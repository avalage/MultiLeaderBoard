#pragma once

#include <stdlib.h>
#include <string>
#include <vector>

#include "UnityEngine/Vector3.hpp"
#include "UnityEngine/Quaternion.hpp"
#include "UnityEngine/Color.hpp"

#include "include/Utils/StringUtils.hpp"
#include "include/Utils/ModConfig.hpp"
#include "include/UI/DarkGoldTheme.hpp"
#include "shared/Models/Player.hpp"
#include "shared/Models/Clan.hpp"
#include "shared/Models/Score.hpp"
#include "shared/Models/ClanScore.hpp"
#include "include/API/PlayerController.hpp"
#include <algorithm>
#include <iomanip>
#include <regex>
using namespace std;
using namespace UnityEngine;

namespace FormatUtils {

        const int Second = 1;
        const int Minute = 60 * Second;
        const int Hour = 60 * Minute;
        const int Day = 24 * Hour;
        const int Month = 30 * Day;
        const int Year = 365 * Day;

        inline int rdiv(int num, int denom) {
            return (num + denom / 2) / denom;
        }

        inline string GetRelativeTimeString(string_view timeSet) {
            int timeSetSeconds = std::stoi(timeSet.data());
            int nowSeconds = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
            int delta = nowSeconds - timeSetSeconds;
            if (delta < 1 * Minute) return delta == 1 ? "one second ago" : to_string(delta) + " seconds ago";
            if (delta < 2 * Minute) return "a minute ago";
            if (delta < 45 * Minute) return to_string(delta / Minute) + " minutes ago";
            if (delta < 90 * Minute) return "an hour ago";
            if (delta < 24 * Hour) return to_string(rdiv(delta, Hour)) + " hours ago";
            if (delta < 48 * Hour) return "yesterday";
            if (delta < 30 * Day) return to_string(rdiv(delta, Day)) + " days ago";
            if (delta < 12 * Month) {
                int months = rdiv(delta, Month);
                return months <= 1 ? "one month ago" : to_string(months) + " months ago";
            }
            int years = rdiv(delta, Year);
            return years <= 1 ? "one year ago" : to_string(years) + " years ago";
        }

        inline string GetCompactRelativeTimeString(string_view timeSet) {
            if (timeSet.empty()) return "";
            int timeSetSeconds = 0;
            try {
                timeSetSeconds = std::stoi(std::string(timeSet));
            } catch (...) {
                return "";
            }
            int nowSeconds = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
            int delta = std::max(0, nowSeconds - timeSetSeconds);
            if (delta < 1 * Minute) return to_string(delta) + "s";
            if (delta < 1 * Hour) return to_string(std::max(1, delta / Minute)) + "m";
            if (delta < 1 * Day) return to_string(std::max(1, rdiv(delta, Hour))) + "h";
            if (delta < 1 * Month) return to_string(std::max(1, rdiv(delta, Day))) + "d";
            if (delta < 1 * Year) return to_string(std::max(1, rdiv(delta, Month))) + "mo";
            return to_string(std::max(1, rdiv(delta, Year))) + "y";
        }

        inline string FormatMistakes(Score const& score) {
            int totalMistakes = score.missedNotes + score.badCuts + score.bombCuts + score.wallsHit;
            if (score.fullCombo || totalMistakes <= 0) {
                string fcColor = BeatLeader::DarkGoldTheme::Enabled() ? BeatLeader::DarkGoldTheme::SuccessGreenHtml : "#88FF88";
                return "<color=" + fcColor + ">FC</color>";
            }
            string badColor = BeatLeader::DarkGoldTheme::Enabled() ? BeatLeader::DarkGoldTheme::WarningOrangeHtml : "#FF8888";
            return "<color=" + badColor + ">" + to_string(totalMistakes) + "<size=70%>x</size></color>";
        }

        inline string FormatRank(int rank, bool withPrefix) {
            string val = (rank <= 0 ? "?" : to_string(rank));
            string core = (withPrefix ? "<size=70%>#</size>" : "") + val;
            if (BeatLeader::DarkGoldTheme::Enabled()) {
                return "<color=" + BeatLeader::DarkGoldTheme::AccentYellowHtml + ">" + core + "</color>";
            }
            return core;
        }

        inline string FormatProfileRank(int rank, string const& colorHtml) {
            string val = (rank <= 0 ? "?" : to_string(rank));
            return "<color=" + colorHtml + "><size=70%>#</size>" + val + "</color>";
        }

