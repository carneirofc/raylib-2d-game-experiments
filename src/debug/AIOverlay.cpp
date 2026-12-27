#include "debug/AIOverlay.hpp"
#include "scene/Scene.hpp"
#include "systems/brains/Brains.hpp"
#include <raylib.h>
#include <algorithm>
#include <array>
#include <cmath>

namespace sc {

namespace {

const char* stateName(const AIState& ai) {
    static constexpr std::array<const char*, GUARD_STATE_COUNT> kGuard{"patrol", "alert", "chase", "search"};
    static constexpr std::array<const char*, 3>                 kMender{"flee", "mend", "wander"};
    static constexpr std::array<const char*, 4>                 kWarden{"free", "windup", "charge", "recover"};
    if (ai.behavior == AI_GUARD && ai.state < kGuard.size()) return kGuard[ai.state];
    if (ai.behavior == AI_MENDER && ai.state < kMender.size()) return kMender[ai.state];
    if (ai.behavior == AI_WARDEN && ai.state < kWarden.size()) return kWarden[ai.state];
    return kBehaviorNames[ai.behavior];
}

void drawFlowField(const FlowField& f, Rectangle view) {
    if (f.goal < 0) return;
    const int c0 = std::max(0, static_cast<int>(view.x / f.cellSize));
    const int r0 = std::max(0, static_cast<int>(view.y / f.cellSize));
    const int c1 = std::min(f.cols - 1, static_cast<int>((view.x + view.width) / f.cellSize));
    const int r1 = std::min(f.rows - 1, static_cast<int>((view.y + view.height) / f.cellSize));
    for (int r = r0; r <= r1; ++r)
        for (int c = c0; c <= c1; ++c) {
            const std::uint16_t distance = f.distance[static_cast<std::size_t>(r) * f.cols + c];
            if (distance == FlowField::kUnreached) continue;
            const Vector2 center{(static_cast<float>(c) + 0.5f) * f.cellSize, (static_cast<float>(r) + 0.5f) * f.cellSize};
            const Vector2 dir   = flowDirection(f, center);
            const Color   color = Fade(ColorFromHSV(200.0f - 3.0f * distance, 0.7f, 1.0f), 0.55f);
            const Vector2 tip{center.x + dir.x * 12.0f, center.y + dir.y * 12.0f};
            DrawLineEx(center, tip, 2.0f, color);
            DrawCircleV(tip, 2.5f, color);
        }
}

void drawSight(const Scene& s, EntityIndex e) {
    const float   half = std::acos(s.ai.sightCosine) * RAD2DEG;
    const float   mid  = facing(s.world, e) > 0.0f ? 0.0f : 180.0f;
    const bool    calm = s.world.ai[e].state == GUARD_PATROL;
    const Vector2 eye  = worldCenter(s.world, e);
    DrawCircleSector(eye, s.ai.sightRange, mid - half, mid + half, 16, Fade(calm ? YELLOW : RED, 0.12f));
    if (!calm) DrawLineV(eye, {s.world.ai[e].seenX, s.world.ai[e].seenY}, RED);
}

} // namespace

void aiOverlayDraw(const Scene& s) {
    BeginMode2D(s.cam);
    drawFlowField(s.flow, cameraView(s.cam, 0.0f));
    for (std::size_t k = 0; k < s.world.aliveCount; ++k) {
        const EntityIndex e = s.world.dense[k];
        if (!(s.world.flags[e] & FLAG_ENEMY)) continue;
        if (s.world.ai[e].behavior == AI_GUARD) drawSight(s, e);
        DrawRectangleLinesEx(worldBox(s.world, e), 1.0f, ORANGE);
        DrawText(TextFormat("%s %.1f", stateName(s.world.ai[e]), s.world.ai[e].timer),
                 static_cast<int>(s.world.pos[e].x), static_cast<int>(s.world.pos[e].y) - 14, 10, WHITE);
    }
    EndMode2D();
}

} // namespace sc
