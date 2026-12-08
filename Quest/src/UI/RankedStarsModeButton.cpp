#include "include/UI/RankedStarsModeButton.hpp"

#include "include/UI/DarkGoldTheme.hpp"
#include "include/UI/Components/SimpleClickHandler.hpp"
#include "include/UI/Components/SmoothHoverController.hpp"
#include "include/Utils/ModConfig.hpp"

#include "TMPro/TextAlignmentOptions.hpp"
#include "UnityEngine/RectTransform.hpp"
#include "UnityEngine/UI/LayoutRebuilder.hpp"

DEFINE_TYPE(MultiLeaderboard, RankedStarsModeButtonComponent);

namespace BeatLeader {

    void RankedStarsModeButton::OnInitialize() {
        LocalComponent()->background->set_raycastTarget(true);
        LocalComponent()->modeText->set_alignment(TMPro::TextAlignmentOptions::Midline);
        LocalComponent()->modeText->set_richText(true);
        LocalComponent()->modeText->set_enableWordWrapping(false);

        auto go = LocalComponent()->background->get_gameObject();
        SimpleClickHandler::Custom(go, [this](bool) {
            if (_onClick) {
                _onClick();
            }
        });
        SmoothHoverController::Scale(go, 1.0f, 1.08f);

        RefreshVisuals();
    }

    StringW RankedStarsModeButton::GetContent() {
        return StringW(R"(
            <horizontal id="background" pref-height="5" pad-left="3" pad-right="3" horizontal-fit="PreferredSize" child-align="MiddleCenter" bg="round-rect-panel">
                <text id="modeText" font-size="3.4" align="Midline" word-wrapping="false"/>
            </horizontal>
        )");
    }

    void RankedStarsModeButton::SetActive(bool value) {
        LocalComponent()->SetRootActive(value);
    }

    void RankedStarsModeButton::SetOnClick(std::function<void()> callback) {
        _onClick = std::move(callback);
    }

    void RankedStarsModeButton::RefreshVisuals() {
        if (!LocalComponent() || !LocalComponent()->modeText) {
            return;
        }
        ApplyTheme();
        LocalComponent()->modeText->SetText(GetModeLabelText(), true);
        if (LocalComponent()->background) {
            auto rt = LocalComponent()->background->get_rectTransform();
            if (rt) {
                UnityEngine::UI::LayoutRebuilder::ForceRebuildLayoutImmediate(rt);
                if (auto parent = rt->get_parent()) {
                    if (auto parentRt = parent.try_cast<UnityEngine::RectTransform>()) {
                        UnityEngine::UI::LayoutRebuilder::ForceRebuildLayoutImmediate(*parentRt);
                    }
                }
            }
        }
    }

    void RankedStarsModeButton::ApplyTheme() {
        if (!LocalComponent() || !LocalComponent()->background) {
            return;
        }
        if (DarkGoldTheme::Enabled()) {
            DarkGoldTheme::ApplyHeaderPill(LocalComponent()->background);
        } else {
            auto color = UnityEngine::Color(1.0f, 1.0f, 1.0f, 221.0f / 255.0f);
            LocalComponent()->background->set_color(color);
            LocalComponent()->background->set_color0(color);
            LocalComponent()->background->set_color1(color);
        }
    }

    std::string RankedStarsModeButton::GetModeLabelText() {
        switch (GetRankedStarsDisplayMode()) {
            case RankedStarsDisplayMode::ScoreSaberOnly:
                return "<color=" + DarkGoldTheme::ScoreSaberPpHtml + ">SS</color>";
            case RankedStarsDisplayMode::BeatLeaderOnly:
                return "<color=" + DarkGoldTheme::BeatLeaderPpHtml + ">BL</color>";
            case RankedStarsDisplayMode::AccSaberOnly:
                return "<color=" + DarkGoldTheme::AccSaberApHtml + ">Acc</color>";
            case RankedStarsDisplayMode::All:
                return "<color=" + DarkGoldTheme::ScoreSaberPpHtml + ">A</color>"
                     + "<color=" + DarkGoldTheme::BeatLeaderPpHtml + ">l</color>"
                     + "<color=" + DarkGoldTheme::AccSaberApHtml + ">l</color>";
            case RankedStarsDisplayMode::Both:
            default:
                return "<color=" + DarkGoldTheme::ScoreSaberPpHtml + ">SS</color>"
                     + "<color=" + DarkGoldTheme::TextMutedHtml + ">+</color>"
                     + "<color=" + DarkGoldTheme::BeatLeaderPpHtml + ">BL</color>";
        }
    }

} // namespace BeatLeader
