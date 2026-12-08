#pragma once

#include "UI/ReeUIComponentV2.hpp"
#include "UI/CaptorClanUI.hpp"
#include "UI/HeaderButton.hpp"
#include "UI/MapTypePanel.hpp"
#include "UI/MapStatus.hpp"
#include "UI/RankedStarsModeButton.hpp"
#include "API/AccSaberProvider.hpp"
#include "API/ScoreSaberProvider.hpp"
#include "Managers/MapTypesManager.hpp"
#include "shared/Models/Difficulty.hpp"

#include <functional>
#include <optional>
#include <utility>

namespace MultiLeaderboard { class LeaderboardInfoPanelComponent; }
namespace BeatLeader { using LeaderboardInfoPanelComponent = ::MultiLeaderboard::LeaderboardInfoPanelComponent; }
DECLARE_CLASS_CUSTOM(MultiLeaderboard, LeaderboardInfoPanelComponent, BeatLeader::ReeComponent) {
    DECLARE_INSTANCE_FIELD(BeatLeader::HeaderButtonComponent*, _homeButton);
    DECLARE_INSTANCE_FIELD(BeatLeader::HeaderButtonComponent*, _websiteButton);
    DECLARE_INSTANCE_FIELD(BeatLeader::HeaderButtonComponent*, _settingsButton);
    DECLARE_INSTANCE_FIELD(BeatLeader::RankedStarsModeButtonComponent*, _rankedStarsModeButton);
    DECLARE_INSTANCE_FIELD(BeatLeader::MapStatusComponent*, _mapStatus);
    DECLARE_INSTANCE_FIELD(BeatLeader::MapTypePanelComponent*, _mapTypePanel0);
    DECLARE_INSTANCE_FIELD(BeatLeader::MapTypePanelComponent*, _mapTypePanel1);
    DECLARE_INSTANCE_FIELD(BeatLeader::MapTypePanelComponent*, _mapTypePanel2);
    DECLARE_INSTANCE_FIELD(BeatLeader::CaptorClanComponent*, _captorClan);

    DECLARE_INSTANCE_METHOD(void, Awake);
};

namespace BeatLeader {

class LeaderboardInfoPanel : public ReeUIComponentV2<LeaderboardInfoPanelComponent*> {
public:
    void OnInitialize() override;
    void OnDispose() override;
    StringW GetContent() override;

    void SetActive(bool value);
    void SetCallbacks(std::function<void()> homeCallback, std::function<void()> websiteCallback, std::function<void()> settingsCallback);
    void SetMapStatusHoverCallback(std::function<void(UnityEngine::Vector3 const&, bool, float)> callback);
    void ClearBeatmapData();
    void SetMapDifficulty(Difficulty const& difficulty);
    void SetScoreSaberInfo(ScoreSaberProvider::LeaderboardInfo const& info);
    void SetAccSaberInfo(AccSaberProvider::DifficultyInfo const& info);
    void RefreshMapStatus();

private:
    HeaderButton* GetHomeButton();
    HeaderButton* GetWebsiteButton();
    HeaderButton* GetSettingsButton();
    RankedStarsModeButton* GetRankedStarsModeButton();
    MapStatus* GetMapStatusView();
    MapTypePanel* GetMapTypePanel(int index);
    CaptorClanView* GetCaptorClanView();
    void ApplyButtonSetup();
    void ApplyBeatmapState();
    void ApplyMapTypes();
    void CycleRankedStarsDisplayMode();

    std::function<void()> _homeCallback;
    std::function<void()> _websiteCallback;
    std::function<void()> _settingsCallback;
    std::optional<Difficulty> _difficulty;
    ScoreSaberProvider::LeaderboardInfo _scoreSaberInfo {};
    AccSaberProvider::DifficultyInfo _accSaberInfo {};
    int _mapTypesCallbackId = 0;
};

} // namespace BeatLeader
