#include "include/UI/ScoreDetails/ScoreDetailsUI.hpp"
#include "include/UI/DarkGoldTheme.hpp"
#include "include/Utils/FormatUtils.hpp"
#include "include/Assets/Sprites.hpp"
#include "include/UI/ScoreDetails/GeneralScoreDetails.hpp"
#include "include/UI/Components/SmoothHoverController.hpp"
#include "include/UI/QuestUI.hpp"

#include "UnityEngine/Resources.hpp"
#include "HMUI/ImageView.hpp"
#include "UnityEngine/Component.hpp"

#include "bsml/shared/BSML/Components/Backgroundable.hpp"

#include "main.hpp"

#include <sstream>

using namespace QuestUI;
using namespace UnityEngine;
using namespace UnityEngine::UI;
using namespace GlobalNamespace;

void BeatLeader::HoverableText::Refresh() const {
    if (!text) return;
    text->SetText((hoverEnabled && hovered) ? hoverText : normalText, true);
}

BeatLeader::GeneralScoreDetails::GeneralScoreDetails(HMUI::ModalView *modal) noexcept {

    datePlayed = CreateText(modal->get_transform(), "", UnityEngine::Vector2(0.0, 11.0));

    modifiedScore = CreateText(modal->get_transform(), "", UnityEngine::Vector2(3.5f, 2.0f));
    accuracy = CreateText(modal->get_transform(), "", UnityEngine::Vector2(22.0f, 2.0f));
    scorePp = CreateText(modal->get_transform(), "", UnityEngine::Vector2(38.0f, 2.0f));
    scorePp->set_enableWordWrapping(false);

    scoreDetails = CreateText(modal->get_transform(), "", UnityEngine::Vector2(3.5f, -12.0f));

    accuracyHover = std::make_shared<HoverableText>();
    accuracyHover->text = accuracy;
    ppHover = std::make_shared<HoverableText>();
    ppHover->text = scorePp;

    auto onHover = [](std::shared_ptr<HoverableText> const& state, bool hovered) {
        if (state->hovered == hovered) return;
        state->hovered = hovered;
        state->Refresh();
    };
    SmoothHoverController::Custom(accuracy->get_gameObject(), [state = accuracyHover, onHover](bool hovered, float progress) {
        onHover(state, hovered);
    });
    SmoothHoverController::Custom(scorePp->get_gameObject(), [state = ppHover, onHover](bool hovered, float progress) {
        onHover(state, hovered);
    });
}

string GetStringWithLabel(const string& value, const string& label) {
    string result = "<color=#888888><size=70%>" + label + "\n</size></color>" + value;
    return result;
}

class MyNumPunct : public std::numpunct<char>
{
protected:
    [[nodiscard]] virtual char do_thousands_sep() const { return ' '; }
    [[nodiscard]] virtual std::string do_grouping() const { return "\03"; }
};

string FormatInt(int score) {
    std::stringstream strm;
    strm.imbue( std::locale( std::locale::classic(), new MyNumPunct ) );
    strm << score;
    return strm.str();
}

string FormatScore(Score const& score) {
    string result = FormatInt(score.modifiedScore);

    if (score.scoreImprovement.score != 0) {
        result += (score.scoreImprovement.score > 0) ? ("\n<color=#20BB20><size=55%>+" + (FormatInt(score.scoreImprovement.score)) + "</size></color>") : "\n<color=#BB2020><size=55%>" + FormatInt(score.scoreImprovement.score) + "</size></color>";
    }
    return result;
}

string GetTimeSetString(Score const& score) {
    stringstream result;
    result << "<color=#FFFFFF>" << FormatUtils::GetRelativeTimeString(score.timeset);
    result << "<color=#888888><size=70%>   on   </size>";
    result << "<color=#FFFFFF>" << score.headsetName;
    return result.str();
}

string GetDetailsString(const Score& score) {
    stringstream result;

    result << "<color=#888888>Pauses: <color=#FFFFFF>" << to_string(score.pauses) << "    ";
    if (score.modifiers.length() == 0) {
        result << "<color=#888888>No Modifiers\n";
    } else {
        result << "<color=#888888>Modifiers: <color=#FFFFFF>" << score.modifiers << "\n";
    }

    result << "<size=70%>";
    if (score.fullCombo) result << "<color=#20BB20>Full Combo</color>    ";
    if (score.missedNotes > 0) result << "<color=#888888>Misses: <color=#BB2020>" << to_string(score.missedNotes) + "</color>    ";
    if (score.badCuts > 0) result << "<color=#888888>Bad cuts: <color=#BB2020>" << to_string(score.badCuts) + "</color>    ";
    if (score.bombCuts > 0) result << "<color=#888888>Bomb cuts: <color=#BB2020>" << to_string(score.bombCuts) + "</color>    ";
    if (score.wallsHit > 0) result << "<color=#888888>Walls hit: <color=#BB2020>" << to_string(score.wallsHit) + "</color>    ";
    result << "</size>";

    return result.str();
}

