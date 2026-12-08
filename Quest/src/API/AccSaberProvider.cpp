#include "include/API/AccSaberProvider.hpp"

#include "include/Utils/WebUtils.hpp"
#include "main.hpp"

#include "beatsaber-hook/shared/config/rapidjson-utils.hpp"
#include "bsml/shared/BSML/MainThreadScheduler.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <mutex>
#include <unordered_map>

namespace BeatLeader::AccSaberProvider {

    namespace {
        constexpr char const* kBaseUrl = "https://api.accsaberreloaded.com/v1";
        constexpr char const* kOverallCategoryId = "b0000000-0000-0000-0000-000000000005";
        constexpr auto kCacheTtl = std::chrono::minutes(10);

        struct DifficultyCacheEntry {
            DifficultyInfo info;
            std::chrono::steady_clock::time_point expiresAt;
        };

        struct ProfileCacheEntry {
            PlayerProfile profile;
            std::chrono::steady_clock::time_point expiresAt;
        };

        struct ScoreCacheEntry {
            ScoreInfo info;
            std::chrono::steady_clock::time_point expiresAt;
        };

        std::mutex gCacheMutex;
        std::unordered_map<std::string, DifficultyCacheEntry> gDifficultyCache;
        std::unordered_map<std::string, ProfileCacheEntry> gProfileCache;
        std::unordered_map<std::string, ScoreCacheEntry> gScoreCache;

