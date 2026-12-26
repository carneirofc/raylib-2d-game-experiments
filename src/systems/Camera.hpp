#pragma once
#include <raylib.h>

namespace sc {

struct CameraConfig {
    float viewHeight = 720.0f;
    float stiffness  = 9.0f;
};

// Eases the camera toward `focus` at a frame-rate independent pace and keeps the
// view inside the world. The zoom keeps the same amount of world visible at any
// window size.
void cameraFollow(Camera2D& cam, const CameraConfig& cfg, Vector2 focus, Vector2 worldSize,
                  int screenW, int screenH, float frameSeconds);

} // namespace sc
