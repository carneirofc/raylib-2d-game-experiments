#include "check.hpp"
#include "systems/BehaviorTree.hpp"
#include "systems/brains/Brains.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

using namespace sc;

static void arena(Scene& s, std::vector<Rectangle> extra = {}) {
    check::flatScene(s);
    s.level.solids.insert(s.level.solids.end(), extra.begin(), extra.end());
    gridBuild(s.grid, s.level, 128.0f);
    flowInit(s.flow, s.level);
    s.roles[roleOfEnemy(AI_SEEKER)].size = {28.0f, 28.0f};
    s.combat.playerMaxHealth = 30000;
    s.world.health[s.playerEntity.index] = 30000;
}

static void lookTowardPlayer(Scene& s, EntityIndex e, bool toward) {
    const bool playerIsLeft = s.world.pos[s.playerEntity.index].x < s.world.pos[e].x;
    faceToward(s.world, e, playerIsLeft == toward ? -1.0f : 1.0f);
}

static void guardWalksItsStates() {
    Scene s;
    arena(s);
    const EntityIndex g = spawnEnemy(s, {800.0f, 400.0f}, AI_GUARD).index;
    check::ticks(s, 1);
    lookTowardPlayer(s, g, true);
    check::ticks(s, 1);
    CHECK(s.world.ai[g].state == GUARD_ALERT);
    check::ticks(s, 30);
    CHECK(s.world.ai[g].state == GUARD_CHASE);
    CHECK(s.run.alarm.timeLeft > 0.0f);
    worldPlace(s.world, s.playerEntity.index, {1900.0f, 360.0f});
    check::ticks(s, 2);
    CHECK(s.world.ai[g].state == GUARD_SEARCH);
    check::ticks(s, 240);
    CHECK(s.world.ai[g].state == GUARD_PATROL);
}

static void guardsDoNotSeeBehindThemOrThroughWalls() {
    Scene open;
    arena(open);
    const EntityIndex g = spawnEnemy(open, {800.0f, 400.0f}, AI_GUARD).index;
    lookTowardPlayer(open, g, false);
    check::ticks(open, 1);
    CHECK(open.world.ai[g].state == GUARD_PATROL);

    Scene walled;
    arena(walled, {{640.0f, 200.0f, 36.0f, 200.0f}});
    const EntityIndex h = spawnEnemy(walled, {800.0f, 400.0f}, AI_GUARD).index;
    lookTowardPlayer(walled, h, true);
    check::ticks(walled, 1);
    CHECK(walled.world.ai[h].state == GUARD_PATROL);
}

static void anAlarmBringsOtherGuards() {
    Scene s;
    arena(s);
    const EntityIndex g = spawnEnemy(s, {1100.0f, 400.0f}, AI_GUARD).index;
    check::ticks(s, 1);
    lookTowardPlayer(s, g, false);
    s.run.alarm = {{700.0f, 380.0f}, 0.5f};
    check::ticks(s, 1);
    CHECK(s.world.ai[g].state == GUARD_SEARCH);
    CHECK(s.world.ai[g].seenX == 700.0f);
}

static void seekersFlyAroundAWall() {
    Scene s;
    arena(s, {{720.0f, 108.0f, 36.0f, 292.0f}});
    const EntityIndex k = spawnEnemy(s, {900.0f, 380.0f}, AI_SEEKER).index;
    float closest = 1e9f;
    for (int t = 0; t < 600; ++t) {
        check::ticks(s, 1);
        const Vector2 d = offsetToPlayer(s.world, k, s.playerEntity.index);
        closest = std::min(closest, std::fabs(d.x) + std::fabs(d.y));
    }
    CHECK(closest < 60.0f);
}

static void flowFieldPointsHomeAndGivesUpWhenSealed() {
    Scene s;
    arena(s, {{900.0f, 0.0f, 36.0f, 400.0f}});
    flowToward(s.flow, {500.0f, 380.0f});
    CHECK(flowDirection(s.flow, {700.0f, 380.0f}).x < -0.9f);
    const Vector2 sealed = flowDirection(s.flow, {1200.0f, 380.0f});
    CHECK(sealed.x == 0.0f && sealed.y == 0.0f);
}

