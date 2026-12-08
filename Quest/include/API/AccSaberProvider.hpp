#pragma once

#include <functional>
#include <string>

namespace BeatLeader::AccSaberProvider {

    struct DifficultyInfo {
        bool isKnown = false;
        float complexity = 0.0f;
        std::string status;
        std::string categoryCode;
    };

    struct PlayerProfile {
        bool valid = false;
        int rank = -1;
        int countryRank = -1;
        float ap = -1.0f;
    };

    struct ScoreInfo {
        bool hasAp = false;
        float ap = 0.0f;
    };

    bool CanRequest(std::string const& hash, std::string const& diffName, std::string const& mode);

    bool TryGetCachedDifficulty(std::string const& hash, std::string const& diffName, std::string const& mode, DifficultyInfo& outInfo);
    void GetDifficultyInfoAsync(
        std::string const& hash,
        std::string const& diffName,
        std::string const& mode,
        std::function<void(DifficultyInfo const&)> callback
    );

    bool TryGetCachedProfile(std::string const& playerId, PlayerProfile& outProfile);
    void ClearProfileCache(std::string const& playerId);
    void GetProfileAsync(
        std::string const& playerId,
        bool useCache,
        std::function<void(PlayerProfile const&)> callback
    );

    bool TryGetCachedScore(std::string const& hash, std::string const& diffName, std::string const& mode, std::string const& playerId, ScoreInfo& outInfo);
    void ClearScoreCache(std::string const& hash, std::string const& diffName, std::string const& mode, std::string const& playerId);
    void GetScoreAsync(
        std::string const& hash,
        std::string const& diffName,
        std::string const& mode,
        std::string const& playerId,
        bool useCache,
        std::function<void(ScoreInfo const&)> callback
    );

} // namespace BeatLeader::AccSaberProvider
