#include "include/UI/LeaderboardUI.hpp"

#include "UI/ExperienceBar.hpp"
#include "Utils/ReplayManager.hpp"
#include "shared/Models/Replay.hpp"
#include "shared/Models/Score.hpp"
#include "shared/Models/ClanScore.hpp"
#include "include/Models/ScoresContext.hpp"

#include "include/API/PlayerController.hpp"
#include "include/API/ScoreSaberProvider.hpp"
#include "include/API/AccSaberProvider.hpp"
#include "include/Assets/Sprites.hpp"
#include "include/Assets/BundleLoader.hpp"
#include "include/Enhancers/MapEnhancer.hpp"

#include "include/UI/UIUtils.hpp"
#include "include/UI/DarkGoldTheme.hpp"
#include "include/UI/ScoreDetails/ScoreDetailsUI.hpp"
#include "include/UI/VotingButton.hpp"
#include "include/UI/VotingUI.hpp"
#include "include/UI/LinksContainer.hpp"
#include "include/UI/LogoAnimation.hpp"
#include "include/UI/PlayerAvatar.hpp"
#include "include/UI/RoleColorScheme.hpp"
#include "include/UI/Themes/ThemeUtils.hpp"
#include "include/UI/ResultsViewController.hpp"
#include "include/UI/LeaderboardUI.hpp"
#include "include/UI/ModifiersUI.hpp"
#include "include/UI/CaptorClanUI.hpp"
#include "include/UI/QuestUI.hpp"
#include "include/UI/MultiplayerLeaderboard.hpp"

#include "include/Utils/WebUtils.hpp"
#include "include/Utils/StringUtils.hpp"
#include "include/Utils/FormatUtils.hpp"
#include "include/Utils/ModConfig.hpp"

#include "include/Managers/LeaderboardContextsManager.hpp"
#include "include/Managers/LeaderboardHeaderManager.hpp"
#include "include/Managers/PrestigeLevelIconsManager.hpp"

#include "include/Core/Events.hpp"

#include "beatsaber-hook/shared/utils/hooking.hpp"
#include "beatsaber-hook/shared/config/rapidjson-utils.hpp"
#include "beatsaber-hook/shared/rapidjson/include/rapidjson/filereadstream.h"

#include "bsml/shared/BSML.hpp"
#include "bsml/shared/BSML-Lite.hpp"
#include "bsml/shared/BSML/MainThreadScheduler.hpp"

#include "HMUI/TableView.hpp"
#include "HMUI/TableCell.hpp"
#include "HMUI/IconSegmentedControl.hpp"
#include "HMUI/CurvedCanvasSettings.hpp"
#include "HMUI/Screen.hpp"
#include "HMUI/ViewController.hpp"
#include "HMUI/CurvedTextMeshPro.hpp"
#include "TMPro/FontStyles.hpp"
#include "TMPro/TextOverflowModes.hpp"

#include "System/Action.hpp"
#include "System/Collections/Generic/List_1.hpp"
#include "UnityEngine/Resources.hpp"
#include "UnityEngine/Application.hpp"
#include "UnityEngine/Time.hpp"
#include "UnityEngine/SceneManagement/SceneManager.hpp"
#include "UnityEngine/UI/LayoutElement.hpp"
#include "UnityEngine/Canvas.hpp"
#include "UnityEngine/AdditionalCanvasShaderChannels.hpp"
#include "UnityEngine/UI/CanvasScaler.hpp"
#include "UnityEngine/Rendering/ShaderPropertyType.hpp"
#include "UnityEngine/ProBuilder/ColorUtility.hpp"
#include "UnityEngine/TextCore/GlyphMetrics.hpp"
#include "UnityEngine/TextCore/GlyphRect.hpp"
#include "UnityEngine/HideFlags.hpp"
#include "UnityEngine/Texture.hpp"
#include "UnityEngine/Bounds.hpp"
#include "UnityEngine/UI/Toggle.hpp"
#include "UnityEngine/Events/UnityAction.hpp"
#include "UnityEngine/TextAnchor.hpp"
#include "UnityEngine/RectOffset.hpp"
#include "UnityEngine/UI/ContentSizeFitter.hpp"
#include "UnityEngine/UI/LayoutRebuilder.hpp"

#include "GlobalNamespace/BeatmapDifficulty.hpp"
#include "GlobalNamespace/PlatformLeaderboardsModel.hpp"
#include "GlobalNamespace/PlatformLeaderboardViewController.hpp"
#include "GlobalNamespace/LocalLeaderboardViewController.hpp"
#include "GlobalNamespace/LoadingControl.hpp"
#include "GlobalNamespace/LeaderboardTableView.hpp"
#include "GlobalNamespace/BeatmapDifficulty.hpp"
#include "GlobalNamespace/IBeatmapLevelData.hpp"
#include "GlobalNamespace/IReadonlyBeatmapData.hpp"
#include "GlobalNamespace/BeatmapCharacteristicSO.hpp"
#include "GlobalNamespace/BeatmapLevel.hpp"
#include "GlobalNamespace/LeaderboardTableCell.hpp"
#include "GlobalNamespace/SinglePlayerLevelSelectionFlowCoordinator.hpp"
#include "GlobalNamespace/SoloFreePlayFlowCoordinator.hpp"
#include "GlobalNamespace/SwitchSettingsController.hpp"
#include "GlobalNamespace/MainSettingsMenuViewControllersInstaller.hpp"
#include "GlobalNamespace/MultiplayerLobbyController.hpp"
#include "BGLib/Polyglot/LocalizedTextMeshProUGUI.hpp"

#include "TMPro/TMP_Sprite.hpp"
#include "TMPro/TMP_SpriteGlyph.hpp"
#include "TMPro/TMP_SpriteCharacter.hpp"
#include "TMPro/TMP_SpriteAsset.hpp"
#include "TMPro/TMP_FontAssetUtilities.hpp"
#include "TMPro/ShaderUtilities.hpp"

#include "custom-types/shared/delegate.hpp"

#include "main.hpp"

#include <regex>
#include <map>
#include <tuple>
#include <chrono>
#include <thread>
#include <future>

using namespace GlobalNamespace;
using namespace HMUI;
using namespace BSML;
using namespace BeatLeader;
using namespace std;
using UnityEngine::Resources;

namespace LeaderboardUI {
    function<void()> retryCallback;
    PlatformLeaderboardViewController* plvc = NULL;

    TMPro::TextMeshProUGUI* uploadStatus = NULL;

    TMPro::TextMeshProUGUI* playerName = NULL;
    HMUI::ImageView* prestigeIcon = NULL;
    UnityEngine::GameObject* prestigeGroupObject = NULL;
    BeatLeader::ExperienceBar* experienceBar = NULL;
    BeatLeader::PlayerAvatar* playerAvatar = NULL;
    RectTransform* playerNameLayoutTransform = NULL;
    RectTransform* rankLayoutTransform = NULL;

    UnityEngine::UI::Toggle* showBeatLeaderButton = NULL;
    HMUI::CurvedTextMeshPro* showBeatleaderText = NULL;

    TMPro::TextMeshProUGUI* globalRank = NULL;
    HMUI::ImageView* globalRankIcon = NULL;
    TMPro::TextMeshProUGUI* countryRankAndPp = NULL;
    TMPro::TextMeshProUGUI* playerPpText = NULL;
    HMUI::ImageView* countryRankIcon = NULL;

    RectTransform* ssRankLayoutTransform = NULL;
    TMPro::TextMeshProUGUI* ssGlobalRank = NULL;
    TMPro::TextMeshProUGUI* ssCountryRank = NULL;
    TMPro::TextMeshProUGUI* ssPpText = NULL;
    RectTransform* asRankLayoutTransform = NULL;
    TMPro::TextMeshProUGUI* asGlobalRank = NULL;
    TMPro::TextMeshProUGUI* asCountryRank = NULL;
    TMPro::TextMeshProUGUI* asPpText = NULL;
    bool ssProfileVisible = false;
    bool asProfileVisible = false;
    int externalProfileRequestId = 0;
    int externalScoreRequestId = 0;
    int currentScoreCount = 0;
    HMUI::ImageView* contextsBg = NULL;
    HMUI::ImageView* votingBg = NULL;
    
    UnityEngine::UI::Button* retryButton = NULL;
    BeatLeader::LogoAnimation* logoAnimation = NULL;
    
    BSML::ClickableImage* upPageButton = NULL;
    BSML::ClickableImage* downPageButton = NULL;
    BSML::ClickableImage* contextsButton = NULL;
    BeatLeader::VotingButton* votingButton = NULL;
    HMUI::HoverHint* contextsButtonHover;
    UnityEngine::GameObject* parentScreen = NULL;

    TMPro::TextMeshProUGUI* loginPrompt = NULL;
    UnityEngine::UI::Button* preferencesButton = NULL;
    QuestUI::CustomTextSegmentedControlData* groupsSelector = NULL;

    BeatLeader::ScoreDetailsPopup* scoreDetailsUI = NULL;
    BeatLeader::RankVotingPopup* votingUI = NULL;
    BeatLeader::LinksContainerPopup* linkContainer = NULL;
    HMUI::ModalView* settingsContainer = NULL;
    HMUI::ModalView* contextsContainer = NULL;
    bool visible = false;
    bool hooksInstalled = false;
    int cachedSelector = -1;
     bool leaderboardLoaded = false;
    int page = 1;
    bool showRetryButton = false;
    int selectedScore = 11;
    static vector<Score> scoreVector = vector<Score>(11);
    static vector<ClanScore> clanScoreVector = vector<ClanScore>(11);

    map<LeaderboardTableCell*, HMUI::ImageView*> avatars;
    map<LeaderboardTableCell*, BeatLeader::PlayerAvatar*> rowAvatars;
    map<LeaderboardTableCell*, HMUI::ImageView*> countryFlags;
    map<LeaderboardTableCell*, string> cellAvatarUrls;
    map<LeaderboardTableCell*, HMUI::ImageView*> cellBackgrounds;
    map<LeaderboardTableCell*, BSML::ClickableImage*> cellHighlights;
    map<LeaderboardTableCell*, Score> cellScores;
    map<string, int> imageRows;

    static UnityEngine::Color underlineHoverColor = UnityEngine::Color(1.0, 0.0, 0.0, 1.0);

    static UnityEngine::Color ownScoreColor = UnityEngine::Color(0.7, 0.0, 0.7, 0.3);
    static UnityEngine::Color someoneElseScoreColor = UnityEngine::Color(0.07, 0.0, 0.14, 0.05);

    static UnityEngine::Color SelectedColor = UnityEngine::Color(0.0, 0.4, 1.0, 1.0);
    static UnityEngine::Color FadedColor = UnityEngine::Color(0.8, 0.8, 0.8, 0.2);

    static UnityEngine::Color ContextsColor = UnityEngine::Color(0.0, 0.4, 0.8, 0.6);

    static string lastUrl = "";
    static string lastVotingStatusUrl = "";
    static string votingUrl = "";

    static ReplayUploadStatus cachedStatus;
    static string cachedDescription;
    static float cachedProgress; 
    static bool cachedShowRestart;
    static bool statusWasCached;
    static vector<UnityEngine::Transform*> ssElements;
    static UnityEngine::GameObject* ssLoadingIndicator;
    bool ssInstalled = true;
    bool ssWasOpened = false;
    bool showBeatLeader = false;
    bool restoredFromPreferences = false;

    void updatePlayerHeaderLayout(bool showExperienceBar);
    void requestExternalProfiles(bool useCache = true);

    void updatePlayerRank() {
        // Function to calculate the coloring and add the + sign if positive 
        auto getColoredChange = [](float change){
            bool positive = change > 0;
            string col = BeatLeader::DarkGoldTheme::Enabled()
                ? (positive ? "28E875" : "FF3B30")
                : (positive ? "00FF00" : "FF0000");
            return " <color=#" + col + ">" + (positive ? "+" : "");
        };

        // If we have a player, update the global rank, country rank and pp
        auto const& player = PlayerController::currentPlayer;
        if (player != std::nullopt && globalRank && countryRankAndPp && playerPpText) {
            // Calculate the changes (only when we have valid rank history)
            int rankChange = (player->rank > 0 && player->lastRank > 0) ? (player->lastRank - player->rank) : 0;
            int countryRankChange = (player->countryRank > 0 && player->lastCountryRank > 0) ? (player->lastCountryRank - player->countryRank) : 0;
            float ppChange = (player->lastPP > 0.0f) ? (player->pp - player->lastPP) : 0.0f;

            bool darkGold = BeatLeader::DarkGoldTheme::Enabled();
            bool compactRows = ssProfileVisible || asProfileVisible;
            string rankStr = player->rank > 0 ? to_string(player->rank) : "?";
            string countryRankStr = player->countryRank > 0 ? to_string(player->countryRank) : "?";

            globalRank->set_enableWordWrapping(false);
            globalRank->set_richText(true);
            countryRankAndPp->set_enableWordWrapping(false);
            countryRankAndPp->set_richText(true);
            playerPpText->set_enableWordWrapping(false);
            playerPpText->set_richText(true);

            if (darkGold) {
                string blColor = BeatLeader::DarkGoldTheme::BeatLeaderPpHtml;
                globalRank->SetText(
                    "<color=" + blColor + "><size=70%>#</size>" + rankStr + "</color>"
                    + (rankChange != 0 ? getColoredChange(rankChange) + to_string(rankChange) + "</color>" : ""),
                    true
                );
                auto countryText = "<color=" + blColor + "><size=70%>#</size>" + countryRankStr + "</color>"
                    + (countryRankChange != 0 ? getColoredChange(countryRankChange) + to_string(countryRankChange) + "</color>" : "");
                auto ppText = "<color=" + blColor + ">" + to_string_wprecision(player->pp, 2) + "<size=70%>pp</size></color>"
                    + (ppChange != 0 ? getColoredChange(ppChange) + to_string_wprecision(ppChange, 2) + "pp</color>" : "");
                countryRankAndPp->SetText(countryText, true);
                playerPpText->SetText(ppText, true);
                float fontSize = compactRows ? 3.2f : 3.6f;
                countryRankAndPp->set_fontSize(fontSize);
                globalRank->set_fontSize(fontSize);
                playerPpText->set_fontSize(fontSize);
            } else {
                globalRank->SetText("#" + rankStr + (rankChange != 0 ? getColoredChange(rankChange) + to_string(rankChange) : ""), true);
                auto countryText = "#" + countryRankStr + (countryRankChange != 0 ? " " + getColoredChange(countryRankChange) + to_string(countryRankChange) : "");
                auto ppText = "<color=#B856FF>" + to_string_wprecision(player->pp, 2) + "pp" + (ppChange != 0 ? " " + getColoredChange(ppChange) + to_string_wprecision(ppChange, 2) + "pp" : "") + "</color>";
                countryRankAndPp->SetText(countryText, true);
                playerPpText->SetText(ppText, true);

                float fontSize = (countryText.length() + ppText.length() > 60) ? 3.0f : 3.6f;
                countryRankAndPp->set_fontSize(fontSize);
                globalRank->set_fontSize(fontSize);
                playerPpText->set_fontSize(fontSize);
            }

            if (rankLayoutTransform) {
                UnityEngine::UI::LayoutRebuilder::ForceRebuildLayoutImmediate(rankLayoutTransform);
            }
        }
    }

