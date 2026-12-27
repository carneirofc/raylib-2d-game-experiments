#include "systems/brains/Brains.hpp"
#include <cmath>

namespace sc {

void aiSeeker(World& w, EntityIndex e, const AIContext& ctx) {
    if (ctx.player == INVALID_INDEX) return;
    const Vector2 d        = offsetToPlayer(w, e, ctx.player);
    const float   distance = std::sqrt(d.x * d.x + d.y * d.y);
    if (distance > ctx.cfg.seekRange || distance < 1.0f) return;

    flowToward(ctx.flow, worldCenter(w, ctx.player));
    Vector2 dir = flowDirection(ctx.flow, worldCenter(w, e));
    if (distance < 2.0f * ctx.flow.cellSize && lineOfSight(ctx, worldCenter(w, e), worldCenter(w, ctx.player)))
        dir = {d.x / distance, d.y / distance};

    w.intent[e].moveX = dir.x * ctx.cfg.seekPace;
    w.intent[e].moveY = dir.y * ctx.cfg.seekPace;
    faceToward(w, e, d.x);
}

} // namespace sc
