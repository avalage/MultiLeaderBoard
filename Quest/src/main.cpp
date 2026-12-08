#include "main.hpp"

#include "Utils/ReplayManager.hpp"
#include "include/UI/LeaderboardUI.hpp"
#include "include/UI/ModifiersUI.hpp"
#include "include/UI/PreferencesViewController.hpp"
#include "include/UI/ResultsViewController.hpp"
#include "include/UI/QuestUI.hpp"
#include "include/UI/MainMenu/BeatLeaderNewsViewController.hpp"
#include "include/UI/PrestigePanel.hpp"

#include "include/API/PlayerController.hpp"
#include "include/Core/ReplayRecorder.hpp"
#include "include/Core/Events.hpp"

#include "include/Assets/BundleLoader.hpp"
#include "include/Assets/Sprites.hpp"
#include "include/UI/DarkGoldTheme.hpp"

#include "include/Utils/ModConfig.hpp"
#include "include/Utils/PlaylistSynchronizer.hpp"
#include "include/Utils/WebUtils.hpp"
#include "include/Utils/FileManager.hpp"

#include "include/Managers/PrestigeLevelIconsManager.hpp"
#include "include/Managers/MapTypesManager.hpp"

#include "config-utils/shared/config-utils.hpp"
#include "custom-types/shared/register.hpp"
#include "beatsaber-hook/shared/config/rapidjson-utils.hpp"

#include "GlobalNamespace/MenuTransitionsHelper.hpp"
#include "GlobalNamespace/AppInit.hpp"
#include "GlobalNamespace/RichPresenceManager.hpp"
#include "GlobalNamespace/MainFlowCoordinator.hpp"
#include "GlobalNamespace/SettingsFlowCoordinator.hpp"
#include "HMUI/FlowCoordinator.hpp"

#include "BeatSaber/Init/BSAppInit.hpp"
#include "UnityEngine/SceneManagement/SceneManager.hpp"
#include "UnityEngine/SceneManagement/Scene.hpp"

#include "bsml/shared/BSML/MainThreadScheduler.hpp"
#include "bsml/shared/BSML.hpp"
#include "bsml/shared/Helpers/creation.hpp"

#include "UI/BSML_Addons/Components/FixedImageView.hpp"
#include "UnityEngine/UI/Image.hpp"

using namespace GlobalNamespace;
using namespace BSML;

// Called at the early stages of game loading
MOD_EXPORT void setup(CModInfo *info) noexcept {
    *info = modInfo.to_c();

    getModConfig().Init(modInfo);

    Paper::Logger::RegisterFileContextId(BeatLeaderLogger.tag);

    BeatLeaderLogger.info("Completed setup!");
}

static BeatLeader::BeatLeaderNewsViewController* newsViewController;
static GlobalNamespace::MainFlowCoordinator* mainCoordinator;

void resetUI() {
    LeaderboardUI::reset();
    Sprites::ResetCache();
    BeatLeader::DarkGoldTheme::ResetCache();

    newsViewController = nullptr;
    mainCoordinator = nullptr;
}

MAKE_HOOK_MATCH(HandleSettingsFlowCoordinatorDidFinish, &MainFlowCoordinator::HandleSettingsFlowCoordinatorDidFinish, void, MainFlowCoordinator* self, ::GlobalNamespace::SettingsFlowCoordinator* settingsFlowCoordinator, ::GlobalNamespace::SettingsFlowCoordinator_FinishAction finishAction) {
    HandleSettingsFlowCoordinatorDidFinish(self, settingsFlowCoordinator, finishAction);

    if (finishAction != ::GlobalNamespace::SettingsFlowCoordinator_FinishAction::Cancel) {
        resetUI();
    }
}

MAKE_HOOK_MATCH(MenuTransitionsHelperRestartGame, &MenuTransitionsHelper::RestartGame, void, MenuTransitionsHelper* self, ::System::Action_1<::Zenject::DiContainer*>* finishCallback) {
    MenuTransitionsHelperRestartGame(self, finishCallback);

    resetUI();
}

namespace BeatLeader {
    invokable<std::optional<ScoreUpload>, ReplayUploadStatus> UploadStateCallback;
}