        inline string FormatProfilePp(float pp, string const& colorHtml) {
            string val = (pp < 0.0f ? "?" : to_string_wprecision(pp, 2));
            return "<color=" + colorHtml + ">" + val + "<size=70%>pp</size></color>";
        }

        inline string FormatProfileAp(float ap, string const& colorHtml) {
            string val = (ap < 0.0f ? "?" : to_string_wprecision(ap, 2));
            return "<color=" + colorHtml + ">" + val + "<size=70%>ap</size></color>";
        }

        inline string FormatUserName(string_view userName) {
            return "<noparse>" + string(userName) + "</noparse>";
        }

        const string ModifiersColor = "";

        inline string FormatModifiers(string_view modifiers) {
            if (modifiers.length() == 0) return "";
            string col = BeatLeader::DarkGoldTheme::Enabled() ? BeatLeader::DarkGoldTheme::TextSecondaryHtml : "#999999";
            return "<color=" + col + ">" + string(modifiers) + "</color>";
        }

        static Color lowAccColor = UnityEngine::Color(0.93, 1, 0.62, 1);
        static Color highAccColor = UnityEngine::Color(1, 0.39, 0.28, 1);

        inline string rgb2hex(Color const& color) {
            int r = std::clamp(static_cast<int>(color.r * 255.0f + 0.5f), 0, 255);
            int g = std::clamp(static_cast<int>(color.g * 255.0f + 0.5f), 0, 255);
            int b = std::clamp(static_cast<int>(color.b * 255.0f + 0.5f), 0, 255);
            stringstream ss;
            ss << std::hex << std::uppercase << std::setfill('0') << std::setw(6) << ((r << 16) | (g << 8) | b);
            return ss.str();
        }

        inline string getAccColorString(float acc) {
            if (BeatLeader::DarkGoldTheme::Enabled()) {
                constexpr float goldStartAcc = 0.7f;
                if (acc <= goldStartAcc) {
                    return rgb2hex(BeatLeader::DarkGoldTheme::AccuracyNeutralColor);
                }
                float t = std::clamp((acc - goldStartAcc) / (1.0f - goldStartAcc), 0.0f, 1.0f);
                t = t * t * (3.0f - 2.0f * t);
                Color themedColor = (t < 0.58f)
                    ? Color::Lerp(BeatLeader::DarkGoldTheme::AccuracyNeutralColor, BeatLeader::DarkGoldTheme::AccentGold, t / 0.58f)
                    : Color::Lerp(BeatLeader::DarkGoldTheme::AccentGold, BeatLeader::DarkGoldTheme::AccentYellow, (t - 0.58f) / 0.42f);
                return rgb2hex(themedColor);
            }

            auto lerpValue = pow(acc, 14.0f);
            auto color = Color::Lerp(lowAccColor, highAccColor, lerpValue);
            return rgb2hex(color);
        }

        inline string formatAcc(float accuracy) {
            return "<color=#" + getAccColorString(accuracy) + ">" + to_string_wprecision(accuracy * 100, 2) + "<size=70%>%</size></color>";
        }

        inline string FormatPP(float value) {
            return "<color=" + BeatLeader::DarkGoldTheme::BeatLeaderPpHtml + ">" + to_string_wprecision(value, 2) + "<size=70%>pp</size></color>";
        }

        inline string FormatScoreSaberPP(float value) {
            return "<color=" + BeatLeader::DarkGoldTheme::ScoreSaberPpHtml + ">" + to_string_wprecision(value, 2) + "<size=70%>pp</size></color>";
        }

        inline string FormatAccSaberAP(float value) {
            return "<color=" + BeatLeader::DarkGoldTheme::AccSaberApHtml + ">" + to_string_wprecision(value, 2) + "<size=70%>ap</size></color>";
        }

