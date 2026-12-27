#include "check.hpp"
#include <algorithm>

using namespace sc;

static void press(Scene& s, InputAction a) {
    s.input.held[a]   = true;
    s.input.buffer[a] = s.input.bufferWindow;
}

static float jumpApex(int holdTicks, bool doubleJump) {
    Scene s;
    check::flatScene(s);
    check::ticks(s, 5);
    const EntityIndex p = s.playerEntity.index;
    press(s, ACTION_JUMP);
    float apex = s.world.pos[p].y;
    for (int i = 0; i < 90; ++i) {
        if (i == holdTicks) s.input.held[ACTION_JUMP] = false;
        if (doubleJump && i == 20) press(s, ACTION_JUMP);
        check::ticks(s, 1);
        apex = std::min(apex, s.world.pos[p].y);
    }
    return 360.0f - apex;
}

static void holdingJumpGoesHigherThanTapping() {
    CHECK(jumpApex(60, false) > 85.0f);
    CHECK(jumpApex(3, false) < 50.0f);
}

static void doubleJumpAddsHeight() { CHECK(jumpApex(90, true) > jumpApex(90, false) + 60.0f); }

static void jumpStillWorksJustAfterLeavingALedge() {
    Scene s;
    check::flatScene(s);
    s.player.airJumps = 0;
    s.level.solids = {{0.0f, 400.0f, 520.0f, 200.0f}};
    gridBuild(s.grid, s.level, 128.0f);
    const EntityIndex p = s.playerEntity.index;
    s.input.held[ACTION_RIGHT] = true;
    check::ticks(s, 2);
    while (s.world.flags[p] & FLAG_GROUNDED) check::ticks(s, 1);
    check::ticks(s, 2);
    press(s, ACTION_JUMP);
    check::ticks(s, 1);
    CHECK(s.world.vel[p].y < -400.0f);
}

static void lateJumpFailsWithoutAirJumps() {
    Scene s;
    check::flatScene(s);
    s.player.airJumps = 0;
    const EntityIndex p = s.playerEntity.index;
    worldPlace(s.world, p, {500.0f, 100.0f});
    check::ticks(s, 10);
    press(s, ACTION_JUMP);
    check::ticks(s, 1);
    CHECK(s.world.vel[p].y > 0.0f);
}

static void dashIsFastLevelAndGatedByCooldown() {
    Scene s;
    check::flatScene(s);
    const EntityIndex p = s.playerEntity.index;
    worldPlace(s.world, p, {500.0f, 100.0f});
    check::ticks(s, 1);
    const Vector2 before = s.world.pos[p];
    press(s, ACTION_DASH);
    check::ticks(s, 5);
    CHECK(s.world.pos[p].x - before.x > 45.0f);
    CHECK(s.world.pos[p].y == before.y);
    check::ticks(s, 10);
    CHECK(!motionDashing(s.motion));
    CHECK(!(s.world.flags[p] & FLAG_NOGRAVITY));
    press(s, ACTION_DASH);
    check::ticks(s, 1);
    CHECK(!motionDashing(s.motion));
}

static void patrolTurnsAroundAtLedges() {
    Scene s;
    check::flatScene(s);
    s.level.solids.push_back({1000.0f, 250.0f, 200.0f, 30.0f});
    gridBuild(s.grid, s.level, 128.0f);
    const EntityIndex e = spawnEnemy(s, {1100.0f, 250.0f}, AI_PATROL).index;
    float left = 1100.0f, right = 1100.0f;
    for (int i = 0; i < 900; ++i) {
        check::ticks(s, 1);
        left  = std::min(left, s.world.pos[e].x);
        right = std::max(right, s.world.pos[e].x);
    }
    CHECK(s.world.pos[e].y == 210.0f);
    CHECK(left < 1030.0f);
    CHECK(right > 1140.0f);
}

int main() {
    return check::run({
        {"holding jump goes higher than tapping", holdingJumpGoesHigherThanTapping},
        {"double jump adds height", doubleJumpAddsHeight},
        {"jump still works just after leaving a ledge", jumpStillWorksJustAfterLeavingALedge},
        {"late jump fails without air jumps", lateJumpFailsWithoutAirJumps},
        {"dash is fast, level and gated by cooldown", dashIsFastLevelAndGatedByCooldown},
        {"patrol turns around at ledges", patrolTurnsAroundAtLedges},
    });
}
