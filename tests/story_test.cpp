#include "check.hpp"
#include "scene/Campaign.hpp"
#include "scene/Conversation.hpp"
#include "scene/Quests.hpp"
#include <filesystem>
#include <fstream>
#include <vector>

using namespace sc;

static void storyScene(Scene& s) {
    check::flatScene(s);
    CHECK(sceneLoadContent(s, "assets/sprites/manifest.json"));
}

static const Choice* choiceNamed(const Scene& s, NodeId node, const std::string& start) {
    for (const Choice* c : conversationChoices(s, node))
        if (c->text.starts_with(start)) return c;
    return nullptr;
}

static bool rejects(const char* items) {
    const auto dir = std::filesystem::temp_directory_path() / "sidescroler_catalog_test";
    std::filesystem::create_directories(dir);
    std::ofstream(dir / "items.json") << items;
    std::ofstream(dir / "quests.json") << "[]";
    std::ofstream(dir / "dialogue.json") << R"({"npcs":[],"nodes":[]})";
    Catalog       catalog;
    AnimationBank bank;
    const bool    ok = catalogLoad(catalog, bank, dir.string());
    std::filesystem::remove_all(dir);
    return !ok;
}

static void brokenContentIsRejected() {
    CHECK(!rejects("[]"));
    CHECK(rejects("{"));
    CHECK(rejects(R"([{"id":"a","name":"A","kind":"hat"}])"));
    CHECK(rejects(R"([{"id":"a","name":"A","kind":"gear"},{"id":"a","name":"B","kind":"gear"}])"));
    CHECK(rejects(R"([{"id":"a","name":"A","kind":"consumable","use":[{"give":"ghost"}]}])"));
    CHECK(rejects(R"([{"id":"a","name":"A","kind":"consumable","use":[{"explode":1}]}])"));
}

static void everyDialogueNodeCanBeReached() {
    Scene s;
    storyScene(s);
    std::vector<bool>   seen(s.catalog.dialogue.size(), false);
    std::vector<NodeId> open;
    const auto visit = [&](NodeId node) {
        if (node == NO_NODE || seen[node]) return;
        seen[node] = true;
        open.push_back(node);
    };
    for (const NpcDef& npc : s.catalog.npcs) visit(npc.greet);
    for (const char* path : kCampaignLevels) {
        Level      level;
        LevelSpawn spawn;
        CHECK(levelLoad(level, spawn, path));
        visit(catalogNode(s.catalog, level.intro));
        visit(catalogNode(s.catalog, level.outro));
    }
    while (!open.empty()) {
        const DialogueNode& node = s.catalog.dialogue[open.back()];
        open.pop_back();
        CHECK(!node.text.empty());
        visit(node.to);
        for (const Redirect& r : node.redirects) visit(r.to);
        for (const Choice& c : node.choices) visit(c.to);
    }
    for (std::size_t i = 0; i < seen.size(); ++i) CHECK(seen[i]);
}

static void everyLevelReferenceResolves() {
    Scene s;
    storyScene(s);
    for (const char* path : kCampaignLevels) {
        Level      level;
        LevelSpawn spawn;
        CHECK(levelLoad(level, spawn, path));
        CHECK(!spawn.npcs.empty() && !spawn.items.empty());
        CHECK(catalogItem(s.catalog, spawn.goalItem) != NO_ID);
        CHECK(catalogNode(s.catalog, level.intro) != NO_NODE);
        for (const NamedSpawn& item : spawn.items) CHECK(catalogItem(s.catalog, item.id) != NO_ID);
        for (const NamedSpawn& npc : spawn.npcs) CHECK(catalogIndex(s.catalog.npcs, npc.id) >= 0);
        for (const EnemySpawn& enemy : spawn.enemies)
            CHECK(enemy.drop.empty() || catalogItem(s.catalog, enemy.drop) != NO_ID);
    }
}