    void updatePlayerHeaderLayout(bool showExperienceBar) {
        bool hasPrestigeSprite = prestigeIcon && prestigeIcon->get_sprite() != nullptr;
        bool showPrestige = showExperienceBar && hasPrestigeSprite;

        if (prestigeGroupObject) {
            prestigeGroupObject->SetActive(showPrestige);
        }

        if (prestigeIcon) {
            prestigeIcon->gameObject->SetActive(showPrestige);
        }

        int extraRows = (ssProfileVisible ? 1 : 0) + (asProfileVisible ? 1 : 0);

        if (playerName) {
            playerName->set_fontSize(extraRows >= 2 ? 4.8f : (extraRows == 1 ? 5.3f : 5.8f));
        }

        if (playerNameLayoutTransform) {
            float nameY = showExperienceBar
                ? (extraRows >= 2 ? 60.8f : (extraRows == 1 ? 58.2f : 55.5f))
                : (extraRows >= 2 ? 57.6f : (extraRows == 1 ? 55.2f : 53.0f));
            playerNameLayoutTransform->set_anchoredPosition({
                142.0f,
                nameY
            });
            UnityEngine::UI::LayoutRebuilder::ForceRebuildLayoutImmediate(playerNameLayoutTransform);
        }

        float rowStep = 3.2f;
        float blRowY = showExperienceBar
            ? (extraRows >= 2 ? 56.2f : (extraRows == 1 ? 53.6f : 50.5f))
            : (extraRows >= 2 ? 53.0f : (extraRows == 1 ? 50.6f : 47.0f));

        if (rankLayoutTransform) {
            rankLayoutTransform->set_anchoredPosition({142.0f, blRowY});
            UnityEngine::UI::LayoutRebuilder::ForceRebuildLayoutImmediate(rankLayoutTransform);
        }

        float nextRowY = blRowY - rowStep;
        if (ssRankLayoutTransform) {
            ssRankLayoutTransform->get_gameObject()->SetActive(ssProfileVisible);
            if (ssProfileVisible) {
                ssRankLayoutTransform->set_anchoredPosition({142.0f, nextRowY});
                UnityEngine::UI::LayoutRebuilder::ForceRebuildLayoutImmediate(ssRankLayoutTransform);
                nextRowY -= rowStep;
            }
        }

        if (asRankLayoutTransform) {
            asRankLayoutTransform->get_gameObject()->SetActive(asProfileVisible);
            if (asProfileVisible) {
                asRankLayoutTransform->set_anchoredPosition({142.0f, nextRowY});
                UnityEngine::UI::LayoutRebuilder::ForceRebuildLayoutImmediate(asRankLayoutTransform);
            }
        }

        if (experienceBar && experienceBar->LocalComponent() && experienceBar->LocalComponent()->HorizontalLayout) {
            auto expBarTransform = experienceBar->LocalComponent()->HorizontalLayout->get_transform().cast<RectTransform>();
            expBarTransform->set_anchoredPosition({142.0f, 126.0f});
        }
    }

    void requestExternalProfiles(bool useCache) {
        ++externalProfileRequestId;
        int reqId = externalProfileRequestId;

        auto const& player = PlayerController::currentPlayer;
        if (!BeatLeader::DarkGoldTheme::Enabled() || player == std::nullopt || player->id.empty() || player->id == "0") {
            ssProfileVisible = false;
            asProfileVisible = false;
            updatePlayerHeaderLayout(getModConfig().ExperienceBarEnabled.GetValue() && player != std::nullopt);
            return;
        }

        std::string playerId = player->id;

        ScoreSaberProvider::GetProfileAsync(playerId, useCache, [reqId, playerId](ScoreSaberProvider::PlayerProfile const& profile) {
            if (reqId != externalProfileRequestId || !ssGlobalRank || !ssCountryRank || !ssPpText) {
                return;
            }
            if (!profile.valid) {
                ssProfileVisible = false;
                updatePlayerRank();
                updatePlayerHeaderLayout(getModConfig().ExperienceBarEnabled.GetValue());
                return;
            }

            ssGlobalRank->SetText(FormatUtils::FormatProfileRank(profile.rank, BeatLeader::DarkGoldTheme::ScoreSaberPpHtml), true);
            ssCountryRank->SetText(FormatUtils::FormatProfileRank(profile.countryRank, BeatLeader::DarkGoldTheme::ScoreSaberPpHtml), true);
            ssPpText->SetText(FormatUtils::FormatProfilePp(profile.pp, BeatLeader::DarkGoldTheme::ScoreSaberPpHtml), true);
            ssProfileVisible = true;
            updatePlayerRank();
            updatePlayerHeaderLayout(getModConfig().ExperienceBarEnabled.GetValue());
        });

        if (!getModConfig().AccSaberProfileStatsDisplay.GetValue()) {
            asProfileVisible = false;
            updatePlayerHeaderLayout(getModConfig().ExperienceBarEnabled.GetValue());
            return;
        }

        AccSaberProvider::GetProfileAsync(playerId, useCache, [reqId, playerId](AccSaberProvider::PlayerProfile const& profile) {
            if (reqId != externalProfileRequestId || !asGlobalRank || !asCountryRank || !asPpText) {
                return;
            }
            if (!profile.valid || !getModConfig().AccSaberProfileStatsDisplay.GetValue()) {
                asProfileVisible = false;
                updatePlayerRank();
                updatePlayerHeaderLayout(getModConfig().ExperienceBarEnabled.GetValue());
                return;
            }

            asGlobalRank->SetText(FormatUtils::FormatProfileRank(profile.rank, BeatLeader::DarkGoldTheme::AccSaberApHtml), true);
            asCountryRank->SetText(FormatUtils::FormatProfileRank(profile.countryRank, BeatLeader::DarkGoldTheme::AccSaberApHtml), true);
            asPpText->SetText(FormatUtils::FormatProfileAp(profile.ap, BeatLeader::DarkGoldTheme::AccSaberApHtml), true);
            asProfileVisible = true;
            updatePlayerRank();
            updatePlayerHeaderLayout(getModConfig().ExperienceBarEnabled.GetValue());
        });
    }

    void refreshGroupsSelector() {
        bool shouldShow = showBeatLeader && plvc && plvc->_scopeSegmentedControl->selectedCellNumber == 2;
        if (groupsSelector) {
            groupsSelector->get_gameObject()->SetActive(shouldShow);
        }
        // if (PlayerController::currentPlayer) {
        //     countryControl->set_icon(BundleLoader::bundle->GetCountryIcon(PlayerController::currentPlayer->country));
        // }
        if (plvc) {
            plvc->_levelStatsView->get_gameObject()->SetActive(!shouldShow);
        }
    }

    void updatePlayerInfoLabel() {
        auto const& player = PlayerController::currentPlayer;
        if (!playerName) return;
        if (player != std::nullopt) {
            if (!player->name.empty()) {

                updatePlayerRank();
                
                playerName->set_alignment(TMPro::TextAlignmentOptions::Center);
                playerName->SetText(FormatUtils::FormatNameWithClans(PlayerController::currentPlayer.value(), 25, false), true);

                auto params = GetAvatarParams(player.value(), false);
                playerAvatar->SetPlayer(player->avatar, params.baseMaterial, params.hueShift, params.saturation);
                auto sprite = BundleLoader::bundle->GetCountryIcon(player->country);
                if (plvc != NULL) {
                    if (countryRankIcon) {
                        countryRankIcon->set_sprite(sprite);
                        RectTransform* rectTransform = countryRankIcon->get_transform().cast<RectTransform>();
                        rectTransform->set_sizeDelta({3.2, sprite->get_bounds().get_size().y * 10});
                    }
                }

                if (groupsSelector) {
                    ArrayW<StringW> values(player->clans.size() + 2);
                    values[0] = u" Friends";
                    values[1] = u" Country";
                    
                    for (size_t i = 0; i < player->clans.size(); ++i) {
                        values[i + 2] = StringW(" " + player->clans[i].tag);
                    }
                    
                    groupsSelector->set_texts(values);
                }

                BeatLeader::EventManagement::AddCallback(BeatLeader::EventManagement::Events::PrestigeIconsLoaded, [player]()  {
                    prestigeIcon->sprite = BeatLeader::PrestigeLevelIconsManagerNS::Instance.getSprite(player.value().prestige);
                    updatePlayerHeaderLayout(getModConfig().ExperienceBarEnabled.GetValue());
                }, true);
                // Call here again, in case it was already loaded. Then we wont get the event callback
                prestigeIcon->sprite = BeatLeader::PrestigeLevelIconsManagerNS::Instance.getSprite(player.value().prestige);
                updatePlayerHeaderLayout(getModConfig().ExperienceBarEnabled.GetValue());
                experienceBar->OnProfileRequestStateChanged(
                        player.value(), ReplayUploadStatus::finished);
                requestExternalProfiles(true);
            } else {
                playerName->SetText(player->name + ", play something!", true);
            }
        } else {
            ++externalProfileRequestId;
            ssProfileVisible = false;
            asProfileVisible = false;
            globalRank->SetText("#0", true);
            countryRankAndPp->SetText("#0", true);
            if (playerPpText) {
                playerPpText->SetText("", true);
            }
            playerAvatar->HideImage();
            updatePlayerHeaderLayout(false);
            if (countryRankIcon) {
                countryRankIcon->set_sprite(BundleLoader::bundle->globeIcon);
            }
            playerName->SetText("", true);
            if (groupsSelector) {
                ArrayW<StringW> values(2);
                values[0] = u" Friends";
                values[1] = u" Country";
                groupsSelector->set_texts(values);
            }
        }
    }

    void toggleGroupsSelector(bool show) {
        if (!show) {
            if (BundleLoader::bundle->IconSegmentedControl == nullptr) return;
            ArrayW<::HMUI::IconSegmentedControl::DataItem*> dataItems = ArrayW<::HMUI::IconSegmentedControl::DataItem*>(4);
            for (int index = 0; index < 3; ++index)
            {
                dataItems[index] = plvc->_scopeSegmentedControl->_dataItems.get(index);
            }
            dataItems[3] = BundleLoader::bundle->IconSegmentedControl;

            plvc->_scopeSegmentedControl->SetData(dataItems);

            BundleLoader::bundle->IconSegmentedControl = nullptr;
        } else {
            if (plvc->_scopeSegmentedControl->_dataItems.size() != 4) return;
            BundleLoader::bundle->IconSegmentedControl = plvc->_scopeSegmentedControl->_dataItems.get(3);
            
            ArrayW<::HMUI::IconSegmentedControl::DataItem*> dataItems = ArrayW<::HMUI::IconSegmentedControl::DataItem*>(3);
            for (int index = 0; index < 3; ++index)
            {
                dataItems[index] = plvc->_scopeSegmentedControl->_dataItems.get(index);
            }

            plvc->_scopeSegmentedControl->SetData(dataItems);
        }
    }

    static bool isSameOrRelated(UnityEngine::Transform* a, UnityEngine::Transform* b) {
        if (!a || !b) return false;
        return a == b || a->IsChildOf(b) || b->IsChildOf(a);
    }