void replayPostCallback(ReplayUploadStatus status, std::optional<ScoreUpload> scoreUpload, const string& description, float progress, int code) {
    if (!ReplayRecorder::recording) {
        BSML::MainThreadScheduler::Schedule([status, scoreUpload, description, progress, code] {
            LeaderboardUI::updateStatus(status, description, progress, code > 450 || code < 200);
            if (status == ReplayUploadStatus::finished && scoreUpload != std::nullopt) {
                if (scoreUpload->status == ScoreUploadStatus::Uploaded && scoreUpload->score != std::nullopt) {
                    Player player = scoreUpload->score->player;
                    player.lastRank = PlayerController::currentPlayer->lastRank;
                    player.lastCountryRank = PlayerController::currentPlayer->lastCountryRank;
                    player.lastPP = PlayerController::currentPlayer->lastPP;
                    PlayerController::currentPlayer = player;
                }
                LeaderboardUI::updatePlayerRank();
            }
            BeatLeader::UploadStateCallback.invoke(scoreUpload, status);
        });
    }
}

MAKE_HOOK_MATCH(AppInitStart, &BeatSaber::Init::BSAppInit::InstallBindings, void,
    BeatSaber::Init::BSAppInit *self) {
    self->::UnityEngine::MonoBehaviour::StartCoroutine(custom_types::Helpers::CoroutineHelper::New(BundleLoader::LoadBundle(self->get_gameObject())));
    AppInitStart(self);
    LeaderboardUI::setup();
}

static bool hasInited = false;
static bool shouldClear = false;

// do things with the scene transition stuff
MAKE_HOOK_MATCH(RichPresenceManager_HandleGameScenesManagerTransitionDidFinish, &GlobalNamespace::RichPresenceManager::HandleGameScenesManagerTransitionDidFinish, void, GlobalNamespace::RichPresenceManager* self, GlobalNamespace::GameScenesManager_SceneTransitionType sceneTransitionType, GlobalNamespace::ScenesTransitionSetupDataSO* setupData, Zenject::DiContainer* container) {
    RichPresenceManager_HandleGameScenesManagerTransitionDidFinish(self, sceneTransitionType, setupData, container);

    if (shouldClear) {
        shouldClear = false;
        QuestUI::ClearCache();
        if (hasInited) {
            hasInited = false;
            QuestUI::SetupPersistentObjects();
        }
    }
}

// Here we just check if we should be doing things after all the scene transitions are done:
MAKE_HOOK_MATCH(SceneManager_Internal_ActiveSceneChanged, &UnityEngine::SceneManagement::SceneManager::Internal_ActiveSceneChanged, void, UnityEngine::SceneManagement::Scene prevScene, UnityEngine::SceneManagement::Scene nextScene) {
    SceneManager_Internal_ActiveSceneChanged(prevScene, nextScene);
    bool prevValid = prevScene.IsValid(), nextValid = nextScene.IsValid();

    if (prevValid && nextValid) {
        std::string prevSceneName(prevScene.get_name());
        std::string nextSceneName(nextScene.get_name());

        if (prevSceneName == "QuestInit") hasInited = true;

        // if we just inited, and aren't already going to clear, check the next scene name for the menu
        if (hasInited && !shouldClear && nextSceneName.find("Menu") != std::u16string::npos) {
            shouldClear = true;
        }
    }
}

#include "HMUI/ModalView.hpp"
#include "HMUI/Screen.hpp"
#include "UnityEngine/Transform.hpp"
#include "UnityEngine/Canvas.hpp"
#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/UI/Toggle.hpp"
#include "UnityEngine/Events/UnityAction_1.hpp"
#include "GlobalNamespace/QuestGraphicSettingsViewController.hpp"
#include "GlobalNamespace/OVRPlugin.hpp"
#include "Unity/XR/Oculus/Performance.hpp"
#include "custom-types/shared/delegate.hpp"
#include "TMPro/TMP_SpriteAsset.hpp"
#include "TMPro/TMP_Settings.hpp"
#include "UnityEngine/Material.hpp"
#include "UnityEngine/Shader.hpp"
#include "UnityEngine/Resources.hpp"
#include "UnityEngine/Color.hpp"
#include "include/Assets/BundleLoader.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>

static bool g_stockBeatLeaderChecked = false;
static bool g_stockBeatLeaderPresent = false;

bool IsStockBeatLeaderPresent() {
    if (!g_stockBeatLeaderChecked) {
        g_stockBeatLeaderChecked = true;
        std::error_code ec;
        g_stockBeatLeaderPresent =
            std::filesystem::exists("/sdcard/ModData/com.beatgames.beatsaber/Modloader/mods/libbl.so", ec) ||
            std::filesystem::exists("/sdcard/ModData/com.beatgames.beatsaber/Modloader/early_mods/libbl.so", ec);
        BeatLeaderLogger.info("[Coexist] Stock BeatLeader (libbl.so) detected: {}", g_stockBeatLeaderPresent);
    }
    return g_stockBeatLeaderPresent;
}

