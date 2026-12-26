#include "systems/BehaviorTree.hpp"
#include "systems/brains/Brains.hpp"
#include <algorithm>
#include <cmath>

namespace sc {

namespace {

constexpr float kWindupTime   = 0.55f;
constexpr float kChargeTime   = 0.80f;
constexpr float kRecoverTime  = 1.30f;
constexpr float kChargePause  = 1.60f;
constexpr float kChargePace   = 2.1f;
constexpr float kStalkPace    = 0.32f;

struct Turn {
    World&           w;
    EntityIndex      e;
    const AIContext& ctx;
    AIState&         ai;
    Vector2          toPlayer;
    float            distance;
};

void enter(Turn& t, WardenPhase phase, float seconds) {
    t.ai.state = phase;
    t.ai.timer = seconds;
}

BtStatus when(bool condition) { return condition ? BtStatus::Success : BtStatus::Failure; }

template <WardenPhase Phase>
BtStatus committedTo(Turn& t) { return when(t.ai.state == Phase); }

BtStatus windUp(Turn& t) {
    if (t.ai.timer > 0.0f) return BtStatus::Running;
    enter(t, WARDEN_CHARGE, kChargeTime);
    return BtStatus::Success;
}

BtStatus charge(Turn& t) {
    const float dir     = facing(t.w, t.e);
    const bool  started = t.ai.timer < kChargeTime - 0.1f;
    const bool  stalled = started && std::fabs(t.w.vel[t.e].x) < 1.0f;
    if (t.ai.timer <= 0.0f || stalled || !groundAhead(t.w, t.e, dir, t.ctx)) {
        enter(t, WARDEN_RECOVER, kRecoverTime);
        return BtStatus::Success;
    }
    t.w.intent[t.e].moveX = dir * kChargePace;
    return BtStatus::Running;
}

BtStatus recover(Turn& t) {
    if (t.ai.timer > 0.0f) return BtStatus::Running;
    enter(t, WARDEN_FREE, kChargePause);
    return BtStatus::Success;
}

BtStatus noticesPlayer(Turn& t) { return when(t.distance < t.ctx.cfg.sightRange); }
BtStatus enraged(Turn& t) { return when(2 * t.w.health[t.e] < t.w.maxHealth[t.e]); }
BtStatus playerAbove(Turn& t) { return when(t.toPlayer.y < -t.ctx.cfg.jumpReach && std::fabs(t.toPlayer.x) < 160.0f); }
BtStatus chargeReady(Turn& t) { return when(t.ai.timer <= 0.0f && std::fabs(t.toPlayer.y) < t.ctx.cfg.aimHeight); }
BtStatus onGround(Turn& t) { return when(t.w.flags[t.e] & FLAG_GROUNDED); }

BtStatus beginCharge(Turn& t) {
    faceToward(t.w, t.e, t.toPlayer.x);
    enter(t, WARDEN_WINDUP, kWindupTime);
    eventEmit(t.ctx.events, EVENT_ALERT, worldCenter(t.w, t.e));
    return BtStatus::Success;
}

BtStatus leap(Turn& t) {
    t.w.intent[t.e].jump = true;
    return BtStatus::Success;
}

BtStatus stalk(Turn& t) {
    if (t.w.flags[t.e] & FLAG_GROUNDED) walkToward(t.w, t.e, worldCenter(t.w, t.ctx.player).x, kStalkPace, t.ctx);
    t.w.intent[t.e].fire = canAim(t.toPlayer, t.ctx.cfg);
    return BtStatus::Success;
}

BtStatus rest(Turn&) { return BtStatus::Success; }

constexpr auto kTree = btSelector<Turn>(
    btSequence<Turn>(btLeaf<Turn>(committedTo<WARDEN_WINDUP>), btLeaf<Turn>(windUp)),
    btSequence<Turn>(btLeaf<Turn>(committedTo<WARDEN_CHARGE>), btLeaf<Turn>(charge)),
    btSequence<Turn>(btLeaf<Turn>(committedTo<WARDEN_RECOVER>), btLeaf<Turn>(recover)),
    btSequence<Turn>(
        btLeaf<Turn>(noticesPlayer),
        btSelector<Turn>(
            btSequence<Turn>(btLeaf<Turn>(enraged), btLeaf<Turn>(playerAbove), btLeaf<Turn>(onGround), btLeaf<Turn>(leap)),
            btSequence<Turn>(btLeaf<Turn>(chargeReady), btLeaf<Turn>(onGround), btLeaf<Turn>(beginCharge)),
            btLeaf<Turn>(stalk))),
    btLeaf<Turn>(rest));

} // namespace

void aiWarden(World& w, EntityIndex e, const AIContext& ctx) {
    if (ctx.player == INVALID_INDEX) return;
    const Vector2 d = offsetToPlayer(w, e, ctx.player);
    Turn turn{w, e, ctx, w.ai[e], d, std::sqrt(d.x * d.x + d.y * d.y)};
    turn.ai.timer = std::max(0.0f, turn.ai.timer - ctx.dt);
    btTick(kTree, turn);
}

} // namespace sc
