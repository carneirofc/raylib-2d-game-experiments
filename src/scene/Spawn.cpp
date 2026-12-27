#include "scene/Spawn.hpp"
#include "systems/Animator.hpp"   // playAnim

namespace sc {

static EntityIndex spawnBody(Scene& s, Role role, Vector2 feet) {
    const RoleDef&    def = s.roles[role];
    const EntityIndex e   = worldCreate(s.world).index;
    s.world.role[e] = role;
    s.world.size[e] = def.size;
    worldPlace(s.world, e, {feet.x - def.size.x * 0.5f, feet.y - def.size.y});
    playAnim(s.world, e, def.idle);
    return e;
}

Entity spawnPlayer(Scene& s, Vector2 feet) {
    const EntityIndex e = spawnBody(s, ROLE_PLAYER, feet);
    s.world.flags[e] |= FLAG_PLAYER;
    s.world.team[e]   = TEAM_PLAYER;
    s.world.health[e] = static_cast<std::int16_t>(s.combat.playerMaxHealth);
    s.world.maxHealth[e] = s.world.health[e];
    return worldHandle(s.world, e);
}

Entity spawnTrigger(Scene& s, Vector2 feet, TriggerKind kind) {
    const EntityIndex e = spawnBody(s, roleOfTrigger(kind), feet);
    s.world.flags[e]  |= FLAG_TRIGGER;
    s.world.trigger[e] = kind;
    return worldHandle(s.world, e);
}

Entity spawnItem(Scene& s, Vector2 feet, std::uint8_t item) {
    const Entity e = spawnTrigger(s, feet, TRIGGER_ITEM);
    s.world.payload[e.index] = item;
    playAnim(s.world, e.index, s.catalog.items[item].anim);
    return e;
}

Entity spawnNpc(Scene& s, Vector2 feet, std::uint8_t npc) {
    const Entity e = spawnTrigger(s, feet, TRIGGER_NPC);
    s.world.payload[e.index] = npc;
    playAnim(s.world, e.index, s.catalog.npcs[npc].anim);
    return e;
}

Entity spawnEnemy(Scene& s, Vector2 feet, std::uint8_t behavior, std::uint8_t drop) {
    const EntityIndex e = spawnBody(s, roleOfEnemy(behavior), feet);
    s.world.flags[e] |= FLAG_ENEMY | FLAG_FLIP_X;
    if (behaviorFlies(behavior)) s.world.flags[e] |= FLAG_NOGRAVITY;
    s.world.payload[e] = drop;
    s.world.team[e]        = TEAM_ENEMY;
    const int health       = s.roles[roleOfEnemy(behavior)].health;
    s.world.health[e]      = static_cast<std::int16_t>(health > 0 ? health : s.combat.enemyHealth);
    s.world.maxHealth[e]   = s.world.health[e];
    s.world.ai[e].behavior = behavior;
    s.world.ai[e].home     = feet.x;
    return worldHandle(s.world, e);
}

Entity spawnBullet(Scene& s, EntityIndex shooter, float dir) {
    const EntityIndex e          = worldCreate(s.world).index;
    const bool        fromPlayer = s.world.team[shooter] == TEAM_PLAYER;
    const Vector2     body{12.0f, 6.0f};
    const Vector2     muzzle = worldCenter(s.world, shooter);
    s.world.flags[e] |= FLAG_BULLET | FLAG_NOGRAVITY;
    s.world.role[e]     = ROLE_BULLET;
    s.world.size[e]     = body;
    playAnim(s.world, e, s.roles[ROLE_BULLET].idle);
    s.world.vel[e]      = {dir * (fromPlayer ? s.weapon.bulletSpeed : s.weapon.enemyBulletSpeed), 0.0f};
    s.world.team[e]     = s.world.team[shooter];
    s.world.lifetime[e] = s.weapon.bulletTTL;
    s.world.tint[e]     = fromPlayer ? 0xFFEE55FFu : 0xFF5533FFu;
    if (dir < 0.0f) s.world.flags[e] |= FLAG_FLIP_X;
    // Launch from the shooter's centre, nudged forward in the travel direction.
    worldPlace(s.world, e, {muzzle.x - body.x * 0.5f + dir * s.weapon.muzzleOffset,
                            muzzle.y - body.y * 0.5f});
    s.world.bullets.push_back(e);
    return worldHandle(s.world, e);
}

void spawnCrowd(Scene& s, int n) {
    for (int k = 0; k < n; ++k) {
        const unsigned    h = static_cast<unsigned>(k + 1) * 2654435761u;
        const EntityIndex e = spawnBody(s, ROLE_CROWD, {76.0f + static_cast<float>(h % 5000),
                                                        72.0f + static_cast<float>((h >> 8) % 300)});
        s.world.vel[e]           = {static_cast<float>(static_cast<int>(h % 120) - 60), 0.0f};
        s.world.anim[e].frameIdx = static_cast<std::uint16_t>(h % 4);
    }
}

void despawnCrowd(Scene& s, int n) {
    int removed = 0;
    // Walk the dense list back-to-front: worldDestroy swap-removes the entry,
    // moving the last live entity into slot k — which we've already passed, so
    // each slot is visited exactly once.
    for (std::size_t k = s.world.aliveCount; k-- > 0 && removed < n;) {
        const EntityIndex e = s.world.dense[k];
        if (s.world.role[e] != ROLE_CROWD) continue;
        worldDestroy(s.world, worldHandle(s.world, e));
        ++removed;
    }
}

} // namespace sc
