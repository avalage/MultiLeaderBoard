#pragma once

#include "UI/ReeUIComponentV2.hpp"
#include "HMUI/ImageView.hpp"
#include "TMPro/TextMeshProUGUI.hpp"

#include <functional>
#include <string>

namespace MultiLeaderboard { class RankedStarsModeButtonComponent; }
namespace BeatLeader { using RankedStarsModeButtonComponent = ::MultiLeaderboard::RankedStarsModeButtonComponent; }
DECLARE_CLASS_CUSTOM(MultiLeaderboard, RankedStarsModeButtonComponent, BeatLeader::ReeComponent) {
    DECLARE_INSTANCE_FIELD(HMUI::ImageView*, background);
    DECLARE_INSTANCE_FIELD(TMPro::TextMeshProUGUI*, modeText);
};

namespace BeatLeader {

class RankedStarsModeButton : public ReeUIComponentV2<RankedStarsModeButtonComponent*> {
public:
    void OnInitialize() override;
    StringW GetContent() override;

    void SetActive(bool value);
    void SetOnClick(std::function<void()> callback);
    void RefreshVisuals();

private:
    static std::string GetModeLabelText();
    void ApplyTheme();

    std::function<void()> _onClick;
};

} // namespace BeatLeader