    static bool isOwnBeatLeaderChild(UnityEngine::Transform* t) {
        if (!t) return true;
        auto go = t->get_gameObject();
        if (!go) return true;
        if (parentScreen && isSameOrRelated(t, parentScreen->get_transform().ptr())) return true;
        if (settingsContainer && isSameOrRelated(t, settingsContainer->get_transform().ptr())) return true;
        if (contextsContainer && isSameOrRelated(t, contextsContainer->get_transform().ptr())) return true;
        if (scoreDetailsUI && scoreDetailsUI->modal && isSameOrRelated(t, scoreDetailsUI->modal->get_transform().ptr())) return true;
        if (votingUI && votingUI->modal && isSameOrRelated(t, votingUI->modal->get_transform().ptr())) return true;
        if (linkContainer && linkContainer->modal && isSameOrRelated(t, linkContainer->modal->get_transform().ptr())) return true;
        if (loginPrompt && isSameOrRelated(t, loginPrompt->get_transform().ptr())) return true;
        if (preferencesButton && isSameOrRelated(t, preferencesButton->get_transform().ptr())) return true;
        if (showBeatLeaderButton && isSameOrRelated(t, showBeatLeaderButton->get_transform().ptr())) return true;
        if (showBeatleaderText && isSameOrRelated(t, showBeatleaderText->get_transform().ptr())) return true;

        if (plvc) {
            if (plvc->_leaderboardTableView && isSameOrRelated(t, plvc->_leaderboardTableView->get_transform().ptr())) return true;
            if (plvc->_scopeSegmentedControl && isSameOrRelated(t, plvc->_scopeSegmentedControl->get_transform().ptr())) return true;
            if (plvc->_loadingControl && isSameOrRelated(t, plvc->_loadingControl->get_transform().ptr())) return true;
            if (plvc->_levelStatsView && isSameOrRelated(t, plvc->_levelStatsView->get_transform().ptr())) return true;
            if (auto header = plvc->get_transform()->Find("HeaderPanel")) {
                if (isSameOrRelated(t, header.ptr())) return true;
            }
        }

        if (go->GetComponent<HMUI::ModalView*>() != nullptr) return true;
        if (go->GetComponent<BeatLeader::ReeComponent*>() != nullptr) return true;

        return false;
    }

    static bool isStockBeatLeaderTransform(UnityEngine::Transform* t) {
        if (!t || !plvc || !IsStockBeatLeaderPresent()) return false;
        auto plvcTransform = plvc->get_transform();
        if (!plvcTransform || !t->IsChildOf(plvcTransform)) return false;
        auto cur = t;
        for (int depth = 0; depth < 6 && cur != nullptr; depth++) {
            auto nameW = cur->get_name();
            if (nameW) {
                std::string n = static_cast<std::string>(nameW);
                if (n.rfind("BeatLeader", 0) == 0 ||
                    n.rfind("MapDifficultyPanel", 0) == 0 ||
                    n.rfind("ReeUIComponent", 0) == 0) {
                    if (!isOwnBeatLeaderChild(cur)) {
                        return true;
                    }
                }
            }
            if (cur == plvcTransform.ptr()) break;
            auto parentW = cur->get_parent();
            cur = parentW ? parentW.ptr() : nullptr;
        }
        return false;
    }

    static void addScoreSaberElement(UnityEngine::Transform* t) {
        if (!t || isStockBeatLeaderTransform(t)) return;
        for (auto* existing : ssElements) {
            if (existing == t) return;
        }
        ssElements.push_back(t);
    }

    void syncScoreSaberElementsVisibility() {
        if (!plvc) return;

        if (ssInstalled) {
            auto plvcTransform = plvc->get_transform();
            ArrayW<UnityEngine::Transform*> transforms = plvc->get_gameObject()->get_transform()->FindObjectsOfType<UnityEngine::Transform*>();
            for (size_t i = 0; i < transforms.size(); ++i) {
                auto transform = transforms[i];
                if (!transform || !transform->get_gameObject()) continue;
                auto nameW = transform->get_name();
                if (!nameW) continue;
                std::string name = static_cast<std::string>(nameW);
                if (isOwnBeatLeaderChild(transform)) continue;

                // Always keep stock BeatLeader (libbl.so) UI elements under plvc hidden, even when MultiLB is toggled OFF
                if (plvcTransform && transform->IsChildOf(plvcTransform) && isStockBeatLeaderTransform(transform)) {
                    if (transform->get_gameObject()->get_activeSelf()) {
                        transform->get_gameObject()->SetActive(false);
                    }
                    continue;
                }

                bool isKnownSS = (name == "ScoreSaberClickableImage" ||
                                  name == "CustomUIText-ScoreSaber");
                auto parentW = transform->get_parent();
                auto grandParentW = parentW ? parentW->get_parent() : UnityW<UnityEngine::Transform>(nullptr);
                bool isSSChild = (name == "BSMLHorizontalLayoutGroup" ||
                                  name == "BSMLVerticalLayoutGroup" ||
                                  name == "SettingsButton" ||
                                  name == "BSMLButton" ||
                                  name == "BSMLClickableImage") &&
                                 parentW &&
                                 ((parentW->get_name() && parentW->get_name() == "PlatformLeaderboardViewController") ||
                                  (grandParentW && grandParentW->get_name() &&
                                   grandParentW->get_name() == "PlatformLeaderboardViewController"));
                if ((isKnownSS || isSSChild) && transform->get_gameObject()->get_activeSelf()) {
                    addScoreSaberElement(transform);
                }
            }

            for (auto* elem : ssElements) {
                if (elem && elem->get_gameObject() && !isOwnBeatLeaderChild(elem)) {
                    if (isStockBeatLeaderTransform(elem)) {
                        elem->get_gameObject()->SetActive(false);
                    } else {
                        elem->get_gameObject()->SetActive(!showBeatLeader);
                    }
                }
            }

            if (!ssLoadingIndicator) {
                ssLoadingIndicator = Resources::FindObjectsOfTypeAll<UnityEngine::GameObject*>()->FirstOrDefault([](auto x) {
                    return x && x->get_name() && x->get_name() == "ScoreSaberLoadingIndicator" &&
                           x->get_transform() && x->get_transform()->get_parent() &&
                           x->get_transform()->get_parent()->get_name() != "BSMLStackLayoutGroup";
                });
            }
            if (ssLoadingIndicator && showBeatLeader) {
                ssLoadingIndicator->SetActive(false);
            }
        }

        // If stock BeatLeader (libbl.so) is installed alongside MultiLeaderboard, hide stock BeatLeader's duplicate toggle/header widgets
        if (IsStockBeatLeaderPresent() && plvc) {
            if (auto header = plvc->get_transform()->Find("HeaderPanel")) {
                int childCount = header->get_childCount();
                for (int i = 0; i < childCount; i++) {
                    auto child = header->GetChild(i);
                    if (!child || !child->get_gameObject()) continue;
                    std::string cn = static_cast<std::string>(child->get_name());
                    if (cn == "BG" || cn == "Text") continue;
                    if (showBeatLeaderButton && isSameOrRelated(child.ptr(), showBeatLeaderButton->get_transform().ptr())) continue;
                    if (showBeatleaderText && isSameOrRelated(child.ptr(), showBeatleaderText->get_transform().ptr())) continue;
                    if (parentScreen && isSameOrRelated(child.ptr(), parentScreen->get_transform().ptr())) continue;
                    if (child->get_gameObject()->get_activeSelf()) {
                        child->get_gameObject()->SetActive(false);
                    }
                }
            }
        }
    }

    MAKE_HOOK_MATCH(LeaderboardActivate, &PlatformLeaderboardViewController::DidActivate, void, PlatformLeaderboardViewController* self, bool firstActivation, bool addedToHeirarchy, bool screenSystemEnabling) {
        LeaderboardActivate(self, firstActivation, addedToHeirarchy, screenSystemEnabling);
        plvc = self;
        BeatLeader::LeaderboardHeaderManagerNS::Instance.SetVisible(showBeatLeader);

        if (parentScreen != NULL) {
            visible = showBeatLeader;
            parentScreen->SetActive(showBeatLeader);
            if (statusWasCached && showBeatLeader) {
                updateStatus(cachedStatus, cachedDescription, cachedProgress, cachedShowRestart);
            }
            toggleGroupsSelector(showBeatLeader);
        }

        if (ssInstalled) {
            syncScoreSaberElementsVisibility();
        }
    }

    MAKE_HOOK_MATCH(
        SegmentedControlHandleCellSelection, 
        &SegmentedControl::HandleCellSelectionDidChange,
        void, 
        SegmentedControl* self,
        ::HMUI::SelectableCell* selectableCell, 
        ::HMUI::SelectableCell_TransitionType transitionType, 
        ::System::Object* changeOwner) {
        SegmentedControlHandleCellSelection(self, selectableCell, transitionType, changeOwner);

        if (plvc &&
            leaderboardLoaded &&
            self == plvc->_scopeSegmentedControl.ptr()) {
            cachedSelector = -1;
            refreshGroupsSelector();
        }
    }

    MAKE_HOOK_MATCH(LeaderboardDeactivate, &PlatformLeaderboardViewController::DidDeactivate, void, PlatformLeaderboardViewController* self, bool removedFromHierarchy, bool screenSystemDisabling) {
        if (ssInstalled && plvc) {
            cachedSelector = plvc->_scopeSegmentedControl->selectedCellNumber;
            leaderboardLoaded = false;
        }
        
        LeaderboardDeactivate(self, removedFromHierarchy, screenSystemDisabling);
        hidePopups();

        if (parentScreen != NULL) {
            visible = false;
            parentScreen->SetActive(false);
        }
    }

    void updateVotingButton() {
        setVotingButtonsState(0);
        hideVotingUIs();
        if (plvc) {
            auto [hash, difficulty, mode] = getLevelDetails(plvc->_beatmapKey);
            string votingStatusUrl = WebUtils::API_URL + "votestatus/" + hash + "/" + difficulty + "/" + mode;

            lastVotingStatusUrl = votingStatusUrl;
            WebUtils::GetAsync(votingStatusUrl, [votingStatusUrl](long status, string response) {
                if (votingStatusUrl == lastVotingStatusUrl && status == 200) {
                    BSML::MainThreadScheduler::Schedule([response] {
                        setVotingButtonsState(stoi(response));
                    });
                }
            }, [](float progress){});
        }
    }

    void setVotingButtonsState(int state){
        if (votingButton) {
            votingButton->SetState(state);
        }
        if(ResultsView::resultsVotingButton){
            ResultsView::resultsVotingButton->SetState(state);
        }
    }

    tuple<string, string, string> getLevelDetails(BeatmapKey levelData)
    {
        string hash = regex_replace((string)levelData.levelId, basic_regex("custom_level_"), "");
        string difficulty = MapEnhancer::DiffName(levelData.difficulty.value__);
        string mode = (string)levelData.beatmapCharacteristic->serializedName;
        return make_tuple(hash, difficulty, mode);
    }

    string lastLeaderboardId = "";

    void refreshVisibleScoresText() {
        if (!plvc || !plvc->_scores || !plvc->_leaderboardTableView || !plvc->_leaderboardTableView->_tableView) {
            return;
        }
        if (CaptorClanUI::showClanRanking) {
            return;
        }
        int count = std::min(currentScoreCount, static_cast<int>(plvc->_scores->get_Count()));
        for (int i = 0; i < count; ++i) {
            auto* existing = plvc->_scores->get_Item(i);
            if (existing) {
                existing->set_playerName(StringW(FormatUtils::FormatPlayerScore(scoreVector[i])));
            }
        }
        for (auto& kv : cellScores) {
            for (int i = 0; i < count; ++i) {
                if (scoreVector[i].id == kv.second.id && scoreVector[i].playerId == kv.second.playerId) {
                    kv.second = scoreVector[i];
                    break;
                }
            }
        }
        plvc->_leaderboardTableView->_tableView->ReloadDataKeepingPosition();
    }

    void requestExternalScoresForCurrentTable(std::string const& hash, std::string const& difficulty, std::string const& mode) {
        if (!BeatLeader::DarkGoldTheme::Enabled() || currentScoreCount <= 0) {
            return;
        }

        ++externalScoreRequestId;
        int reqId = externalScoreRequestId;

        if (ScoreSaberProvider::CanRequestLeaderboard(hash, difficulty, mode)) {
            ScoreSaberProvider::GetLeaderboardInfoAsync(
                hash,
                difficulty,
                mode,
                [reqId](ScoreSaberProvider::LeaderboardInfo const& ssInfo) {
                    if (reqId != externalScoreRequestId || !ssInfo.CanEstimatePp() || CaptorClanUI::showClanRanking) {
                        return;
                    }
                    bool anyUpdated = false;
                    for (int i = 0; i < currentScoreCount; ++i) {
                        auto& row = scoreVector[i];
                        float ssPp = 0.0f;
                        if (ScoreSaberProvider::TryCalculatePp(row.accuracy, row.modifiers, ssInfo, ssPp)) {
                            row.scoreSaberPp = ssPp;
                            row.withScoreSaberPp = true;
                            float ssFcPp = 0.0f;
                            if (!row.fullCombo && ScoreSaberProvider::TryCalculatePp(row.fcAccuracy, row.modifiers, ssInfo, ssFcPp)) {
                                row.scoreSaberFcPp = ssFcPp;
                                row.withScoreSaberFcPp = true;
                            }
                            anyUpdated = true;
                        }
                    }
                    if (anyUpdated) {
                        refreshVisibleScoresText();
                    }
                }
            );
        }

        if (AccSaberProvider::CanRequest(hash, difficulty, mode)) {
            AccSaberProvider::GetDifficultyInfoAsync(
                hash,
                difficulty,
                mode,
                [reqId, hash, difficulty, mode](AccSaberProvider::DifficultyInfo const& asDiff) {
                    if (reqId != externalScoreRequestId || !asDiff.isKnown || CaptorClanUI::showClanRanking) {
                        return;
                    }
                    for (int i = 0; i < currentScoreCount; ++i) {
                        std::string pid = scoreVector[i].player.id;
                        if (pid.empty()) {
                            pid = scoreVector[i].playerId;
                        }
                        if (pid.empty()) {
                            continue;
                        }
                        AccSaberProvider::GetScoreAsync(
                            hash,
                            difficulty,
                            mode,
                            pid,
                            true,
                            [reqId, i, pid](AccSaberProvider::ScoreInfo const& scoreInfo) {
                                if (reqId != externalScoreRequestId || CaptorClanUI::showClanRanking) {
                                    return;
                                }
                                if (i < 0 || i >= currentScoreCount || !scoreInfo.hasAp || scoreInfo.ap <= 0.0f) {
                                    return;
                                }
                                auto& row = scoreVector[i];
                                std::string rowPid = row.player.id.empty() ? row.playerId : row.player.id;
                                if (rowPid != pid) {
                                    return;
                                }
                                row.accSaberAp = scoreInfo.ap;
                                row.withAccSaberAp = true;
                                refreshVisibleScoresText();
                            }
                        );
                    }
                }
            );
        }
    }

