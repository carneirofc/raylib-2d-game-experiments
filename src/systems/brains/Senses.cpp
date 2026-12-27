#include "systems/brains/Brains.hpp"
#include <algorithm>
#include <cmath>
#include <utility>

namespace sc {

bool groundAhead(const World& w, EntityIndex e, float dir, const AIContext& ctx) {
    constexpr float kProbe = 4.0f;
    const Rectangle box  = worldBox(w, e);
    const float     edge = dir > 0.0f ? box.x + box.width : box.x - kProbe;
    const Rectangle probe{edge, box.y + box.height, kProbe, kProbe};
    bool found = false;
    gridQuery(ctx.grid, probe, [&](std::uint32_t solid) {
        found = found || CheckCollisionRecs(probe, ctx.level.solids[solid]);
    });
    return found;
}

bool canAim(Vector2 toPlayer, const AIConfig& cfg) {
    return std::fabs(toPlayer.x) < cfg.fireRange && std::fabs(toPlayer.y) < cfg.aimHeight;
}

void faceToward(World& w, EntityIndex e, float dx) {
    if (dx < 0.0f) w.flags[e] |= FLAG_FLIP_X; else w.flags[e] &= ~FLAG_FLIP_X;
}

float facing(const World& w, EntityIndex e) { return w.flags[e] & FLAG_FLIP_X ? -1.0f : 1.0f; }

Vector2 offsetToPlayer(const World& w, EntityIndex e, EntityIndex player) {
    const Vector2 from = worldCenter(w, e);
    const Vector2 to   = worldCenter(w, player);
    return {to.x - from.x, to.y - from.y};
}

void walkToward(World& w, EntityIndex e, float targetX, float pace, const AIContext& ctx) {
    constexpr float kArrived = 6.0f;
    const float dx = targetX - worldCenter(w, e).x;
    if (std::fabs(dx) < kArrived) return;
    const float dir      = dx > 0.0f ? 1.0f : -1.0f;
    const bool  grounded = w.flags[e] & FLAG_GROUNDED;
    faceToward(w, e, dir);
    if (!grounded || groundAhead(w, e, dir, ctx)) w.intent[e].moveX = dir * pace;
}

static bool clipAxis(float start, float delta, float low, float high, float& enter, float& leave) {
    if (std::fabs(delta) < 1e-6f) return start > low && start < high;
    float a = (low - start) / delta;
    float b = (high - start) / delta;
    if (a > b) std::swap(a, b);
    enter = std::max(enter, a);
    leave = std::min(leave, b);
    return enter < leave;
}

static bool segmentHits(Vector2 from, Vector2 to, const Rectangle& box) {
    float enter = 0.0f;
    float leave = 1.0f;
    return clipAxis(from.x, to.x - from.x, box.x, box.x + box.width, enter, leave) &&
           clipAxis(from.y, to.y - from.y, box.y, box.y + box.height, enter, leave);
}

bool lineOfSight(const AIContext& ctx, Vector2 from, Vector2 to) {
    const Rectangle span{std::min(from.x, to.x), std::min(from.y, to.y),
                         std::fabs(to.x - from.x), std::fabs(to.y - from.y)};
    bool clear = true;
    gridQuery(ctx.grid, span, [&](std::uint32_t solid) {
        clear = clear && !segmentHits(from, to, ctx.level.solids[solid]);
    });
    return clear;
}

} // namespace sc
