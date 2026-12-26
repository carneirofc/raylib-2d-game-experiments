#include "rpg/SaveGame.hpp"
#include <nlohmann/json.hpp>
#include <raylib.h>
#include <algorithm>
#include <filesystem>
#include <fstream>

using nlohmann::json;

namespace sc {

namespace {

constexpr int kVersion = 1;

json encode(const SaveGame& save, const Catalog& catalog) {
    json bag = json::array(), flags = json::array(), quests = json::array();
    for (std::size_t i = 0; i < save.adventure.bag.slots.size(); ++i) {
        const ItemStack& slot = save.adventure.bag.slots[i];
        if (slot.item >= catalog.items.size()) continue;
        bag.push_back({{"slot", i}, {"item", catalog.items[slot.item].id},
                       {"count", slot.count}, {"equipped", slot.equipped}});
    }
    for (std::size_t i = 0; i < catalog.flags.size(); ++i)
        if (adventureFlag(save.adventure, static_cast<std::uint8_t>(i))) flags.push_back(catalog.flags[i]);
    for (std::size_t i = 0; i < catalog.quests.size(); ++i) {
        const QuestProgress& quest = save.adventure.quests[i];
        if (quest.status != QUEST_UNKNOWN)
            quests.push_back({{"id", catalog.quests[i].id}, {"done", quest.status == QUEST_DONE},
                              {"count", quest.count}});
    }
    return {{"version", kVersion}, {"level", save.level}, {"bag", bag}, {"flags", flags}, {"quests", quests}};
}

void decodeBag(Bag& bag, const json& list, const Catalog& catalog) {
    for (const json& j : list) {
        const int slot = j.at("slot").get<int>();
        const int item = catalogIndex(catalog.items, j.at("item").get<std::string>());
        if (slot < 0 || slot >= Bag::kSlots || item < 0) continue;
        const ItemDef& def   = catalog.items[item];
        const int      count = std::clamp(j.at("count").get<int>(), 1, def.maxStack);
        const bool     worn  = def.kind == ITEM_GEAR && j.value("equipped", false) &&
                               bagEquipped(bag) < Bag::kMaxEquipped;
        bag.slots[slot] = {static_cast<std::uint8_t>(item), static_cast<std::uint8_t>(count), worn};
    }
}

SaveGame decode(const json& j, const Catalog& catalog) {
    SaveGame save;
    save.level = j.at("level").get<std::size_t>();
    decodeBag(save.adventure.bag, j.at("bag"), catalog);
    for (const json& name : j.at("flags")) {
        const auto it = std::find(catalog.flags.begin(), catalog.flags.end(), name.get<std::string>());
        if (it != catalog.flags.end())
            adventureRaise(save.adventure, static_cast<std::uint8_t>(it - catalog.flags.begin()));
    }
    for (const json& q : j.at("quests")) {
        const int id = catalogIndex(catalog.quests, q.at("id").get<std::string>());
        if (id < 0) continue;
        const int count = std::clamp(q.at("count").get<int>(), 0, catalog.quests[id].count);
        save.adventure.quests[id] = {q.at("done").get<bool>() ? QUEST_DONE : QUEST_ACTIVE,
                                     static_cast<std::uint8_t>(count)};
    }
    return save;
}

} // namespace

bool saveWrite(const SaveGame& save, const Catalog& catalog, const std::string& path) {
    const std::string pending = path + ".tmp";
    {
        std::ofstream f(pending);
        f << encode(save, catalog).dump(2) << '\n';
        if (!f) return false;
    }
    std::error_code failure;
    std::filesystem::rename(pending, path, failure);
    if (failure) TraceLog(LOG_WARNING, "save: cannot write %s: %s", path.c_str(), failure.message().c_str());
    return !failure;
}

std::optional<SaveGame> saveRead(const Catalog& catalog, const std::string& path) {
    std::ifstream f(path);
    if (!f) return std::nullopt;
    try {
        const json j = json::parse(f);
        if (j.at("version").get<int>() != kVersion) return std::nullopt;
        return decode(j, catalog);
    } catch (const json::exception& e) {
        TraceLog(LOG_WARNING, "save: bad data in %s: %s", path.c_str(), e.what());
        return std::nullopt;
    }
}

} // namespace sc