    void refreshFromTheServerScores() {
        auto [hash, difficulty, mode] = getLevelDetails(plvc->_beatmapKey);
        string url = WebUtils::API_URL + "v3/scores/" + hash + "/" + difficulty + "/" + mode + "/" + ScoresContexts::getContextForId(getModConfig().Context.GetValue())->key;

        int selectedCellNumber = cachedSelector != -1 ? cachedSelector : plvc->_scopeSegmentedControl->selectedCellNumber;
        int selectedGroup = groupsSelector->segmentedControl->selectedCellNumber;

        switch (selectedCellNumber)
        {
        case 1:
            url += "/global/around";
            break;
        case 2:
            if (selectedGroup == 0) {
                url += "/friends/page";
            } else if (selectedGroup == 1) {
                url += "/country/page";
            } else {
                url += "/clan_" + PlayerController::currentPlayer->clans[selectedGroup - 2].tag + "/page";
            }
            break;
        
        default:
            url += "/global/page";
            break;
        }

        url += "?page=" + to_string(page) + "&player=" + PlayerController::currentPlayer->id;

        lastUrl = url;
        lastLeaderboardId = "";
        ++externalScoreRequestId;
        currentScoreCount = 0;

        WebUtils::GetAsync(url, [url, hash, difficulty, mode](long status, string stringResult){
            if (url != lastUrl) return;
            if (!showBeatLeader) return;

            if (status != 200) {
                return;
            }

            BSML::MainThreadScheduler::Schedule([status, stringResult, hash, difficulty, mode] {
                rapidjson::Document result;
                result.Parse(stringResult.c_str());
                if (result.HasParseError() || !result.HasMember("data")) return;

                auto scores = result["data"].GetArray();

                plvc->_scores->Clear();
                if ((int)scores.Size() == 0) {
                    currentScoreCount = 0;
                    plvc->_loadingControl->Hide();
                    plvc->_hasScoresData = false;
                    plvc->_loadingControl->ShowText("No scores were found!", true);
                    
                    plvc->_leaderboardTableView->_tableView->SetDataSource(plvc->_leaderboardTableView.cast<HMUI::TableView::IDataSource>(), true);
                    return;
                }

                auto metadata = result["metadata"].GetObject();
                int perPage = metadata["itemsPerPage"].GetInt();
                int pageNum = metadata["page"].GetInt();
                int total = metadata["total"].GetInt();
                int topRank = 0;
                bool isBlRanked = BeatLeader::LeaderboardHeaderManagerNS::Instance.IsCurrentBeatmapBeatLeaderRanked();

                for (int index = 0; index < 10; ++index)
                {
                    if (index < (int)scores.Size())
                    {
                        auto const& score = scores[index];
                        
                        Score currentScore = Score(score);
                        currentScore.displayBeatLeaderPp = isBlRanked || currentScore.pp > 0.0f;
                        scoreVector[index] = currentScore;

                        if (index == 0) {
                            topRank = currentScore.rank;
                            lastLeaderboardId = currentScore.leaderboardId;
                        }
                        
                        if (currentScore.playerId.compare(PlayerController::currentPlayer->id) == 0) {
                            selectedScore = index;
                        }

                        LeaderboardTableView::ScoreData* scoreData = LeaderboardTableView::ScoreData::New_ctor(
                            currentScore.modifiedScore, 
                            FormatUtils::FormatPlayerScore(currentScore), 
                            currentScore.rank, 
                            false);
                        plvc->_scores->Add(scoreData);
                    }
                }
                plvc->_leaderboardTableView->_rowHeight = 6;
                if (selectedScore > 9 && !result["selection"].IsNull()) {
                    Score currentScore = Score(result["selection"]);
                    currentScore.displayBeatLeaderPp = isBlRanked || currentScore.pp > 0.0f;

                    LeaderboardTableView::ScoreData* scoreData = LeaderboardTableView::ScoreData::New_ctor(
                            currentScore.modifiedScore, 
                            FormatUtils::FormatPlayerScore(currentScore), 
                            currentScore.rank, 
                            false);
                    
                    if (currentScore.rank > topRank) {
                        plvc->_scores->Add(scoreData);
                        scoreVector[10] = currentScore;
                        selectedScore = 10;
                    } else {
                        for (size_t i = 10; i > 0; i--)
                        {
                            scoreVector[i] = scoreVector[i - 1];
                        }
                        plvc->_scores->Insert(0, scoreData);
                        scoreVector[0] = currentScore;
                        selectedScore = 0;
                    }
                    if (plvc->_scores->get_Count() > 10) {
                        plvc->_leaderboardTableView->_rowHeight = 5.5;
                    }
                }

                currentScoreCount = plvc->_scores->get_Count();
                    
                plvc->_leaderboardTableView->_scores = plvc->_scores;
                plvc->_leaderboardTableView->_specialScorePos = 12;
                if (upPageButton != NULL) {
                    upPageButton->get_gameObject()->SetActive(pageNum != 1);
                    downPageButton->get_gameObject()->SetActive(pageNum * perPage < total);
                }

                plvc->_loadingControl->Hide();
                plvc->_hasScoresData = true;
                plvc->_leaderboardTableView->_tableView->SetDataSource(plvc->_leaderboardTableView.cast<HMUI::TableView::IDataSource>(), true);

                requestExternalScoresForCurrentTable(hash, difficulty, mode);
            });
        });
        
        string votingStatusUrl = WebUtils::API_URL + "votestatus/" + hash + "/" + difficulty + "/" + mode;
        votingUrl = WebUtils::API_URL + "vote/" + hash + "/" + difficulty + "/" + mode;
        if (lastVotingStatusUrl != votingStatusUrl) {
            updateVotingButton();
        }

        plvc->_loadingControl->ShowText("Loading", true);
    }

    void refreshFromTheServerClans() {
        auto [hash, difficulty, mode] = getLevelDetails(plvc->_beatmapKey);
        string url = WebUtils::API_URL + "v1/clanScores/" + hash + "/" + difficulty + "/" + mode + "/page";

        url += "?page=" + to_string(page);

        lastUrl = url;

        WebUtils::GetAsync(url, [url](long status, string stringResult){
            if (url != lastUrl) return;
            if (!showBeatLeader) return;

            if (status != 200) {
                return;
            }

            BSML::MainThreadScheduler::Schedule([status, stringResult] {
                rapidjson::Document result;
                result.Parse(stringResult.c_str());
                if (result.HasParseError() || !result.HasMember("data")) return;

                auto scores = result["data"].GetArray();

                plvc->_scores->Clear();
                if ((int)scores.Size() == 0) {
                    plvc->_loadingControl->Hide();
                    plvc->_hasScoresData = false;
                    plvc->_loadingControl->ShowText("No clan rankings were found!", true);
                    
                    plvc->_leaderboardTableView->_tableView->SetDataSource(plvc->_leaderboardTableView.cast<HMUI::TableView::IDataSource>(), true);
                    return;
                }

                auto metadata = result["metadata"].GetObject();
                int perPage = metadata["itemsPerPage"].GetInt();
                int pageNum = metadata["page"].GetInt();
                int total = metadata["total"].GetInt();

                for (int index = 0; index < 10; ++index)
                {
                    if (index < (int)scores.Size())
                    {
                        auto const& score = scores[index];
                        
                        ClanScore currentScore = ClanScore(score);
                        clanScoreVector[index] = currentScore;

                        BeatLeaderLogger.info("ClanScore");
                        LeaderboardTableView::ScoreData* scoreData = LeaderboardTableView::ScoreData::New_ctor(
                            currentScore.modifiedScore, 
                            FormatUtils::FormatClanScore(currentScore), 
                            currentScore.rank, 
                            false);
                        plvc->_scores->Add(scoreData);
                    }
                }

                plvc->_leaderboardTableView->_rowHeight = 6;
                    
                plvc->_leaderboardTableView->_scores = plvc->_scores;
                plvc->_leaderboardTableView->_specialScorePos = 12;

                if (upPageButton != NULL) {
                    upPageButton->get_gameObject()->SetActive(pageNum != 1);
                    downPageButton->get_gameObject()->SetActive(pageNum * perPage < total);
                }

                plvc->_loadingControl->Hide();
                plvc->_hasScoresData = true;
                plvc->_leaderboardTableView->_tableView->SetDataSource(plvc->_leaderboardTableView.cast<HMUI::TableView::IDataSource>(), true);
            });
        });

        plvc->_loadingControl->ShowText("Loading", true);
    }

    void updateModifiersButton() {
        auto currentContext = ScoresContexts::getContextForId(getModConfig().Context.GetValue());
        contextsButtonHover->set_text("Currently selected leaderboard - " + currentContext->name);
        contextsButton->set_sprite(BundleLoader::bundle->generalContextIcon);
        if (currentContext->icon != "") {
            Sprites::get_Icon(currentContext->icon, [](UnityEngine::Sprite* sprite) {
                if (sprite) {
                    contextsButton->set_sprite(sprite);
                }
            });
        }
    }

    void voteCallback(bool voted, bool rankable, float stars, int type) {
        if (voted) {
            setVotingButtonsState(0);
            string rankableString = "?rankability=" + (rankable ? (string)"1.0" : (string)"0.0");
            string starsString = stars > 0 ? "&stars=" + to_string_wprecision(stars, 2) : "";
            string typeString = type > 0 ? "&type=" + to_string(type) : "";
            string currentVotingUrl = votingUrl;
            WebUtils::PostJSONAsync(votingUrl + rankableString + starsString + typeString, "", [currentVotingUrl, rankable, type](long status, string response) {
                if (votingUrl != currentVotingUrl) return;

                BSML::MainThreadScheduler::Schedule([status, response, rankable, type] {
                    if (status == 200) {
                        setVotingButtonsState(stoi(response));
                        BeatLeader::LeaderboardHeaderManagerNS::Instance.ApplyVoteToCurrentBeatmap(rankable, type);
                    } else {
                        setVotingButtonsState(1);
                    } 
                });
            });
        }

        hideVotingUIs();
    }

    void hideVotingUIs()
    {
        if (votingUI && votingUI->modal) {
            votingUI->modal->Hide(true, nullptr);
        }
        if(ResultsView::votingUI && ResultsView::votingUI->modal){ ResultsView::votingUI->modal->Hide(true, nullptr); }
    }

    static bool isLocal = false;

    void clearTable() {
        selectedScore = 11;
        if (plvc->_leaderboardTableView->_scores != NULL) {
            plvc->_leaderboardTableView->_scores->Clear();
        }
        if (plvc->_leaderboardTableView && plvc->_leaderboardTableView->_tableView) {
            plvc->_leaderboardTableView->_tableView->SetDataSource(plvc->_leaderboardTableView.cast<HMUI::TableView::IDataSource>(), true);
        }
    }

    void refreshFromTheServerCurrent() {
        if (CaptorClanUI::showClanRanking) {
            refreshFromTheServerClans();
        } else {
            refreshFromTheServerScores();
        }
    }

    void PageDown() {
        page++;

        clearTable();
        refreshFromTheServerCurrent();
    }

    void PageUp() {
        page--;

        clearTable();
        refreshFromTheServerCurrent();
    }

