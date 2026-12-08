#include "include/API/ScoreSaberProvider.hpp"

#include "include/Utils/WebUtils.hpp"
#include "main.hpp"

#include "beatsaber-hook/shared/config/rapidjson-utils.hpp"
#include "bsml/shared/BSML/MainThreadScheduler.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cmath>
#include <mutex>
#include <unordered_map>

namespace BeatLeader::ScoreSaberProvider {

    namespace {
        constexpr double kScoreSaberStarsToMaxPp = 42.114296;
        constexpr float kNoFailAccuracyMultiplier = 0.5f;
        constexpr auto kCacheTtl = std::chrono::minutes(10);

        struct CurvePoint {
            double accuracy;
            double multiplier;
        };

        // Exact ScoreSaber standardCurve matching PC MultiLeaderboard / PPCounter
        constexpr std::array<CurvePoint, 37> kAccuracyCurve = {{
            {0.0, 0.0},
            {0.6, 0.182232335},
            {0.65, 0.586601},
            {0.7, 0.6125566},
            {0.75, 0.6451808},
            {0.8, 0.6872269},
            {0.825, 0.7150466},
            {0.85, 0.746229053},
            {0.875, 0.781693459},
            {0.9, 0.825756133},
            {0.91, 0.8488376},
            {0.92, 0.872871041},
            {0.93, 0.9039994},
            {0.94, 0.9417363},
            {0.95, 1.0},
            {0.955, 1.0388633},
            {0.96, 1.08718836},
            {0.965, 1.155212},
            {0.97, 1.24858081},
            {0.9725, 1.30903327},
            {0.975, 1.38071024},
            {0.9775, 1.46647263},
            {0.98, 1.570241},
            {0.9825, 1.69753623},
            {0.985, 1.85638881},
            {0.9875, 2.058947},
            {0.99, 2.32450628},
            {0.99125, 2.49029064},
            {0.9925, 2.68566775},
            {0.99375, 2.91901565},
            {0.995, 3.20220184},
            {0.99625, 3.55261445},
            {0.9975, 3.99679351},
            {0.99825, 4.32502747},
            {0.999, 4.715471},
            {0.9995, 5.01954365},
            {1.0, 5.36739445}
        }};

        struct LeaderboardCacheEntry {
            LeaderboardInfo info;
            std::chrono::steady_clock::time_point expiresAt;
        };

        struct ProfileCacheEntry {
            PlayerProfile profile;
            std::chrono::steady_clock::time_point expiresAt;
        };

        std::mutex gCacheMutex;
        std::unordered_map<std::string, LeaderboardCacheEntry> gLeaderboardCache;
        std::unordered_map<std::string, ProfileCacheEntry> gProfileCache;

