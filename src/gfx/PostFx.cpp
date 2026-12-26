#include "gfx/PostFx.hpp"
#include <algorithm>
#include <cmath>
#include <utility>

namespace sc {

namespace {

struct PassDef {
    const char* file;
    bool (*wanted)(const PostFx&, const FrameLook&);
    void (*bind)(const PostFx&, const Shader&, const FrameLook&);
};

void setFloat(const Shader& shader, const char* name, float value) {
    SetShaderValue(shader, GetShaderLocation(shader, name), &value, SHADER_UNIFORM_FLOAT);
}

void setResolution(const Shader& shader) {
    const Vector2 size{static_cast<float>(GetScreenWidth()), static_cast<float>(GetScreenHeight())};
    SetShaderValue(shader, GetShaderLocation(shader, "resolution"), &size, SHADER_UNIFORM_VEC2);
}

bool wantsLighting(const PostFx&, const FrameLook& look) {
    return std::min({look.ambient.x, look.ambient.y, look.ambient.z}) < 1.0f;
}

void bindLighting(const PostFx&, const Shader& shader, const FrameLook& look) {
    std::array<Vector3, kMaxLights> shapes{};
    std::array<Vector3, kMaxLights> colors{};
    const int count = static_cast<int>(std::min(look.lights.size(), kMaxLights));
    for (int i = 0; i < count; ++i) {
        shapes[i] = look.lights[i].shape;
        colors[i] = look.lights[i].color;
    }
    setResolution(shader);
    SetShaderValue(shader, GetShaderLocation(shader, "ambient"), &look.ambient, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader, GetShaderLocation(shader, "lightCount"), &count, SHADER_UNIFORM_INT);
    SetShaderValueV(shader, GetShaderLocation(shader, "lightShape"), shapes.data(), SHADER_UNIFORM_VEC3, kMaxLights);
    SetShaderValueV(shader, GetShaderLocation(shader, "lightColor"), colors.data(), SHADER_UNIFORM_VEC3, kMaxLights);
}

bool wantsGrade(const PostFx& fx, const FrameLook& look) { return fx.rewind > 0.01f || look.danger > 0.0f; }

void bindGrade(const PostFx& fx, const Shader& shader, const FrameLook& look) {
    setFloat(shader, "rewind", fx.rewind);
    setFloat(shader, "danger", look.danger);
    setFloat(shader, "seconds", look.seconds);
}

bool wantsCrt(const PostFx& fx, const FrameLook&) { return fx.crt; }

void bindCrt(const PostFx&, const Shader& shader, const FrameLook&) { setResolution(shader); }

constexpr std::array<PassDef, PASS_COUNT> kPasses{{
    {"assets/shaders/lighting.fs", wantsLighting, bindLighting},
    {"assets/shaders/grade.fs", wantsGrade, bindGrade},
    {"assets/shaders/crt.fs", wantsCrt, bindCrt},
}};

bool compiled(const Shader& shader) { return IsShaderValid(shader) && shader.id != 0; }

void unloadTargets(PostFx& fx) {
    for (RenderTexture2D& target : fx.targets) {
        if (target.id != 0) UnloadRenderTexture(target);
        target = {};
    }
}

bool prepareTargets(PostFx& fx) {
    const int width  = GetScreenWidth();
    const int height = GetScreenHeight();
    if (fx.targets[0].texture.width != width || fx.targets[0].texture.height != height) {
        unloadTargets(fx);
        for (RenderTexture2D& target : fx.targets) {
            target = LoadRenderTexture(width, height);
            SetTextureWrap(target.texture, TEXTURE_WRAP_CLAMP);
        }
    }
    return IsRenderTextureValid(fx.targets[0]) && IsRenderTextureValid(fx.targets[1]);
}

void drawFullScreen(const Texture2D& texture) {
    const float width  = static_cast<float>(texture.width);
    const float height = static_cast<float>(texture.height);
    DrawTexturePro(texture, {0.0f, 0.0f, width, -height}, {0.0f, 0.0f, width, height}, {0.0f, 0.0f}, 0.0f, WHITE);
}

} // namespace

void postLoad(PostFx& fx) {
    for (std::size_t i = 0; i < kPasses.size(); ++i) fx.shaders[i] = LoadShader(nullptr, kPasses[i].file);
}

void postUnload(PostFx& fx) {
    unloadTargets(fx);
    for (Shader& shader : fx.shaders) {
        if (compiled(shader)) UnloadShader(shader);
        shader = {};
    }
}

bool postBegin(PostFx& fx) {
    if (!fx.enabled || !prepareTargets(fx)) return false;
    BeginTextureMode(fx.targets[0]);
    ClearBackground(BLACK);
    return true;
}

void postEnd(PostFx& fx, const FrameLook& look) {
    EndTextureMode();
    const float blend = 1.0f - std::exp(-12.0f * GetFrameTime());
    fx.rewind += ((look.rewinding ? 1.0f : 0.0f) - fx.rewind) * blend;

    std::size_t source = 0;
    for (std::size_t i = 0; i < kPasses.size(); ++i) {
        const Shader& shader = fx.shaders[i];
        if (!compiled(shader) || !kPasses[i].wanted(fx, look)) continue;
        kPasses[i].bind(fx, shader, look);
        BeginTextureMode(fx.targets[1 - source]);
        BeginShaderMode(shader);
        drawFullScreen(fx.targets[source].texture);
        EndShaderMode();
        EndTextureMode();
        source = 1 - source;
    }
    drawFullScreen(fx.targets[source].texture);
}

} // namespace sc