        inline string FormatPerformancePoints(Score const& score, int* outPartsCount = nullptr, bool compact = true) {
            std::vector<string> parts;
            int prec = compact ? 1 : 2;
            bool showBl = score.displayBeatLeaderPp && score.pp > 0.0f;
            if (showBl) {
                parts.push_back("<color=" + BeatLeader::DarkGoldTheme::BeatLeaderPpHtml + ">" + to_string_wprecision(score.pp, prec) + "<size=70%>pp</size></color>");
            }
            if (score.withScoreSaberPp && score.scoreSaberPp > 0.0f) {
                parts.push_back("<color=" + BeatLeader::DarkGoldTheme::ScoreSaberPpHtml + ">" + to_string_wprecision(score.scoreSaberPp, prec) + "<size=70%>pp</size></color>");
            }
            if (score.withAccSaberAp && score.accSaberAp > 0.0f) {
                parts.push_back("<color=" + BeatLeader::DarkGoldTheme::AccSaberApHtml + ">" + to_string_wprecision(score.accSaberAp, prec) + "<size=70%>ap</size></color>");
            }

            if (outPartsCount) {
                *outPartsCount = static_cast<int>(parts.size());
            }

            if (parts.empty()) {
                return "";
            }

            string sep = "<color=" + BeatLeader::DarkGoldTheme::TextMutedHtml + ">/</color>";
            string result = parts[0];
            for (size_t i = 1; i < parts.size(); ++i) {
                result += sep + parts[i];
            }
            return result;
        }

        inline string FormatFcPerformancePoints(Score const& score) {
            std::vector<string> parts;
            if (score.displayBeatLeaderPp && score.fcPp > 0.0f) {
                parts.push_back("<color=" + BeatLeader::DarkGoldTheme::BeatLeaderPpHtml + ">" + to_string_wprecision(score.fcPp, 2) + "<size=70%>pp</size></color>");
            }
            if (score.withScoreSaberFcPp && score.scoreSaberFcPp > 0.0f) {
                parts.push_back("<color=" + BeatLeader::DarkGoldTheme::ScoreSaberPpHtml + ">" + to_string_wprecision(score.scoreSaberFcPp, 2) + "<size=70%>pp</size></color>");
            }
            if (parts.empty()) {
                return FormatPP(score.fcPp);
            }
            string sep = "<color=" + BeatLeader::DarkGoldTheme::TextMutedHtml + ">/</color>";
            string result = parts[0];
            for (size_t i = 1; i < parts.size(); ++i) {
                result += sep + parts[i];
            }
            return result;
        }

        inline string FormatStars(float value) {
            if (BeatLeader::DarkGoldTheme::Enabled()) {
                return "<color=" + BeatLeader::DarkGoldTheme::AccentGoldHtml + ">" + to_string_wprecision(value, 2) + "<size=70%>★</size></color>";
            }
            return to_string_wprecision(value, 2) + "★";
        }

        inline string FormatClanTag(string_view tag) {
            return "<alpha=#00>.<alpha=#FF><b><noparse>" + string(tag) + "</noparse></b><alpha=#00>.<alpha=#FF>";
        }

        inline string formatInlineClanTag(Clan const& clan) {
            string hex = clan.color;
            if (!hex.empty() && hex.front() == '#') {
                hex = hex.substr(1);
            }
            if (hex.size() >= 6) {
                hex = hex.substr(0, 6);
            } else {
                hex = "444444";
            }

            int r = 68, g = 68, b = 68;
            try {
                r = std::stoi(hex.substr(0, 2), nullptr, 16);
                g = std::stoi(hex.substr(2, 2), nullptr, 16);
                b = std::stoi(hex.substr(4, 2), nullptr, 16);
            } catch (...) {
                r = 68; g = 68; b = 68;
            }

            // TMP <mark> renders over the glyph pass, so black text disappears under opaque bright marks.
            // Keep text crisp white and cap mark luminance + use 40% alpha so every clan color stays vivid and legible.
            float luminance = (r * 0.299f + g * 0.687f + b * 0.114f) / 255.0f;
            if (luminance > 0.45f) {
                float scale = 0.45f / luminance;
                r = std::clamp(static_cast<int>(r * scale), 0, 255);
                g = std::clamp(static_cast<int>(g * scale), 0, 255);
                b = std::clamp(static_cast<int>(b * scale), 0, 255);
            } else if (luminance < 0.08f) {
                r = std::max(r, 48);
                g = std::max(g, 48);
                b = std::max(b, 48);
            }

            char markBuf[16];
            snprintf(markBuf, sizeof(markBuf), "#%02X%02X%02X66", r, g, b);
            return " <mark=" + string(markBuf) + "><color=#FFFFFF><alpha=#00>.<alpha=#FF><b><noparse>" + clan.tag + "</noparse></b><alpha=#00>.<alpha=#FF></color></mark>";
        }