        std::string ToUpper(std::string value) {
            std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
                return static_cast<char>(std::toupper(c));
            });
            return value;
        }

        std::string NormalizeGameMode(std::string const& mode) {
            if (mode.rfind("Solo", 0) == 0) {
                return mode;
            }
            return "Solo" + mode;
        }

        std::string MakeLeaderboardKey(std::string const& hash, int diffId, std::string const& mode) {
            return ToUpper(hash) + "|" + std::to_string(diffId) + "|" + NormalizeGameMode(mode);
        }

        bool ReadBoolField(rapidjson::Value const& obj, char const* name, bool defaultValue = false) {
            if (!obj.IsObject() || !obj.HasMember(name)) {
                return defaultValue;
            }
            auto const& v = obj[name];
            if (v.IsBool()) return v.GetBool();
            if (v.IsInt()) return v.GetInt() != 0;
            return defaultValue;
        }

        bool ReadDoubleField(rapidjson::Value const& obj, std::initializer_list<char const*> names, double& outVal) {
            if (!obj.IsObject()) return false;
            for (auto const* name : names) {
                if (!obj.HasMember(name)) continue;
                auto const& v = obj[name];
                if (v.IsNumber()) {
                    outVal = v.GetDouble();
                    return true;
                }
                if (v.IsString()) {
                    try {
                        outVal = std::stod(v.GetString());
                        return true;
                    } catch (...) {}
                }
            }
            return false;
        }

        bool ReadIntField(rapidjson::Value const& obj, std::initializer_list<char const*> names, int& outVal) {
            if (!obj.IsObject()) return false;
            for (auto const* name : names) {
                if (!obj.HasMember(name)) continue;
                auto const& v = obj[name];
                if (v.IsInt()) {
                    outVal = v.GetInt();
                    return true;
                }
                if (v.IsInt64()) {
                    outVal = static_cast<int>(v.GetInt64());
                    return true;
                }
                if (v.IsString()) {
                    try {
                        outVal = std::stoi(v.GetString());
                        return true;
                    } catch (...) {}
                }
            }
            return false;
        }

        bool ParseLeaderboardInfo(rapidjson::Document const& doc, LeaderboardInfo& outInfo) {
            if (!doc.IsObject()) {
                return false;
            }
            double stars = 0.0;
            ReadDoubleField(doc, {"stars"}, stars);
            bool ranked = ReadBoolField(doc, "ranked", false);
            bool qualified = ReadBoolField(doc, "qualified", false);
            bool loved = ReadBoolField(doc, "loved", false);

            outInfo.isKnown = true;
            outInfo.isRanked = ranked && stars > 0.0;
            outInfo.isQualified = qualified;
            outInfo.isLoved = loved;
            outInfo.stars = stars;
            outInfo.maxPp = outInfo.isRanked ? (stars * kScoreSaberStarsToMaxPp) : 0.0;
            return true;
        }

        bool ParsePlayerProfile(rapidjson::Document const& doc, PlayerProfile& outProfile) {
            if (!doc.IsObject()) {
                return false;
            }
            rapidjson::Value const* target = &doc;
            if (doc.HasMember("playerInfo") && doc["playerInfo"].IsObject()) {
                target = &doc["playerInfo"];
            } else if (doc.HasMember("player") && doc["player"].IsObject()) {
                target = &doc["player"];
            }

            int rank = -1;
            int countryRank = -1;
            double ppDouble = -1.0;
            bool hasRank = ReadIntField(*target, {"rank", "globalRank"}, rank);
            bool hasCountry = ReadIntField(*target, {"countryRank", "country_rank"}, countryRank);
            bool hasPp = ReadDoubleField(*target, {"pp", "rankedPP"}, ppDouble);
            if (!hasRank && !hasCountry && !hasPp) {
                return false;
            }

            outProfile.valid = true;
            outProfile.rank = hasRank ? rank : -1;
            outProfile.countryRank = hasCountry ? countryRank : -1;
            outProfile.pp = hasPp ? static_cast<float>(ppDouble) : -1.0f;
            return true;
        }

        bool HasModifier(std::string const& modifiers, std::string const& targetUpper) {
            if (modifiers.empty()) return false;
            size_t start = 0;
            while (start < modifiers.size()) {
                size_t end = modifiers.find_first_of(",; ", start);
                if (end == std::string::npos) end = modifiers.size();
                if (end > start) {
                    std::string token = ToUpper(modifiers.substr(start, end - start));
                    if (token == targetUpper) {
                        return true;
                    }
                }
                start = end + 1;
            }
            return false;
        }

        double CurveMultiplier(double accuracy) {
            if (accuracy >= kAccuracyCurve.back().accuracy) {
                return kAccuracyCurve.back().multiplier;
            }
            for (size_t i = 0; i + 1 < kAccuracyCurve.size(); ++i) {
                auto const& lower = kAccuracyCurve[i];
                auto const& upper = kAccuracyCurve[i + 1];
                if (accuracy < lower.accuracy || accuracy > upper.accuracy) {
                    continue;
                }
                double range = upper.accuracy - lower.accuracy;
                if (range <= 0.0) return upper.multiplier;
                double t = (accuracy - lower.accuracy) / range;
                return lower.multiplier + (upper.multiplier - lower.multiplier) * t;
            }
            return 0.0;
        }
    } // namespace

    int DiffIdForName(std::string const& diffName) {
        std::string upper = ToUpper(diffName);
        if (upper == "EASY") return 1;
        if (upper == "NORMAL") return 3;
        if (upper == "HARD") return 5;
        if (upper == "EXPERT") return 7;
        if (upper == "EXPERTPLUS" || upper == "EXPERT_PLUS") return 9;
        return 0;
    }

    bool CanRequestLeaderboard(std::string const& hash, std::string const& diffName, std::string const& mode) {
        return !hash.empty() && !mode.empty() && DiffIdForName(diffName) > 0;
    }

    bool TryGetCachedLeaderboardInfo(std::string const& hash, std::string const& diffName, std::string const& mode, LeaderboardInfo& outInfo) {
        int diffId = DiffIdForName(diffName);
        if (hash.empty() || mode.empty() || diffId == 0) {
            return false;
        }
        std::string key = MakeLeaderboardKey(hash, diffId, mode);
        std::lock_guard<std::mutex> lock(gCacheMutex);
        auto it = gLeaderboardCache.find(key);
        if (it == gLeaderboardCache.end()) {
            return false;
        }
        if (std::chrono::steady_clock::now() >= it->second.expiresAt) {
            gLeaderboardCache.erase(it);
            return false;
        }
        outInfo = it->second.info;
        return true;
    }

    void GetLeaderboardInfoAsync(
        std::string const& hash,
        std::string const& diffName,
        std::string const& mode,
        std::function<void(LeaderboardInfo const&)> callback
    ) {
        int diffId = DiffIdForName(diffName);
        if (hash.empty() || mode.empty() || diffId == 0) {
            if (callback) {
                BSML::MainThreadScheduler::Schedule([callback]() {
                    callback(LeaderboardInfo{});
                });
            }
            return;
        }

        LeaderboardInfo cached;
        if (TryGetCachedLeaderboardInfo(hash, diffName, mode, cached)) {
            if (callback) {
                BSML::MainThreadScheduler::Schedule([callback, cached]() {
                    callback(cached);
                });
            }
            return;
        }

        std::string cacheKey = MakeLeaderboardKey(hash, diffId, mode);
        std::string url = "https://scoresaber.com/api/leaderboard/by-hash/" + ToUpper(hash)
            + "/info?difficulty=" + std::to_string(diffId)
            + "&gameMode=" + NormalizeGameMode(mode);

        WebUtils::GetJSONAsync(url, [cacheKey, callback](long status, bool parseError, rapidjson::Document const& doc) {
            LeaderboardInfo info;
            if (status == 200 && !parseError) {
                ParseLeaderboardInfo(doc, info);
            }
            if (status == 200 || status == 404) {
                std::lock_guard<std::mutex> lock(gCacheMutex);
                gLeaderboardCache[cacheKey] = LeaderboardCacheEntry{
                    info,
                    std::chrono::steady_clock::now() + kCacheTtl
                };
            }
            if (callback) {
                BSML::MainThreadScheduler::Schedule([callback, info]() {
                    callback(info);
                });
            }
        });
    }

    bool TryGetCachedProfile(std::string const& playerId, PlayerProfile& outProfile) {
        if (playerId.empty() || playerId == "0") {
            return false;
        }
        std::lock_guard<std::mutex> lock(gCacheMutex);
        auto it = gProfileCache.find(playerId);
        if (it == gProfileCache.end()) {
            return false;
        }
        if (std::chrono::steady_clock::now() >= it->second.expiresAt) {
            gProfileCache.erase(it);
            return false;
        }
        outProfile = it->second.profile;
        return true;
    }

    void ClearProfileCache(std::string const& playerId) {
        std::lock_guard<std::mutex> lock(gCacheMutex);
        gProfileCache.erase(playerId);
    }

    void GetProfileAsync(
        std::string const& playerId,
        bool useCache,
        std::function<void(PlayerProfile const&)> callback
    ) {
        if (playerId.empty() || playerId == "0") {
            if (callback) {
                BSML::MainThreadScheduler::Schedule([callback]() {
                    callback(PlayerProfile{});
                });
            }
            return;
        }

        if (useCache) {
            PlayerProfile cached;
            if (TryGetCachedProfile(playerId, cached)) {
                if (callback) {
                    BSML::MainThreadScheduler::Schedule([callback, cached]() {
                        callback(cached);
                    });
                }
                return;
            }
        } else {
            ClearProfileCache(playerId);
        }

        std::string url = "https://scoresaber.com/api/player/" + playerId + "/full";
        if (!useCache) {
            auto nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch()
            ).count();
            url += "?_=" + std::to_string(nowMs);
        }

        WebUtils::GetJSONAsync(url, [playerId, callback](long status, bool parseError, rapidjson::Document const& doc) {
            PlayerProfile profile;
            bool parsed = (status == 200 && !parseError && ParsePlayerProfile(doc, profile));
            BeatLeaderLogger.info("[ScoreSaber] Profile id={} status={} parseErr={} valid={} rank={} pp={}",
                playerId, status, parseError, parsed, profile.rank, profile.pp);
            if (parsed) {
                std::lock_guard<std::mutex> lock(gCacheMutex);
                gProfileCache[playerId] = ProfileCacheEntry{
                    profile,
                    std::chrono::steady_clock::now() + kCacheTtl
                };
            } else if (status == 404) {
                std::lock_guard<std::mutex> lock(gCacheMutex);
                gProfileCache[playerId] = ProfileCacheEntry{
                    PlayerProfile{},
                    std::chrono::steady_clock::now() + kCacheTtl
                };
            }
            if (callback) {
                BSML::MainThreadScheduler::Schedule([callback, profile]() {
                    callback(profile);
                });
            }
        });
    }

    bool TryCalculatePp(
        float accuracy,
        std::string const& modifiers,
        LeaderboardInfo const& info,
        float& outPp
    ) {
        outPp = 0.0f;
        if (!info.CanEstimatePp()) {
            return false;
        }

        double normalized = accuracy > 1.0f ? (static_cast<double>(accuracy) / 100.0) : static_cast<double>(accuracy);
        if (HasModifier(modifiers, "NF")) {
            normalized *= kNoFailAccuracyMultiplier;
        }
        normalized = std::clamp(normalized, 0.0, 1.0);
        if (normalized <= 0.0) {
            return false;
        }

        double mult = CurveMultiplier(normalized);
        if (mult <= 0.0) {
            return false;
        }

        double val = info.maxPp * mult;
        outPp = static_cast<float>(std::round(val * 100.0) / 100.0);
        return outPp > 0.0f;
    }

} // namespace BeatLeader::ScoreSaberProvider