static void mendersHealUntilThePlayerComesClose() {
    Scene s;
    arena(s);
    const EntityIndex hurt   = spawnEnemy(s, {1300.0f, 400.0f}, AI_SENTRY).index;
    const EntityIndex mender = spawnEnemy(s, {1360.0f, 400.0f}, AI_MENDER).index;
    s.world.health[hurt] = 10;
    check::ticks(s, 120);
    CHECK(s.world.health[hurt] > 10);
    CHECK(s.world.health[hurt] <= s.world.maxHealth[hurt]);
    s.world.health[hurt] = 10;
    worldPlace(s.world, s.playerEntity.index, {s.world.pos[mender].x - 50.0f, 360.0f});
    check::ticks(s, 1);
    CHECK(s.world.intent[mender].moveX > 0.0f);
    CHECK(!s.world.intent[mender].mend);
}

static void theWardenCommitsToItsCharge() {
    Scene s;
    arena(s);
    const EntityIndex boss = spawnEnemy(s, {860.0f, 400.0f}, AI_WARDEN).index;
    std::vector<std::uint8_t> phases;
    for (int t = 0; t < 400; ++t) {
        check::ticks(s, 1);
        if (phases.empty() || phases.back() != s.world.ai[boss].state) phases.push_back(s.world.ai[boss].state);
    }
    const std::vector<std::uint8_t> expected{WARDEN_FREE, WARDEN_WINDUP, WARDEN_CHARGE, WARDEN_RECOVER, WARDEN_FREE};
    CHECK(phases.size() >= expected.size());
    if (phases.size() >= expected.size()) CHECK(std::equal(expected.begin(), expected.end(), phases.begin()));
}

struct Probe {
    int calls = 0;
};
static BtStatus yes(Probe& p) { ++p.calls; return BtStatus::Success; }
static BtStatus no(Probe& p) { ++p.calls; return BtStatus::Failure; }
static BtStatus busy(Probe& p) { ++p.calls; return BtStatus::Running; }

static void behaviorTreesShortCircuit() {
    constexpr auto kSequence = btSequence<Probe>(btLeaf<Probe>(yes), btLeaf<Probe>(no), btLeaf<Probe>(yes));
    constexpr auto kSelector = btSelector<Probe>(kSequence, btLeaf<Probe>(busy), btLeaf<Probe>(yes));
    static_assert(kSelector.size() == 7);
    Probe a, b;
    CHECK(btTick(kSequence, a) == BtStatus::Failure);
    CHECK(a.calls == 2);
    CHECK(btTick(kSelector, b) == BtStatus::Running);
    CHECK(b.calls == 3);
}

static void brainsSurviveWithoutAPlayer() {
    Scene s;
    arena(s);
    for (std::uint8_t b = 0; b < AI_COUNT; ++b) spawnEnemy(s, {900.0f + b * 60.0f, 400.0f}, b);
    worldDestroy(s.world, s.playerEntity);
    check::ticks(s, 60);
    CHECK(s.world.aliveCount >= AI_COUNT);
}

int main() {
    return check::run({
        {"guard walks its states", guardWalksItsStates},
        {"guards do not see behind them or through walls", guardsDoNotSeeBehindThemOrThroughWalls},
        {"an alarm brings other guards", anAlarmBringsOtherGuards},
        {"seekers fly around a wall", seekersFlyAroundAWall},
        {"flow field points home and gives up when sealed", flowFieldPointsHomeAndGivesUpWhenSealed},
        {"menders heal until the player comes close", mendersHealUntilThePlayerComesClose},
        {"the warden commits to its charge", theWardenCommitsToItsCharge},
        {"behavior trees short circuit", behaviorTreesShortCircuit},
        {"brains survive without a player", brainsSurviveWithoutAPlayer},
    });
}
