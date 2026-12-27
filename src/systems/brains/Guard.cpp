#include "systems/brains/Brains.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace sc {

namespace {

struct Senses {
    bool    seesPlayer  = false;
    bool    hearsAlarm  = false;
    Vector2 toPlayer    = {0.0f, 0.0f};
};

struct StateDef {
    float      dwell;
    void       (*act)(World&, EntityIndex, const AIContext&, const Senses&);
    GuardState (*next)(const AIState&, const Senses&);
};

bool inView(const World& w, EntityIndex e, Vector2 d, const AIConfig& cfg) {
    const float distance = std::sqrt(d.x * d.x + d.y * d.y);
    if (distance > cfg.sightRange) return false;
    const bool wary  = w.ai[e].state != GUARD_PATROL;
    const bool ahead = d.x * facing(w, e) >= distance * cfg.sightCosine;
    return wary || ahead || distance < cfg.hearingRange;
}

Senses sense(const World& w, EntityIndex e, const AIContext& ctx) {
    Senses        s;
    const Vector2 eye = worldCenter(w, e);
    if (ctx.player != INVALID_INDEX) {
        s.toPlayer   = offsetToPlayer(w, e, ctx.player);
        s.seesPlayer = inView(w, e, s.toPlayer, ctx.cfg) &&
                       lineOfSight(ctx, eye, worldCenter(w, ctx.player));
    }
    s.hearsAlarm = ctx.alarm.timeLeft > 0.0f &&
                   std::fabs(ctx.alarm.at.x - eye.x) < ctx.cfg.alarmRange;
    return s;
}

void patrol(World& w, EntityIndex e, const AIContext& ctx, const Senses&) { aiPatrol(w, e, ctx); }

void stare(World& w, EntityIndex e, const AIContext&, const Senses& s) { faceToward(w, e, s.toPlayer.x); }

void chase(World& w, EntityIndex e, const AIContext& ctx, const Senses& s) {
    ctx.alarm = {{w.ai[e].seenX, w.ai[e].seenY}, ctx.cfg.alarmTime};
    walkToward(w, e, w.ai[e].seenX, ctx.cfg.chasePace, ctx);
    w.intent[e].fire = s.seesPlayer && canAim(s.toPlayer, ctx.cfg);
    w.intent[e].jump = (w.flags[e] & FLAG_GROUNDED) && s.toPlayer.y < -ctx.cfg.jumpReach;
}

void search(World& w, EntityIndex e, const AIContext& ctx, const Senses&) {
    walkToward(w, e, w.ai[e].seenX, ctx.cfg.patrolPace, ctx);
    if (w.intent[e].moveX != 0.0f) return;
    const bool lookLeft = std::fmod(w.ai[e].timer, 1.2f) > 0.6f;
    faceToward(w, e, lookLeft ? -1.0f : 1.0f);
}

GuardState fromPatrol(const AIState&, const Senses& s) {
    if (s.seesPlayer) return GUARD_ALERT;
    return s.hearsAlarm ? GUARD_SEARCH : GUARD_PATROL;
}
GuardState fromAlert(const AIState& ai, const Senses&) {
    return ai.timer > 0.0f ? GUARD_ALERT : GUARD_CHASE;
}
GuardState fromChase(const AIState&, const Senses& s) {
    return s.seesPlayer ? GUARD_CHASE : GUARD_SEARCH;
}
GuardState fromSearch(const AIState& ai, const Senses& s) {
    if (s.seesPlayer) return GUARD_CHASE;
    return ai.timer > 0.0f ? GUARD_SEARCH : GUARD_PATROL;
}

constexpr std::array<StateDef, GUARD_STATE_COUNT> kStates{{
    {0.0f, patrol, fromPatrol},
    {0.4f, stare, fromAlert},
    {0.0f, chase, fromChase},
    {3.6f, search, fromSearch},
}};

} // namespace

void aiGuard(World& w, EntityIndex e, const AIContext& ctx) {
    AIState&     ai = w.ai[e];
    const Senses s  = sense(w, e, ctx);
    ai.timer = std::max(0.0f, ai.timer - ctx.dt);
    if (s.seesPlayer || (ai.state == GUARD_PATROL && s.hearsAlarm)) {
        const Vector2 at = s.seesPlayer ? worldCenter(w, ctx.player) : ctx.alarm.at;
        ai.seenX = at.x;
        ai.seenY = at.y;
    }

    const GuardState next = kStates[ai.state].next(ai, s);
    if (next != ai.state) {
        ai.state = next;
        ai.timer = kStates[next].dwell;
        if (next == GUARD_ALERT) eventEmit(ctx.events, EVENT_ALERT, worldCenter(w, e));
    }
    kStates[ai.state].act(w, e, ctx, s);
}

} // namespace sc
