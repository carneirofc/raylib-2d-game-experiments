#pragma once
#include <raylib.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace sc {

inline constexpr std::size_t kMaxLights = 32;

struct Light {
    Vector3 shape;
    Vector3 color;
};

struct FrameLook {
    Vector3            ambient   = {1.0f, 1.0f, 1.0f};
    std::vector<Light> lights;
    bool               rewinding = false;
    float              danger    = 0.0f;
    float              seconds   = 0.0f;
};

enum PassId : std::uint8_t { PASS_LIGHTING = 0, PASS_GRADE, PASS_CRT, PASS_COUNT };

struct PostFx {
    std::array<Shader, PASS_COUNT> shaders{};
    std::array<RenderTexture2D, 2> targets{};
    bool                           enabled = true;
    bool                           crt     = false;
    float                          rewind  = 0.0f;
};

void postLoad(PostFx& fx);
void postUnload(PostFx& fx);

bool postBegin(PostFx& fx);

void postEnd(PostFx& fx, const FrameLook& look);

} // namespace sc
