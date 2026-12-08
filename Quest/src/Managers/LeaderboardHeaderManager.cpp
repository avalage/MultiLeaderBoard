#include "include/Managers/LeaderboardHeaderManager.hpp"

#include "beatsaber-hook/shared/config/rapidjson-utils.hpp"
#include "bsml/shared/BSML/MainThreadScheduler.hpp"

#include "include/API/AccSaberProvider.hpp"
#include "include/API/ScoreSaberProvider.hpp"
#include "include/Enhancers/MapEnhancer.hpp"
#include "include/UI/DarkGoldTheme.hpp"
#include "include/UI/ModifiersUI.hpp"
#include "include/Utils/WebUtils.hpp"
#include "GlobalNamespace/BeatmapCharacteristicSO.hpp"
#include "UnityEngine/CanvasRenderer.hpp"
#include "UnityEngine/RectTransform.hpp"
#include "UnityEngine/Vector2.hpp"

#include <regex>

namespace {
    UnityEngine::Color FunnyColor = UnityEngine::Color(0.64f, 0.64f, 0.64f, 1.0f);
    UnityEngine::Color FunnyColor0 = UnityEngine::Color(0.93f, 0.0f, 0.55f, 1.0f);
    UnityEngine::Color FunnyColor1 = UnityEngine::Color(0.25f, 0.52f, 0.9f, 1.0f);

    UnityEngine::Color BoringColor = UnityEngine::Color(0.5f, 0.5f, 0.5f, 1.0f);

    constexpr float kDarkGoldHeaderScaleX = 1.04f;
    constexpr float kDarkGoldHeaderScaleY = 1.02f;
}

namespace BeatLeader {
    namespace LeaderboardHeaderManagerNS {
        LeaderboardHeaderManager Instance {};
    }

    void LeaderboardHeaderManager::EnsureInitialized(GlobalNamespace::PlatformLeaderboardViewController* controller,
                                                     std::function<void()> homeCallback,
                                                     std::function<void()> websiteCallback,
                                                     std::function<void()> settingsCallback) {
        if (_infoPanel) {
            _infoPanel->SetCallbacks(std::move(homeCallback), std::move(websiteCallback), std::move(settingsCallback));
            return;
        }

        UnityEngine::GameObject* header = nullptr;
        if (!TryFindHeader(controller, header)) {
            return;
        }

        _header = header;
        _headerText = header->GetComponentInChildren<TMPro::TextMeshProUGUI*>();
        _headerImage = header->GetComponentInChildren<HMUI::ImageView*>();

        if (!_headerImage) {
            return;
        }

        CaptureOriginalHeaderImage();

        auto* infoPanel = BeatLeader::LeaderboardInfoPanel::Instantiate<BeatLeader::LeaderboardInfoPanel>(_headerImage->get_transform());
        infoPanel->LocalComponent()->ManualInit(_headerImage->get_transform());
        infoPanel->SetCallbacks(std::move(homeCallback), std::move(websiteCallback), std::move(settingsCallback));
        infoPanel->SetActive(false);

        ::UnityW<::UnityEngine::Transform> leaderboardTransform = controller->get_transform();
        auto* mapDifficultyPanel = BeatLeader::MapDifficultyPanel::Instantiate<BeatLeader::MapDifficultyPanel>(leaderboardTransform);
        mapDifficultyPanel->LocalComponent()->ManualInit(leaderboardTransform);
        mapDifficultyPanel->Clear();

        infoPanel->SetMapStatusHoverCallback([this](UnityEngine::Vector3 const& worldPos, bool isHovered, float progress) {
            if (_mapDifficultyPanel) {
                _mapDifficultyPanel->SetHoverState(worldPos, isHovered, progress);
            }
        });

        _mapDifficultyPanel = mapDifficultyPanel;
        _infoPanel = infoPanel;
        ApplyCurrentBeatmapData();
    }

