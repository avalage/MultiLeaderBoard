#include "include/UI/MapStatus.hpp"

#include "include/UI/DarkGoldTheme.hpp"
#include "include/UI/Components/SmoothHoverController.hpp"
#include "include/UI/ModifiersUI.hpp"
#include "include/Utils/FormatUtils.hpp"
#include "include/Utils/StringUtils.hpp"

#include "TMPro/TextAlignmentOptions.hpp"
#include "UnityEngine/RectTransform.hpp"
#include "UnityEngine/UI/LayoutRebuilder.hpp"

#include <cmath>
#include <utility>
#include <vector>

DEFINE_TYPE(MultiLeaderboard, MapStatusComponent);

namespace BeatLeader {

    void MapStatus::OnInitialize() {
        LocalComponent()->background->set_raycastTarget(true);
        ApplyTheme();
        LocalComponent()->statusText->set_alignment(TMPro::TextAlignmentOptions::Midline);
        LocalComponent()->statusText->set_richText(true);
        LocalComponent()->statusText->set_enableWordWrapping(false);

        SmoothHoverController::Custom(LocalComponent()->background->get_gameObject(), [this](bool hovered, float progress) {
            if (!_hoverCallback) {
                return;
            }

            _hoverCallback(LocalComponent()->background->get_transform()->get_position(), hovered, progress);
        });

        UpdateVisuals();
    }

    StringW MapStatus::GetContent() {
        return StringW(R"(
            <horizontal id="background" pref-height="5" pad-left="3" pad-right="3" horizontal-fit="PreferredSize" child-align="MiddleCenter" bg="round-rect-panel">
                <text id="statusText" font-size="3.4" align="Midline" word-wrapping="false"/>
            </horizontal>
        )");
    }

    void MapStatus::SetActive(bool value) {
        LocalComponent()->SetRootActive(value);

        if (!value && _hoverCallback) {
            _hoverCallback(LocalComponent()->background->get_transform()->get_position(), false, 0.0f);
        }
    }

    void MapStatus::SetValues(
        std::optional<Difficulty> const& difficulty,
        ScoreSaberProvider::LeaderboardInfo const& scoreSaberInfo,
        AccSaberProvider::DifficultyInfo const& accSaberInfo,
        RankedStarsDisplayMode displayMode
    ) {
        if (difficulty.has_value()) {
            _rankedStatus = difficulty->status;
            _difficulty = *difficulty;
            _hasDifficulty = true;
        } else {
            _rankedStatus = -1;
            _difficulty = Difficulty{};
            _hasDifficulty = false;
        }

        _scoreSaberInfo = scoreSaberInfo;
        _accSaberInfo = accSaberInfo;
        _displayMode = displayMode;
        UpdateVisuals();
    }

    void MapStatus::SetValues(int rankedStatus, Difficulty const& difficulty) {
        _rankedStatus = rankedStatus;
        _difficulty = difficulty;
        _hasDifficulty = true;
        _displayMode = GetRankedStarsDisplayMode();
        UpdateVisuals();
    }

    void MapStatus::RefreshVisuals() {
        _displayMode = GetRankedStarsDisplayMode();
        ApplyTheme();
        UpdateVisuals();
    }

    void MapStatus::SetHoverCallback(std::function<void(UnityEngine::Vector3 const&, bool, float)> callback) {
        _hoverCallback = std::move(callback);
    }

    void MapStatus::ApplyTheme() {
        if (!LocalComponent() || !LocalComponent()->background) {
            return;
        }
        if (DarkGoldTheme::Enabled()) {
            DarkGoldTheme::ApplyHeaderPill(LocalComponent()->background);
            if (LocalComponent()->statusText) {
                LocalComponent()->statusText->set_color(DarkGoldTheme::TextPrimary);
            }
        } else {
            auto color = UnityEngine::Color(1.0f, 1.0f, 1.0f, 221.0f / 255.0f);
            LocalComponent()->background->set_color(color);
            LocalComponent()->background->set_color0(color);
            LocalComponent()->background->set_color1(color);
            if (LocalComponent()->statusText) {
                LocalComponent()->statusText->set_color(UnityEngine::Color::get_white());
            }
        }
    }