static void DisableStockBeatLeaderLeaderboardUI() {
    if (!IsStockBeatLeaderPresent()) return;
    const std::string cfgPath = "/sdcard/ModData/com.beatgames.beatsaber/Configs/bl.json";
    std::error_code ec;
    if (!std::filesystem::exists(cfgPath, ec)) return;
    std::ifstream in(cfgPath);
    if (!in.is_open()) return;
    std::stringstream ss;
    ss << in.rdbuf();
    in.close();
    std::string content = ss.str();
    const std::string targetTrue = "\"Show BeatLeader\":true";
    const std::string targetTrueSpace = "\"Show BeatLeader\": true";
    bool changed = false;
    auto pos = content.find(targetTrue);
    if (pos != std::string::npos) {
        content.replace(pos, targetTrue.size(), "\"Show BeatLeader\":false");
        changed = true;
    } else if ((pos = content.find(targetTrueSpace)) != std::string::npos) {
        content.replace(pos, targetTrueSpace.size(), "\"Show BeatLeader\": false");
        changed = true;
    }
    if (changed) {
        std::ofstream out(cfgPath, std::ios::trunc);
        if (out.is_open()) {
            out << content;
            out.close();
            BeatLeaderLogger.info("[Coexist] Set stock BeatLeader bl.json 'Show BeatLeader' = false (stock handles score upload, MultiLeaderboard handles UI)");
        }
    }
}

static UnityEngine::Shader* GetCleanSpriteShader() {
    if (BundleLoader::bundle && BundleLoader::bundle->TMP_SpriteCurved) {
        auto* s = BundleLoader::bundle->TMP_SpriteCurved;
        if (s && s->get_isSupported()) {
            return s;
        }
    }
    static SafePtrUnity<UnityEngine::Shader> fallbackShader;
    if (!fallbackShader) {
        fallbackShader = UnityEngine::Shader::Find("TextMeshPro/Sprite");
    }
    return fallbackShader.ptr();
}

static void FixUnicodeSpriteAsset(TMPro::TMP_SpriteAsset* sa) {
    if (!sa || !sa->material || !sa->spriteSheet) return;
    auto* mat = sa->material.ptr();
    if (!mat) return;
    auto* targetShader = GetCleanSpriteShader();
    if (!targetShader) return;
    if (mat->get_shader().ptr() == targetShader) return;

    std::string matName = mat->get_name() ? static_cast<std::string>(mat->get_name()) : "";
    std::string oldShaderName = (mat->get_shader() && mat->get_shader()->get_name())
        ? static_cast<std::string>(mat->get_shader()->get_name()) : "";

    if (matName.find("UINoGlow") != std::string::npos ||
        oldShaderName.find("UINoGlow") != std::string::npos ||
        oldShaderName.find("NoGlow") != std::string::npos) {
        mat->set_shader(targetShader);
        mat->set_mainTexture(sa->spriteSheet);
        mat->set_color(UnityEngine::Color::get_white());
        mat->set_renderQueue(targetShader->get_renderQueue());
        BeatLeaderLogger.info("[UnicodeFix] Patched TMP_SpriteAsset '{}' mat '{}' shader '{}' -> '{}'",
            sa->get_name() ? static_cast<std::string>(sa->get_name()) : "",
            matName,
            oldShaderName,
            targetShader->get_name() ? static_cast<std::string>(targetShader->get_name()) : "");
    }
}

static void FixAllUnicodeSpriteAssets() {
    if (auto defaultAsset = TMPro::TMP_Settings::get_defaultSpriteAsset()) {
        FixUnicodeSpriteAsset(defaultAsset.ptr());
        if (defaultAsset->fallbackSpriteAssets) {
            int count = defaultAsset->fallbackSpriteAssets->get_Count();
            for (int i = 0; i < count; i++) {
                if (auto fb = defaultAsset->fallbackSpriteAssets->get_Item(i)) {
                    FixUnicodeSpriteAsset(fb.ptr());
                }
            }
        }
    }
    if (auto allAssets = UnityEngine::Resources::FindObjectsOfTypeAll<TMPro::TMP_SpriteAsset*>()) {
        for (int i = 0; i < allAssets.size(); i++) {
            FixUnicodeSpriteAsset(allAssets[i]);
        }
    }
}

