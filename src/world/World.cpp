#include "world/World.hpp"

namespace sc {

template <class Fn>
static void forEachComponent(World& w, Fn&& fn) {
    fn(w.flags, std::uint32_t{FLAG_NONE});
    fn(w.pos, Vector2{});
    fn(w.prevPos, Vector2{});
    fn(w.vel, Vector2{});
    fn(w.size, Vector2{16.0f, 16.0f});
    fn(w.role, std::uint8_t{ROLE_CROWD});
    fn(w.trigger, std::uint8_t{TRIGGER_COIN});
    fn(w.payload, std::uint8_t{NO_PAYLOAD});
    fn(w.anim, AnimState{});
    fn(w.fx, SpriteFx{});
    fn(w.intent, Intent{});
    fn(w.ai, AIState{});
    fn(w.tint, std::uint32_t{0xFFFFFFFFu});
    fn(w.health, std::int16_t{0});
    fn(w.maxHealth, std::int16_t{0});
    fn(w.lifetime, -1.0f);
    fn(w.cooldown, 0.0f);
    fn(w.team, std::uint8_t{TEAM_NEUTRAL});
}

static void worldGrow(World& w, std::size_t n) {
    forEachComponent(w, [n](auto& column, const auto& initial) { column.resize(n, initial); });
    w.generation.resize(n, 0);
    w.denseSlot.resize(n, INVALID_INDEX);
}

void worldInit(World& w, std::size_t reserve) {
    forEachComponent(w, [reserve](auto& column, const auto&) { column.reserve(reserve); });
    w.generation.reserve(reserve);
    w.dense.reserve(reserve);
    w.denseSlot.reserve(reserve);
    w.freeList.reserve(reserve);
}

Entity worldCreate(World& w) {
    EntityIndex e;
    if (!w.freeList.empty()) {
        e = w.freeList.back();
        w.freeList.pop_back();
    } else {
        e = static_cast<EntityIndex>(w.flags.size());
        worldGrow(w, w.flags.size() + 1);
    }
    forEachComponent(w, [e](auto& column, const auto& initial) { column[e] = initial; });
    w.flags[e] = FLAG_ACTIVE;

    // Append to the dense list.
    w.denseSlot[e] = static_cast<std::uint32_t>(w.aliveCount);
    if (w.aliveCount < w.dense.size()) w.dense[w.aliveCount] = e;
    else                               w.dense.push_back(e);
    ++w.aliveCount;

    return Entity{e, w.generation[e]};
}

void worldDestroy(World& w, Entity handle) {
    EntityIndex e = worldResolve(w, handle);
    if (e == INVALID_INDEX) return; // stale or already dead — double-free safe

    // Swap-remove from the dense list to keep [0,aliveCount) contiguous.
    std::uint32_t slot = w.denseSlot[e];
    std::uint32_t last = static_cast<std::uint32_t>(w.aliveCount - 1);
    EntityIndex   lastEntity = w.dense[last];
    w.dense[slot]          = lastEntity;
    w.denseSlot[lastEntity] = slot;
    w.denseSlot[e]         = INVALID_INDEX;
    --w.aliveCount;

    w.flags[e] = FLAG_NONE;
    ++w.generation[e]; // invalidate any stored handle to this slot
    w.freeList.push_back(e);
}

void worldClear(World& w) {
    while (w.aliveCount > 0) worldDestroy(w, worldHandle(w, w.dense[w.aliveCount - 1]));
    w.destroyQueue.clear();
    w.actors.clear();
    w.bullets.clear();
    w.triggers.clear();
    w.wounded.clear();
}

void worldBeginTick(World& w) {
    w.prevPos = w.pos;
    w.actors.clear();
    w.bullets.clear();
    w.triggers.clear();
    w.wounded.clear();
    for (std::size_t k = 0; k < w.aliveCount; ++k) {
        const EntityIndex   e = w.dense[k];
        const std::uint32_t f = w.flags[e];
        if (!(f & (FLAG_ACTOR | FLAG_BULLET | FLAG_TRIGGER))) continue;
        if ((f & FLAG_ACTOR) && w.health[e] > 0 && w.health[e] < w.maxHealth[e]) w.wounded.push_back(e);
        if (f & FLAG_ACTOR)       w.actors.push_back(e);
        else if (f & FLAG_BULLET) w.bullets.push_back(e);
        else                      w.triggers.push_back(e);
    }
}

void worldFlushDestroys(World& w) {
    // worldDestroy via a fresh handle: a slot queued twice is dead on the second
    // visit, so worldResolve rejects it — the drain is idempotent per slot.
    for (EntityIndex e : w.destroyQueue)
        if (worldAliveIndex(w, e)) worldDestroy(w, worldHandle(w, e));
    w.destroyQueue.clear();
}

} // namespace sc