    void LeaderboardHeaderManager::SetBeatmap(GlobalNamespace::BeatmapKey beatmapKey) {
        BeatmapLookup lookup;
        if (!TryGetBeatmapLookup(beatmapKey, lookup)) {
            _currentLookup.reset();
            ++_requestId;
            ClearCurrentBeatmapData();
            return;
        }

        _currentLookup = lookup;
        ++_requestId;
        auto requestId = _requestId;

        ClearCurrentBeatmapData();

        // Trigger ScoreSaber info lookup
        if (ScoreSaberProvider::CanRequestLeaderboard(lookup.hash, lookup.difficulty, lookup.mode)) {
            ScoreSaberProvider::GetLeaderboardInfoAsync(
                lookup.hash,
                lookup.difficulty,
                lookup.mode,
                [this, lookup, requestId](ScoreSaberProvider::LeaderboardInfo const& ssInfo) {
                    if (requestId != _requestId || !_currentLookup.has_value() || !(*_currentLookup == lookup)) {
                        return;
                    }
                    if (_infoPanel) {
                        _infoPanel->SetScoreSaberInfo(ssInfo);
                    }
                }
            );
        }

        // Trigger AccSaber info lookup
        if (AccSaberProvider::CanRequest(lookup.hash, lookup.difficulty, lookup.mode)) {
            AccSaberProvider::GetDifficultyInfoAsync(
                lookup.hash,
                lookup.difficulty,
                lookup.mode,
                [this, lookup, requestId](AccSaberProvider::DifficultyInfo const& asInfo) {
                    if (requestId != _requestId || !_currentLookup.has_value() || !(*_currentLookup == lookup)) {
                        return;
                    }
                    if (_infoPanel) {
                        _infoPanel->SetAccSaberInfo(asInfo);
                    }
                }
            );
        }

        // BeatLeader map info
        if (_mapInfos.contains(lookup.hash)) {
            ApplyCurrentBeatmapData();
            return;
        }

        auto url = WebUtils::API_URL + "map/modinterface/" + lookup.hash;
        WebUtils::GetAsync(url, [this, lookup, requestId](long status, std::string stringResult) {
            BSML::MainThreadScheduler::Schedule([this, lookup, requestId, status, stringResult = std::move(stringResult)]() {
                if (requestId != _requestId) {
                    return;
                }

                if (!_currentLookup.has_value() || !(*_currentLookup == lookup)) {
                    return;
                }

                if (status != 200) {
                    return;
                }

                rapidjson::Document result;
                result.Parse(stringResult.c_str());
                if (result.HasParseError()) {
                    return;
                }

                _mapInfos.insert_or_assign(lookup.hash, Song(result));
                ApplyCurrentBeatmapData();
            });
        });
    }

    void LeaderboardHeaderManager::SetVisible(bool visible) {
        _isVisible = visible;

        if (_infoPanel) {
            _infoPanel->SetActive(visible);
            if (visible) {
                _infoPanel->RefreshMapStatus();
            }
        }
        if (!visible && _mapDifficultyPanel) {
            _mapDifficultyPanel->Clear();
        }

        if (_headerText) {
            _headerText->get_gameObject()->SetActive(!visible);
        }

        ApplyColors(visible);
    }

    void LeaderboardHeaderManager::RefreshTheme() {
        ApplyColors(_isVisible);
        RefreshMapStatus();
    }

    bool LeaderboardHeaderManager::IsCurrentBeatmapBeatLeaderRanked() const {
        if (!_currentLookup.has_value()) {
            return false;
        }
        auto songIt = _mapInfos.find(_currentLookup->hash);
        if (songIt == _mapInfos.end()) {
            return false;
        }
        auto diffIt = songIt->second.difficulties.find(_currentLookup->diffModeKey);
        if (diffIt == songIt->second.difficulties.end()) {
            return false;
        }
        return diffIt->second.status == 3;
    }

    void LeaderboardHeaderManager::Reset() {
        _header = nullptr;
        _headerImage = nullptr;
        _darkGoldHeaderBackground = nullptr;
        _headerText = nullptr;
        _mapDifficultyPanel = nullptr;
        _infoPanel = nullptr;
        _currentLookup.reset();
        _capturedOriginalHeader = false;
        _isVisible = false;
        ++_requestId;
    }

