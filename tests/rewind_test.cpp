#include "check.hpp"
#include <vector>

using namespace sc;

static void rewindRetracesThePathExactly() {
    Scene s;
    check::flatScene(s);
    const EntityIndex p = s.playerEntity.index;
    s.input.held[ACTION_RIGHT] = true;
    std::vector<Vector2> path;
    for (int i = 0; i < 60; ++i) {
        if (i == 20) s.input.buffer[ACTION_JUMP] = s.input.bufferWindow;
        path.push_back(s.world.pos[p]);
        check::ticks(s, 1);
    }
    s.input.held[ACTION_RIGHT]  = false;
    s.input.held[ACTION_REWIND] = true;
    for (int i = 59; i >= 0; --i) {
        check::ticks(s, 1);
        CHECK(s.rewinding);
        CHECK(s.world.pos[p].x == path[i].x && s.world.pos[p].y == path[i].y);
    }
}

static void rewindUndoesDeathAndCoins() {
    Scene s;
    check::flatScene(s);
    spawnTrigger(s, {500.0f, 400.0f}, TRIGGER_COIN);
    check::ticks(s, 1);
    CHECK(s.run.coins == 1);
    s.world.health[s.playerEntity.index] = 1;
    spawnTrigger(s, {500.0f, 400.0f}, TRIGGER_SPIKES);
    check::ticks(s, 1);
    CHECK(s.run.phase == RUN_DEAD);
    s.input.held[ACTION_REWIND] = true;
    check::ticks(s, 2);
    CHECK(s.run.phase == RUN_PLAYING);
    CHECK(s.run.coins == 0);
    CHECK(worldAlive(s.world, s.playerEntity));
}

static void rewindStopsWhenTheMeterIsEmpty() {
    Scene s;
    check::flatScene(s);
    check::ticks(s, 400);
    s.input.held[ACTION_REWIND] = true;
    check::ticks(s, 245);
    CHECK(s.rewindEnergy == 0.0f);
    CHECK(!s.rewinding);
}

static void hugeCrowdsAreNotRecorded() {
    Scene s;
    check::flatScene(s);
    spawnCrowd(s, 2000);
    check::ticks(s, 10);
    CHECK(s.history.count == 0);
}

int main() {
    return check::run({
        {"rewind retraces the path exactly", rewindRetracesThePathExactly},
        {"rewind undoes death and coins", rewindUndoesDeathAndCoins},
        {"rewind stops when the meter is empty", rewindStopsWhenTheMeterIsEmpty},
        {"huge crowds are not recorded", hugeCrowdsAreNotRecorded},
    });
}