static void talkingToMossaStartsTheQuest() {
    Scene s;
    storyScene(s);
    spawnNpc(s, {500.0f, 400.0f}, 0);
    check::ticks(s, 1);
    CHECK(s.nearNpc == 0);
    CHECK(s.talk == NO_NODE);
    s.input.buffer[ACTION_INTERACT] = s.input.bufferWindow;
    check::ticks(s, 1);
    CHECK(s.talk == s.catalog.npcs[0].greet);

    NodeId node = conversationEnter(s, s.talk);
    node = conversationPick(s, *choiceNamed(s, node, "The road"));
    conversationPick(s, *choiceNamed(s, node, "Deal"));
    const int quest = catalogIndex(s.catalog.quests, "clear_road");
    CHECK(s.run.adventure.quests[quest].status == QUEST_ACTIVE);
    CHECK(bagCount(s.run.adventure.bag, catalogItem(s.catalog, "glowcap")) == 2);
    CHECK(s.catalog.dialogue[conversationEnter(s, s.catalog.npcs[0].greet)].id == "mossa_waiting");
}

static void questsCountEventsAndPayOutOnce() {
    Scene s;
    storyScene(s);
    const int quest = catalogIndex(s.catalog.quests, "clear_road");
    const std::uint8_t feather = catalogItem(s.catalog, "cloud_feather");
    eventEmit(s.events, EVENT_ENEMY_DIED, {0.0f, 0.0f});
    questsUpdate(s);
    s.events.events.clear();
    CHECK(s.run.adventure.quests[quest].count == 0);
    questStart(s, static_cast<std::uint8_t>(quest));
    s.events.events.clear();
    for (int i = 0; i < 6; ++i) eventEmit(s.events, EVENT_ENEMY_DIED, {0.0f, 0.0f});
    questsUpdate(s);
    CHECK(s.run.adventure.quests[quest].status == QUEST_DONE);
    CHECK(bagCount(s.run.adventure.bag, feather) == 1);
}

static void tradesNeedEnoughCoins() {
    Scene s;
    storyScene(s);
    const NodeId pip = catalogNode(s.catalog, "pip");
    s.run.coins = 9;
    CHECK(choiceNamed(s, pip, "Trade") == nullptr);
    s.run.coins = 12;
    const Choice* trade = choiceNamed(s, pip, "Trade");
    CHECK(trade != nullptr);
    if (trade) conversationPick(s, *trade);
    CHECK(s.run.coins == 2);
    CHECK(choiceNamed(s, pip, "Trade") == nullptr);
}

static void theGateNeedsItsShard() {
    Scene s;
    storyScene(s);
    s.goalItem = catalogItem(s.catalog, "meadow_shard");
    spawnTrigger(s, {500.0f, 400.0f}, TRIGGER_GOAL);
    check::ticks(s, 5);
    CHECK(s.run.phase == RUN_PLAYING);
    CHECK(s.notices.size() == 1);
    bagAdd(s.run.adventure.bag, s.goalItem, 1, 1);
    check::ticks(s, 1);
    CHECK(s.run.phase == RUN_WON);
}

static void aCarrierThatFallsStillGivesUpItsShard() {
    Scene s;
    storyScene(s);
    const std::uint8_t shard = catalogItem(s.catalog, "meadow_shard");
    const EntityIndex  guard = spawnEnemy(s, {900.0f, 400.0f}, AI_GUARD, shard).index;
    worldPlace(s.world, guard, {900.0f, 5000.0f});
    check::ticks(s, 3);
    CHECK(bagCount(s.run.adventure.bag, shard) == 1);
}

static void adventureCarriesIntoTheNextLevel() {
    Scene s;
    storyScene(s);
    Adventure carried;
    bagAdd(carried.bag, catalogItem(s.catalog, "ember_core"), 1, 1);
    CHECK(sceneStartLevel(s, kCampaignLevels[1], carried));
    CHECK(bagCount(s.run.adventure.bag, catalogItem(s.catalog, "ember_core")) == 1);
    CHECK(sceneStartLevel(s, kCampaignLevels[0]));
    CHECK(bagCount(s.run.adventure.bag, catalogItem(s.catalog, "ember_core")) == 0);
}

int main() {
    return check::run({
        {"broken content is rejected", brokenContentIsRejected},
        {"every dialogue node can be reached", everyDialogueNodeCanBeReached},
        {"every level reference resolves", everyLevelReferenceResolves},
        {"talking to Mossa starts the quest", talkingToMossaStartsTheQuest},
        {"quests count events and pay out once", questsCountEventsAndPayOutOnce},
        {"trades need enough coins", tradesNeedEnoughCoins},
        {"the gate needs its shard", theGateNeedsItsShard},
        {"a carrier that falls still gives up its shard", aCarrierThatFallsStillGivesUpItsShard},
        {"adventure carries into the next level", adventureCarriesIntoTheNextLevel},
    });
}
