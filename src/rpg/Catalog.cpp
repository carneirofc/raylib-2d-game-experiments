#include "rpg/Catalog.hpp"
#include <nlohmann/json.hpp>
#include <raylib.h>
#include <array>
#include <fstream>
#include <stdexcept>
#include <utility>

using nlohmann::json;

namespace sc {

namespace {

struct ContentError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

json readFile(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw ContentError("cannot open " + path);
    return json::parse(f);
}

template <std::size_t N>
std::uint8_t indexIn(const std::array<const char*, N>& names, const std::string& name) {
    for (std::size_t i = 0; i < N; ++i)
        if (name == names[i]) return static_cast<std::uint8_t>(i);
    throw ContentError("unknown name \"" + name + "\"");
}

template <class Def>
int require(const std::vector<Def>& defs, const std::string& id) {
    const int index = catalogIndex(defs, id);
    if (index < 0) throw ContentError("unknown reference \"" + id + "\"");
    return index;
}

template <class Def>
void declare(std::vector<Def>& defs, const json& list, std::size_t limit) {
    if (list.size() > limit) throw ContentError("too many definitions");
    for (const json& j : list) {
        Def def;
        def.id = j.at("id").get<std::string>();
        if (catalogIndex(defs, def.id) >= 0) throw ContentError("duplicate id \"" + def.id + "\"");
        defs.push_back(std::move(def));
    }
}

class Parser {
public:
    Parser(Catalog& catalog, const AnimationBank& bank) : c(catalog), bank(bank) {}

    void parse(const std::string& directory) {
        const json items  = readFile(directory + "/items.json");
        const json quests = readFile(directory + "/quests.json");
        const json story  = readFile(directory + "/dialogue.json");
        const json& npcs  = story.at("npcs");
        const json& nodes = story.at("nodes");

        declare(c.items, items, NO_ID);
        declare(c.quests, quests, Adventure::kMaxQuests);
        declare(c.npcs, npcs, NO_ID);
        declare(c.dialogue, nodes, NO_NODE);

        for (std::size_t i = 0; i < items.size(); ++i) fill(c.items[i], items[i]);
        for (std::size_t i = 0; i < quests.size(); ++i) fill(c.quests[i], quests[i]);
        for (std::size_t i = 0; i < npcs.size(); ++i) fill(c.npcs[i], npcs[i]);
        for (std::size_t i = 0; i < nodes.size(); ++i) fill(c.dialogue[i], nodes[i]);
    }

private:
    Catalog&             c;
    const AnimationBank& bank;

    std::uint8_t flag(const std::string& name) {
        for (std::size_t i = 0; i < c.flags.size(); ++i)
            if (c.flags[i] == name) return static_cast<std::uint8_t>(i);
        if (c.flags.size() == Adventure::kMaxFlags) throw ContentError("too many flags");
        c.flags.push_back(name);
        return static_cast<std::uint8_t>(c.flags.size() - 1);
    }

    std::uint8_t item(const json& j, const char* key) const {
        return static_cast<std::uint8_t>(require(c.items, j.at(key).get<std::string>()));
    }

    std::uint8_t quest(const json& j) const {
        return static_cast<std::uint8_t>(require(c.quests, j.at("quest").get<std::string>()));
    }

    NodeId target(const json& j) const {
        if (!j.contains("to")) return NO_NODE;
        return static_cast<NodeId>(require(c.dialogue, j.at("to").get<std::string>()));
    }

    Condition condition(const json& j) {
        static constexpr std::array<const char*, 3> kStatus{"unknown", "active", "done"};
        if (j.contains("has"))   return {CONDITION_HAS_ITEM, item(j, "has"), j.value("count", 1)};
        if (j.contains("flag"))  return {CONDITION_FLAG_UP, flag(j.at("flag")), 0};
        if (j.contains("not"))   return {CONDITION_FLAG_DOWN, flag(j.at("not")), 0};
        if (j.contains("coins")) return {CONDITION_COINS, NO_ID, j.at("coins").get<int>()};
        if (j.contains("quest")) return {CONDITION_QUEST_IS, quest(j), indexIn(kStatus, j.at("is"))};
        throw ContentError("unknown condition " + j.dump());
    }

