#include "systems/brains/Brains.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace sc {

// --- Behaviours -------------------------------------------------------------
// Each writes self's Intent for this tick (already zeroed by aiUpdate). They may
// also set FLAG_FLIP_X directly to aim; controlUpdate only overrides facing when
// the entity is actually moving (vx != 0), so a stationary aim sticks.

void aiPatrol(World& w, EntityIndex e, const AIContext& ctx) {
    if (w.flags[e] & FLAG_GROUNDED) {
        const bool stalledByWall = std::fabs(w.vel[e].x) < 1.0f;
        if (stalledByWall || !groundAhead(w, e, facing(w, e), ctx)) w.flags[e] ^= FLAG_FLIP_X;
    }
    w.intent[e].moveX = facing(w, e) * ctx.cfg.patrolPace;
}

static void aiChaser(World& w, EntityIndex e, const AIContext& ctx) {
    if (ctx.player == INVALID_INDEX) { aiPatrol(w, e, ctx); return; }
    const Vector2 d = offsetToPlayer(w, e, ctx.player);
    if (std::fabs(d.x) >= ctx.cfg.aggroRange) { aiPatrol(w, e, ctx); return; }

    const float dir      = d.x > 0.0f ? 1.0f : -1.0f;
    const bool  grounded = w.flags[e] & FLAG_GROUNDED;
    faceToward(w, e, d.x);
    if (!grounded || groundAhead(w, e, dir, ctx)) w.intent[e].moveX = dir * ctx.cfg.chasePace;
    w.intent[e].fire = canAim(d, ctx.cfg);
    w.intent[e].jump = grounded && d.y < -ctx.cfg.jumpReach;
}

static void aiSentry(World& w, EntityIndex e, const AIContext& ctx) {
    if (ctx.player == INVALID_INDEX) return;
    const Vector2 d = offsetToPlayer(w, e, ctx.player);
    faceToward(w, e, d.x);
    w.intent[e].fire = canAim(d, ctx.cfg);
}

static void aiFlyer(World& w, EntityIndex e, const AIContext& ctx) {
    if (ctx.player == INVALID_INDEX) return;
    const Vector2 d    = offsetToPlayer(w, e, ctx.player);
    const float   dist = std::sqrt(d.x * d.x + d.y * d.y);
    if (dist < ctx.cfg.aggroRange && dist > 1.0f) {
        w.intent[e].moveX = d.x / dist * ctx.cfg.flyPace;
        w.intent[e].moveY = d.y / dist * ctx.cfg.flyPace;
        w.intent[e].fire  = canAim(d, ctx.cfg);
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

// Table indexed by AIBehavior. Order MUST match the enum (AI_PATROL..AI_WARDEN).
static constexpr std::array<AIBehaviorFn, AI_COUNT> kBehaviors{
    aiPatrol, aiChaser, aiSentry, aiFlyer, aiCoward, aiGuard, aiSeeker, aiMender, aiWarden,
};

// --- Dispatch ---------------------------------------------------------------

void aiUpdate(World& w, const AIContext& ctx) {
    ctx.alarm.timeLeft = std::max(0.0f, ctx.alarm.timeLeft - ctx.dt);
    for (const EntityIndex e : w.actors) {
        if (!(w.flags[e] & FLAG_ENEMY)) continue;
        w.intent[e] = Intent{};
        const std::uint8_t b = w.ai[e].behavior;
        if (b < AI_COUNT) kBehaviors[b](w, e, ctx);
    }
}

std::uint8_t aiBehaviorFromName(const std::string& name) {
    for (std::size_t i = 0; i < kBehaviorNames.size(); ++i)
        if (name == kBehaviorNames[i]) return static_cast<std::uint8_t>(i);
    return AI_CHASER;
}

char aiMood(const AIState& ai) {
    if (ai.behavior == AI_GUARD && ai.state == GUARD_SEARCH) return '?';
    if (ai.behavior == AI_GUARD && ai.state != GUARD_PATROL) return '!';
    if (ai.behavior == AI_WARDEN && ai.state == WARDEN_WINDUP) return '!';
    return '\0';
}

} // namespace sc
