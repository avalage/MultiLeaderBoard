#include "include/UI/DarkGoldTheme.hpp"

#include "include/Utils/ModConfig.hpp"
#include "include/assets.hpp"
#include "main.hpp"

#include "UnityEngine/FilterMode.hpp"
#include "UnityEngine/HideFlags.hpp"
#include "UnityEngine/ImageConversion.hpp"
#include "UnityEngine/Rect.hpp"
#include "UnityEngine/Resources.hpp"
#include "UnityEngine/SpriteMeshType.hpp"
#include "UnityEngine/Texture2D.hpp"
#include "UnityEngine/TextureFormat.hpp"
#include "UnityEngine/TextureWrapMode.hpp"
#include "UnityEngine/UI/Image.hpp"
#include "UnityEngine/Vector2.hpp"
#include "UnityEngine/Vector4.hpp"

#include <algorithm>
#include <cmath>

namespace BeatLeader::DarkGoldTheme {

    namespace {
        SafePtrUnity<UnityEngine::Material> cachedUINoGlow;
        SafePtrUnity<UnityEngine::Sprite> cachedLogoSprite;
        SafePtrUnity<UnityEngine::Sprite> cachedHeaderSprite;
        SafePtrUnity<UnityEngine::Sprite> cachedSelectedRowSprite;
        SafePtrUnity<UnityEngine::Sprite> cachedSolidPanelSprite;
        SafePtrUnity<UnityEngine::Sprite> cachedRoundedPillSprite;
        SafePtrUnity<UnityEngine::Sprite> cachedHomeIconSprite;

        UnityEngine::Sprite* CreateSpriteFromPngBytes(uint8_t const* data, size_t length, char const* debugName) {
            if (!data || length == 0) {
                return nullptr;
            }

            ArrayW<uint8_t> bytes(length);
            std::copy(data, data + length, bytes.begin());

            auto* texture = UnityEngine::Texture2D::New_ctor(2, 2, UnityEngine::TextureFormat::RGBA32, false, false);
            if (!UnityEngine::ImageConversion::LoadImage(texture, bytes, false)) {
                BeatLeaderLogger.warn("[DarkGoldTheme] Failed to decode embedded PNG: {}", debugName);
                return nullptr;
            }

            texture->set_wrapMode(UnityEngine::TextureWrapMode::Clamp);
            texture->set_filterMode(UnityEngine::FilterMode::Bilinear);
            texture->set_hideFlags(UnityEngine::HideFlags::DontUnloadUnusedAsset);

            UnityEngine::Sprite* sprite = UnityEngine::Sprite::Create(
                texture,
                UnityEngine::Rect(0.0f, 0.0f, static_cast<float>(texture->get_width()), static_cast<float>(texture->get_height())),
                UnityEngine::Vector2(0.5f, 0.5f),
                100.0f,
                0,
                UnityEngine::SpriteMeshType::FullRect,
                UnityEngine::Vector4(0.0f, 0.0f, 0.0f, 0.0f),
                false
            ).ptr();
            if (sprite) {
                sprite->set_hideFlags(UnityEngine::HideFlags::DontUnloadUnusedAsset);
            }
            return sprite;
        }
    }

    bool Enabled() {
        return getModConfig().DarkGoldThemeEnabled.GetValue();
    }

    UnityEngine::Material* GetUINoGlowMaterial() {
        if (!cachedUINoGlow) {
            auto materials = UnityEngine::Resources::FindObjectsOfTypeAll<UnityEngine::Material*>();
            for (size_t i = 0; i < materials.size(); ++i) {
                auto* mat = materials[i];
                if (mat && mat->get_name() == "UINoGlow") {
                    cachedUINoGlow = mat;
                    break;
                }
            }
        }
        return cachedUINoGlow.ptr();
    }

    UnityEngine::Sprite* GetDarkGoldLogoSprite() {
        if (!cachedLogoSprite) {
            cachedLogoSprite = CreateSpriteFromPngBytes(
                dark_gold_logo_png::getData(),
                dark_gold_logo_png::getLength(),
                "dark_gold_logo.png"
            );
        }
        return cachedLogoSprite.ptr();
    }

    UnityEngine::Sprite* GetLeaderboardHeaderSprite() {
        if (!cachedHeaderSprite) {
            cachedHeaderSprite = CreateSpriteFromPngBytes(
                leaderboard_header_dark_gold_png::getData(),
                leaderboard_header_dark_gold_png::getLength(),
                "leaderboard_header_dark_gold.png"
            );
        }
        return cachedHeaderSprite.ptr();
    }

