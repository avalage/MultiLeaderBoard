#pragma once

#include "HMUI/ImageView.hpp"
#include "UnityEngine/Color.hpp"
#include "UnityEngine/Material.hpp"
#include "UnityEngine/Sprite.hpp"
#include "bsml/shared/BSML/Components/ClickableImage.hpp"

#include <string>

namespace BeatLeader::DarkGoldTheme {

    bool Enabled();

    // Palette colors matching PC BeatLeaderDarkGoldTheme.cs
    inline const UnityEngine::Color BackgroundDark(0.020f, 0.020f, 0.027f, 1.0f);       // #050507
    inline const UnityEngine::Color PanelDark(0.043f, 0.047f, 0.063f, 1.0f);            // #0B0C10
    inline const UnityEngine::Color PanelDark2(0.071f, 0.075f, 0.102f, 1.0f);           // #12131A
    inline const UnityEngine::Color PanelTransparent(0.043f, 0.047f, 0.063f, 0.86f);
    inline const UnityEngine::Color PanelHover(0.098f, 0.102f, 0.133f, 0.94f);
    inline const UnityEngine::Color BorderGold(1.0f, 0.824f, 0.102f, 1.0f);             // #FFD21A
    inline const UnityEngine::Color AccentYellow(1.0f, 0.878f, 0.302f, 1.0f);           // #FFE04D
    inline const UnityEngine::Color AccentGold(1.0f, 0.690f, 0.0f, 1.0f);               // #FFB000
    inline const UnityEngine::Color AccentAmber(1.0f, 0.549f, 0.0f, 1.0f);              // #FF8C00
    inline const UnityEngine::Color TextPrimary(0.961f, 0.961f, 0.961f, 1.0f);          // #F5F5F5
    inline const UnityEngine::Color TextSecondary(0.659f, 0.659f, 0.659f, 1.0f);        // #A8A8A8
    inline const UnityEngine::Color TextMuted(0.435f, 0.435f, 0.435f, 1.0f);            // #6F6F6F
    inline const UnityEngine::Color AccuracyNeutralColor(0.812f, 0.812f, 0.812f, 1.0f); // #CFCFCF
    inline const UnityEngine::Color SuccessGreen(0.157f, 0.910f, 0.459f, 1.0f);         // #28E875
    inline const UnityEngine::Color AccSaberGreen(0.082f, 0.600f, 0.278f, 1.0f);        // #159947
    inline const UnityEngine::Color WarningOrange(1.0f, 0.478f, 0.102f, 1.0f);          // #FF7A1A
    inline const UnityEngine::Color ErrorRed(1.0f, 0.231f, 0.188f, 1.0f);               // #FF3B30
    inline const UnityEngine::Color BeatLeaderPp(0.722f, 0.337f, 1.0f, 1.0f);           // #B856FF

    inline const UnityEngine::Color ButtonDefaultColor(1.0f, 0.824f, 0.102f, 0.85f);
    inline const UnityEngine::Color ButtonHoverColor(1.0f, 0.878f, 0.302f, 1.0f);
    inline const UnityEngine::Color ButtonActiveColor(1.0f, 0.878f, 0.302f, 1.0f);
    inline const UnityEngine::Color ButtonInactiveColor(0.659f, 0.659f, 0.659f, 0.42f);
    inline const UnityEngine::Color HeaderButtonDefaultColor(1.0f, 1.0f, 1.0f, 0.92f);
    inline const UnityEngine::Color HeaderButtonHoverColor(1.0f, 1.0f, 1.0f, 1.0f);
    inline const UnityEngine::Color HeaderPillColor(0.035f, 0.039f, 0.055f, 0.96f);

    inline const UnityEngine::Color ExperienceBarBackgroundColor(0.071f, 0.075f, 0.102f, 0.95f);
    inline const UnityEngine::Color ExperienceBarProgressColor(1.0f, 0.690f, 0.0f, 1.0f);
    inline const UnityEngine::Color ExperienceBarSessionColor(1.0f, 0.878f, 0.302f, 1.0f);
    inline const UnityEngine::Color CurrentPlayerScoreBackgroundColor(0.424f, 0.255f, 0.063f, 0.85f);

    inline const std::string AccentYellowHtml = "#FFE04D";
    inline const std::string AccentGoldHtml = "#FFB000";
    inline const std::string BorderGoldHtml = "#FFD21A";
    inline const std::string TextPrimaryHtml = "#F5F5F5";
    inline const std::string TextSecondaryHtml = "#A8A8A8";
    inline const std::string TextMutedHtml = "#6F6F6F";
    inline const std::string SuccessGreenHtml = "#28E875";
    inline const std::string WarningOrangeHtml = "#FF7A1A";
    inline const std::string ErrorRedHtml = "#FF3B30";
    inline const std::string BeatLeaderPpHtml = "#B856FF";
    inline const std::string ScoreSaberPpHtml = "#FFE04D";
    inline const std::string AccSaberApHtml = "#22C55E";

    UnityEngine::Material* GetUINoGlowMaterial();
    UnityEngine::Sprite* GetDarkGoldLogoSprite();
    UnityEngine::Sprite* GetLeaderboardHeaderSprite();
    UnityEngine::Sprite* GetSelectedScoreRowSprite();
    UnityEngine::Sprite* GetSolidPanelSprite();
    UnityEngine::Sprite* GetRoundedPillSprite();
    UnityEngine::Sprite* GetHomeIconSprite();

    UnityEngine::Color GetOtherScoreBackgroundColor();
    void ApplyPanel(HMUI::ImageView* image, UnityEngine::Color const& color);
    void ApplyHeaderPill(HMUI::ImageView* image);
    void ApplyGlowingButton(BSML::ClickableImage* image, bool active = false);
    void ApplyHeaderIconButton(BSML::ClickableImage* image);
    void ResetCache();

} // namespace BeatLeader::DarkGoldTheme
