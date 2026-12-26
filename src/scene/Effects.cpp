#include "scene/Effects.hpp"
#include "scene/Quests.hpp"
#include "scene/Scene.hpp"
#include "scene/Spawn.hpp"
#include <algorithm>
#include <array>

namespace sc {

namespace {

EntityIndex playerOf(const Scene& s) { return worldResolve(s.world, s.playerEntity); }

void give(Scene& s, const Effect& e) {
    const ItemDef& def      = s.catalog.items[e.id];
    const int      leftover = bagAdd(s.run.adventure.bag, e.id, static_cast<int>(e.amount), def.maxStack);
    const EntityIndex player = playerOf(s);
    if (player == INVALID_INDEX) return;
    const Rectangle body = worldBox(s.world, player);
    for (int i = 0; i < leftover; ++i)
        spawnItem(s, {body.x + body.width * 0.5f, body.y + body.height}, e.id);
    sceneNotify(s, "Received " + def.name);
    eventEmit(s.events, def.kind == ITEM_QUEST ? EVENT_SHARD : EVENT_ITEM, worldCenter(s.world, player));
}

void take(Scene& s, const Effect& e) { bagRemove(s.run.adventure.bag, e.id, static_cast<int>(e.amount)); }

void raiseFlag(Scene& s, const Effect& e) { adventureRaise(s.run.adventure, e.id); }

void startQuest(Scene& s, const Effect& e) { questStart(s, e.id); }

void changeCoins(Scene& s, const Effect& e) {
    s.run.coins = std::max(0, s.run.coins + static_cast<int>(e.amount));
}

void heal(Scene& s, const Effect& e) {
    const EntityIndex player = playerOf(s);
    if (player == INVALID_INDEX) return;
    const int health = s.world.health[player] + static_cast<int>(e.amount);
    s.world.health[player] = static_cast<std::int16_t>(std::min(s.combat.playerMaxHealth, health));
}

void refillRewind(Scene& s, const Effect& e) { s.rewindEnergy = std::min(1.0f, s.rewindEnergy + e.amount); }

void shield(Scene& s, const Effect& e) { s.motion.invulnerable = std::max(s.motion.invulnerable, e.amount); }

constexpr std::array<void (*)(Scene&, const Effect&), EFFECT_COUNT> kEffects{
    give, take, raiseFlag, startQuest, changeCoins, heal, refillRewind, shield,
};

} // namespace

void effectApply(Scene& s, const Effect& effect) { kEffects[effect.kind](s, effect); }

void effectsApply(Scene& s, const std::vector<Effect>& effects) {
    for (const Effect& effect : effects) effectApply(s, effect);
}

bool effectUseful(const Scene& s, const Effect& effect) {
    const EntityIndex player = playerOf(s);
    if (effect.kind == EFFECT_HEAL)
        return player != INVALID_INDEX && s.world.health[player] < s.combat.playerMaxHealth;
    if (effect.kind == EFFECT_REWIND) return s.rewindEnergy < 1.0f;
    return true;
}

} // namespace sc