    Effect effect(const json& j) {
        const float count = j.value("count", 1.0f);
        if (j.contains("give"))   return {EFFECT_GIVE, item(j, "give"), count};
        if (j.contains("take"))   return {EFFECT_TAKE, item(j, "take"), count};
        if (j.contains("flag"))   return {EFFECT_RAISE_FLAG, flag(j.at("flag")), 0.0f};
        if (j.contains("quest"))  return {EFFECT_START_QUEST, quest(j), 0.0f};
        if (j.contains("coins"))  return {EFFECT_COINS, NO_ID, j.at("coins").get<float>()};
        if (j.contains("heal"))   return {EFFECT_HEAL, NO_ID, j.at("heal").get<float>()};
        if (j.contains("rewind")) return {EFFECT_REWIND, NO_ID, j.at("rewind").get<float>()};
        if (j.contains("shield")) return {EFFECT_SHIELD, NO_ID, j.at("shield").get<float>()};
        throw ContentError("unknown effect " + j.dump());
    }

    std::vector<Condition> conditions(const json& j) {
        std::vector<Condition> all;
        for (const json& entry : j.value("if", json::array())) all.push_back(condition(entry));
        return all;
    }

    std::vector<Effect> effects(const json& j, const char* key) {
        std::vector<Effect> all;
        for (const json& entry : j.value(key, json::array())) all.push_back(effect(entry));
        return all;
    }

    void fill(ItemDef& def, const json& j) {
        static constexpr std::array<const char*, 3> kKinds{"consumable", "gear", "quest"};
        def.name        = j.at("name").get<std::string>();
        def.description = j.value("description", std::string{});
        def.kind        = static_cast<ItemKind>(indexIn(kKinds, j.at("kind")));
        def.maxStack    = j.value("stack", 1);
        def.anim        = bankAnimId(bank, j.value("sprite", std::string{}));
        def.effects     = effects(j, "use");
        for (const json& m : j.value("modifiers", json::array()))
            def.modifiers.push_back({static_cast<Stat>(indexIn(kStatNames, m.at("stat"))),
                                     m.value("add", 0.0f), m.value("scale", 1.0f)});
        if (def.maxStack < 1 || def.maxStack > 99) throw ContentError("bad stack size for " + def.id);
    }

    void fill(QuestDef& def, const json& j) {
        def.title   = j.at("title").get<std::string>();
        def.hint    = j.value("hint", std::string{});
        def.event   = static_cast<EventType>(indexIn(kEventNames, j.at("event")));
        def.count   = j.value("count", 1);
        def.rewards = effects(j, "rewards");
        if (def.count < 1 || def.count > 255) throw ContentError("bad count for " + def.id);
    }

    void fill(NpcDef& def, const json& j) {
        def.name  = j.at("name").get<std::string>();
        def.anim  = bankAnimId(bank, j.value("sprite", std::string{}));
        def.greet = static_cast<NodeId>(require(c.dialogue, j.at("greet").get<std::string>()));
    }

    void fill(DialogueNode& node, const json& j) {
        node.speaker = j.value("speaker", std::string{});
        node.text    = j.value("text", std::string{});
        node.effects = effects(j, "do");
        node.to      = target(j);
        for (const json& r : j.value("redirect", json::array()))
            node.redirects.push_back({conditions(r), target(r)});
        for (const json& choice : j.value("choices", json::array()))
            node.choices.push_back({choice.at("text").get<std::string>(), conditions(choice),
                                    effects(choice, "do"), target(choice)});
    }
};

} // namespace

bool catalogLoad(Catalog& out, const AnimationBank& bank, const std::string& directory) {
    Catalog loaded;
    try {
        Parser(loaded, bank).parse(directory);
    } catch (const json::exception& e) {
        TraceLog(LOG_WARNING, "catalog: bad data in %s: %s", directory.c_str(), e.what());
        return false;
    } catch (const ContentError& e) {
        TraceLog(LOG_WARNING, "catalog: %s in %s", e.what(), directory.c_str());
        return false;
    }
    out = std::move(loaded);
    return true;
}

} // namespace sc
