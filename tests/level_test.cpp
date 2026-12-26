#include "check.hpp"
#include "scene/Campaign.hpp"
#include <filesystem>
#include <fstream>
#include <string>

using namespace sc;

static float area(const std::vector<Rectangle>& solids) {
    float total = 0.0f;
    for (const Rectangle& r : solids) total += r.width * r.height;
    return total;
}

static void adjacentTilesMergeIntoFewSolids() {
    const std::vector<std::string> rows{"..##", "####", "####"};
    const auto solids = tilemapSolids(rows, 10.0f);
    CHECK(solids.size() == 2);
    CHECK(area(solids) == 1000.0f);
}

static bool loads(const char* text) {
    const auto path = std::filesystem::temp_directory_path() / "sidescroler_level_test.json";
    std::ofstream(path) << text;
    Level      lv;
    LevelSpawn sp;
    const bool ok = levelLoad(lv, sp, path.string().c_str());
    std::filesystem::remove(path);
    return ok;
}

static void malformedLevelsAreRejectedNotFatal() {
    CHECK(!loads("{"));
    CHECK(!loads(R"({"world":{"width":"wide"}})"));
    CHECK(!loads(R"({"tiles":{"rows":[1,2]}})"));
    CHECK(!loads(R"({"tiles":{}})"));
    CHECK(loads(R"({"tiles":{"rows":["P.G","###"]}})"));
}

static void everyShippedLevelLoads() {
    for (const char* path : kCampaignLevels) {
        Scene s;
        CHECK(sceneStartLevel(s, path));
        CHECK(s.run.coinsTotal > 0);
        CHECK(!s.level.name.empty());
    }
    Scene sandbox;
    CHECK(sceneStartLevel(sandbox, kSandboxLevel));
    CHECK(sandbox.world.aliveCount == 1007);
}

static void restartingALevelResetsTheRun() {
    Scene s;
    CHECK(sceneStartLevel(s, kCampaignLevels[0]));
    const std::size_t population = s.world.aliveCount;
    s.input.held[ACTION_RIGHT] = true;
    check::ticks(s, 200);
    CHECK(sceneStartLevel(s, kCampaignLevels[0]));
    CHECK(s.world.aliveCount == population);
    CHECK(s.run.score == 0);
    CHECK(s.history.count == 0);
}

int main() {
    return check::run({
        {"adjacent tiles merge into few solids", adjacentTilesMergeIntoFewSolids},
        {"malformed levels are rejected, not fatal", malformedLevelsAreRejectedNotFatal},
        {"every shipped level loads", everyShippedLevelLoads},
        {"restarting a level resets the run", restartingALevelResetsTheRun},
    });
}