        inline string FormatNameWithClans(Player const& player, int limit, bool withClans) {
            string clansLabel = withClans ? "<size=90%>" : "";
            int clanCount = player.clans.size();
            if (withClans) {                
                if (clanCount == 2) {
                    clansLabel = "<size=80%>";
                } 
                else if (clanCount == 3) {
                    clansLabel = "<size=70%>";
                }

                for (size_t i = 0; i < clanCount; i++) {
                    Clan clan = player.clans[i];
                    clansLabel += formatInlineClanTag(clan);
                }
                clansLabel += "</size>";
            }

            string name = "";
            if (!player.name.empty() && player.name != "<blank>") {
                name = player.name;
            } else {
                name = "[REDACTED]";
            }

            int safeLimit = std::max(4, limit - clanCount * 3);
            return "<noparse>" + truncate(name, static_cast<size_t>(safeLimit)) + "</noparse>" + clansLabel;
        }

        inline string FormatPlayerScore(Score const& score) {
            bool darkGold = BeatLeader::DarkGoldTheme::Enabled();
            bool scoresActive = getModConfig().ScoresActive.GetValue();
            bool clansActive = getModConfig().ClansActive.GetValue();
            bool ppActive = getModConfig().PpActive.GetValue();
            bool modsActive = getModConfig().ModifiersActive.GetValue();
            bool timeActive = getModConfig().TimesetActive.GetValue();
            bool mistakesActive = getModConfig().MistakesActive.GetValue();

            int ppParts = 0;
            string ppText = "";
            if (ppActive) {
                ppText = darkGold
                    ? FormatPerformancePoints(score, &ppParts, true)
                    : FormatPP(score.pp);
                if (!darkGold) {
                    ppParts = score.pp > 0.0f ? 1 : 0;
                }
            }

            // Dynamic right-to-left column layout in order:
            // Name(+Clan) | Acc (%) | PP/AP | Modifiers | Date | Mistakes | [BeatSaber Score]
            float rightEdge = scoresActive ? 77.5f : 89.5f;
            float wMistakes = mistakesActive ? 5.8f : 0.0f;
            float wTime = timeActive ? 6.2f : 0.0f;
            float wMods = modsActive ? 8.8f : 0.0f;
            float wPp = (ppParts > 0) ? ((ppParts >= 3) ? 26.5f : (ppParts == 2 ? 21.5f : 11.5f)) : 0.0f;
            float wAcc = 11.2f;

            float totalRight = wMistakes + wTime + wMods + wPp + wAcc;
            float minAccPos = 25.0f;
            float availRight = rightEdge - minAccPos;
            float colScale = (totalRight > availRight && totalRight > 0.0f)
                ? std::clamp(availRight / totalRight, 0.72f, 1.0f)
                : 1.0f;

            float cursor = rightEdge;

            float posMistakes = -1.0f;
            if (mistakesActive) {
                cursor -= wMistakes * colScale;
                posMistakes = cursor;
            }

            float posTime = -1.0f;
            if (timeActive) {
                cursor -= wTime * colScale;
                posTime = cursor;
            }

            float posMods = -1.0f;
            if (modsActive) {
                cursor -= wMods * colScale;
                posMods = cursor;
            }

            float posPp = -1.0f;
            if (ppParts > 0) {
                cursor -= wPp * colScale;
                posPp = cursor;
            }

            cursor -= wAcc * colScale;
            float posAcc = std::max(minAccPos, cursor);

            float normalWidth = std::clamp((posAcc - 3.5f) * 0.42f, 7.0f, 22.0f);
            float maxWidth = normalWidth / 0.56f;
            string trimmedName = "[REDACTED]";
            float clanWidth = 0.0f;
            float clanSizeScale = 0.88f;
            bool hasClans = false;
            float visualLen = 10.0f;
            if (!PlayerController::IsIncognito(score.player)) {
                string rawName = (!score.player.name.empty() && score.player.name != "<blank>") ? score.player.name : "[REDACTED]";
                if (clansActive && !score.player.clans.empty()) {
                    hasClans = true;
                    int clanCount = static_cast<int>(score.player.clans.size());
                    clanSizeScale = clanCount == 1 ? 0.86f : (clanCount == 2 ? 0.76f : 0.66f);
                    for (auto const& clan : score.player.clans) {
                        clanWidth += (utf8VisualWidth(clan.tag) + 2.2f) * clanSizeScale;
                    }
                }
                float allowedNameWidth = std::max(5.0f, maxWidth - clanWidth);
                trimmedName = truncateByVisualWidth(rawName, allowedNameWidth, true);
                visualLen = utf8VisualWidth(trimmedName) + clanWidth;
            }

            int nameScalePct = 100;
            if (visualLen > normalWidth && visualLen > 0.0f) {
                nameScalePct = std::clamp(
                    static_cast<int>((normalWidth / visualLen) * 100.0f),
                    56,
                    98
                );
            }

            string name = "<size=" + to_string(nameScalePct) + "%><noparse>" + trimmedName + "</noparse></size>";
            if (hasClans) {
                int clanScalePct = std::clamp(static_cast<int>(nameScalePct * clanSizeScale), 46, 88);
                name += "<size=" + to_string(clanScalePct) + "%>";
                for (auto const& clan : score.player.clans) {
                    name += formatInlineClanTag(clan);
                }
                name += "</size>";
            }

            auto posTag = [](float p) {
                return "<pos=" + to_string(static_cast<int>(p + 0.5f)) + "%>";
            };
            auto scaledPct = [colScale](int basePct) {
                return std::clamp(static_cast<int>(basePct * colScale), 54, basePct);
            };

            string row = name;
            row += posTag(posAcc) + "<size=" + to_string(scaledPct(90)) + "%>" + formatAcc(score.accuracy) + "</size>";

            if (posPp >= 0.0f && !ppText.empty()) {
                int ppBase = (ppParts >= 3) ? 68 : (ppParts == 2 ? 76 : 86);
                row += posTag(posPp) + "<size=" + to_string(scaledPct(ppBase)) + "%>" + ppText + "</size>";
            }

            if (posMods >= 0.0f && !score.modifiers.empty()) {
                string modsColor = darkGold ? BeatLeader::DarkGoldTheme::TextSecondaryHtml : "#CCCCCC";
                int modScale = score.modifiers.size() > 8 ? 58 : (score.modifiers.size() > 5 ? 66 : 74);
                row += posTag(posMods) + "<size=" + to_string(scaledPct(modScale)) + "%><color=" + modsColor + ">" + truncate(score.modifiers, 12) + "</color></size>";
            }

            if (posTime >= 0.0f) {
                string timeColor = darkGold ? BeatLeader::DarkGoldTheme::TextMutedHtml : "#AAAAAA";
                string compactTime = GetCompactRelativeTimeString(score.timeset);
                if (!compactTime.empty()) {
                    row += posTag(posTime) + "<size=" + to_string(scaledPct(74)) + "%><color=" + timeColor + ">" + compactTime + "</color></size>";
                }
            }

            if (posMistakes >= 0.0f) {
                row += posTag(posMistakes) + "<size=86%>" + FormatMistakes(score) + "</size>";
            }

            return row;
        }