    UnityEngine::Sprite* GetSelectedScoreRowSprite() {
        if (!cachedSelectedRowSprite) {
            cachedSelectedRowSprite = CreateSpriteFromPngBytes(
                selected_score_row_gold_png::getData(),
                selected_score_row_gold_png::getLength(),
                "selected_score_row_gold.png"
            );
        }
        return cachedSelectedRowSprite.ptr();
    }

    UnityEngine::Sprite* GetSolidPanelSprite() {
        if (!cachedSolidPanelSprite) {
            auto* texture = UnityEngine::Texture2D::New_ctor(1, 1, UnityEngine::TextureFormat::RGBA32, false, false);
            texture->SetPixel(0, 0, UnityEngine::Color(1.0f, 1.0f, 1.0f, 1.0f));
            texture->Apply(false, true);
            texture->set_wrapMode(UnityEngine::TextureWrapMode::Clamp);
            texture->set_filterMode(UnityEngine::FilterMode::Point);
            texture->set_hideFlags(UnityEngine::HideFlags::DontUnloadUnusedAsset);

            UnityEngine::Sprite* sprite = UnityEngine::Sprite::Create(
                texture,
                UnityEngine::Rect(0.0f, 0.0f, 1.0f, 1.0f),
                UnityEngine::Vector2(0.5f, 0.5f),
                100.0f,
                0,
                UnityEngine::SpriteMeshType::FullRect,
                UnityEngine::Vector4(0.0f, 0.0f, 0.0f, 0.0f),
                false
            ).ptr();
            if (sprite) {
                sprite->set_hideFlags(UnityEngine::HideFlags::DontUnloadUnusedAsset);
            }
            cachedSolidPanelSprite = sprite;
        }
        return cachedSolidPanelSprite.ptr();
    }

    UnityEngine::Sprite* GetRoundedPillSprite() {
        if (!cachedRoundedPillSprite) {
            constexpr int size = 64;
            constexpr float radius = 14.0f;
            auto* texture = UnityEngine::Texture2D::New_ctor(size, size, UnityEngine::TextureFormat::RGBA32, false, false);
            for (int y = 0; y < size; ++y) {
                for (int x = 0; x < size; ++x) {
                    float px = static_cast<float>(x) + 0.5f;
                    float py = static_cast<float>(y) + 0.5f;
                    float cx = std::clamp(px, radius, static_cast<float>(size) - radius);
                    float cy = std::clamp(py, radius, static_cast<float>(size) - radius);
                    float dx = px - cx;
                    float dy = py - cy;
                    float dist = std::sqrt(dx * dx + dy * dy);
                    float alpha = std::clamp(radius - dist + 0.5f, 0.0f, 1.0f);
                    texture->SetPixel(x, y, UnityEngine::Color(1.0f, 1.0f, 1.0f, alpha));
                }
            }
            texture->Apply(false, true);
            texture->set_wrapMode(UnityEngine::TextureWrapMode::Clamp);
            texture->set_filterMode(UnityEngine::FilterMode::Bilinear);
            texture->set_hideFlags(UnityEngine::HideFlags::DontUnloadUnusedAsset);

            UnityEngine::Sprite* sprite = UnityEngine::Sprite::Create(
                texture,
                UnityEngine::Rect(0.0f, 0.0f, static_cast<float>(size), static_cast<float>(size)),
                UnityEngine::Vector2(0.5f, 0.5f),
                100.0f,
                0,
                UnityEngine::SpriteMeshType::FullRect,
                UnityEngine::Vector4(16.0f, 16.0f, 16.0f, 16.0f),
                false
            ).ptr();
            if (sprite) {
                sprite->set_hideFlags(UnityEngine::HideFlags::DontUnloadUnusedAsset);
            }
            cachedRoundedPillSprite = sprite;
        }
        return cachedRoundedPillSprite.ptr();
    }