    void updateLeaderboard(PlatformLeaderboardViewController* self) {
        clearTable();
        page = 1;
        isLocal = false;

        if (ssInstalled) {
            syncScoreSaberElementsVisibility();
        }

        if (PlayerController::currentPlayer == std::nullopt) {
            self->_loadingControl->Hide();
            
            if (loginPrompt == NULL) {
                loginPrompt = ::BSML::Lite::CreateText(plvc->get_transform(), "Please log in or sign up in settings to post scores!", {24, 0}, {100, 4});
                preferencesButton = ::BSML::Lite::CreateUIButton(plvc->get_transform(), "Open settings", {65, -50}, [](){
                    UIUtils::OpenSettings();
                });
            }
            loginPrompt->get_gameObject()->SetActive(true);
            preferencesButton->get_gameObject()->SetActive(true);

            return;
        }

        if (loginPrompt != NULL) {
            loginPrompt->get_gameObject()->SetActive(false);
            preferencesButton->get_gameObject()->SetActive(false);
        }

        if (uploadStatus == NULL) {
            auto dataItem = plvc->_scopeSegmentedControl->_dataItems.get(2);
            int selectedCell = plvc->_scopeSegmentedControl->selectedCellNumber;
            auto controlRectTransform = plvc->_scopeSegmentedControl->get_transform().cast<RectTransform>();
            if (showBeatLeader) {
                dataItem->set_hintText("Groups");
                controlRectTransform->set_sizeDelta({10, 20});
            } else {
                dataItem->set_hintText("Friends");
                controlRectTransform->set_sizeDelta({10, 30});
            }
            toggleGroupsSelector(showBeatLeader);
            plvc->_scopeSegmentedControl->ReloadData();
            plvc->_scopeSegmentedControl->SelectCellWithNumber(selectedCell);

            parentScreen = CreateCustomScreen(self, UnityEngine::Vector2(480, 160));
            visible = true;

            BeatLeader::initScoreDetailsPopup(
                &scoreDetailsUI, 
                self->get_transform(),
                []() {
                    plvc->Refresh(true, true);
                });
            BeatLeader::initLinksContainerPopup(&linkContainer, self->get_transform());
            BeatLeader::initVotingPopup(&votingUI, self->get_transform(), voteCallback);

            auto playerAvatarImage = ::BSML::Lite::CreateImage(parentScreen->get_transform(), plvc->_aroundPlayerLeaderboardIcon, UnityEngine::Vector2(182, 53), UnityEngine::Vector2(16, 16));
            playerAvatar = playerAvatarImage->get_gameObject()->AddComponent<BeatLeader::PlayerAvatar*>();
            playerAvatar->Init(playerAvatarImage);

            auto playerNameLayout = ::BSML::Lite::CreateHorizontalLayoutGroup(parentScreen->get_transform());
            playerNameLayout->set_spacing(1.0f);
            EnableHorizontalFit(playerNameLayout);
            playerNameLayoutTransform = playerNameLayout->get_transform().cast<RectTransform>();
            playerNameLayoutTransform->set_anchorMin(UnityEngine::Vector2(0.5f, 0.5f));
            playerNameLayoutTransform->set_anchorMax(UnityEngine::Vector2(0.5f, 0.5f));
            playerNameLayoutTransform->set_anchoredPosition({142.0f, 55.5f});

            auto prestigeGroup = BSML::Lite::CreateHorizontalLayoutGroup(playerNameLayout->get_transform());
            prestigeGroupObject = prestigeGroup->get_gameObject();
            prestigeGroup->GetComponentInChildren<UnityEngine::UI::ContentSizeFitter*>()->set_horizontalFit(UnityEngine::UI::ContentSizeFitter_FitMode::PreferredSize);
            prestigeGroup->GetComponentInChildren<UnityEngine::UI::LayoutElement*>()->set_preferredWidth(5.0f);
            prestigeGroup->GetComponentInChildren<UnityEngine::UI::LayoutElement*>()->set_preferredHeight(5.0f);
            prestigeIcon = BSML::Lite::CreateImage(prestigeGroup->get_transform(), NULL, {0, 2}, {5, 5});

            playerName = ::BSML::Lite::CreateText(playerNameLayout->get_transform(), "");
            playerName->set_fontSize(6);
            playerName->set_fontStyle(TMPro::FontStyles::Normal);

            experienceBar = ExperienceBar::Instantiate<ExperienceBar>(parentScreen->get_transform());
            experienceBar->LocalComponent()->ManualInit(parentScreen->get_transform());
            auto expBarTransform = experienceBar->LocalComponent()->HorizontalLayout->get_transform().cast<RectTransform>();
            expBarTransform->set_anchorMin(UnityEngine::Vector2(0.5f, 0.5f));
            expBarTransform->set_anchorMax(UnityEngine::Vector2(0.5f, 0.5f));
            expBarTransform->set_anchoredPosition({142, 126});

            auto setFixedCell = [](UnityEngine::GameObject* go, float w, float h) {
                auto* le = go->GetComponent<UnityEngine::UI::LayoutElement*>();
                if (!le) le = go->AddComponent<UnityEngine::UI::LayoutElement*>();
                le->set_minWidth(w);
                le->set_preferredWidth(w);
                le->set_minHeight(h);
                le->set_preferredHeight(h);
            };
            auto createStatsCellText = [&](UnityEngine::Transform* parent, float w) -> TMPro::TextMeshProUGUI* {
                auto* txt = ::BSML::Lite::CreateText(parent, "");
                txt->set_fontSize(3.2f);
                txt->set_fontStyle(TMPro::FontStyles::Normal);
                txt->set_richText(true);
                txt->set_enableWordWrapping(false);
                txt->set_alignment(TMPro::TextAlignmentOptions::Center);
                setFixedCell(txt->get_gameObject(), w, 3.2f);
                return txt;
            };
            auto createStatsIconSlot = [&](UnityEngine::Transform* parent, float w) -> UnityEngine::UI::HorizontalLayoutGroup* {
                auto* slot = ::BSML::Lite::CreateHorizontalLayoutGroup(parent);
                slot->set_childControlWidth(false);
                slot->set_childControlHeight(false);
                slot->set_childForceExpandWidth(false);
                slot->set_childForceExpandHeight(false);
                slot->set_childAlignment(UnityEngine::TextAnchor::MiddleCenter);
                setFixedCell(slot->get_gameObject(), w, 3.2f);
                return slot;
            };
            auto configureStatsRow = [](UnityEngine::UI::HorizontalLayoutGroup* row, float y) -> RectTransform* {
                row->set_spacing(1.0f);
                row->set_childControlWidth(true);
                row->set_childControlHeight(true);
                row->set_childForceExpandWidth(false);
                row->set_childForceExpandHeight(false);
                row->set_childAlignment(UnityEngine::TextAnchor::MiddleCenter);
                EnableHorizontalFit(row);
                auto rt = row->get_transform().cast<RectTransform>();
                rt->set_anchorMin(UnityEngine::Vector2(0.5f, 0.5f));
                rt->set_anchorMax(UnityEngine::Vector2(0.5f, 0.5f));
                rt->set_anchoredPosition({142.0f, y});
                return rt.ptr();
            };

            constexpr float iconColW = 3.2f;
            constexpr float globalColW = 10.5f;
            constexpr float countryColW = 7.5f;
            constexpr float ppColW = 15.0f;

            auto rankLayout = ::BSML::Lite::CreateHorizontalLayoutGroup(parentScreen->get_transform());
            rankLayoutTransform = configureStatsRow(rankLayout, 50.0f);

            auto globalIconSlot = createStatsIconSlot(rankLayout->get_transform(), iconColW);
            globalRankIcon = ::BSML::Lite::CreateImage(globalIconSlot->get_transform(), BundleLoader::bundle->globeIcon);
            globalRankIcon->get_transform().cast<RectTransform>()->set_sizeDelta({3.2f, 3.2f});
            globalRank = createStatsCellText(rankLayout->get_transform(), globalColW);

            auto countryIconSlot = createStatsIconSlot(rankLayout->get_transform(), iconColW);
            countryRankIcon = ::BSML::Lite::CreateImage(countryIconSlot->get_transform(), BundleLoader::bundle->globeIcon);
            countryRankIcon->get_transform().cast<RectTransform>()->set_sizeDelta({3.2f, 2.2f});
            countryRankAndPp = createStatsCellText(rankLayout->get_transform(), countryColW);
            playerPpText = createStatsCellText(rankLayout->get_transform(), ppColW);

            auto ssRankLayout = ::BSML::Lite::CreateHorizontalLayoutGroup(parentScreen->get_transform());
            ssRankLayoutTransform = configureStatsRow(ssRankLayout, 46.5f);
            createStatsIconSlot(ssRankLayout->get_transform(), iconColW);
            ssGlobalRank = createStatsCellText(ssRankLayout->get_transform(), globalColW);
            createStatsIconSlot(ssRankLayout->get_transform(), iconColW);
            ssCountryRank = createStatsCellText(ssRankLayout->get_transform(), countryColW);
            ssPpText = createStatsCellText(ssRankLayout->get_transform(), ppColW);
            ssRankLayout->get_gameObject()->SetActive(false);

            auto asRankLayout = ::BSML::Lite::CreateHorizontalLayoutGroup(parentScreen->get_transform());
            asRankLayoutTransform = configureStatsRow(asRankLayout, 43.0f);
            createStatsIconSlot(asRankLayout->get_transform(), iconColW);
            asGlobalRank = createStatsCellText(asRankLayout->get_transform(), globalColW);
            createStatsIconSlot(asRankLayout->get_transform(), iconColW);
            asCountryRank = createStatsCellText(asRankLayout->get_transform(), countryColW);
            asPpText = createStatsCellText(asRankLayout->get_transform(), ppColW);
            asRankLayout->get_gameObject()->SetActive(false);

            if (PlayerController::currentPlayer != std::nullopt) {
                updatePlayerInfoLabel();
            }

            auto websiteLink = ::BSML::Lite::CreateClickableImage(parentScreen->get_transform(), BundleLoader::bundle->beatLeaderLogoGradient, []() {
                linkContainer->modal->Show(true, true, nullptr);
            }, UnityEngine::Vector2(102, 53), UnityEngine::Vector2(16, 16));
            
            logoAnimation = websiteLink->get_gameObject()->AddComponent<BeatLeader::LogoAnimation*>();
            logoAnimation->Init(websiteLink);
            websiteLink->onEnter = [](){ 
                logoAnimation->SetGlowing(true);
            };

            websiteLink->onExit = [](){ 
                logoAnimation->SetGlowing(false);
            };

            retryButton = QuestUI::CreateUIButton(parentScreen->get_transform(), "Retry", UnityEngine::Vector2(116, 59), UnityEngine::Vector2(15, 8), [](){
                retryButton->get_gameObject()->SetActive(false);
                showRetryButton = false;
                retryCallback();
            });
            retryButton->get_gameObject()->SetActive(false);
            retryButton->GetComponentInChildren<CurvedTextMeshPro*>()->set_alignment(TMPro::TextAlignmentOptions::Left);

            
            uploadStatus = QuestUI::CreateText(parentScreen->get_transform(), "", {200, 60});
            resize(uploadStatus, 100, 3);
            uploadStatus->set_fontSize(3);
            uploadStatus->set_richText(true);
            upPageButton = ::BSML::Lite::CreateClickableImage(parentScreen->get_transform(), BundleLoader::bundle->upIcon, [](){
                PageUp();
            }, UnityEngine::Vector2(100, 11), UnityEngine::Vector2(5, 5));
            downPageButton = ::BSML::Lite::CreateClickableImage(parentScreen->get_transform(), BundleLoader::bundle->downIcon, [](){
                PageDown();
            }, UnityEngine::Vector2(100, -13), UnityEngine::Vector2(5, 5));

            contextsBg = UIUtils::CreateRoundRectImage(parentScreen->get_transform(), UnityEngine::Vector2(100, -22), UnityEngine::Vector2(7, 7));
            contextsButton = ::BSML::Lite::CreateClickableImage(parentScreen->get_transform(), BundleLoader::bundle->generalContextIcon, [](){
                contextsContainer->Show(true, true, nullptr);
            }, UnityEngine::Vector2(100, -22), UnityEngine::Vector2(5, 5));
            if (BeatLeader::DarkGoldTheme::Enabled()) {
                BeatLeader::DarkGoldTheme::ApplyGlowingButton(upPageButton, false);
                BeatLeader::DarkGoldTheme::ApplyGlowingButton(downPageButton, false);
                BeatLeader::DarkGoldTheme::ApplyGlowingButton(contextsButton, false);
                BeatLeader::DarkGoldTheme::ApplyPanel(contextsBg, BeatLeader::DarkGoldTheme::PanelTransparent);
            } else {
                contextsButton->set_defaultColor(ContextsColor);
                contextsButton->set_highlightColor(SelectedColor);
            }
            // We need to add an empty hover hint, so we can set it later to the correct content depending on the selected context
            contextsButtonHover = ::BSML::Lite::AddHoverHint(contextsButton, "");
            initContextsModal(self->get_transform());
            updateModifiersButton();
            votingBg = UIUtils::CreateRoundRectImage(parentScreen->get_transform(), UnityEngine::Vector2(100, 20), UnityEngine::Vector2(7, 7));
            if (BeatLeader::DarkGoldTheme::Enabled()) {
                BeatLeader::DarkGoldTheme::ApplyPanel(votingBg, BeatLeader::DarkGoldTheme::PanelTransparent);
            }
            auto votingButtonImage = ::BSML::Lite::CreateClickableImage(
                parentScreen->get_transform(), 
                BundleLoader::bundle->modifiersIcon, 
                []() {
                    if (votingButton->state != 2) return;
                    
                    votingUI->reset();
                    votingUI->modal->Show(true, true, nullptr);
                },
                UnityEngine::Vector2(100, 20), 
                UnityEngine::Vector2(4, 4)
            );
            votingButton = websiteLink->get_gameObject()->AddComponent<BeatLeader::VotingButton*>();
            votingButton->Init(votingButtonImage);

            initSettingsModal(self->get_transform());

            CaptorClanUI::showClanRankingCallback = []() {
                clearTable();
                refreshFromTheServerCurrent();
            };

            BeatLeader::LeaderboardHeaderManagerNS::Instance.EnsureInitialized(
                plvc,
                []() {
                    UIUtils::OpenSettings();
                },
                []() {
                    if (lastLeaderboardId.empty()) {
                        return;
                    }

                    string url = WebUtils::WEB_URL + "leaderboard/global/" + lastLeaderboardId;
                    static auto UnityEngine_Application_OpenURL = il2cpp_utils::resolve_icall<void, StringW>("UnityEngine.Application::OpenURL");
                    UnityEngine_Application_OpenURL(url);
                },
                []() {
                    if (settingsContainer) {
                        settingsContainer->Show(true, true, nullptr);
                    }
                }
            );
            if (showBeatLeader) {
                BeatLeader::LeaderboardHeaderManagerNS::Instance.SetBeatmap(plvc->_beatmapKey);
            }

            BeatLeader::LeaderboardHeaderManagerNS::Instance.SetVisible(showBeatLeader);

            bool hasClans = PlayerController::currentPlayer && !PlayerController::currentPlayer->clans.empty();
            ArrayW<StringW> values(hasClans ? PlayerController::currentPlayer->clans.size() + 2 : 2);
            values[0] = u" Friends";
            values[1] = u" Country";
            if (hasClans) {
                for (size_t i = 0; i < PlayerController::currentPlayer->clans.size(); ++i) {
                    values[i + 2] = StringW(" " + PlayerController::currentPlayer->clans[i].tag);
                }
            }
            groupsSelector = QuestUI::CreateTextSegmentedControl(parentScreen->get_transform(), {347, -36}, {20, 6}, values, [](int index) {
                clearTable();
                refreshFromTheServerCurrent();
            });
            groupsSelector->get_gameObject()->SetActive(false);
        }

        if (parentScreen != NULL) {
            parentScreen->GetComponent<HMUI::Screen*>()->_rootViewController = self;
        }

        if (upPageButton != NULL) {
            upPageButton->get_gameObject()->SetActive(false);
            downPageButton->get_gameObject()->SetActive(false);
        }

        refreshFromTheServerCurrent();

        if (ssLoadingIndicator != nullptr && showBeatLeader) {
            ssLoadingIndicator->SetActive(false);
        }
    }

