#include "check.hpp"
#include "rpg/SaveGame.hpp"
#include "scene/Commands.hpp"
#include <cmath>
#include <filesystem>
#include <fstream>

using namespace sc;

static void storyScene(Scene& s) {
    check::flatScene(s);
    CHECK(sceneLoadContent(s, "assets/sprites/manifest.json"));
}

static std::uint8_t put(Scene& s, const char* id, int count = 1) {
    const std::uint8_t item = catalogItem(s.catalog, id);
    CHECK(item != NO_ID);
    CHECK(bagAdd(s.run.adventure.bag, item, count, s.catalog.items[item].maxStack) == 0);
    return item;
}

static void order(Scene& s, Command command) {
    s.commands.pending.push_back(command);
    check::ticks(s, 1);
}

static void stacksFillBeforeNewSlotsAndReportLeftovers() {
    Bag bag;
    CHECK(bagAdd(bag, 1, 3, 5) == 0);
    CHECK(bagAdd(bag, 1, 4, 5) == 0);
    CHECK(bag.slots[0].count == 5 && bag.slots[1].count == 2);
    CHECK(bagAdd(bag, 1, 1000, 5) == 1000 - (Bag::kSlots * 5 - 7));
    CHECK(bagCount(bag, 1) == Bag::kSlots * 5);
}

static void removingIsAllOrNothing() {
    Bag bag;
    bagAdd(bag, 2, 7, 5);
    CHECK(!bagRemove(bag, 2, 8));
    CHECK(bagCount(bag, 2) == 7);
    CHECK(bagRemove(bag, 2, 6));
    CHECK(bagCount(bag, 2) == 1);
}

static void movingMergesOrSwaps() {
    Bag bag;
    bag.slots[0] = {1, 4, false};
    bag.slots[1] = {1, 3, false};
    bag.slots[2] = {2, 1, true};
    bagMove(bag, 0, 1, 5);
    CHECK(bag.slots[0].count == 2 && bag.slots[1].count == 5);
    bagMove(bag, 0, 2, 5);
    CHECK(bag.slots[0].item == 2 && bag.slots[0].equipped);
    CHECK(bag.slots[2].item == 1 && bag.slots[2].count == 2);
}

static void healingIsNotWastedAtFullHealth() {
    Scene s;
    storyScene(s);
    const std::uint8_t cap = put(s, "glowcap", 2);
    order(s, UseItem{0});
    CHECK(bagCount(s.run.adventure.bag, cap) == 2);
    s.world.health[s.playerEntity.index] = 30;
    order(s, UseItem{0});
    CHECK(bagCount(s.run.adventure.bag, cap) == 1);
    CHECK(s.world.health[s.playerEntity.index] == 70);
}

static void wornGearChangesStatsAndIsLimited() {
    Scene s;
    storyScene(s);
    put(s, "cloud_feather");
    put(s, "ember_core");
    put(s, "hare_slippers");
    for (int slot = 0; slot < 3; ++slot) order(s, UseItem{slot});
    CHECK(bagEquipped(s.run.adventure.bag) == Bag::kMaxEquipped);
    CHECK(s.stats.motion.airJumps == s.player.airJumps + 1);
    CHECK(s.stats.bulletDamage == s.combat.bulletDamage + 8);
    CHECK(s.stats.motion.runScale == 1.0f);
    order(s, UseItem{0});
    CHECK(s.stats.motion.airJumps == s.player.airJumps);
}

static void slippersSpeedUpOnlyThePlayer() {
    Scene s;
    storyScene(s);
    put(s, "hare_slippers");
    order(s, UseItem{0});
    const EntityIndex other = spawnEnemy(s, {1200.0f, 400.0f}, AI_PATROL).index;
    s.input.held[ACTION_RIGHT] = true;
    check::ticks(s, 1);
    CHECK(s.world.vel[s.playerEntity.index].x == s.player.moveSpeed * 1.25f);
    CHECK(std::fabs(s.world.vel[other].x) == s.player.moveSpeed * s.ai.patrolPace);
}

