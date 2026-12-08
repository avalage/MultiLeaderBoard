#pragma once

#include <functional>
#include <string>

namespace BeatLeader::ScoreSaberProvider {

    struct LeaderboardInfo {
        bool isKnown = false;
        bool isRanked = false;
        bool isQualified = false;
        bool isLoved = false;
        double stars = 0.0;
        double maxPp = 0.0;

        bool CanEstimatePp() const {
            return isRanked && maxPp > 0.0;
        }
    };

    struct PlayerProfile {
        bool valid = false;
        int rank = -1;
        int countryRank = -1;
        float pp = -1.0f;
    };

    int DiffIdForName(std::string const& diffName);
    bool CanRequestLeaderboard(std::string const& hash, std::string const& diffName, std::string const& mode);

    bool TryGetCachedLeaderboardInfo(std::string const& hash, std::string const& diffName, std::string const& mode, LeaderboardInfo& outInfo);
    void GetLeaderboardInfoAsync(
        std::string const& hash,
        std::string const& diffName,
        std::string const& mode,
        std::function<void(LeaderboardInfo const&)> callback
    );

    bool TryGetCachedProfile(std::string const& playerId, PlayerProfile& outProfile);
    void ClearProfileCache(std::string const& playerId);
    void GetProfileAsync(
        std::string const& playerId,
        bool useCache,
        std::function<void(PlayerProfile const&)> callback
    );

    bool TryCalculatePp(
        float accuracy,
        std::string const& modifiers,
        LeaderboardInfo const& info,
        float& outPp
    );

} // namespace BeatLeader::ScoreSaberProvider
