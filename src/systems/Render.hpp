#pragma once
#include "world/World.hpp"
#include "gfx/AnimationBank.hpp"
#include "gfx/TextureCache.hpp"
#include <raylib.h>
#include <vector>

namespace sc {

struct SpriteCommand {
    Rectangle src;
    Rectangle dst;
    Vector2   origin;
    float     rotation;
    Color     tint;
};

struct RenderQueue {
    std::vector<std::vector<SpriteCommand>> byTexture;
    std::vector<SpriteCommand>              untextured;
};

struct RenderStats {
    int drawn   = 0;
    int batches = 0;
};

// World-space rectangle the camera shows, grown by `margin` on every side.
Rectangle cameraView(const Camera2D& cam, float margin);

// Draws every on-screen entity from its current animation frame, `alpha` of the
// way from its previous tick position to the current one. Commands are bucketed
// by texture so sprites sharing a sheet go to the GPU in one batch.
RenderStats renderEntities(const World& w,
                           const AnimationBank& bank,
                           const TextureCache& textures,
                           Rectangle view,
                           float alpha,
                           RenderQueue& queue);

} // namespace sc
