#pragma once
#include "config-utils/shared/config-utils.hpp"
#include "metacore/shared/game.hpp"
#include "include/UI/LeaderboardUI.hpp"

enum class ReplaySaveMode {
    KeepLatest = 0,
    KeepBetterScore = 1,
    KeepAllAttempts = 2
};

enum class RankedStarsDisplayMode {
    Both = 0,
    ScoreSaberOnly = 1,
    BeatLeaderOnly = 2,
    AccSaberOnly = 3,
    All = 4
};

DECLARE_CONFIG(ModConfig) {
    CONFIG_VALUE(ServerType, std::string, "ServerType", "Main", "");
    CONFIG_VALUE(DomainType, int, "Domain Type", 0);
    CONFIG_VALUE(SaveLocalReplays, bool, "Keep local replays", true, "Save replays on this device");
    CONFIG_VALUE(KeepFailReplays, bool, "Keep failed replays", true);
    CONFIG_VALUE(KeepExitReplays, bool, "Keep exit replays", true);
    CONFIG_VALUE(KeepPracticeReplays, bool, "Keep practice replays", false);
    CONFIG_VALUE(ReplaySaveMode, int, "Replay save mode", static_cast<int>(ReplaySaveMode::KeepLatest));
    CONFIG_VALUE(AvatarsActive, bool, "Show Avatars", false);
    CONFIG_VALUE(CountryActive, bool, "Show Country", true);
    CONFIG_VALUE(ClansActive, bool, "Show Clans", true);
    CONFIG_VALUE(PpActive, bool, "Show PP", true);
    CONFIG_VALUE(ModifiersActive, bool, "Show Modifiers", true);
    CONFIG_VALUE(MistakesActive, bool, "Show Mistakes", true);
    CONFIG_VALUE(ScoresActive, bool, "Show Scores", true);
    CONFIG_VALUE(TimesetActive, bool, "Show Timeset", true);
    CONFIG_VALUE(Force120Hz, bool, "Force 120Hz Mode", false);
    CONFIG_VALUE(IncognitoList, std::string, "Hidden players", "{}");
    CONFIG_VALUE(ShowReplaySettings, bool, "Show replay buttons", true);
    CONFIG_VALUE(ShowBeatleader, bool, "Show BeatLeader", true, "Priority for BeatLeader or SS");
    CONFIG_VALUE(StarValueToShow, int, "Display Stars", 0);
    CONFIG_VALUE(Context, int, "Selected Context", static_cast<int>(LeaderboardUI::Context::Standard));
    CONFIG_VALUE(CaptureActive, bool, "Show Leaderboard clan capture status", true);
    CONFIG_VALUE(NoticeboardEnabled, bool, "Show Noticeboard in main menu", true);
    CONFIG_VALUE(ExperienceBarEnabled, bool, "Show experience bar", true);
    CONFIG_VALUE(DarkGoldThemeEnabled, bool, "Dark Gold Theme", true);
    CONFIG_VALUE(RankedStarsDisplayMode, int, "Ranked Stars Display Mode", static_cast<int>(RankedStarsDisplayMode::All));
    CONFIG_VALUE(AccSaberProfileStatsDisplay, bool, "Show AccSaber Profile Stats", true);
    CONFIG_VALUE(LeaderboardOtherScoreBackgroundOpacity, float, "Other Score Background Opacity", 1.0f);
};

inline RankedStarsDisplayMode GetRankedStarsDisplayMode() {
    auto value = getModConfig().RankedStarsDisplayMode.GetValue();
    if (value < static_cast<int>(RankedStarsDisplayMode::Both)
        || value > static_cast<int>(RankedStarsDisplayMode::All)) {
        return RankedStarsDisplayMode::All;
    }

    return static_cast<RankedStarsDisplayMode>(value);
}

inline void SetRankedStarsDisplayMode(RankedStarsDisplayMode mode) {
    getModConfig().RankedStarsDisplayMode.SetValue(static_cast<int>(mode));
}

inline ReplaySaveMode GetReplaySaveMode() {
    auto configuredValue = getModConfig().ReplaySaveMode.GetValue();
    if (configuredValue < static_cast<int>(ReplaySaveMode::KeepLatest)
        || configuredValue > static_cast<int>(ReplaySaveMode::KeepAllAttempts)) {
        return ReplaySaveMode::KeepLatest;
    }

    return static_cast<ReplaySaveMode>(configuredValue);
}

inline bool UploadEnabled() {
    return !MetaCore::Game::IsScoreSubmissionDisabled();
}

inline bool UploadDisabledByReplay() {
    for (auto kv : MetaCore::Game::GetScoreSubmissionDisablers()) {
        if (kv == "Replay") {
            return true;
        }
    }
    return false;
}

inline std::string UploadDisablers() {
    std::vector<std::string> disablers;

    // Add MetaCore disablers
    auto metacoreDisablers = MetaCore::Game::GetScoreSubmissionDisablers();
    for (auto disabler : metacoreDisablers) {
        // Only add if not already present
        if (std::find(disablers.begin(), disablers.end(), disabler) == disablers.end()) {
            disablers.push_back(disabler);
        }
    }

    std::string result = "Score submission disabled by ";
    for (int i = 0; i < disablers.size(); i++) {
        result += disablers[i];
        if (i < disablers.size() - 1) {
            result += ", ";
        }
    }
    return result;
}
