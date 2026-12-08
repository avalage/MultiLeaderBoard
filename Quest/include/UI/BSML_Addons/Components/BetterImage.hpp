#pragma once

#include "UnityEngine/MonoBehaviour.hpp"
#include "UI/BSML_Addons/Components/FixedImageView.hpp"
#include "custom-types/shared/macros.hpp"

namespace MultiLeaderboard::UI::BSML_Addons { class BetterImage; }
namespace BeatLeader::UI::BSML_Addons { using BetterImage = ::MultiLeaderboard::UI::BSML_Addons::BetterImage; }
DECLARE_CLASS_CODEGEN(MultiLeaderboard::UI::BSML_Addons, BetterImage, UnityEngine::MonoBehaviour) {
    DECLARE_INSTANCE_FIELD(BeatLeader::UI::BSML_Addons::FixedImageView*, image);
};