        std::string ToUpper(std::string value) {
            std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
                return static_cast<char>(std::toupper(c));
            });
            return value;
        }

        std::string ToLower(std::string value) {
            std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return value;
        }

        bool EqualsIgnoreCase(std::string const& a, std::string const& b) {
            return ToUpper(a) == ToUpper(b);
        }

        bool IsStandardMode(std::string const& mode) {
            return EqualsIgnoreCase(mode, "Standard") || EqualsIgnoreCase(mode, "SoloStandard");
        }

        bool TryNormalizeDifficulty(std::string const& diffName, std::string& outNormalized) {
            std::string upper = ToUpper(diffName);
            if (upper == "EASY") { outNormalized = "EASY"; return true; }
            if (upper == "NORMAL") { outNormalized = "NORMAL"; return true; }
            if (upper == "HARD") { outNormalized = "HARD"; return true; }
            if (upper == "EXPERT") { outNormalized = "EXPERT"; return true; }
            if (upper == "EXPERTPLUS" || upper == "EXPERT_PLUS") { outNormalized = "EXPERT_PLUS"; return true; }
            return false;
        }

        std::string MakeDifficultyKey(std::string const& hash, std::string const& normalizedDiff) {
            return ToUpper(hash) + "|" + normalizedDiff + "|Standard";
        }

        std::string MakeScoreKey(std::string const& hash, std::string const& normalizedDiff, std::string const& playerId) {
            return playerId + "|" + ToUpper(hash) + "|" + normalizedDiff + "|Standard";
        }

        bool ReadIntField(rapidjson::Value const& obj, std::initializer_list<char const*> names, int& outVal) {
            if (!obj.IsObject()) return false;
            for (auto const* name : names) {
                if (!obj.HasMember(name)) continue;
                auto const& v = obj[name];
                if (v.IsInt()) { outVal = v.GetInt(); return true; }
                if (v.IsInt64()) { outVal = static_cast<int>(v.GetInt64()); return true; }
                if (v.IsString()) {
                    try { outVal = std::stoi(v.GetString()); return true; } catch (...) {}
                }
            }
            return false;
        }

        bool ReadFloatField(rapidjson::Value const& obj, std::initializer_list<char const*> names, float& outVal) {
            if (!obj.IsObject()) return false;
            for (auto const* name : names) {
                if (!obj.HasMember(name)) continue;
                auto const& v = obj[name];
                if (v.IsNumber()) { outVal = static_cast<float>(v.GetDouble()); return true; }
                if (v.IsString()) {
                    try { outVal = std::stof(v.GetString()); return true; } catch (...) {}
                }
            }
            return false;
        }

        std::string ReadStringField(rapidjson::Value const& obj, std::initializer_list<char const*> names) {
            if (!obj.IsObject()) return "";
            for (auto const* name : names) {
                if (!obj.HasMember(name)) continue;
                auto const& v = obj[name];
                if (v.IsString()) return v.GetString();
            }
            return "";
        }

        rapidjson::Value const* FindDifficultyInArray(rapidjson::Value const& arr, std::string const& normalizedDiff) {
            if (!arr.IsArray() || arr.Empty()) return nullptr;
            for (auto const& item : arr.GetArray()) {
                std::string d = ReadStringField(item, {"difficulty", "difficultyName", "difficultyString"});
                if (EqualsIgnoreCase(d, normalizedDiff)) {
                    return &item;
                }
            }
            return &arr[0];
        }

        bool ParseDifficulty(rapidjson::Document const& doc, std::string const& normalizedDiff, DifficultyInfo& outInfo) {
            rapidjson::Value const* diffToken = nullptr;
            if (doc.IsArray()) {
                diffToken = FindDifficultyInArray(doc, normalizedDiff);
            } else if (doc.IsObject()) {
                if (doc.HasMember("difficulties") && doc["difficulties"].IsArray()) {
                    diffToken = FindDifficultyInArray(doc["difficulties"], normalizedDiff);
                } else if (doc.HasMember("complexity")) {
                    diffToken = &doc;
                }
            }
            if (!diffToken || !diffToken->IsObject()) {
                return false;
            }

            float complexity = 0.0f;
            if (!ReadFloatField(*diffToken, {"complexity"}, complexity) || complexity <= 0.0f) {
                return false;
            }

            outInfo.isKnown = true;
            outInfo.complexity = complexity;
            outInfo.status = ReadStringField(*diffToken, {"status", "rankedStatus"});
            outInfo.categoryCode = ReadStringField(*diffToken, {"categoryCode", "categoryId"});
            return true;
        }

        rapidjson::Value const* FindOverallStatsToken(rapidjson::Value const& statistics) {
            if (statistics.IsArray()) {
                for (auto const& item : statistics.GetArray()) {
                    std::string catId = ReadStringField(item, {"categoryId"});
                    if (EqualsIgnoreCase(catId, kOverallCategoryId)) {
                        return &item;
                    }
                }
                return statistics.Empty() ? nullptr : &statistics[0];
            }
            if (statistics.IsObject()) {
                if (statistics.HasMember("overall") && statistics["overall"].IsObject()) {
                    return &statistics["overall"];
                }
                if (statistics.HasMember("overall_acc") && statistics["overall_acc"].IsObject()) {
                    return &statistics["overall_acc"];
                }
                return &statistics;
            }
            return nullptr;
        }

        bool ParseProfile(rapidjson::Document const& doc, PlayerProfile& outProfile) {
            if (!doc.IsObject() || !doc.HasMember("statistics")) {
                return false;
            }
            auto const* statsToken = FindOverallStatsToken(doc["statistics"]);
            if (!statsToken || !statsToken->IsObject()) {
                return false;
            }

            int rank = -1;
            int countryRank = -1;
            float ap = -1.0f;
            bool hasRank = ReadIntField(*statsToken, {"ranking", "rank"}, rank);
            bool hasCountry = ReadIntField(*statsToken, {"countryRanking", "countryRank"}, countryRank);
            bool hasAp = ReadFloatField(*statsToken, {"ap", "weightedAp"}, ap);
            if (!hasRank && !hasCountry && !hasAp) {
                return false;
            }

            outProfile.valid = true;
            outProfile.rank = hasRank ? rank : -1;
            outProfile.countryRank = hasCountry ? countryRank : -1;
            outProfile.ap = hasAp ? ap : -1.0f;
            return true;
        }

        bool ParseScore(rapidjson::Document const& doc, ScoreInfo& outInfo) {
            if (!doc.IsObject()) {
                return false;
            }
            float ap = 0.0f;
            if (!ReadFloatField(doc, {"ap"}, ap) || ap <= 0.0f) {
                return false;
            }
            outInfo.hasAp = true;
            outInfo.ap = ap;
            return true;
        }
    } // namespace

    bool CanRequest(std::string const& hash, std::string const& diffName, std::string const& mode) {
        std::string norm;
        return !hash.empty() && IsStandardMode(mode) && TryNormalizeDifficulty(diffName, norm);
    }

    bool TryGetCachedDifficulty(std::string const& hash, std::string const& diffName, std::string const& mode, DifficultyInfo& outInfo) {
        std::string norm;
        if (hash.empty() || !IsStandardMode(mode) || !TryNormalizeDifficulty(diffName, norm)) {
            return false;
        }
        std::string key = MakeDifficultyKey(hash, norm);
        std::lock_guard<std::mutex> lock(gCacheMutex);
        auto it = gDifficultyCache.find(key);
        if (it == gDifficultyCache.end()) {
            return false;
        }
        if (std::chrono::steady_clock::now() >= it->second.expiresAt) {
            gDifficultyCache.erase(it);
            return false;
        }
        outInfo = it->second.info;
        return true;
    }

    void GetDifficultyInfoAsync(
        std::string const& hash,
        std::string const& diffName,
        std::string const& mode,
        std::function<void(DifficultyInfo const&)> callback
    ) {
        std::string norm;
        if (hash.empty() || !IsStandardMode(mode) || !TryNormalizeDifficulty(diffName, norm)) {
            if (callback) {
                BSML::MainThreadScheduler::Schedule([callback]() {
                    callback(DifficultyInfo{});
                });
            }
            return;
        }

        DifficultyInfo cached;
        if (TryGetCachedDifficulty(hash, diffName, mode, cached)) {
            if (callback) {
                BSML::MainThreadScheduler::Schedule([callback, cached]() {
                    callback(cached);
                });
            }
            return;
        }

        std::string cacheKey = MakeDifficultyKey(hash, norm);
        std::string url = std::string(kBaseUrl) + "/maps/hash/" + ToUpper(hash) + "?difficulty=" + norm;

        auto doRequest = [cacheKey, norm, url, callback](int attempt, auto&& selfRef) -> void {
            WebUtils::GetJSONAsync(url, [cacheKey, norm, url, callback, attempt, selfRef](long status, bool parseError, rapidjson::Document const& doc) {
                if ((status <= 0 || status >= 500) && attempt == 0) {
                    selfRef(1, selfRef);
                    return;
                }
                DifficultyInfo info;
                if (status == 200 && !parseError) {
                    ParseDifficulty(doc, norm, info);
                }
                if (status == 200 || status == 404) {
                    std::lock_guard<std::mutex> lock(gCacheMutex);
                    gDifficultyCache[cacheKey] = DifficultyCacheEntry{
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
        };
        doRequest(0, doRequest);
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

        std::string url = std::string(kBaseUrl) + "/users/" + playerId + "?statistics=true";
        if (!useCache) {
            auto nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch()
            ).count();
            url += "&_=" + std::to_string(nowMs);
        }

        auto doProfileReq = [playerId, url, callback](int attempt, auto&& selfRef) -> void {
            WebUtils::GetJSONAsync(url, [playerId, url, callback, attempt, selfRef](long status, bool parseError, rapidjson::Document const& doc) {
                if ((status <= 0 || status >= 500) && attempt == 0) {
                    selfRef(1, selfRef);
                    return;
                }
                PlayerProfile profile;
                bool parsed = (status == 200 && !parseError && ParseProfile(doc, profile));
                BeatLeaderLogger.info("[AccSaber] Profile id={} status={} parseErr={} valid={} rank={} ap={}",
                    playerId, status, parseError, parsed, profile.rank, profile.ap);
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
        };
        doProfileReq(0, doProfileReq);
    }

    bool TryGetCachedScore(std::string const& hash, std::string const& diffName, std::string const& mode, std::string const& playerId, ScoreInfo& outInfo) {
        std::string norm;
        if (hash.empty() || playerId.empty() || !IsStandardMode(mode) || !TryNormalizeDifficulty(diffName, norm)) {
            return false;
        }
        std::string key = MakeScoreKey(hash, norm, playerId);
        std::lock_guard<std::mutex> lock(gCacheMutex);
        auto it = gScoreCache.find(key);
        if (it == gScoreCache.end()) {
            return false;
        }
        if (std::chrono::steady_clock::now() >= it->second.expiresAt) {
            gScoreCache.erase(it);
            return false;
        }
        outInfo = it->second.info;
        return true;
    }

    void ClearScoreCache(std::string const& hash, std::string const& diffName, std::string const& mode, std::string const& playerId) {
        std::string norm;
        if (!TryNormalizeDifficulty(diffName, norm)) return;
        std::lock_guard<std::mutex> lock(gCacheMutex);
        gScoreCache.erase(MakeScoreKey(hash, norm, playerId));
    }

    void GetScoreAsync(
        std::string const& hash,
        std::string const& diffName,
        std::string const& mode,
        std::string const& playerId,
        bool useCache,
        std::function<void(ScoreInfo const&)> callback
    ) {
        std::string norm;
        if (hash.empty() || playerId.empty() || !IsStandardMode(mode) || !TryNormalizeDifficulty(diffName, norm)) {
            if (callback) {
                BSML::MainThreadScheduler::Schedule([callback]() {
                    callback(ScoreInfo{});
                });
            }
            return;
        }

        if (useCache) {
            ScoreInfo cached;
            if (TryGetCachedScore(hash, diffName, mode, playerId, cached)) {
                if (callback) {
                    BSML::MainThreadScheduler::Schedule([callback, cached]() {
                        callback(cached);
                    });
                }
                return;
            }
        } else {
            ClearScoreCache(hash, diffName, mode, playerId);
        }

        std::string cacheKey = MakeScoreKey(hash, norm, playerId);
        std::string url = std::string(kBaseUrl) + "/users/" + playerId
            + "/scores/by-hash/" + ToLower(hash)
            + "?difficulty=" + norm
            + "&characteristic=Standard";

        WebUtils::GetJSONAsync(url, [cacheKey, callback](long status, bool parseError, rapidjson::Document const& doc) {
            ScoreInfo info;
            if (status == 200 && !parseError) {
                ParseScore(doc, info);
            }
            if (status == 200 || status == 404) {
                std::lock_guard<std::mutex> lock(gCacheMutex);
                gScoreCache[cacheKey] = ScoreCacheEntry{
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

} // namespace BeatLeader::AccSaberProvider