MAKE_HOOK_MATCH(TMP_SpriteAsset_UpdateLookupTables, &TMPro::TMP_SpriteAsset::UpdateLookupTables, void,
    TMPro::TMP_SpriteAsset* self) {
    TMP_SpriteAsset_UpdateLookupTables(self);
    FixUnicodeSpriteAsset(self);
}

static void ApplyQuestRefreshRate(bool enable120Hz) {
    float targetHz = enable120Hz ? 120.0f : 90.0f;
    bool ok = Unity::XR::Oculus::Performance::TrySetDisplayRefreshRate(targetHz);
    GlobalNamespace::OVRPlugin::set_systemDisplayFrequency(targetHz);
    BeatLeaderLogger.info("[120Hz] Applied target {}Hz (TrySetDisplayRefreshRate={})", targetHz, ok);
}

MAKE_HOOK_MATCH(QuestGraphicSettings_DidActivate, &GlobalNamespace::QuestGraphicSettingsViewController::DidActivate, void,
    GlobalNamespace::QuestGraphicSettingsViewController* self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
    QuestGraphicSettings_DidActivate(self, firstActivation, addedToHierarchy, screenSystemEnabling);

    if (self && self->_120HzMode) {
        if (auto toggleGo = self->_120HzMode->get_gameObject()) {
            toggleGo->SetActive(true);
            if (auto parent = toggleGo->get_transform()->get_parent()) {
                if (auto parentGo = parent->get_gameObject()) {
                    parentGo->SetActive(true);
                }
            }
        }
        self->_120HzMode->set_interactable(true);
        if (firstActivation && self->_120HzMode->onValueChanged) {
            self->_120HzMode->onValueChanged->AddListener(
                custom_types::MakeDelegate<UnityEngine::Events::UnityAction_1<bool>*>(
                    std::function<void(bool)>([](bool newState) {
                        getModConfig().Force120Hz.SetValue(newState);
                        ApplyQuestRefreshRate(newState);
                    })
                )
            );
        }
        bool is120 = getModConfig().Force120Hz.GetValue();
        self->_120HzMode->SetIsOnWithoutNotify(is120);
    }
}

MAKE_HOOK_MATCH(QuestGraphicSettings_Handle120Hz, &GlobalNamespace::QuestGraphicSettingsViewController::Handle120HzToggleValueChanged, void,
    GlobalNamespace::QuestGraphicSettingsViewController* self, bool newState) {
    QuestGraphicSettings_Handle120Hz(self, newState);
    getModConfig().Force120Hz.SetValue(newState);
    ApplyQuestRefreshRate(newState);
}

MAKE_HOOK_MATCH(ModalView_Show, &HMUI::ModalView::Show, void, HMUI::ModalView* self, bool animated, bool moveToCenter, System::Action* finishedCallback)
{
	ModalView_Show(self, animated, moveToCenter, finishedCallback); 

    if (((string)self->get_name()).find("BeatLeader") != string::npos) {
        auto cb = self->_blockerGO->get_gameObject()->GetComponent<UnityEngine::Canvas*>();
        cb->set_overrideSorting(false);

        auto cm = self->get_gameObject()->GetComponent<UnityEngine::Canvas*>();
        cm->set_overrideSorting(false); 
    }
}

static bool changingToMain = false;

MAKE_HOOK_MATCH(MainFlowCoordinator_DidActivate, &GlobalNamespace::MainFlowCoordinator::DidActivate, void, 
    GlobalNamespace::MainFlowCoordinator* self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
    MainFlowCoordinator_DidActivate(self, firstActivation, addedToHierarchy, screenSystemEnabling);

    if (!addedToHierarchy) return;

    if (firstActivation && getModConfig().Force120Hz.GetValue()) {
        ApplyQuestRefreshRate(true);
    }

    FixAllUnicodeSpriteAssets();

    if (!IsStockBeatLeaderPresent()) {
        if (!newsViewController) {
            newsViewController = BSML::Helpers::CreateViewController<BeatLeader::BeatLeaderNewsViewController*>();
        }
        
        if (getModConfig().NoticeboardEnabled.GetValue()) {
            self->_providedRightScreenViewController = newsViewController;
        }
    }
}

