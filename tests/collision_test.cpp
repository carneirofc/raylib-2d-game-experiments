#include "check.hpp"
#include "systems/Collision.hpp"
#include <cmath>
#include <set>

using namespace sc;

static void bodyLandsOnTheFloorAndStaysGrounded() {
    Scene s;
    check::flatScene(s);
    const EntityIndex p = s.playerEntity.index;
    worldPlace(s.world, p, {500.0f, 100.0f});
    check::ticks(s, 120);
    CHECK(s.world.flags[p] & FLAG_GROUNDED);
    CHECK(std::fabs(s.world.pos[p].y + 40.0f - 400.0f) < 0.01f);
}

static void walkingAcrossSolidSeamsNeverStalls() {
    for (const bool reversed : {false, true}) {
        Scene s;
        check::flatScene(s);
        s.level.solids.clear();
        for (int i = 0; i < 40; ++i)
            s.level.solids.push_back({(reversed ? 39 - i : i) * 36.0f, 400.0f, 36.0f, 36.0f});
        gridBuild(s.grid, s.level, 72.0f);
        const EntityIndex p = s.playerEntity.index;
        worldPlace(s.world, p, {100.0f, 360.0f});
        check::ticks(s, 2);
        s.input.held[ACTION_RIGHT] = true;
        check::ticks(s, 2);
        bool stalled = false;
        for (int i = 0; i < 200; ++i) {
            const float before = s.world.pos[p].x;
            check::ticks(s, 1);
            stalled = stalled || s.world.pos[p].x - before < 3.0f;
        }
        CHECK(!stalled);
    }
}

static void wallStopsHorizontalMovement() {
    Scene s;
    check::flatScene(s);
    s.level.solids.push_back({600.0f, 200.0f, 50.0f, 200.0f});
    gridBuild(s.grid, s.level, 128.0f);
    s.input.held[ACTION_RIGHT] = true;
    check::ticks(s, 120);
    CHECK(std::fabs(s.world.pos[s.playerEntity.index].x + 28.0f - 600.0f) < 0.01f);
}

static void gridFindsEveryOverlappingSolid() {
    Level lv;
    lv.worldW = lv.worldH = 1000.0f;
    std::uint32_t h = 1;
    const auto next = [&h](int limit) { h = h * 1664525u + 1013904223u; return static_cast<float>((h >> 8) % limit); };
    for (int i = 0; i < 200; ++i) lv.solids.push_back({next(1100) - 50, next(1100) - 50, next(300) + 1, next(60) + 1});
    SpatialGrid grid;
    gridBuild(grid, lv, 90.0f);
    for (int i = 0; i < 500; ++i) {
        const Rectangle box{next(1100) - 50, next(1100) - 50, next(80) + 1, next(80) + 1};
        std::set<std::uint32_t> reported, expected;
        gridQuery(grid, box, [&](std::uint32_t si) { if (CheckCollisionRecs(box, lv.solids[si])) reported.insert(si); });
        for (std::uint32_t si = 0; si < lv.solids.size(); ++si)
            if (CheckCollisionRecs(box, lv.solids[si])) expected.insert(si);
        CHECK(reported == expected);
    }
}

int main() {
    return check::run({
        {"body lands on the floor and stays grounded", bodyLandsOnTheFloorAndStaysGrounded},
        {"walking across solid seams never stalls", walkingAcrossSolidSeamsNeverStalls},
        {"wall stops horizontal movement", wallStopsHorizontalMovement},
        {"grid finds every overlapping solid", gridFindsEveryOverlappingSolid},
    });
}