        inline string FormatClanScore(ClanScore const& score) {
            string name = "";
            
            name = "<noparse>" + truncate(score.clan.name, 24) + "</noparse>" + formatInlineClanTag(score.clan);

            string time = getModConfig().TimesetActive.GetValue() ? " <size=60%>" + GetRelativeTimeString(score.timeset) + "</size>" : "";

            return name + "<pos=40%>" + FormatPP(score.pp) + "   " + formatAcc(score.accuracy) + " " + time;
        }

        inline string GetFullPlatformName(string serverPlatform) {
            
            if (serverPlatform == "oculus") {
                return "Oculus Standalone";
            } else if (serverPlatform == "oculuspc") {
                return "Oculus PC";
            } else {
                return "Steam";
            }
        }

        inline float ParseFloat(string_view value) {
            return std::stof(value.data());
        }

        inline int ParseInt(string_view value) {
            return std::stoi(value.data());
        }

        inline bool ParseBool(string_view value) {
            return std::string(value) == "true";
        }

        template<typename T>
        inline T ParseEnum(string_view value) {
            return static_cast<T>(std::stoi(value.data()));
        }

        inline ::UnityEngine::Color ParseColor(string_view value) {
            return UnityEngine::Color(ParseFloat(value.substr(0, 2)), ParseFloat(value.substr(2, 4)), ParseFloat(value.substr(4, 6)), ParseFloat(value.substr(6, 8)));
        }
    }