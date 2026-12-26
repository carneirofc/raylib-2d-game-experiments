#include "check.hpp"
#include "LevelSolver.hpp"
#include "scene/Campaign.hpp"

using namespace sc;

static bool prepare(Scene& s, const char* path) {
    CHECK(sceneLoadContent(s, "assets/sprites/manifest.json"));
    const bool started = sceneStartLevel(s, path);
    CHECK(started);
    return started;
}

static void everyCampaignLevelCanBeFinished() {
    for (const char* path : kCampaignLevels) {
        Scene s;
        if (!prepare(s, path)) continue;
        const SolverResult result = solveLevel(s);
        std::printf("  %s: %s, %zu states, reached x=%.0f of %.0f, route %.1fs\n", path,
                    result.solved ? "solved" : "NOT SOLVED", result.explored, result.furthest,
                    s.level.worldW, result.route.size() * kTicksPerMove / 60.0f);
        CHECK(result.solved);
    }
}

static void solverRouteReplaysToTheGoal() {
    Scene s;
    if (!prepare(s, kCampaignLevels[0])) return;
    const SolverResult result = solveLevel(s);
    CHECK(sceneStartLevel(s, kCampaignLevels[0]));
    for (const Move& move : result.route) {
        inputReleaseAll(s.input);
        applyMove(s, move);
        for (int t = 0; t < kTicksPerMove && s.run.phase == RUN_PLAYING; ++t) check::ticks(s, 1);
    }
    CHECK(s.run.phase == RUN_WON);
}

int main() {
    return check::run({
        {"every campaign level can be finished", everyCampaignLevelCanBeFinished},
        {"solver route replays to the goal", solverRouteReplaysToTheGoal},
    });
}
