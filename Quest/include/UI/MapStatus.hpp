#pragma once

#include "UI/ReeUIComponentV2.hpp"
#include "API/AccSaberProvider.hpp"
#include "API/ScoreSaberProvider.hpp"
#include "Utils/ModConfig.hpp"
#include "shared/Models/Difficulty.hpp"

#include "HMUI/ImageView.hpp"
#include "TMPro/TextMeshProUGUI.hpp"
#include "UnityEngine/Vector3.hpp"

#include <functional>
#include <optional>
#include <string>

namespace MultiLeaderboard { class MapStatusComponent; }
namespace BeatLeader { using MapStatusComponent = ::MultiLeaderboard::MapStatusComponent; }
DECLARE_CLASS_CUSTOM(MultiLeaderboard, MapStatusComponent, BeatLeader::ReeComponent) {
    DECLARE_INSTANCE_FIELD(HMUI::ImageView*, background);
    DECLARE_INSTANCE_FIELD(TMPro::TextMeshProUGUI*, statusText);
};

namespace BeatLeader {

class MapStatus : public ReeUIComponentV2<MapStatusComponent*> {
public:
    void OnInitialize() override;
    StringW GetContent() override;

    void SetActive(bool value);
    void SetValues(
        std::optional<Difficulty> const& difficulty,
        ScoreSaberProvider::LeaderboardInfo const& scoreSaberInfo,
        AccSaberProvider::DifficultyInfo const& accSaberInfo,
        RankedStarsDisplayMode displayMode
    );
    void SetValues(int rankedStatus, Difficulty const& difficulty);
    void RefreshVisuals();
    void SetHoverCallback(std::function<void(UnityEngine::Vector3 const&, bool, float)> callback);

private:
    void ApplyTheme();
    void UpdateVisuals();
    std::string BeatLeaderOnlyText() const;
    std::string ScoreSaberOnlyText() const;
    std::string AccSaberOnlyText() const;
    std::string BothText() const;
    std::string AllText() const;
    std::string BeatLeaderFallbackText() const;
    std::string BeatLeaderText(bool includeStatus) const;
    std::string ScoreSaberText(bool includeStatus) const;
    std::string AccSaberText(bool includeStatus) const;
    static std::string GetRankedStatusText(int rankedStatus);

    std::function<void(UnityEngine::Vector3 const&, bool, float)> _hoverCallback;
    Difficulty _difficulty {};
    int _rankedStatus = -1;
    bool _hasDifficulty = false;
    ScoreSaberProvider::LeaderboardInfo _scoreSaberInfo {};
    AccSaberProvider::DifficultyInfo _accSaberInfo {};
    RankedStarsDisplayMode _displayMode = RankedStarsDisplayMode::All;
};

} // namespace BeatLeader
