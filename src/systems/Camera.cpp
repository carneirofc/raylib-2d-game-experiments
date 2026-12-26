#include "systems/Camera.hpp"
#include <algorithm>
#include <cmath>

namespace sc {

static float clampAxis(float target, float halfView, float worldSpan) {
    if (worldSpan <= 2.0f * halfView) return worldSpan * 0.5f;
    return std::clamp(target, halfView, worldSpan - halfView);
}

void cameraFollow(Camera2D& cam, const CameraConfig& cfg, Vector2 focus, Vector2 worldSize,
                  int screenW, int screenH, float frameSeconds) {
    cam.offset = {screenW * 0.5f, screenH * 0.5f};
    cam.zoom   = std::max(0.1f, screenH / cfg.viewHeight);

    const float blend = 1.0f - std::exp(-cfg.stiffness * frameSeconds);
    cam.target.x += (focus.x - cam.target.x) * blend;
    cam.target.y += (focus.y - cam.target.y) * blend;
    cam.target.x = clampAxis(cam.target.x, cam.offset.x / cam.zoom, worldSize.x);
    cam.target.y = clampAxis(cam.target.y, cam.offset.y / cam.zoom, worldSize.y);
}

} // namespace sc