static void droppedItemsCanBePickedUpAgain() {
    Scene s;
    storyScene(s);
    const std::uint8_t cap = put(s, "glowcap");
    order(s, DropItem{0});
    CHECK(bagCount(s.run.adventure.bag, cap) == 0);
    s.input.held[ACTION_RIGHT] = true;
    check::ticks(s, 30);
    CHECK(bagCount(s.run.adventure.bag, cap) == 1);
}

static void questItemsCannotBeDropped() {
    Scene s;
    storyScene(s);
    const std::uint8_t shard = put(s, "meadow_shard");
    order(s, DropItem{0});
    CHECK(bagCount(s.run.adventure.bag, shard) == 1);
}

static void badCommandsAreIgnored() {
    Scene s;
    storyScene(s);
    for (const Command& c : {Command{UseItem{-1}}, Command{UseItem{99}}, Command{DropItem{3}},
                             Command{MoveItem{0, 400}}, Command{QuickUse{}}})
        order(s, c);
    CHECK(bagEquipped(s.run.adventure.bag) == 0);
}

static void rewindReturnsAUsedItem() {
    Scene s;
    storyScene(s);
    const std::uint8_t cap = put(s, "glowcap");
    s.world.health[s.playerEntity.index] = 30;
    check::ticks(s, 1);
    order(s, QuickUse{});
    CHECK(bagCount(s.run.adventure.bag, cap) == 0);
    s.input.held[ACTION_REWIND] = true;
    check::ticks(s, 1);
    CHECK(bagCount(s.run.adventure.bag, cap) == 1);
    CHECK(s.world.health[s.playerEntity.index] == 30);
}

static void savesRoundTripAndSurviveBadFiles() {
    Scene s;
    storyScene(s);
    put(s, "glowcap", 3);
    put(s, "ember_core");
    s.run.adventure.bag.slots[1].equipped = true;
    s.run.adventure.quests[1]             = {QUEST_ACTIVE, 2};
    adventureRaise(s.run.adventure, 0);

    const std::string path = (std::filesystem::temp_directory_path() / "sidescroler_save_test.json").string();
    CHECK(saveWrite({2, s.run.adventure}, s.catalog, path));
    const auto loaded = saveRead(s.catalog, path);
    CHECK(loaded.has_value());
    if (loaded) {
        CHECK(loaded->level == 2);
        CHECK(loaded->adventure.bag.slots[0].count == 3);
        CHECK(loaded->adventure.bag.slots[1].equipped);
        CHECK(loaded->adventure.quests[1].count == 2);
        CHECK(loaded->adventure.flags == s.run.adventure.flags);
    }
    for (const char* bad : {"", "{", "[]", R"({"version":99})", R"({"version":1,"level":"x"})"}) {
        std::ofstream(path) << bad;
        CHECK(!saveRead(s.catalog, path).has_value());
    }
    std::filesystem::remove(path);
    CHECK(!saveRead(s.catalog, path).has_value());
}

int main() {
    return check::run({
        {"stacks fill before new slots and report leftovers", stacksFillBeforeNewSlotsAndReportLeftovers},
        {"removing is all or nothing", removingIsAllOrNothing},
        {"moving merges or swaps", movingMergesOrSwaps},
        {"healing is not wasted at full health", healingIsNotWastedAtFullHealth},
        {"worn gear changes stats and is limited", wornGearChangesStatsAndIsLimited},
        {"slippers speed up only the player", slippersSpeedUpOnlyThePlayer},
        {"dropped items can be picked up again", droppedItemsCanBePickedUpAgain},
        {"quest items cannot be dropped", questItemsCannotBeDropped},
        {"bad commands are ignored", badCommandsAreIgnored},
        {"rewind returns a used item", rewindReturnsAUsedItem},
        {"saves round trip and survive bad files", savesRoundTripAndSurviveBadFiles},
    });
}
