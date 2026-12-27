#include "check.hpp"
#include "gfx/AnimationBank.hpp"
#include "systems/Animator.hpp"
#include <cstdio>
#include <filesystem>
#include <fstream>

using namespace sc;

static void staleHandleDoesNotAliasRecycledSlot() {
    World w;
    const Entity first = worldCreate(w);
    worldDestroy(w, first);
    const Entity second = worldCreate(w);
    CHECK(second.index == first.index);
    CHECK(worldResolve(w, first) == INVALID_INDEX);
    CHECK(worldResolve(w, second) == second.index);
}

static void clearInvalidatesEveryHandle() {
    World w;
    const Entity a = worldCreate(w);
    const Entity b = worldCreate(w);
    worldClear(w);
    CHECK(w.aliveCount == 0);
    CHECK(!worldAlive(w, a));
    CHECK(!worldAlive(w, b));
}

static void recycledSlotStartsFromDefaults() {
    World w;
    const Entity a = worldCreate(w);
    w.health[a.index] = 7;
    w.role[a.index]   = ROLE_PLAYER;
    worldDestroy(w, a);
    const Entity b = worldCreate(w);
    CHECK(w.health[b.index] == 0);
    CHECK(w.role[b.index] == ROLE_CROWD);
    CHECK(w.flags[b.index] == FLAG_ACTIVE);
}

static void beginTickGroupsEntitiesByKind() {
    World w;
    w.flags[worldCreate(w).index] |= FLAG_PLAYER;
    w.flags[worldCreate(w).index] |= FLAG_ENEMY;
    w.flags[worldCreate(w).index] |= FLAG_BULLET;
    w.flags[worldCreate(w).index] |= FLAG_TRIGGER;
    worldCreate(w);
    worldBeginTick(w);
    CHECK(w.actors.size() == 2);
    CHECK(w.bullets.size() == 1);
    CHECK(w.triggers.size() == 1);
}

static void writeSheet(const std::string& path, const char* animations) {
    std::ofstream(path) << R"({"texture":"missing.png","animations":)" << animations << "}";
}

static void reloadingASheetKeepsAnimationIdsStable() {
    const auto dir = std::filesystem::temp_directory_path() / "sidescroler_world_test";
    std::filesystem::create_directories(dir);
    const std::string a = (dir / "a.json").string(), b = (dir / "b.json").string();
    writeSheet(a, R"({"idle":{"frames":[0]},"run":{"frames":[1,2]}})");
    writeSheet(b, R"({"spin":{"frames":[3]}})");

    AnimationBank bank;
    TextureCache  textures;
    bankLoadSheet(bank, "a", a, dir.string(), textures);
    bankLoadSheet(bank, "b", b, dir.string(), textures);
    const int run = bankAnimId(bank, "a:run"), spin = bankAnimId(bank, "b:spin");

    writeSheet(a, R"({"aim":{"frames":[9]},"idle":{"frames":[0]},"run":{"frames":[4,5,6]}})");
    CHECK(bankReloadSheet(bank, "a", textures));
    CHECK(bankAnimId(bank, "a:run") == run);
    CHECK(bankAnimId(bank, "b:spin") == spin);
    CHECK(bank.clips[run].length == 3);
    CHECK(bankAnimId(bank, "a:aim") >= 0);
    std::filesystem::remove_all(dir);
}

int main() {
    return check::run({
        {"stale handle does not alias a recycled slot", staleHandleDoesNotAliasRecycledSlot},
        {"clear invalidates every handle", clearInvalidatesEveryHandle},
        {"recycled slot starts from defaults", recycledSlotStartsFromDefaults},
        {"begin tick groups entities by kind", beginTickGroupsEntitiesByKind},
        {"reloading a sheet keeps animation ids stable", reloadingASheetKeepsAnimationIdsStable},
    });
}
