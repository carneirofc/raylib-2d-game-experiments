#include "check.hpp"
#include "scene/Combat.hpp"

using namespace sc;

static EntityIndex bulletOver(Scene& s, EntityIndex target) {
    const EntityIndex b = spawnBullet(s, s.playerEntity.index, 1.0f).index;
    worldPlace(s.world, b, worldCenter(s.world, target));
    return b;
}

static void twoBulletsInOneTickKillOnlyOnce() {
    Scene s;
    check::flatScene(s);
    const EntityIndex enemy = spawnEnemy(s, {900.0f, 400.0f}, AI_PATROL).index;
    s.world.health[enemy] = 10;
    worldBeginTick(s.world);
    s.world.bullets.clear();
    bulletOver(s, enemy);
    bulletOver(s, enemy);
    combatUpdate(s);
    CHECK(s.run.kills == 1);
    CHECK(s.world.destroyQueue.size() == 2);
}

static void bulletsFindTargetsAmongManyActors() {
    Scene s;
    check::flatScene(s);
    for (int i = 0; i < 50; ++i) spawnEnemy(s, {40.0f + i * 38.0f, 400.0f}, AI_PATROL);
    worldBeginTick(s.world);
    s.world.bullets.clear();
    const std::vector<EntityIndex> actors = s.world.actors;
    int expected = 0;
    for (const EntityIndex a : actors) {
        if (!(s.world.flags[a] & FLAG_ENEMY)) continue;
        bulletOver(s, a);
        ++expected;
    }
    combatUpdate(s);
    int hits = 0;
    for (const GameEvent& e : s.events.events) hits += e.type == EVENT_BULLET_HIT;
    CHECK(hits == expected);
}

static void landingOnAnEnemyStompsIt() {
    Scene s;
    check::flatScene(s);
    spawnEnemy(s, {500.0f, 400.0f}, AI_SENTRY);
    const EntityIndex p = s.playerEntity.index;
    worldPlace(s.world, p, {486.0f, 250.0f});
    check::ticks(s, 40);
    CHECK(s.run.kills == 1);
    CHECK(s.world.health[p] == s.combat.playerMaxHealth);
}

static void walkingIntoAnEnemyHurtsOncePerInvulnerabilityWindow() {
    Scene s;
    check::flatScene(s);
    spawnEnemy(s, {505.0f, 400.0f}, AI_PATROL);
    check::ticks(s, 5);
    CHECK(s.world.health[s.playerEntity.index] == s.combat.playerMaxHealth - s.combat.contactDamage);
}

static void dashPassesThroughDanger() {
    Scene s;
    check::flatScene(s);
    spawnEnemy(s, {540.0f, 400.0f}, AI_PATROL);
    s.input.buffer[ACTION_DASH] = s.input.bufferWindow;
    check::ticks(s, 9);
    CHECK(s.world.pos[s.playerEntity.index].x > 545.0f);
    CHECK(s.world.health[s.playerEntity.index] == s.combat.playerMaxHealth);
}

static void deadPlayerRespawnsAtTheCheckpoint() {
    Scene s;
    check::flatScene(s);
    spawnTrigger(s, {500.0f, 400.0f}, TRIGGER_CHECKPOINT);
    check::ticks(s, 2);
    const EntityIndex p = s.playerEntity.index;
    worldPlace(s.world, p, {900.0f, 900.0f});
    check::ticks(s, 1);
    CHECK(s.run.phase == RUN_DEAD);
    s.input.buffer[ACTION_JUMP] = s.input.bufferWindow;
    check::ticks(s, 1);
    CHECK(s.run.phase == RUN_PLAYING);
    CHECK(s.world.pos[p].x == 486.0f);
    CHECK(s.world.health[p] == s.combat.playerMaxHealth);
}

int main() {
    return check::run({
        {"two bullets in one tick kill only once", twoBulletsInOneTickKillOnlyOnce},
        {"bullets find targets among many actors", bulletsFindTargetsAmongManyActors},
        {"landing on an enemy stomps it", landingOnAnEnemyStompsIt},
        {"walking into an enemy hurts once per window", walkingIntoAnEnemyHurtsOncePerInvulnerabilityWindow},
        {"dash passes through danger", dashPassesThroughDanger},
        {"dead player respawns at the checkpoint", deadPlayerRespawnsAtTheCheckpoint},
    });
}