    Score detailsTextWorkaround;

    void setTheScoreAgain() {
        scoreDetailsUI->setScore(detailsTextWorkaround);
    }

    void updateSelectedLeaderboard() {
        if (loginPrompt && PlayerController::currentPlayer == std::nullopt) {
            loginPrompt->get_gameObject()->SetActive(showBeatLeader);
            preferencesButton->get_gameObject()->SetActive(showBeatLeader);
        }

        ModifiersUI::SetModifiersActive(showBeatLeader);
        CaptorClanUI::setActive(showBeatLeader && getModConfig().CaptureActive.GetValue());

        if (ssInstalled) {
            syncScoreSaberElementsVisibility();
        }

        if (upPageButton != NULL) {
            upPageButton->get_gameObject()->SetActive(showBeatLeader);
            downPageButton->get_gameObject()->SetActive(showBeatLeader);
        }
        
        BeatLeader::LeaderboardHeaderManagerNS::Instance.SetVisible(showBeatLeader);
        if (showBeatLeader && plvc) {
            BeatLeader::LeaderboardHeaderManagerNS::Instance.SetBeatmap(plvc->_beatmapKey);
        }

        auto dataItem = plvc->_scopeSegmentedControl->_dataItems.get(2);
        int selectedCell = plvc->_scopeSegmentedControl->selectedCellNumber;
        auto rectTransform = plvc->_scopeSegmentedControl->get_transform().cast<RectTransform>();
        if (showBeatLeader) {
            dataItem->set_hintText("Groups");
            rectTransform->set_sizeDelta({10, 20});
        } else {
            dataItem->set_hintText("Friends");
            rectTransform->set_sizeDelta({10, 30});
        }
        toggleGroupsSelector(showBeatLeader);
        plvc->_scopeSegmentedControl->ReloadData();
        plvc->_scopeSegmentedControl->SelectCellWithNumber(selectedCell);

        if (parentScreen != NULL) {
            parentScreen->get_gameObject()->SetActive(showBeatLeader);
            retryButton->get_gameObject()->SetActive(showBeatLeader && showRetryButton);

            plvc->_leaderboardTableView->_rowHeight = 6;
        }
    }

    void refreshLeaderboardCall() {
        auto self = plvc;
        if (showBeatLeader) {
            updateLeaderboard(self);
        }

        if (showBeatLeaderButton == NULL) {
            auto headerTransform = self->get_gameObject()->get_transform()->Find("HeaderPanel")->get_transform();
            showBeatleaderText = BSML::Lite::CreateText(headerTransform, "BeatLeader", {-54.0f, 5.5f}, {16, 3});
            showBeatleaderText->set_fontSize(3.0f);
            showBeatleaderText->set_alignment(TMPro::TextAlignmentOptions::Center);
            if (BeatLeader::DarkGoldTheme::Enabled()) {
                showBeatleaderText->set_color(BeatLeader::DarkGoldTheme::AccentYellow);
            }
            showBeatLeaderButton = CreateToggle(headerTransform, showBeatLeader, {-104.0f, 25.0f}, [](bool changed){
                showBeatLeader = changed;
                if (ssInstalled) {
                    getModConfig().ShowBeatleader.SetValue(showBeatLeader);
                }
                updateSelectedLeaderboard();
                if (plvc) {
                    plvc->Refresh(true, true);
                    if (showBeatLeader) {
                        updateLeaderboard(plvc);
                    }
                }
                syncScoreSaberElementsVisibility();
            });
            if (showBeatLeaderButton && showBeatLeaderButton->get_transform()) {
                showBeatLeaderButton->get_transform()->set_localScale({0.85f, 0.85f, 1.0f});
            }

            if (!ssInstalled && BeatLeader::DarkGoldTheme::Enabled()) {
                if (showBeatLeaderButton) {
                    showBeatLeaderButton->get_gameObject()->set_active(false);
                }
                if (showBeatleaderText) {
                    showBeatleaderText->get_gameObject()->set_active(false);
                }
            }

            BeatLeader::LeaderboardHeaderManagerNS::Instance.SetVisible(showBeatLeader);
            
            if (ssInstalled) {
                updateSelectedLeaderboard();
            }
        }
    }

    MAKE_HOOK_MATCH(RefreshLeaderboard, &PlatformLeaderboardViewController::Refresh, void, PlatformLeaderboardViewController* self, bool showLoadingIndicator, bool clear) {
        plvc = self;
        if (!showBeatLeader && (!plvc->_beatmapKey.levelId.starts_with("custom_level") || ssInstalled)) {
            RefreshLeaderboard(self, showLoadingIndicator, clear);
            ssWasOpened = true;
        }

        if (ssInstalled && showBeatLeader && ssElements.size() == 0) {
            std::async(std::launch::async, [] () {
                std::this_thread::sleep_for(std::chrono::seconds{1});
                BSML::MainThreadScheduler::Schedule([] {
                    refreshLeaderboardCall();
                });
            });
        } else {
            refreshLeaderboardCall();
        }

        if (!plvc->_beatmapKey.levelId.starts_with("custom_level")) {
            bool showOstToggle = ssInstalled || !BeatLeader::DarkGoldTheme::Enabled();
            if (showBeatLeaderButton) {
                showBeatLeaderButton->get_gameObject()->set_active(showOstToggle);
            }
            if (showBeatleaderText) {
                showBeatleaderText->get_gameObject()->set_active(showOstToggle);
            }
        } else if (!ssInstalled) {
            if (!showBeatLeader) {
                showBeatLeader = true;
                updateSelectedLeaderboard();
                updateLeaderboard(plvc);
            }
            if (showBeatLeaderButton) {
                showBeatLeaderButton->set_isOn(true);
                showBeatLeaderButton->get_gameObject()->set_active(false);
            }
            if (showBeatleaderText) {
                showBeatleaderText->get_gameObject()->set_active(false);
            }
        }

        leaderboardLoaded = true;
    }

    MAKE_HOOK_MATCH(RefreshLevelStats, &PlatformLeaderboardViewController::RefreshLevelStats, void, PlatformLeaderboardViewController* self) {
        RefreshLevelStats(self);

        refreshGroupsSelector();
        if (showBeatLeader) {
            BeatLeader::LeaderboardHeaderManagerNS::Instance.SetBeatmap(self->_beatmapKey);
        }
    }

    LeaderboardTableCell* CellForIdxReimplement(LeaderboardTableView* self, HMUI::TableView* tableView, int row) {
        LeaderboardTableCell* leaderboardTableCell = tableView->DequeueReusableCellForIdentifier("Cell").try_cast<LeaderboardTableCell>().value_or(UnityW<LeaderboardTableCell>());
        if (leaderboardTableCell == NULL)
        {
            leaderboardTableCell = (LeaderboardTableCell *)Object::Instantiate<LeaderboardTableCell*>(self->_cellPrefab);
            ((TableCell *)leaderboardTableCell)->set_reuseIdentifier("Cell");
        }
        auto score = self->_scores->get_Item(row);
        leaderboardTableCell->set_rank(score->rank);
        leaderboardTableCell->set_playerName(score->playerName);
        leaderboardTableCell->set_score(score->score);
        leaderboardTableCell->set_showFullCombo(score->fullCombo);
        leaderboardTableCell->set_showSeparator(false);
        leaderboardTableCell->set_specialScore(self->_specialScorePos == row);
        return leaderboardTableCell;
    }

