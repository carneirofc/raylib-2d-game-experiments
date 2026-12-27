#include "systems/AI.hpp"
#include <cmath>

namespace sc {

// --- Behaviours -------------------------------------------------------------
// Each writes self's Intent for this tick (already zeroed by aiUpdate). They may
// also set FLAG_FLIP_X directly to aim; controlUpdate only overrides facing when
// the entity is actually moving (vx != 0), so a stationary aim sticks.

static bool groundAhead(const World& w, EntityIndex e, float dir, const AIContext& ctx) {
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

static bool canAim(float dx, float dy, const AIConfig& cfg) {
    return std::fabs(dx) < cfg.fireRange && std::fabs(dy) < cfg.aimHeight;
}

static void faceToward(World& w, EntityIndex e, float dx) {
    if (dx < 0.0f) w.flags[e] |= FLAG_FLIP_X; else w.flags[e] &= ~FLAG_FLIP_X;
}

static Vector2 offsetToPlayer(const World& w, EntityIndex e, EntityIndex player) {
    const Vector2 from = worldCenter(w, e);
    const Vector2 to   = worldCenter(w, player);
    return {to.x - from.x, to.y - from.y};
}

static void aiPatrol(World& w, EntityIndex e, const AIContext& ctx) {
    const float facing = (w.flags[e] & FLAG_FLIP_X) ? -1.0f : 1.0f;
    if (w.flags[e] & FLAG_GROUNDED) {
        const bool stalledByWall = std::fabs(w.vel[e].x) < 1.0f;
        if (stalledByWall || !groundAhead(w, e, facing, ctx)) w.flags[e] ^= FLAG_FLIP_X;
    }
    w.intent[e].moveX = (w.flags[e] & FLAG_FLIP_X) ? -ctx.cfg.patrolPace : ctx.cfg.patrolPace;
}

static void aiChaser(World& w, EntityIndex e, const AIContext& ctx) {
    if (ctx.player == INVALID_INDEX) { aiPatrol(w, e, ctx); return; }
    const Vector2 d = offsetToPlayer(w, e, ctx.player);
    if (std::fabs(d.x) >= ctx.cfg.aggroRange) { aiPatrol(w, e, ctx); return; }

    const float dir      = d.x > 0.0f ? 1.0f : -1.0f;
    const bool  grounded = w.flags[e] & FLAG_GROUNDED;
    faceToward(w, e, d.x);
    if (!grounded || groundAhead(w, e, dir, ctx)) w.intent[e].moveX = dir * ctx.cfg.chasePace;
    w.intent[e].fire = canAim(d.x, d.y, ctx.cfg);
    w.intent[e].jump = grounded && d.y < -ctx.cfg.jumpReach;
}

static void aiSentry(World& w, EntityIndex e, const AIContext& ctx) {
    if (ctx.player == INVALID_INDEX) return;
    const Vector2 d = offsetToPlayer(w, e, ctx.player);
    faceToward(w, e, d.x);
    w.intent[e].fire = canAim(d.x, d.y, ctx.cfg);
}

static void aiFlyer(World& w, EntityIndex e, const AIContext& ctx) {
    if (ctx.player == INVALID_INDEX) return;
    const Vector2 d    = offsetToPlayer(w, e, ctx.player);
    const float   dist = std::sqrt(d.x * d.x + d.y * d.y);
    if (dist < ctx.cfg.aggroRange && dist > 1.0f) {
        w.intent[e].moveX = d.x / dist * ctx.cfg.flyPace;
        w.intent[e].moveY = d.y / dist * ctx.cfg.flyPace;
        w.intent[e].fire  = canAim(d.x, d.y, ctx.cfg);
    }
    faceToward(w, e, d.x);
}

static void aiCoward(World& w, EntityIndex e, const AIContext& ctx) {
    if (ctx.player == INVALID_INDEX) { aiPatrol(w, e, ctx); return; }
    const Vector2 d = offsetToPlayer(w, e, ctx.player);
    if (std::fabs(d.x) < ctx.cfg.aggroRange)
        w.intent[e].moveX = d.x > 0.0f ? -ctx.cfg.fleePace : ctx.cfg.fleePace;
    else
        aiPatrol(w, e, ctx);
}

// Table indexed by AIBehavior. Order MUST match the enum (AI_PATROL..AI_COWARD).
static const AIBehaviorFn kBehaviors[AI_COUNT] = {
    aiPatrol, aiChaser, aiSentry, aiFlyer, aiCoward,
};

// --- Dispatch ---------------------------------------------------------------

void aiUpdate(World& w, const AIContext& ctx) {
    for (const EntityIndex e : w.actors) {
        if (!(w.flags[e] & FLAG_ENEMY)) continue;
        w.intent[e] = Intent{};
        const std::uint8_t b = w.ai[e].behavior;
        if (b < AI_COUNT) kBehaviors[b](w, e, ctx);
    }
}

std::uint8_t aiBehaviorFromName(const std::string& name) {
    if (name == "patrol") return AI_PATROL;
    if (name == "sentry") return AI_SENTRY;
    if (name == "flyer")  return AI_FLYER;
    if (name == "coward") return AI_COWARD;
    return AI_CHASER; // default (also covers "chaser" and unknown)
}

} // namespace sc
