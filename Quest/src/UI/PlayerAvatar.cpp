#include "HMUI/Touchable.hpp"

#include "bsml/shared/BSML.hpp"
#include "bsml/shared/BSML-Lite.hpp"
#include "bsml/shared/BSML/MainThreadScheduler.hpp"

#include "UnityEngine/Application.hpp"
#include "UnityEngine/GUIUtility.hpp"
#include "UnityEngine/HideFlags.hpp"
#include "UnityEngine/Object.hpp"
#include "UnityEngine/Time.hpp"
#include "UnityEngine/SpriteMeshType.hpp"

#include "Utils/ModConfig.hpp"
#include "Utils/WebUtils.hpp"
#include "UI/RoleColorScheme.hpp"
#include "UI/PlayerAvatar.hpp"
#include "API/PlayerController.hpp"
#include "Assets/Sprites.hpp"
#include "Assets/BundleLoader.hpp"

#include "main.hpp"

using namespace BSML;

static int AvatarTexturePropertyId;
static int FadeValuePropertyId;
static int HueShiftPropertyId;
static int SaturationPropertyId;
static int ScalePropertyId;

DEFINE_TYPE(MultiLeaderboard, PlayerAvatar);

void BeatLeader::PlayerAvatar::Init(HMUI::ImageView* imageView) {
    this->imageView = imageView;
    imageView->get_gameObject()->SetActive(false);

    AvatarTexturePropertyId = UnityEngine::Shader::PropertyToID("_AvatarTexture");
    FadeValuePropertyId = UnityEngine::Shader::PropertyToID("_FadeValue");
    HueShiftPropertyId = UnityEngine::Shader::PropertyToID("_HueShift");
    SaturationPropertyId = UnityEngine::Shader::PropertyToID("_Saturation");
    ScalePropertyId = UnityEngine::Shader::PropertyToID("_Scale");
}

static uint64_t HashAvatarUrl(const std::string& s) {
    uint64_t h = 14695981039346656037ULL;
    for (unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ULL;
    }
    return h ? h : 1ULL;
}

static void DestroyFramesArray(ArrayW<UnityEngine::Texture2D*> frames) {
    if (!frames) return;
    for (int i = 0; i < frames.size(); i++) {
        if (frames[i] != nullptr) {
            UnityEngine::Object::Destroy(frames[i]);
        }
    }
}

void BeatLeader::PlayerAvatar::ReleaseOwnedTextures() {
    this->play = false;
    if (this->ownedSprite != nullptr) {
        if (this->imageView && this->imageView->get_sprite().ptr() == this->ownedSprite) {
            this->imageView->set_sprite(BundleLoader::bundle ? BundleLoader::bundle->defaultAvatar : nullptr);
        }
        UnityEngine::Object::Destroy(this->ownedSprite);
        this->ownedSprite = nullptr;
    }
    if (this->ownsFrames && this->animationFrames) {
        DestroyFramesArray(this->animationFrames);
    }
    this->animationFrames = nullptr;
    this->animationTimings = nullptr;
    this->ownsFrames = false;
    this->currentUrlHash = 0;
}

void BeatLeader::PlayerAvatar::OnDestroy() {
    ReleaseOwnedTextures();
    if (this->materialInstance != nullptr) {
        UnityEngine::Object::Destroy(this->materialInstance);
        this->materialInstance = nullptr;
    }
}