    void LeaderboardHeaderManager::RefreshMapStatus() {
        if (_infoPanel) {
            _infoPanel->RefreshMapStatus();
        }
        if (_mapDifficultyPanel) {
            _mapDifficultyPanel->RefreshVisuals();
        }
    }

    void LeaderboardHeaderManager::ApplyVoteToCurrentBeatmap(bool rankable, int type) {
        if (!_currentLookup.has_value()) {
            return;
        }

        auto songIt = _mapInfos.find(_currentLookup->hash);
        if (songIt == _mapInfos.end()) {
            return;
        }

        auto diffIt = songIt->second.difficulties.find(_currentLookup->diffModeKey);
        if (diffIt == songIt->second.difficulties.end()) {
            return;
        }

        if (type > 0) {
            diffIt->second.type |= type;
        }

        diffIt->second.votes.push_back(rankable ? 1.0f : 0.0f);
        ApplyCurrentBeatmapData();
    }

    bool LeaderboardHeaderManager::TryFindHeader(GlobalNamespace::PlatformLeaderboardViewController* controller, UnityEngine::GameObject*& header) {
        if (!controller) {
            header = nullptr;
            return false;
        }

        UnityW<::UnityEngine::Transform> headerTransform = controller->get_transform()->Find("HeaderPanel");
        if (!headerTransform) {
            header = nullptr;
            return false;
        }

        header = headerTransform->get_gameObject();
        return header != nullptr;
    }

    bool LeaderboardHeaderManager::TryGetBeatmapLookup(GlobalNamespace::BeatmapKey beatmapKey, BeatmapLookup& lookup) const {
        if (!beatmapKey.beatmapCharacteristic) {
            return false;
        }

        auto levelId = static_cast<std::string>(beatmapKey.levelId);
        auto hash = std::regex_replace(levelId, std::basic_regex("custom_level_"), "");
        auto difficulty = MapEnhancer::DiffName(beatmapKey.difficulty.value__);
        auto mode = static_cast<std::string>(beatmapKey.beatmapCharacteristic->serializedName);

        if (levelId.empty() || hash.empty() || difficulty.empty() || mode.empty()) {
            return false;
        }

        lookup.hash = hash;
        lookup.difficulty = difficulty;
        lookup.mode = mode;
        lookup.diffModeKey = difficulty + mode;
        return true;
    }

    void LeaderboardHeaderManager::CaptureOriginalHeaderImage() {
        if (!_headerImage || _capturedOriginalHeader) {
            return;
        }
        _originalHeaderSprite = _headerImage->get_sprite();
        _originalHeaderMaterial = _headerImage->get_material();
        _originalHeaderType = _headerImage->get_type();
        _originalHeaderPreserveAspect = _headerImage->get_preserveAspect();
        _originalHeaderColor = _headerImage->get_color();
        _originalHeaderColor0 = _headerImage->get_color0();
        _originalHeaderColor1 = _headerImage->get_color1();
        _originalHeaderScale = _headerImage->get_rectTransform()->get_localScale();
        _capturedOriginalHeader = true;
    }