inline string FormatAcc(const Score& score) {
    string result = FormatUtils::formatAcc(score.accuracy);

    if (score.scoreImprovement.accuracy != 0) {
       result += (score.scoreImprovement.accuracy > 0) ? ("\n<color=#20BB20><size=55%>+" + (to_string_wprecision(score.scoreImprovement.accuracy * 100, 2)) + "%</size></color>") : "\n<color=#BB2020><size=55%>" + to_string_wprecision(score.scoreImprovement.accuracy * 100, 2) + "%</size></color>";
    }

    return result;
}

inline string FormatPP(const Score& score, int* outPartsCount = nullptr) {
    string result;
    int count = 1;
    if (BeatLeader::DarkGoldTheme::Enabled()) {
        int parts = 0;
        // Count parts first to choose compact precision when 3 sources are shown
        FormatUtils::FormatPerformancePoints(score, &parts, false);
        bool compact = (parts >= 3);
        result = FormatUtils::FormatPerformancePoints(score, &count, compact);
        if (count == 0) {
            result = FormatUtils::FormatPP(score.pp);
            count = 1;
        }
    } else {
        result = FormatUtils::FormatPP(score.pp);
    }
    if (outPartsCount) {
        *outPartsCount = count;
    }
    if (score.scoreImprovement.pp != 0) {
       result += "\n<color=#28E875><size=55%>+" + to_string_wprecision(score.scoreImprovement.pp, 2) + "pp</size></color>";
    }
    return result;
}

static const string Good = "#28E875";
static const string HoverHint = " <size=60%><color=" + Good + ">[?]</color></size>";

void BeatLeader::GeneralScoreDetails::setScore(const Score& score) const {
    auto timeSetStr = GetTimeSetString(score);
    datePlayed->SetText(timeSetStr, true);
    datePlayed->set_alignment(TMPro::TextAlignmentOptions::Center);
    size_t dateVisibleLen = utf8Length(FormatUtils::GetRelativeTimeString(score.timeset)) + 6 + utf8Length(score.headsetName);
    datePlayed->set_fontSize(dateVisibleLen <= 28 ? 3.6f : std::clamp(3.6f * (28.0f / static_cast<float>(dateVisibleLen)), 2.5f, 3.6f));

    modifiedScore->SetText(GetStringWithLabel(FormatScore(score), "score"), true);

    bool accHoverEnabled = !score.fullCombo;
    accuracyHover->hoverEnabled = accHoverEnabled;
    accuracyHover->normalText = GetStringWithLabel(FormatAcc(score), accHoverEnabled ? "accuracy" + HoverHint : "accuracy");
    accuracyHover->hoverText = GetStringWithLabel(FormatUtils::formatAcc(score.fcAccuracy), "<color=" + Good + ">FC accuracy</color>");
    accuracy->set_raycastTarget(accHoverEnabled);
    accuracyHover->Refresh();

    bool hasFcPp = (score.displayBeatLeaderPp && score.fcPp != 0) || (score.withScoreSaberFcPp && score.scoreSaberFcPp > 0.0f);
    bool ppHoverEnabled = !score.fullCombo && hasFcPp;
    int ppParts = 1;
    ppHover->hoverEnabled = ppHoverEnabled;
    ppHover->normalText = GetStringWithLabel(FormatPP(score, &ppParts), ppHoverEnabled ? "pp" + HoverHint : "pp");
    scorePp->set_fontSize(ppParts >= 3 ? 2.6f : (ppParts == 2 ? 3.1f : 4.0f));
    ppHover->hoverText = GetStringWithLabel(FormatUtils::FormatFcPerformancePoints(score), "<color=" + Good + ">FC pp</color>");
    scorePp->set_raycastTarget(ppHoverEnabled);
    ppHover->Refresh();

    scoreDetails->SetText(GetDetailsString(score), true);
}

void BeatLeader::GeneralScoreDetails::setSelected(bool selected) const {
    datePlayed->get_gameObject()->SetActive(selected);
    modifiedScore->get_gameObject()->SetActive(selected);
    accuracy->get_gameObject()->SetActive(selected);
    scorePp->get_gameObject()->SetActive(selected);
    scoreDetails->get_gameObject()->SetActive(selected);
}