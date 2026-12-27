#include "scene/Triggers.hpp"
#include "scene/Combat.hpp"
#include "scene/Scene.hpp"
#include <algorithm>
#include <array>

namespace sc {

namespace {

using TriggerFn = void (*)(Scene& s, EntityIndex trigger, EntityIndex player);

void collectCoin(Scene& s, EntityIndex t, EntityIndex) {
    ++s.run.coins;
    eventEmit(s.events, EVENT_COIN, worldCenter(s.world, t));
    worldQueueDestroy(s.world, t);
}

void collectHeart(Scene& s, EntityIndex t, EntityIndex player) {
    std::int16_t& health = s.world.health[player];
    if (health >= s.combat.playerMaxHealth) return;
    health = static_cast<std::int16_t>(std::min(s.combat.playerMaxHealth, health + s.combat.heartHeal));
    eventEmit(s.events, EVENT_HEART, worldCenter(s.world, t));
    worldQueueDestroy(s.world, t);
}

void touchSpikes(Scene& s, EntityIndex, EntityIndex player) {
    hurtPlayer(s, player, s.combat.spikeDamage);
}

void bounceOnSpring(Scene& s, EntityIndex t, EntityIndex player) {
    if (s.world.vel[player].y < 0.0f) return;
    s.world.vel[player].y = -s.combat.springSpeed;
    s.motion.airJumps     = s.stats.motion.airJumps;
    s.motion.jumpRising   = false;
    juiceKick(s.world.fx[player], s.juice.jumpStretch, /*stretchTall=*/true);
    juiceKick(s.world.fx[t], s.juice.hitPunch, /*stretchTall=*/false);
    eventEmit(s.events, EVENT_SPRING, worldCenter(s.world, t));
}

void reachCheckpoint(Scene& s, EntityIndex t, EntityIndex) {
    const Rectangle box = worldBox(s.world, t);
    const Vector2   feet{box.x + box.width * 0.5f, box.y + box.height};
    if (s.run.respawn.x == feet.x && s.run.respawn.y == feet.y) return;
    s.run.respawn = feet;
    juiceKick(s.world.fx[t], s.juice.jumpStretch, /*stretchTall=*/true);
    eventEmit(s.events, EVENT_CHECKPOINT, worldCenter(s.world, t));
}

void reachGoal(Scene& s, EntityIndex t, EntityIndex) {
    if (s.goalItem != NO_ID && bagCount(s.run.adventure.bag, s.goalItem) == 0) {
        sceneNotify(s, "The gate waits for the " + s.catalog.items[s.goalItem].name);
        return;
    }
    s.run.phase = RUN_WON;
    eventEmit(s.events, EVENT_GOAL, worldCenter(s.world, t));
}

void collectItem(Scene& s, EntityIndex t, EntityIndex) {
    const std::uint8_t item = s.world.payload[t];
    const ItemDef&     def  = s.catalog.items[item];
    if (bagAdd(s.run.adventure.bag, item, 1, def.maxStack) > 0) return;
    sceneNotify(s, "Found " + def.name);
    eventEmit(s.events, def.kind == ITEM_QUEST ? EVENT_SHARD : EVENT_ITEM, worldCenter(s.world, t));
    worldQueueDestroy(s.world, t);
}

void meetNpc(Scene& s, EntityIndex t, EntityIndex) {
    s.nearNpc = s.world.payload[t];
    if (!inputBuffered(s.input, ACTION_INTERACT)) return;
    inputConsume(s.input, ACTION_INTERACT);
    s.talk    = s.catalog.npcs[s.nearNpc].greet;
    s.nearNpc = NO_ID;
}

constexpr std::array<TriggerFn, TRIGGER_COUNT> kEffects{
    collectCoin, collectHeart, touchSpikes, bounceOnSpring, reachCheckpoint, reachGoal,
    collectItem, meetNpc,
};

} // namespace

void triggersUpdate(Scene& s) {
    s.nearNpc = NO_ID;
    const EntityIndex player = worldResolve(s.world, s.playerEntity);
    if (player == INVALID_INDEX) return;
    for (const EntityIndex t : s.world.triggers) {
        if (s.run.phase != RUN_PLAYING) return;
        if (CheckCollisionRecs(worldBox(s.world, t), worldBox(s.world, player)))
            kEffects[s.world.trigger[t]](s, t, player);
    }
}

} // namespace sc