void BeatLeader::PlayerAvatar::SetPlayer(
    StringW url, 
    UnityEngine::Material* roleMaterial, 
    float hueShift,
    float saturation) {

    if (!imageView) {
        return;
    }

    if (!roleMaterial) {
        roleMaterial = BundleLoader::bundle->defaultAvatarMaterial;
    }

    imageView->get_gameObject()->SetActive(true);
    
    if (this->materialInstance == NULL || roleMaterial->get_name() != this->materialName) {
      if (this->materialInstance != NULL) {
        UnityEngine::Object::Destroy(this->materialInstance);
      }
      this->materialInstance = UnityEngine::Object::Instantiate(roleMaterial);
      this->materialName = roleMaterial->get_name();
      imageView->set_material(this->materialInstance);
    }
    
    float scale = materialInstance->GetFloat(ScalePropertyId);
    imageView->get_transform()->set_localScale({scale, scale, scale});
    materialInstance->SetFloat(HueShiftPropertyId, hueShift);
    materialInstance->SetFloat(SaturationPropertyId, saturation);

    // Reuse already-decoded textures if this slot is displaying the exact same avatar URL
    std::string urlStr = url ? static_cast<std::string>(url) : "";
    uint64_t urlHash = urlStr.empty() ? 0ULL : HashAvatarUrl(urlStr);
    if (urlHash != 0ULL && urlHash == this->currentUrlHash &&
        this->animationFrames && this->animationFrames.size() > 0 && this->animationFrames[0] != nullptr) {
      materialInstance->SetTexture(AvatarTexturePropertyId, this->animationFrames[this->currentFrame % this->animationFrames.size()]);
      materialInstance->SetFloat(FadeValuePropertyId, 1.0f);
      play = (this->animationFrames.size() > 1);
      return;
    }

    play = false;
    currentFrame = 0;
    frameTime = 0;
    int expectedId = static_cast<int>(this->requestId) + 1;
    this->requestId = expectedId;

    if (url != "defaultAvatar") {
      if (!Sprites::has_Icon(url)) {
        materialInstance->SetFloat(FadeValuePropertyId, 0);
      }

      auto self = this;
      Sprites::get_AnimatedIcon(url, [self, expectedId, urlHash](AllFramesResult result) {
          if (!self || !self->imageView || !self->materialInstance || self->requestId != expectedId) {
              DestroyFramesArray(result.frames);
              return;
          }
          if (!result.frames || result.frames.size() == 0 || result.frames[0] == nullptr) {
              return;
          }
          self->ReleaseOwnedTextures();
          UnityEngine::Sprite* newSprite = UnityEngine::Sprite::Create(
                  result.frames[0], 
                  UnityEngine::Rect(0.0, 0.0, (float)result.frames[0]->get_width(), (float)result.frames[0]->get_height()), 
                  UnityEngine::Vector2(0.5, 0.5), 
                  100.0, 
                  0, 
                  UnityEngine::SpriteMeshType::FullRect, 
                  UnityEngine::Vector4(0.0, 0.0, 0.0, 0.0), 
                  false).ptr();
          self->ownedSprite = newSprite;
          self->ownsFrames = true;
          self->currentUrlHash = urlHash;
          self->imageView->set_sprite(newSprite);
          self->materialInstance->SetTexture(AvatarTexturePropertyId, result.frames[0]);
          self->animationFrames = result.frames;
          self->animationTimings = result.timings;
          self->materialInstance->SetFloat(FadeValuePropertyId, 1.0f);
          self->play = (result.frames.size() > 1);
      });
    } else {
      ReleaseOwnedTextures();
      auto sprite = BundleLoader::bundle->defaultAvatar;
      imageView->set_sprite(sprite);

      Texture2D* texture = sprite->get_texture();
      ArrayW<UnityEngine::Texture2D*> frames = ArrayW<UnityEngine::Texture2D*>(1);
      ArrayW<float> timings = ArrayW<float> (1);

      frames[0] = texture;
      timings[0] = 0;
      animationFrames = frames;
      animationTimings = timings;
      ownsFrames = false;
      currentUrlHash = urlHash;
      materialInstance->SetTexture(AvatarTexturePropertyId, texture);
      materialInstance->SetFloat(FadeValuePropertyId, 1.0f);
      play = false;
    }
}

void BeatLeader::PlayerAvatar::SetHiddenPlayer() {
  SetPlayer("defaultAvatar", BundleLoader::bundle->defaultAvatarMaterial, 0, 0);
}

void BeatLeader::PlayerAvatar::HideImage() {
  this->requestId = static_cast<int>(this->requestId) + 1;
  ReleaseOwnedTextures();
  if (imageView) {
    imageView->get_gameObject()->SetActive(false);
  }
}

// Stolen from Nya: https://github.com/FrozenAlex/Nya-utils :lovege:
void BeatLeader::PlayerAvatar::Update() {
  if (play) {
    int length = animationFrames.size();
    if (length > 0) {
      float deltaTime = UnityEngine::Time::get_deltaTime();

      bool isFrameNeeded = false;

      // Count frame length
      float frameLength = animationTimings[currentFrame] / 100;
      if (frameLength > 0.0f) {
        // Basic delta time based frame switching
        while (frameTime > frameLength) {
          currentFrame = (currentFrame + 1) % length;
          isFrameNeeded = true;
          frameTime = frameTime - frameLength;
          frameLength = animationTimings[currentFrame] / 100;
        }
      } else {
        // Skip the frame with 0 ms
        currentFrame = (currentFrame + 1) % length;
        isFrameNeeded = true;
        frameLength = animationTimings[currentFrame] / 100;
      }

      if (isFrameNeeded) {
        if (animationFrames.size() > currentFrame) {
          auto frame = animationFrames.get(currentFrame);

          if (frame != nullptr) {
            materialInstance->SetTexture(AvatarTexturePropertyId, frame);
          }
        }
      }
      frameTime += deltaTime;
    }
  }
}