    UnityEngine::Sprite* GetHomeIconSprite() {
        if (!cachedHomeIconSprite) {
            constexpr int size = 64;
            auto* texture = UnityEngine::Texture2D::New_ctor(size, size, UnityEngine::TextureFormat::RGBA32, false, false);
            UnityEngine::Color clear(0.0f, 0.0f, 0.0f, 0.0f);
            UnityEngine::Color white(1.0f, 1.0f, 1.0f, 1.0f);

            for (int y = 0; y < size; ++y) {
                for (int x = 0; x < size; ++x) {
                    texture->SetPixel(x, y, clear);
                }
            }

            // House body (walls)
            for (int y = 8; y <= 31; ++y) {
                for (int x = 16; x <= 48; ++x) {
                    texture->SetPixel(x, y, white);
                }
            }

            // Roof triangle
            for (int y = 30; y <= 55; ++y) {
                int halfWidth = 58 - y;
                int xStart = std::max(4, 32 - halfWidth);
                int xEnd = std::min(size - 5, 32 + halfWidth);
                for (int x = xStart; x <= xEnd; ++x) {
                    texture->SetPixel(x, y, white);
                }
            }

            // Doorway cutout
            for (int y = 8; y <= 24; ++y) {
                for (int x = 27; x <= 37; ++x) {
                    texture->SetPixel(x, y, clear);
                }
            }

            texture->Apply(false, true);
            texture->set_wrapMode(UnityEngine::TextureWrapMode::Clamp);
            texture->set_filterMode(UnityEngine::FilterMode::Bilinear);
            texture->set_hideFlags(UnityEngine::HideFlags::DontUnloadUnusedAsset);

            UnityEngine::Sprite* sprite = UnityEngine::Sprite::Create(
                texture,
                UnityEngine::Rect(0.0f, 0.0f, static_cast<float>(size), static_cast<float>(size)),
                UnityEngine::Vector2(0.5f, 0.5f),
                static_cast<float>(size),
                0,
                UnityEngine::SpriteMeshType::FullRect,
                UnityEngine::Vector4(0.0f, 0.0f, 0.0f, 0.0f),
                false
            ).ptr();
            if (sprite) {
                sprite->set_hideFlags(UnityEngine::HideFlags::DontUnloadUnusedAsset);
            }
            cachedHomeIconSprite = sprite;
        }
        return cachedHomeIconSprite.ptr();
    }

    UnityEngine::Color GetOtherScoreBackgroundColor() {
        float opacity = std::clamp(getModConfig().LeaderboardOtherScoreBackgroundOpacity.GetValue(), 0.0f, 1.0f);
        return UnityEngine::Color(PanelDark.r, PanelDark.g, PanelDark.b, 0.72f * opacity);
    }

    void ApplyPanel(HMUI::ImageView* image, UnityEngine::Color const& color) {
        if (!image) {
            return;
        }
        if (auto* mat = GetUINoGlowMaterial()) {
            image->set_material(mat);
        }
        image->set_gradient(false);
        image->set_color(color);
        image->set_color0(color);
        image->set_color1(color);
    }

    void ApplyHeaderPill(HMUI::ImageView* image) {
        if (!image) {
            return;
        }
        if (auto* mat = GetUINoGlowMaterial()) {
            image->set_material(mat);
        }
        if (auto* pillSprite = GetRoundedPillSprite()) {
            image->set_sprite(pillSprite);
            image->set_type(UnityEngine::UI::Image::Type::Sliced);
            image->set_pixelsPerUnitMultiplier(2.2f);
        }
        image->set_gradient(false);
        image->set_color(HeaderPillColor);
        image->set_color0(HeaderPillColor);
        image->set_color1(HeaderPillColor);
    }

    void ApplyGlowingButton(BSML::ClickableImage* image, bool active) {
        if (!image) {
            return;
        }
        image->set_defaultColor(active ? ButtonActiveColor : ButtonDefaultColor);
        image->set_highlightColor(ButtonHoverColor);
    }

    void ApplyHeaderIconButton(BSML::ClickableImage* image) {
        if (!image) {
            return;
        }
        image->set_defaultColor(HeaderButtonDefaultColor);
        image->set_highlightColor(HeaderButtonHoverColor);
        image->set_color(HeaderButtonDefaultColor);
    }

    void ResetCache() {
        cachedUINoGlow = nullptr;
        cachedLogoSprite = nullptr;
        cachedHeaderSprite = nullptr;
        cachedSelectedRowSprite = nullptr;
        cachedSolidPanelSprite = nullptr;
        cachedRoundedPillSprite = nullptr;
        cachedHomeIconSprite = nullptr;
    }

} // namespace BeatLeader::DarkGoldTheme
