#pragma once

#include "HMUI/ImageView.hpp"
#include "custom-types/shared/macros.hpp"

namespace MultiLeaderboard::UI::BSML_Addons { class FixedImageView; }
namespace BeatLeader::UI::BSML_Addons { using FixedImageView = ::MultiLeaderboard::UI::BSML_Addons::FixedImageView; }
DECLARE_CLASS_CODEGEN(MultiLeaderboard::UI::BSML_Addons, FixedImageView, HMUI::ImageView) {};