    void MapStatus::UpdateVisuals() {
        if (!LocalComponent() || !LocalComponent()->statusText) {
            return;
        }

        std::string text;
        switch (_displayMode) {
            case RankedStarsDisplayMode::ScoreSaberOnly:
                text = ScoreSaberOnlyText();
                break;
            case RankedStarsDisplayMode::BeatLeaderOnly:
                text = BeatLeaderOnlyText();
                break;
            case RankedStarsDisplayMode::AccSaberOnly:
                text = AccSaberOnlyText();
                break;
            case RankedStarsDisplayMode::All:
                text = AllText();
                break;
            case RankedStarsDisplayMode::Both:
            default:
                text = BothText();
                break;
        }

        LocalComponent()->statusText->SetText(text, true);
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

    std::string MapStatus::BeatLeaderOnlyText() const {
        return _hasDifficulty ? BeatLeaderText(true) : "<color=" + DarkGoldTheme::BeatLeaderPpHtml + ">Unranked</color>";
    }

    std::string MapStatus::ScoreSaberOnlyText() const {
        return _scoreSaberInfo.isKnown
            ? ScoreSaberText(true)
            : "<color=" + DarkGoldTheme::ScoreSaberPpHtml + ">Unranked</color>";
    }

    std::string MapStatus::AccSaberOnlyText() const {
        return _accSaberInfo.isKnown
            ? AccSaberText(true)
            : "<color=" + DarkGoldTheme::AccSaberApHtml + ">Unranked</color>";
    }

    std::string MapStatus::BothText() const {
        bool beatLeaderRanked = _hasDifficulty && _rankedStatus == 3;
        bool scoreSaberRanked = _scoreSaberInfo.isRanked;
        if (!beatLeaderRanked && !scoreSaberRanked) {
            return BeatLeaderFallbackText();
        }
        if (beatLeaderRanked && scoreSaberRanked) {
            return BeatLeaderText(false) + " <color=" + DarkGoldTheme::TextMutedHtml + ">/</color> " + ScoreSaberText(false);
        }
        return beatLeaderRanked ? BeatLeaderText(true) : ScoreSaberText(true);
    }

    std::string MapStatus::AllText() const {
        std::vector<std::string> parts;
        if (_scoreSaberInfo.isRanked) {
            parts.push_back(ScoreSaberText(false));
        }
        if (_hasDifficulty && _rankedStatus == 3) {
            parts.push_back(BeatLeaderText(false));
        }
        if (_accSaberInfo.isKnown) {
            parts.push_back(AccSaberText(false));
        }
        if (parts.empty()) {
            return BeatLeaderFallbackText();
        }
        std::string sep = " <color=" + DarkGoldTheme::TextMutedHtml + ">/</color> ";
        std::string result = parts[0];
        for (size_t i = 1; i < parts.size(); ++i) {
            result += sep + parts[i];
        }
        return result;
    }

    std::string MapStatus::BeatLeaderFallbackText() const {
        if (!_hasDifficulty) {
            return "";
        }
        return BeatLeaderText(true);
    }

    std::string MapStatus::BeatLeaderText(bool includeStatus) const {
        auto displayedRating = ModifiersUI::ApplyCurrentModifiers(_difficulty.rating);
        auto stars = displayedRating.stars;
        auto modifiersApplied = std::abs(stars - _difficulty.rating.stars) > 1e-4f;

        std::string text = includeStatus ? GetRankedStatusText(_rankedStatus) : "BL";
        if (_difficulty.rating.stars > 0.0f) {
            text += ": " + to_string_wprecision(stars, 2) + "<size=70%>★</size>";
            if (modifiersApplied) {
                text += " <color=" + DarkGoldTheme::SuccessGreenHtml + ">[M]</color>";
            }
        }
        return "<color=" + DarkGoldTheme::BeatLeaderPpHtml + ">" + text + "</color>";
    }

    std::string MapStatus::ScoreSaberText(bool includeStatus) const {
        std::string status = _scoreSaberInfo.isRanked
            ? "Ranked"
            : _scoreSaberInfo.isQualified
                ? "Qualified"
                : _scoreSaberInfo.isLoved
                    ? "Loved"
                    : "Unranked";
        std::string text = includeStatus ? status : "SS";
        if (_scoreSaberInfo.stars > 0.0) {
            text += ": " + to_string_wprecision(static_cast<float>(_scoreSaberInfo.stars), 2) + "<size=70%>★</size>";
        }
        return "<color=" + DarkGoldTheme::ScoreSaberPpHtml + ">" + text + "</color>";
    }

    std::string MapStatus::AccSaberText(bool includeStatus) const {
        (void)includeStatus;
        std::string text = "Acc";
        if (_accSaberInfo.complexity > 0.0f) {
            text += ": " + to_string_wprecision(_accSaberInfo.complexity, 2) + "<size=70%>★</size>";
        }
        return "<color=" + DarkGoldTheme::AccSaberApHtml + ">" + text + "</color>";
    }

    std::string MapStatus::GetRankedStatusText(int rankedStatus) {
        switch (rankedStatus) {
            case 0: return "Unranked";
            case 1: return "Nominated";
            case 2: return "Qualified";
            case 3: return "Ranked";
            case 4: return "Unrankable";
            case 5: return "Outdated";
            case 6: return "Event";
            case 7: return "OST";
            default: return "Unknown";
        }
    }

} // namespace BeatLeader
