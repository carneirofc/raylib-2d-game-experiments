#include "scene/Combat.hpp"
#include "scene/Spawn.hpp"
#include "systems/Juice.hpp" // juiceKick, juiceFlash
#include <raylib.h>
#include <algorithm>

namespace sc {

namespace {

bool isPlayer(const World& w, EntityIndex e) { return w.flags[e] & FLAG_PLAYER; }

void damageEnemy(Scene& s, EntityIndex e, int damage) {
    World& w = s.world;
    w.health[e] = static_cast<std::int16_t>(w.health[e] - damage);
    juiceKick(w.fx[e], s.juice.hitPunch, /*stretchTall=*/false);
    juiceFlash(w.fx[e]);
    if (w.health[e] > 0) return;
    ++s.run.kills;
    eventEmit(s.events, EVENT_ENEMY_DIED, worldCenter(w, e));
    worldQueueDestroy(w, e);
    releaseDrop(s, e, {w.pos[e].x + w.size[e].x * 0.5f, w.pos[e].y + w.size[e].y});
}

float sortActorsByX(const World& w, std::vector<EntityIndex>& actors) {
    std::sort(actors.begin(), actors.end(),
              [&](EntityIndex a, EntityIndex b) { return w.pos[a].x < w.pos[b].x; });
    float widest = 0.0f;
    for (const EntityIndex a : actors) widest = std::max(widest, w.size[a].x);
    return widest;
}

bool canHit(const Scene& s, EntityIndex bullet, EntityIndex actor) {
    const World& w = s.world;
    if (w.team[actor] == w.team[bullet] || w.health[actor] <= 0) return false;
    return !(isPlayer(w, actor) && motionUntouchable(s.motion));
}

EntityIndex firstHit(const Scene& s, EntityIndex bullet, float widest) {
    const World&    w      = s.world;
    const Rectangle box    = worldBox(w, bullet);
    const auto      column = std::lower_bound(
        w.actors.begin(), w.actors.end(), box.x - widest,
        [&](EntityIndex a, float x) { return w.pos[a].x < x; });
    for (auto it = column; it != w.actors.end() && w.pos[*it].x < box.x + box.width; ++it)
        if (canHit(s, bullet, *it) && CheckCollisionRecs(box, worldBox(w, *it))) return *it;
    return INVALID_INDEX;
}

void stomp(Scene& s, EntityIndex player, EntityIndex enemy) {
    s.world.vel[player].y = -s.combat.stompBounce;
    s.motion.airJumps     = s.stats.motion.airJumps;
    s.motion.jumpRising   = false;
    juiceKick(s.world.fx[player], s.juice.jumpStretch, /*stretchTall=*/true);
    eventEmit(s.events, EVENT_STOMP, worldCenter(s.world, enemy));
    damageEnemy(s, enemy, s.combat.stompDamage);
}

} // namespace

void weaponUpdate(Scene& s, float dt) {
    World& w = s.world;
    for (const EntityIndex e : w.actors) {
        if (w.cooldown[e] > 0.0f) w.cooldown[e] -= dt;
        if (!w.intent[e].fire || w.cooldown[e] > 0.0f) continue;

        spawnBullet(s, e, (w.flags[e] & FLAG_FLIP_X) ? -1.0f : 1.0f);
        w.cooldown[e] = isPlayer(w, e) ? s.weapon.fireCooldown : s.weapon.enemyFireCooldown;
        juiceKick(w.fx[e], s.juice.firePunch, /*stretchTall=*/false); // recoil pop
        eventEmit(s.events, EVENT_SHOOT, worldCenter(w, e));
    }
}

void supportUpdate(Scene& s) {
    constexpr int   kMendAmount   = 8;
    constexpr float kMendCooldown = 0.7f;
    World& w = s.world;
    for (const EntityIndex e : w.actors) {
        if (!w.intent[e].mend || w.cooldown[e] > 0.0f) continue;
        const EntityIndex patient = mostHurtAlly(w, e, s.ai.mendReach);
        if (patient == INVALID_INDEX) continue;
        w.health[patient] = static_cast<std::int16_t>(
            std::min<int>(w.maxHealth[patient], w.health[patient] + kMendAmount));
        w.cooldown[e] = kMendCooldown;
        juiceKick(w.fx[e], s.juice.firePunch, /*stretchTall=*/true);
        eventEmit(s.events, EVENT_MEND, worldCenter(w, patient));
    }
}

void releaseDrop(Scene& s, EntityIndex e, Vector2 feet) {
    const std::uint8_t drop = s.world.payload[e];
    if (drop == NO_PAYLOAD) return;
    s.world.payload[e] = NO_PAYLOAD;
    spawnItem(s, feet, drop);
}

void combatUpdate(Scene& s) {
    World& w = s.world;
    if (w.bullets.empty()) return;
    const float widest = sortActorsByX(w, w.actors);
    for (const EntityIndex bullet : w.bullets) {
        const EntityIndex target = firstHit(s, bullet, widest);
        if (target == INVALID_INDEX) continue;
        eventEmit(s.events, EVENT_BULLET_HIT, worldCenter(w, bullet));
        worldQueueDestroy(w, bullet);
        if (isPlayer(w, target)) hurtPlayer(s, target, s.combat.bulletDamage);
        else                     damageEnemy(s, target, s.stats.bulletDamage);
    }
}

void contactUpdate(Scene& s) {
    World&            w      = s.world;
    const EntityIndex player = worldResolve(w, s.playerEntity);
    if (player == INVALID_INDEX) return;
    for (const EntityIndex e : w.actors) {
        if (s.run.phase != RUN_PLAYING) return;
        if (w.team[e] != TEAM_ENEMY || w.health[e] <= 0) continue;
        const Rectangle body = worldBox(w, player);
        const Rectangle foe  = worldBox(w, e);
        if (!CheckCollisionRecs(body, foe)) continue;

        const float feetBefore = w.prevPos[player].y + body.height;
        const float foeTop     = w.prevPos[e].y + foe.height * 0.5f;
        const bool  falling    = w.pos[player].y > w.prevPos[player].y;
        if (falling && feetBefore <= foeTop) stomp(s, player, e);
        else                                 hurtPlayer(s, player, s.combat.contactDamage);
    }
}

void hurtPlayer(Scene& s, EntityIndex player, int damage) {
    if (motionUntouchable(s.motion) || s.run.phase != RUN_PLAYING) return;
    World& w = s.world;
    w.health[player] = static_cast<std::int16_t>(w.health[player] - damage);
    if (w.health[player] <= 0) {
        killPlayer(s, player);
        return;
    }
    s.motion.invulnerable = s.combat.hurtInvulnerability;
    juiceKick(w.fx[player], s.juice.hitPunch, /*stretchTall=*/false); // recoil from impact
    juiceFlash(w.fx[player]);                                         // white pop
    eventEmit(s.events, EVENT_PLAYER_HURT, worldCenter(w, player));
}

void killPlayer(Scene& s, EntityIndex player) {
    if (s.run.phase != RUN_PLAYING) return;
    s.run.phase = RUN_DEAD;
    s.run.combo = 0;
    eventEmit(s.events, EVENT_PLAYER_DIED, worldCenter(s.world, player));
}

} // namespace sc