MAKE_HOOK_MATCH(MainFlowCoordinator_TopViewControllerWillChange, &GlobalNamespace::MainFlowCoordinator::TopViewControllerWillChange, void,
    GlobalNamespace::MainFlowCoordinator* self, ::HMUI::ViewController* oldViewController, ::HMUI::ViewController* newViewController,
                                                                              ::HMUI::ViewController_AnimationType animationType) {
    MainFlowCoordinator_TopViewControllerWillChange(self, oldViewController, newViewController, animationType);
    
    mainCoordinator = self;
    changingToMain = newViewController == self->_mainMenuViewController.ptr();

    if (!IsStockBeatLeaderPresent()) {
        if ((changingToMain && !getModConfig().NoticeboardEnabled.GetValue()) || (!changingToMain && newsViewController && self->_rightScreenViewController == newsViewController)) {
            self->SetRightScreenViewController(nullptr, animationType);
        } else if (changingToMain && getModConfig().NoticeboardEnabled.GetValue() && newsViewController) {
            self->SetRightScreenViewController(newsViewController, animationType);
        }
    }
    FixAllUnicodeSpriteAssets();
}

MAKE_HOOK_MATCH(Image_get_pixelsPerUnit, &UnityEngine::UI::Image::get_pixelsPerUnit, float, UnityEngine::UI::Image* self) {
    float result = Image_get_pixelsPerUnit(self);
    
    // Check if the instance is a FixedImageView
    auto fixedView = il2cpp_utils::try_cast<BeatLeader::UI::BSML_Addons::FixedImageView>(self);
    if (fixedView != nullopt) {
        result *= self->pixelsPerUnitMultiplier;
    }
    
    return result;
}

// Called later on in the game loading - a good time to install function hooks
MOD_EXPORT "C" void late_load() {
    il2cpp_functions::Init();
    custom_types::Register::AutoRegister();
    WebUtils::refresh_urls();
    FileManager::EnsureReplaysFolderExists();

    BSML::Init();
    BSML::Register::RegisterSettingsMenu<BeatLeader::PreferencesViewController*>("MultiLeaderboard");

    DisableStockBeatLeaderLeaderboardUI();

    BeatLeader::EventManagement::RegisterAllEvents();
    BeatLeader::PrestigeLevelIconsManagerNS::Instance.Init();
    BeatLeader::MapTypesManagerNS::Instance.Init();
    
    LeaderboardUI::retryCallback = []() {
        ReplayManager::RetryPosting(replayPostCallback);
    };

    if (!IsStockBeatLeaderPresent()) {
        ModifiersUI::setup();
        ResultsView::setup();
    }

    PlayerController::playerChanged.emplace_back([](optional<Player> const& updated) {
        // if (synchronizer == nullopt) {
        //     synchronizer.emplace();
        // }
    });
    BSML::MainThreadScheduler::Schedule([] {
        PlayerController::Refresh(0, nullptr, true);
        INSTALL_HOOK(BeatLeaderLogger, ModalView_Show);
    });

    if (!IsStockBeatLeaderPresent()) {
        PlaylistSynchronizer::SyncPlaylist();

        ReplayRecorder::StartRecording(
            []() {
                LeaderboardUI::hidePopups();
            },
            [](Replay const& replay, PlayEndData status, bool skipUpload) {
                ReplayManager::ProcessReplay(replay, status, skipUpload, replayPostCallback); 
            });
    } else {
        BeatLeaderLogger.info("[Coexist] Delegating replay recording, score upload, and ResultsView to stock BeatLeader (libbl.so)");
    }
    
    BeatLeaderLogger.info("Installing main hooks...");
    
    INSTALL_HOOK(BeatLeaderLogger, HandleSettingsFlowCoordinatorDidFinish);
    INSTALL_HOOK(BeatLeaderLogger, MenuTransitionsHelperRestartGame);
    INSTALL_HOOK(BeatLeaderLogger, AppInitStart);
    INSTALL_HOOK(BeatLeaderLogger, SceneManager_Internal_ActiveSceneChanged);
    INSTALL_HOOK(BeatLeaderLogger, RichPresenceManager_HandleGameScenesManagerTransitionDidFinish);
    INSTALL_HOOK(BeatLeaderLogger, MainFlowCoordinator_DidActivate);
    INSTALL_HOOK(BeatLeaderLogger, MainFlowCoordinator_TopViewControllerWillChange);
    INSTALL_HOOK(BeatLeaderLogger, Image_get_pixelsPerUnit);
    INSTALL_HOOK(BeatLeaderLogger, QuestGraphicSettings_DidActivate);
    INSTALL_HOOK(BeatLeaderLogger, QuestGraphicSettings_Handle120Hz);
    INSTALL_HOOK(BeatLeaderLogger, TMP_SpriteAsset_UpdateLookupTables);

    BeatLeaderLogger.info("Installed main hooks!");
}