    MAKE_HOOK_MATCH(LeaderboardCellSource, &LeaderboardTableView::CellForIdx, UnityW<HMUI::TableCell>, LeaderboardTableView* self, HMUI::TableView* tableView, int row) {
        LeaderboardTableCell* result = showBeatLeader && !isLocal ? CellForIdxReimplement(self, tableView, row) : LeaderboardCellSource(self, tableView, row).cast<LeaderboardTableCell>().ptr();

        if (showBeatLeader && !isLocal) {
            if (result->_playerNameText->get_fontSize() > 3.5f || result->_playerNameText->get_enableAutoSizing()) {
                result->_playerNameText->set_enableAutoSizing(false);
                result->_playerNameText->set_richText(true);
                
                resize(result->_playerNameText, 26, 0);
                resize(result->_rankText, 4, 0);

                move(result->_rankText, 0.7, 0);

                move(result->_playerNameText, -0.5, 0);
                move(result->_fullComboText, 0.2, 0);
                move(result->_scoreText, 4, 0);
                result->_playerNameText->set_fontSize(3.15f);
                result->_playerNameText->set_overflowMode(TMPro::TextOverflowModes::Overflow);
                result->_fullComboText->set_fontSize(3.0f);
                result->_scoreText->set_fontSize(2.5f);
                result->_rankText->set_enableWordWrapping(false);
                result->_rankText->set_overflowMode(TMPro::TextOverflowModes::Overflow);

                if (!cellBackgrounds.count(result)) {
                    avatars[result] = ::BSML::Lite::CreateImage(result->get_transform(), plvc->_aroundPlayerLeaderboardIcon, UnityEngine::Vector2(-29.7f, 0), UnityEngine::Vector2(4.0f, 4.0f));
                    auto* rowAvatar = avatars[result]->get_gameObject()->AddComponent<BeatLeader::PlayerAvatar*>();
                    rowAvatar->Init(avatars[result]);
                    rowAvatars[result] = rowAvatar;
                    avatars[result]->get_gameObject()->set_active(getModConfig().AvatarsActive.GetValue());

                    countryFlags[result] = ::BSML::Lite::CreateImage(result->get_transform(), BundleLoader::bundle->globeIcon, UnityEngine::Vector2(-25.4f, 0), UnityEngine::Vector2(3.0f, 2.0f));
                    countryFlags[result]->set_preserveAspect(true);
                    countryFlags[result]->get_gameObject()->set_active(getModConfig().CountryActive.GetValue());

                    auto scoreSelector = ::BSML::Lite::CreateClickableImage(result->get_transform(), Sprites::get_TransparentPixel(), [result]() {
                        auto openEvent = custom_types::MakeDelegate<System::Action *>((std::function<void()>)setTheScoreAgain);
                        detailsTextWorkaround = cellScores[result];

                        scoreDetailsUI->modal->Show(true, true, openEvent);
                        scoreDetailsUI->setScore(cellScores[result]);
                    }, UnityEngine::Vector2(0, 0), UnityEngine::Vector2(80, 6));
                    
                    scoreSelector->set_material(UnityEngine::Object::Instantiate(BundleLoader::bundle->scoreUnderlineMaterial));
                    
                    cellHighlights[result] = scoreSelector;

                    auto backgroundImage = ::BSML::Lite::CreateImage(result->get_transform(), Sprites::get_TransparentPixel(), UnityEngine::Vector2(0, 0), UnityEngine::Vector2(80, 5.4f));
                    backgroundImage->set_material(BundleLoader::bundle->scoreBackgroundMaterial);
                    backgroundImage->get_transform()->SetAsFirstSibling();
                    cellBackgrounds[result] = backgroundImage;  

                    // auto tagsList = BSML::Lite::CreateHorizontalLayoutGroup(result->get_transform());
                    // clanGroups[result] = tagsList;         
                }
            }
        } else {
            if (result->_scoreText->get_fontSize() < 3.5f) {
                result->_playerNameText->set_enableAutoSizing(true);
                resize(result->_playerNameText, -26, 0);
                resize(result->_rankText, -4, 0);
                
                move(result->_rankText, -0.7, 0);
                
                move(result->_playerNameText, 0.5, 0);
                move(result->_fullComboText, -0.2, 0);
                move(result->_scoreText, -4, 0);
                result->_playerNameText->set_fontSize(4);
                result->_fullComboText->set_fontSize(4);
                result->_scoreText->set_fontSize(4);
                result->_rankText->set_fontSize(4);
            }
        }
        

        if (!isLocal && showBeatLeader) {
            if (cellBackgrounds.count(result)) {
                if (!CaptorClanUI::showClanRanking) {
                    auto currentScore = scoreVector[row];
                    auto player = currentScore.player;
                    cellBackgrounds[result]->get_gameObject()->set_active(true);

                    bool showAvatars = getModConfig().AvatarsActive.GetValue();
                    bool showCountry = getModConfig().CountryActive.GetValue() && !PlayerController::IsIncognito(player) && !player.country.empty();
                    float nameX = 6.5f;
                    if (showAvatars && showCountry) {
                        nameX = 15.0f;
                    } else if (showAvatars) {
                        nameX = 10.5f;
                    } else if (showCountry) {
                        nameX = 11.0f;
                    }
                    result->_playerNameText->GetComponent<UnityEngine::RectTransform*>()->set_anchoredPosition({
                        nameX,
                        result->_playerNameText->GetComponent<UnityEngine::RectTransform*>()->get_anchoredPosition().y
                    });
                    avatars[result]->get_gameObject()->set_active(showAvatars);
                    if (countryFlags.count(result) && countryFlags[result] != NULL) {
                        if (showCountry) {
                            auto flagSprite = BundleLoader::bundle->GetCountryIcon(player.country);
                            if (flagSprite) {
                                countryFlags[result]->set_sprite(flagSprite);
                                auto flagRt = countryFlags[result]->get_transform().cast<RectTransform>();
                                flagRt->set_anchoredPosition({showAvatars ? -25.4f : -29.7f, 0.0f});
                                flagRt->set_sizeDelta({3.0f, 2.0f});
                                countryFlags[result]->get_gameObject()->set_active(true);
                            } else {
                                countryFlags[result]->get_gameObject()->set_active(false);
                            }
                        } else {
                            countryFlags[result]->get_gameObject()->set_active(false);
                        }
                    }
                    result->_scoreText->get_gameObject()->set_active(getModConfig().ScoresActive.GetValue());
                    
                    auto applyRowBg = [&](bool isOwn) {
                        auto* bg = cellBackgrounds[result];
                        if (BeatLeader::DarkGoldTheme::Enabled()) {
                            if (auto* mat = BeatLeader::DarkGoldTheme::GetUINoGlowMaterial()) {
                                bg->set_material(mat);
                            }
                            bg->set_gradient(false);
                            bg->set_sprite(BeatLeader::DarkGoldTheme::GetSolidPanelSprite());
                            bg->set_type(UnityEngine::UI::Image::Type::Simple);
                            auto rowColor = isOwn
                                ? BeatLeader::DarkGoldTheme::CurrentPlayerScoreBackgroundColor
                                : BeatLeader::DarkGoldTheme::GetOtherScoreBackgroundColor();
                            bg->set_color(rowColor);
                            bg->set_color0(rowColor);
                            bg->set_color1(rowColor);
                            result->_rankText->set_color(BeatLeader::DarkGoldTheme::AccentYellow);
                            result->_scoreText->set_color(BeatLeader::DarkGoldTheme::TextSecondary);
                        } else {
                            bg->set_material(BundleLoader::bundle->scoreBackgroundMaterial);
                            bg->set_sprite(Sprites::get_TransparentPixel());
                            bg->set_color(isOwn ? ownScoreColor : someoneElseScoreColor);
                            result->_rankText->set_color(UnityEngine::Color::get_white());
                            result->_scoreText->set_color(UnityEngine::Color::get_white());
                        }
                    };

                    bool isOwnRow = (row == selectedScore);
                    applyRowBg(isOwnRow);
                    cellScores[result] = currentScore;

                    if (currentScore.rank >= 1000) {
                        result->_rankText->set_fontSize(2.3f);
                    } else if (currentScore.rank >= 100) {
                        result->_rankText->set_fontSize(3.0f);
                    } else if (currentScore.rank >= 10) {
                        result->_rankText->set_fontSize(3.4f);
                    } else {
                        result->_rankText->set_fontSize(3.8f);
                    }

                    if (getModConfig().AvatarsActive.GetValue()){
                        if (rowAvatars.count(result) && rowAvatars[result] != NULL) {
                            if (!PlayerController::IsIncognito(player) && !player.avatar.empty()) {
                                auto params = GetAvatarParams(player, true);
                                rowAvatars[result]->SetPlayer(player.avatar, params.baseMaterial, params.hueShift, params.saturation);
                            } else {
                                rowAvatars[result]->SetHiddenPlayer();
                            }
                        }
                    } else if (rowAvatars.count(result) && rowAvatars[result] != NULL) {
                        rowAvatars[result]->HideImage();
                    }

                    auto scoreSelector = cellHighlights[result];
                    scoreSelector->get_gameObject()->set_active(true);

                    if (BeatLeader::DarkGoldTheme::Enabled() && isOwnRow) {
                        scoreSelector->set_defaultColor(UnityEngine::Color(0.0f, 0.0f, 0.0f, 1.0f));
                        scoreSelector->set_highlightColor(UnityEngine::Color(0.22f, 0.0f, 0.0f, 1.0f));
                    } else {
                        float hg = idleHighlight(player.role);
                        scoreSelector->set_defaultColor(UnityEngine::Color(hg, 0.0, 0.0, 1.0));
                        scoreSelector->set_highlightColor(underlineHoverColor);
                    }
                    schemeForRole(player.role, false).Apply(scoreSelector->get_material());
                } else {
                    auto clan = clanScoreVector[row].clan;
                    cellBackgrounds[result]->get_gameObject()->set_active(true);

                    result->_playerNameText->GetComponent<UnityEngine::RectTransform*>()->set_anchoredPosition({
                        getModConfig().AvatarsActive.GetValue() ? 10.5f : 6.5f,
                        result->_playerNameText->GetComponent<UnityEngine::RectTransform*>()->get_anchoredPosition().y
                    });
                    avatars[result]->get_gameObject()->set_active(getModConfig().AvatarsActive.GetValue());
                    if (countryFlags.count(result) && countryFlags[result] != NULL) {
                        countryFlags[result]->get_gameObject()->set_active(false);
                    }
                    result->_scoreText->get_gameObject()->set_active(getModConfig().ScoresActive.GetValue());
                    
                    {
                        auto* bg = cellBackgrounds[result];
                        bool isOwnClan = PlayerController::IsMainClan(clan.tag);
                        if (BeatLeader::DarkGoldTheme::Enabled()) {
                            if (auto* mat = BeatLeader::DarkGoldTheme::GetUINoGlowMaterial()) {
                                bg->set_material(mat);
                            }
                            bg->set_gradient(false);
                            bg->set_sprite(BeatLeader::DarkGoldTheme::GetSolidPanelSprite());
                            bg->set_type(UnityEngine::UI::Image::Type::Simple);
                            auto rowColor = isOwnClan
                                ? BeatLeader::DarkGoldTheme::CurrentPlayerScoreBackgroundColor
                                : BeatLeader::DarkGoldTheme::GetOtherScoreBackgroundColor();
                            bg->set_color(rowColor);
                            bg->set_color0(rowColor);
                            bg->set_color1(rowColor);
                            result->_rankText->set_color(BeatLeader::DarkGoldTheme::AccentYellow);
                        } else {
                            bg->set_material(BundleLoader::bundle->scoreBackgroundMaterial);
                            bg->set_sprite(Sprites::get_TransparentPixel());
                            bg->set_color(isOwnClan ? ownScoreColor : someoneElseScoreColor);
                            result->_rankText->set_color(UnityEngine::Color::get_white());
                        }
                    }

                    if (clan.rank >= 1000) {
                        result->_rankText->set_fontSize(2.3f);
                    } else if (clan.rank >= 100) {
                        result->_rankText->set_fontSize(3.0f);
                    } else if (clan.rank >= 10) {
                        result->_rankText->set_fontSize(3.4f);
                    } else {
                        result->_rankText->set_fontSize(3.8f);
                    }

                    if (getModConfig().AvatarsActive.GetValue()){
                        if (rowAvatars.count(result) && rowAvatars[result] != NULL) {
                            if (!clan.icon.empty()) {
                                rowAvatars[result]->SetPlayer(clan.icon, BundleLoader::bundle->defaultAvatarMaterial, 0.0f, 1.0f);
                            } else {
                                rowAvatars[result]->SetHiddenPlayer();
                            }
                        }
                    } else if (rowAvatars.count(result) && rowAvatars[result] != NULL) {
                        rowAvatars[result]->HideImage();
                    }

                    auto scoreSelector = cellHighlights[result];
                    scoreSelector->get_gameObject()->set_active(false);

                    
                    float hg = idleHighlight("");
                    scoreSelector->set_defaultColor(UnityEngine::Color(hg, 0.0, 0.0, 1.0));
                    scoreSelector->set_highlightColor(underlineHoverColor);
                    schemeForRole("", false).Apply(scoreSelector->get_material());
                }
            }
        } else {
            if (cellBackgrounds.count(result) && cellBackgrounds[result]) {
                cellBackgrounds[result]->get_gameObject()->set_active(false);
                if (rowAvatars.count(result) && rowAvatars[result]) {
                    rowAvatars[result]->HideImage();
                } else {
                    avatars[result]->get_gameObject()->set_active(false);
                }
                if (countryFlags.count(result) && countryFlags[result]) {
                    countryFlags[result]->get_gameObject()->set_active(false);
                }
                cellHighlights[result]->get_gameObject()->set_active(false);
            }
        }

        return (TableCell *)result;
    }

    void updateStatus(ReplayUploadStatus status, string description, float progress, bool showRestart) {
        lastVotingStatusUrl = "";

        if (status != ReplayUploadStatus::inProgress) {
            updateVotingButton();
        }
        
        if (visible && showBeatLeader) {
            statusWasCached = false;
            uploadStatus->SetText(description, true);
            switch (status)
            {
                case ReplayUploadStatus::finished:
                    logoAnimation->SetAnimating(false);
                    requestExternalProfiles(false);
                    plvc->HandleDidPressRefreshButton();
                    break;
                case ReplayUploadStatus::error:
                    logoAnimation->SetAnimating(false);
                    if (showRestart) {
                        retryButton->get_gameObject()->SetActive(true);
                        showRetryButton = true;
                    }
                    break;
                case ReplayUploadStatus::inProgress:
                    logoAnimation->SetAnimating(true);
                    if (progress >= 100)
                        uploadStatus->SetText("<color=#b103fcff>Posting replay: Finishing up...", true);
                    break;
            }
        } else {
            statusWasCached = true;
            cachedStatus = status;
            cachedDescription = description;
            cachedProgress = progress;
            cachedShowRestart = showRestart;
        }
    }

    void initContextsModal(UnityEngine::Transform* parent) {
        // Calculate modal height based on number of contexts
        float modalHeight = static_cast<float>((ScoresContexts::allContexts.size() + 1) * 10 + 5);
        auto container = BSML::Lite::CreateModal(parent, {40, modalHeight}, nullptr, true);

        BSML::Lite::CreateText(container->get_transform(), "Scores Context", {-10, 27 + ((ScoresContexts::allContexts.size() - 4) * 4.0f)});

        int i = 0;
        for (const auto& context : ScoresContexts::allContexts) {
            BSML::Lite::CreateUIButton(container->get_transform(), context->name, {20.0f, static_cast<float>(-6 - (i + 1) * 10)}, [context](){
                // Set the new value
                getModConfig().Context.SetValue(context->id);
                // Hide the modal
                contextsContainer->Hide(true, nullptr);
                // Clear the leaderboard
                clearTable();
                // Refresh the context button icon
                updateModifiersButton();
                // Fill the leaderboard
                refreshFromTheServerCurrent();
                // Refresh the player rank
                PlayerController::Refresh(0, [](auto player, auto str){
                    BSML::MainThreadScheduler::Schedule([]{
                        LeaderboardUI::updatePlayerRank();
                    });
                });
            });
            i++;
        }

        contextsContainer = container;
    }

    void refreshTheme() {
        if (logoAnimation) {
            logoAnimation->RefreshTheme();
        }
        BeatLeader::LeaderboardHeaderManagerNS::Instance.RefreshTheme();
        if (BeatLeader::DarkGoldTheme::Enabled()) {
            BeatLeader::DarkGoldTheme::ApplyGlowingButton(upPageButton, false);
            BeatLeader::DarkGoldTheme::ApplyGlowingButton(downPageButton, false);
            BeatLeader::DarkGoldTheme::ApplyGlowingButton(contextsButton, false);
            BeatLeader::DarkGoldTheme::ApplyPanel(contextsBg, BeatLeader::DarkGoldTheme::PanelTransparent);
            BeatLeader::DarkGoldTheme::ApplyPanel(votingBg, BeatLeader::DarkGoldTheme::PanelTransparent);
        } else {
            if (contextsButton) {
                contextsButton->set_defaultColor(ContextsColor);
                contextsButton->set_highlightColor(SelectedColor);
            }
        }
        requestExternalProfiles(true);
        updatePlayerRank();
        if (plvc) {
            plvc->Refresh(true, true);
        }
    }