    void LeaderboardHeaderManager::ApplyDarkGoldHeaderImage() {
        if (!_headerImage) {
            return;
        }
        auto* headerSprite = DarkGoldTheme::GetLeaderboardHeaderSprite();
        if (!headerSprite) {
            _headerImage->set_color(DarkGoldTheme::AccentGold);
            _headerImage->set_color0(DarkGoldTheme::PanelDark);
            _headerImage->set_color1(DarkGoldTheme::AccentGold);
            return;
        }

        if (!_darkGoldHeaderBackground) {
            auto* go = UnityEngine::GameObject::New_ctor("DarkGoldHeaderBackground");
            auto* rt = go->AddComponent<UnityEngine::RectTransform*>();
            rt->SetParent(_headerImage->get_transform(), false);
            auto* img = go->AddComponent<HMUI::ImageView*>();
            if (auto* mat = DarkGoldTheme::GetUINoGlowMaterial()) {
                img->set_material(mat);
            }
            img->set_sprite(headerSprite);
            img->set_type(UnityEngine::UI::Image::Type::Simple);
            img->set_preserveAspect(false);
            img->set_gradient(false);
            img->set_color(UnityEngine::Color::get_white());
            img->set_raycastTarget(false);

            rt->set_anchorMin(UnityEngine::Vector2(0.0f, 0.0f));
            rt->set_anchorMax(UnityEngine::Vector2(1.0f, 1.0f));
            rt->set_offsetMin(UnityEngine::Vector2(0.0f, 0.0f));
            rt->set_offsetMax(UnityEngine::Vector2(0.0f, 0.0f));
            rt->set_pivot(UnityEngine::Vector2(0.5f, 0.5f));
            rt->set_localScale(UnityEngine::Vector3(kDarkGoldHeaderScaleX, kDarkGoldHeaderScaleY, 1.0f));

            _darkGoldHeaderBackground = img;
        }

        _darkGoldHeaderBackground->get_gameObject()->SetActive(true);
        _darkGoldHeaderBackground->get_transform()->SetAsFirstSibling();

        if (auto* mat = DarkGoldTheme::GetUINoGlowMaterial()) {
            _headerImage->set_material(mat);
        }
        _headerImage->set_color(UnityEngine::Color::get_clear());
        _headerImage->set_color0(UnityEngine::Color::get_clear());
        _headerImage->set_color1(UnityEngine::Color::get_clear());
        _headerImage->get_rectTransform()->set_localScale(_originalHeaderScale);
    }

    void LeaderboardHeaderManager::RestoreOriginalHeaderImage() {
        if (_darkGoldHeaderBackground) {
            _darkGoldHeaderBackground->get_gameObject()->SetActive(false);
        }
        if (!_headerImage || !_capturedOriginalHeader) {
            return;
        }
        _headerImage->set_material(_originalHeaderMaterial);
        _headerImage->set_sprite(_originalHeaderSprite);
        _headerImage->set_type(_originalHeaderType);
        _headerImage->set_preserveAspect(_originalHeaderPreserveAspect);
        _headerImage->set_color(_originalHeaderColor);
        _headerImage->set_color0(_originalHeaderColor0);
        _headerImage->set_color1(_originalHeaderColor1);
        _headerImage->get_rectTransform()->set_localScale(_originalHeaderScale);
    }

    void LeaderboardHeaderManager::ApplyColors(bool funny) {
        if (!_headerImage) {
            return;
        }

        if (funny) {
            if (DarkGoldTheme::Enabled()) {
                ApplyDarkGoldHeaderImage();
                return;
            }
            RestoreOriginalHeaderImage();
            _headerImage->set_color(FunnyColor);
            _headerImage->set_color0(FunnyColor0);
            _headerImage->set_color1(FunnyColor1);
            return;
        }

        RestoreOriginalHeaderImage();
        _headerImage->set_color(BoringColor);
        _headerImage->set_color0(BoringColor);
        _headerImage->set_color1(BoringColor);
    }

    void LeaderboardHeaderManager::ApplyCurrentBeatmapData() {
        if (!_infoPanel) {
            return;
        }

        if (!_currentLookup.has_value()) {
            ClearCurrentBeatmapData();
            return;
        }

        auto songIt = _mapInfos.find(_currentLookup->hash);
        if (songIt == _mapInfos.end()) {
            return;
        }

        auto diffIt = songIt->second.difficulties.find(_currentLookup->diffModeKey);
        if (diffIt == songIt->second.difficulties.end()) {
            return;
        }

        ModifiersUI::SetSongModifiers(diffIt->second.modifierValues, diffIt->second.modifiersRating);
        _infoPanel->SetMapDifficulty(diffIt->second);
        if (_mapDifficultyPanel) {
            _mapDifficultyPanel->SetDifficulty(diffIt->second);
        }
    }

    void LeaderboardHeaderManager::ClearCurrentBeatmapData() {
        ModifiersUI::ClearSongModifiers();
        if (_infoPanel) {
            _infoPanel->ClearBeatmapData();
        }
        if (_mapDifficultyPanel) {
            _mapDifficultyPanel->Clear();
        }
    }
} // namespace BeatLeader
