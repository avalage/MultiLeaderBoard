#pragma once

#include "GlobalNamespace/PlatformLeaderboardViewController.hpp"
#include "GlobalNamespace/BeatmapKey.hpp"
#include "HMUI/ImageView.hpp"
#include "TMPro/TextMeshProUGUI.hpp"
#include "UI/MapDifficultyPanel.hpp"
#include "UI/LeaderboardInfoPanel.hpp"
#include "UnityEngine/Color.hpp"
#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/Material.hpp"
#include "UnityEngine/Sprite.hpp"
#include "UnityEngine/UI/Image.hpp"
#include "UnityEngine/Vector3.hpp"
#include "shared/Models/Song.hpp"

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>

namespace BeatLeader {

class LeaderboardHeaderManager {
public:
    void EnsureInitialized(GlobalNamespace::PlatformLeaderboardViewController* controller,
                           std::function<void()> homeCallback,
                           std::function<void()> websiteCallback,
                           std::function<void()> settingsCallback);
    void ApplyVoteToCurrentBeatmap(bool rankable, int type);
    void SetBeatmap(GlobalNamespace::BeatmapKey beatmapKey);
    void SetVisible(bool visible);
    void RefreshMapStatus();
    void RefreshTheme();
    bool IsCurrentBeatmapBeatLeaderRanked() const;
    void Reset();

private:
    struct BeatmapLookup {
        std::string hash;
        std::string difficulty;
        std::string mode;
        std::string diffModeKey;

        bool operator==(BeatmapLookup const& other) const {
            return hash == other.hash && diffModeKey == other.diffModeKey;
        }
    };

    bool TryFindHeader(GlobalNamespace::PlatformLeaderboardViewController* controller, UnityEngine::GameObject*& header);
    bool TryGetBeatmapLookup(GlobalNamespace::BeatmapKey beatmapKey, BeatmapLookup& lookup) const;
    void ApplyColors(bool funny);
    void CaptureOriginalHeaderImage();
    void ApplyDarkGoldHeaderImage();
    void RestoreOriginalHeaderImage();
    void ApplyCurrentBeatmapData();
    void ClearCurrentBeatmapData();

    UnityEngine::GameObject* _header = nullptr;
    HMUI::ImageView* _headerImage = nullptr;
    HMUI::ImageView* _darkGoldHeaderBackground = nullptr;
    TMPro::TextMeshProUGUI* _headerText = nullptr;
    BeatLeader::MapDifficultyPanel* _mapDifficultyPanel = nullptr;
    BeatLeader::LeaderboardInfoPanel* _infoPanel = nullptr;
    std::map<std::string, Song> _mapInfos;
    std::optional<BeatmapLookup> _currentLookup;
    int _requestId = 0;
    bool _isVisible = false;
    bool _capturedOriginalHeader = false;

    UnityEngine::Sprite* _originalHeaderSprite = nullptr;
    UnityEngine::Material* _originalHeaderMaterial = nullptr;
    UnityEngine::UI::Image::Type _originalHeaderType = UnityEngine::UI::Image::Type::Simple;
    bool _originalHeaderPreserveAspect = false;
    UnityEngine::Color _originalHeaderColor = UnityEngine::Color(1.0f, 1.0f, 1.0f, 1.0f);
    UnityEngine::Color _originalHeaderColor0 = UnityEngine::Color(0.5f, 0.5f, 0.5f, 1.0f);
    UnityEngine::Color _originalHeaderColor1 = UnityEngine::Color(0.5f, 0.5f, 0.5f, 1.0f);
    UnityEngine::Vector3 _originalHeaderScale = UnityEngine::Vector3(1.0f, 1.0f, 1.0f);
};

namespace LeaderboardHeaderManagerNS {
    extern LeaderboardHeaderManager Instance;
}

} // namespace BeatLeader