    void initSettingsModal(UnityEngine::Transform* parent){
        auto container = BSML::Lite::CreateModal(parent, {86, 68}, nullptr, true);

        auto rootLayout = BSML::Lite::CreateVerticalLayoutGroup(container->get_transform());
        rootLayout->set_spacing(1.5f);
        rootLayout->set_padding(UnityEngine::RectOffset::New_ctor(0, 0, 0, 0));
        rootLayout->set_childControlWidth(true);
        rootLayout->set_childControlHeight(true);
        rootLayout->set_childForceExpandWidth(true);
        rootLayout->set_childForceExpandHeight(false);
        rootLayout->set_childAlignment(UnityEngine::TextAnchor::UpperCenter);
        if (auto csf = rootLayout->GetComponent<UnityEngine::UI::ContentSizeFitter*>()) {
            csf->set_horizontalFit(UnityEngine::UI::ContentSizeFitter::FitMode::Unconstrained);
            csf->set_verticalFit(UnityEngine::UI::ContentSizeFitter::FitMode::Unconstrained);
        }
        auto rootRt = rootLayout->get_transform().cast<RectTransform>();
        rootRt->set_anchorMin({0.0f, 0.0f});
        rootRt->set_anchorMax({1.0f, 1.0f});
        rootRt->set_offsetMin({3.5f, 3.0f});
        rootRt->set_offsetMax({-3.5f, -3.0f});

        auto title = BSML::Lite::CreateText(rootLayout->get_transform(), "Leaderboard Settings");
        title->set_alignment(TMPro::TextAlignmentOptions::Center);
        title->set_fontSize(4.4f);
        title->set_fontStyle(TMPro::FontStyles::Normal);
        if (BeatLeader::DarkGoldTheme::Enabled()) {
            title->set_color(BeatLeader::DarkGoldTheme::AccentYellow);
        }
        auto titleLe = title->get_gameObject()->AddComponent<UnityEngine::UI::LayoutElement*>();
        titleLe->set_preferredWidth(78.0f);
        titleLe->set_preferredHeight(6.5f);

        auto columns = BSML::Lite::CreateHorizontalLayoutGroup(rootLayout->get_transform());
        columns->set_spacing(3.0f);
        columns->set_childControlWidth(true);
        columns->set_childControlHeight(true);
        columns->set_childForceExpandWidth(true);
        columns->set_childForceExpandHeight(false);
        columns->set_childAlignment(UnityEngine::TextAnchor::UpperCenter);
        if (auto csf = columns->GetComponent<UnityEngine::UI::ContentSizeFitter*>()) {
            csf->set_horizontalFit(UnityEngine::UI::ContentSizeFitter::FitMode::Unconstrained);
            csf->set_verticalFit(UnityEngine::UI::ContentSizeFitter::FitMode::Unconstrained);
        }

        auto makeColumn = [&]() {
            auto col = BSML::Lite::CreateVerticalLayoutGroup(columns->get_transform());
            col->set_spacing(0.8f);
            col->set_childControlWidth(true);
            col->set_childControlHeight(true);
            col->set_childForceExpandWidth(true);
            col->set_childForceExpandHeight(false);
            col->set_childAlignment(UnityEngine::TextAnchor::UpperCenter);
            if (auto csf = col->GetComponent<UnityEngine::UI::ContentSizeFitter*>()) {
                csf->set_horizontalFit(UnityEngine::UI::ContentSizeFitter::FitMode::Unconstrained);
                csf->set_verticalFit(UnityEngine::UI::ContentSizeFitter::FitMode::Unconstrained);
            }
            auto colLe = col->get_gameObject()->GetComponent<UnityEngine::UI::LayoutElement*>();
            if (!colLe) {
                colLe = col->get_gameObject()->AddComponent<UnityEngine::UI::LayoutElement*>();
            }
            colLe->set_minWidth(37.0f);
            colLe->set_preferredWidth(38.0f);
            return col;
        };

        auto leftCol = makeColumn();
        auto rightCol = makeColumn();

        auto addToggle = [](UnityEngine::UI::VerticalLayoutGroup* col, char const* label, bool initialValue, std::function<void(bool)> onChange) {
            auto toggle = BSML::Lite::CreateToggle(col->get_transform(), label, initialValue, std::move(onChange));
            if (toggle) {
                auto go = toggle->get_gameObject();
                if (auto csf = go->GetComponent<UnityEngine::UI::ContentSizeFitter*>()) {
                    csf->set_horizontalFit(UnityEngine::UI::ContentSizeFitter::FitMode::Unconstrained);
                    csf->set_verticalFit(UnityEngine::UI::ContentSizeFitter::FitMode::Unconstrained);
                }
                auto le = go->GetComponent<UnityEngine::UI::LayoutElement*>();
                if (!le) {
                    le = go->AddComponent<UnityEngine::UI::LayoutElement*>();
                }
                le->set_minWidth(36.0f);
                le->set_preferredWidth(38.0f);
                le->set_preferredHeight(7.5f);
                if (auto rt = toggle->get_transform().try_cast<RectTransform>()) {
                    (*rt)->set_sizeDelta({38.0f, 7.5f});
                }
            }
        };

        addToggle(leftCol, "Avatar", getModConfig().AvatarsActive.GetValue(), [](bool value){
            getModConfig().AvatarsActive.SetValue(value);
            plvc->Refresh(true, true);
        });
        addToggle(leftCol, "Country", getModConfig().CountryActive.GetValue(), [](bool value){
            getModConfig().CountryActive.SetValue(value);
            plvc->Refresh(true, true);
        });
        addToggle(leftCol, "Clans", getModConfig().ClansActive.GetValue(), [](bool value){
            getModConfig().ClansActive.SetValue(value);
            plvc->Refresh(true, true);
        });
        addToggle(leftCol, "PP / AP", getModConfig().PpActive.GetValue(), [](bool value){
            getModConfig().PpActive.SetValue(value);
            plvc->Refresh(true, true);
        });
        addToggle(leftCol, "Modifiers", getModConfig().ModifiersActive.GetValue(), [](bool value){
            getModConfig().ModifiersActive.SetValue(value);
            plvc->Refresh(true, true);
        });
        addToggle(leftCol, "Mistakes", getModConfig().MistakesActive.GetValue(), [](bool value){
            getModConfig().MistakesActive.SetValue(value);
            plvc->Refresh(true, true);
        });

        addToggle(rightCol, "Score", getModConfig().ScoresActive.GetValue(), [](bool value){
            getModConfig().ScoresActive.SetValue(value);
            plvc->Refresh(true, true);
        });
        addToggle(rightCol, "Time", getModConfig().TimesetActive.GetValue(), [](bool value){
            getModConfig().TimesetActive.SetValue(value);
            plvc->Refresh(true, true);
        });
        addToggle(rightCol, "Capture", getModConfig().CaptureActive.GetValue(), [](bool value){
            getModConfig().CaptureActive.SetValue(value);
            CaptorClanUI::setActive(value);
            plvc->Refresh(true, true);
        });
        addToggle(rightCol, "XP Bar", getModConfig().ExperienceBarEnabled.GetValue(), [](bool value){
            getModConfig().ExperienceBarEnabled.SetValue(value);
            if (experienceBar) {
                experienceBar->OnExperienceBarConfigChanged(value);
                updatePlayerHeaderLayout(value);
            }
        });
        addToggle(rightCol, "Dark Gold", getModConfig().DarkGoldThemeEnabled.GetValue(), [](bool value){
            getModConfig().DarkGoldThemeEnabled.SetValue(value);
            refreshTheme();
        });
        addToggle(rightCol, "AccSaber", getModConfig().AccSaberProfileStatsDisplay.GetValue(), [](bool value){
            getModConfig().AccSaberProfileStatsDisplay.SetValue(value);
            requestExternalProfiles(true);
        });

        UnityEngine::UI::LayoutRebuilder::ForceRebuildLayoutImmediate(rootRt);
        settingsContainer = container;
    }

    UnityEngine::UI::Toggle* CreateToggle(UnityEngine::Transform* parent, bool currentValue, UnityEngine::Vector2 anchoredPosition, std::function<void(bool)> onValueChange)
    {
        // Code adapted from: https://github.com/darknight1050/bsml/blob/master/src/BeatSaberUI.cpp#L826
        static SafePtrUnity<GameObject> toggleCopy;
        if (!toggleCopy) {
            auto foundToggle = Resources::FindObjectsOfTypeAll<UnityEngine::UI::Toggle*>()->FirstOrDefault([](auto x) { return x->get_transform()->get_parent()->get_gameObject()->get_name() == "Fullscreen"; });
            toggleCopy = foundToggle ? foundToggle->get_transform()->get_parent()->get_gameObject() : nullptr;
        }


        GameObject* gameObject = Object::Instantiate(toggleCopy.ptr(), parent, false);
        static ConstString nameTextName("NameText");
        GameObject* nameText = gameObject->get_transform()->Find(nameTextName)->get_gameObject();
        Object::Destroy(gameObject->GetComponent<GlobalNamespace::SwitchSettingsController*>());

        static ConstString name("QuestUICheckboxSetting");
        gameObject->set_name(name);

        gameObject->SetActive(false);

        Object::Destroy(nameText->GetComponent<BGLib::Polyglot::LocalizedTextMeshProUGUI*>());
        nameText->SetActive(false);
        
        UnityEngine::UI::Toggle* toggle = gameObject->GetComponentInChildren<UnityEngine::UI::Toggle*>();
        toggle->set_interactable(true);
        toggle->set_isOn(currentValue);
        toggle->onValueChanged = UnityEngine::UI::Toggle::ToggleEvent::New_ctor();
        if(onValueChange)
            toggle->onValueChanged->AddListener(custom_types::MakeDelegate<UnityEngine::Events::UnityAction_1<bool>*>(onValueChange));
        RectTransform* rectTransform = gameObject->GetComponent<RectTransform*>();
        rectTransform->set_anchoredPosition({anchoredPosition.x, anchoredPosition.y - 27});

        gameObject->SetActive(true);
        return toggle;
    }

    MAKE_HOOK_MATCH(LocalLeaderboardDidActivate, &LocalLeaderboardViewController::DidActivate, void, LocalLeaderboardViewController* self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
        isLocal = true;

        LocalLeaderboardDidActivate(self, firstActivation, addedToHierarchy, screenSystemEnabling);
    }

    Zenject::DiContainer* mpcontainer;

    MAKE_HOOK_MATCH(MultiplayerLobbyControllerActivateMultiplayerLobby, &MultiplayerLobbyController::ActivateMultiplayerLobby, void, MultiplayerLobbyController* self) {
        MultiplayerLobbyControllerActivateMultiplayerLobby(self);

        MultiplayerLeaderboardManager::Initialize(mpcontainer);
    }
    MAKE_HOOK_MATCH(MultiplayerLobbyControllerDeactivateMultiplayerLobby, &MultiplayerLobbyController::DeactivateMultiplayerLobby, void, MultiplayerLobbyController* self) {
        MultiplayerLobbyControllerDeactivateMultiplayerLobby(self);
        MultiplayerLeaderboardManager::Dispose();
    }

    MAKE_HOOK_MATCH(MainSettingsMenuViewControllersInstallerInstall, &MainSettingsMenuViewControllersInstaller::InstallBindings, void, MainSettingsMenuViewControllersInstaller* installer) {
        MainSettingsMenuViewControllersInstallerInstall(installer);
        mpcontainer = installer->get_Container();
    }

    void setup() {
        if (hooksInstalled) return;

        PlayerController::playerChanged.emplace_back([](std::optional<Player> const& updated) {
            BSML::MainThreadScheduler::Schedule([] {
                if (playerName != NULL) {
                    updatePlayerInfoLabel();
                }
            });
        });

        ssInstalled = false;
        showBeatLeader = true;

        for(auto& modInfo : modloader::get_all())
        {
            if(auto loadedMod = std::get_if<modloader::ModData>(&modInfo))
            {
                if(loadedMod->info.id == "ScoreSaber"){
                    ssInstalled = true;
                    showBeatLeader = getModConfig().ShowBeatleader.GetValue();
                    break;
                }
            }
        }

        INSTALL_HOOK(BeatLeaderLogger, LeaderboardActivate);
        INSTALL_HOOK(BeatLeaderLogger, LeaderboardDeactivate);
        INSTALL_HOOK(BeatLeaderLogger, LocalLeaderboardDidActivate);
        INSTALL_HOOK(BeatLeaderLogger, RefreshLeaderboard);
        INSTALL_HOOK(BeatLeaderLogger, RefreshLevelStats);
        INSTALL_HOOK(BeatLeaderLogger, LeaderboardCellSource);
        INSTALL_HOOK(BeatLeaderLogger, SegmentedControlHandleCellSelection);

        if (!ssInstalled) {
            INSTALL_HOOK(BeatLeaderLogger, MultiplayerLobbyControllerActivateMultiplayerLobby);
            INSTALL_HOOK(BeatLeaderLogger, MultiplayerLobbyControllerDeactivateMultiplayerLobby);
            INSTALL_HOOK(BeatLeaderLogger, MainSettingsMenuViewControllersInstallerInstall);
        }

        ScoresContexts::initializeGeneral();
        LeaderboardContextsManager::UpdateContexts([] {
            if (contextsContainer) {
                initContextsModal(plvc->get_transform());
                updateModifiersButton();
            }
        });

        hooksInstalled = true;
    }

    void reset() {
        uploadStatus = NULL;
        plvc = NULL;
        scoreDetailsUI = NULL;
        votingUI = NULL;
        linkContainer = NULL;
        settingsContainer = NULL;
        contextsContainer = NULL;
        BeatLeader::LeaderboardHeaderManagerNS::Instance.Reset();
        loginPrompt = NULL;
        preferencesButton = NULL;
        parentScreen = NULL;
        cellScores.clear();
        avatars = {};
        rowAvatars = {};
        countryFlags = {};
        cellAvatarUrls = {};
        cellHighlights = {};
        cellBackgrounds = {};
        showBeatLeaderButton = NULL;
        ResultsView::reset();
        upPageButton = NULL;
        groupsSelector = NULL;
        playerPpText = NULL;
        ssRankLayoutTransform = NULL;
        ssGlobalRank = NULL;
        ssCountryRank = NULL;
        ssPpText = NULL;
        asRankLayoutTransform = NULL;
        asGlobalRank = NULL;
        asCountryRank = NULL;
        asPpText = NULL;
        contextsBg = NULL;
        votingBg = NULL;
        ssProfileVisible = false;
        asProfileVisible = false;
        currentScoreCount = 0;
        ++externalProfileRequestId;
        ++externalScoreRequestId;
        CaptorClanUI::setShowClanRanking(false);
        CaptorClanUI::Reset();
        ssWasOpened = false;
        if (ssInstalled) {
            showBeatLeader = getModConfig().ShowBeatleader.GetValue();
        }
        ssElements = {};
        ModifiersUI::ResetModifiersUI();
    }    

    void hidePopups() {
        if (scoreDetailsUI) {
            scoreDetailsUI->modal->Hide(false, nullptr);
        }
        if (votingUI) {
            votingUI->modal->Hide(false, nullptr);
        }
        if (linkContainer) {
            linkContainer->modal->Hide(false, nullptr);
        }
        if (settingsContainer) {
            settingsContainer->Hide(false, nullptr);
        }
        if (contextsContainer) {
            contextsContainer->Hide(false, nullptr);
        }
    }
}
