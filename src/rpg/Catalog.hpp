#pragma once
#include "gfx/AnimationBank.hpp"
#include "rpg/Rules.hpp"
#include "rpg/Stats.hpp"
#include "world/Events.hpp"
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace sc {

using NodeId = std::uint16_t;
inline constexpr NodeId NO_NODE = 0xFFFF;

enum ItemKind : std::uint8_t { ITEM_CONSUMABLE = 0, ITEM_GEAR, ITEM_QUEST };

struct ItemDef {
    std::string           id;
    std::string           name;
    std::string           description;
    ItemKind              kind     = ITEM_CONSUMABLE;
    int                   maxStack = 1;
    int                   anim     = -1;
    std::vector<Effect>   effects;
    std::vector<Modifier> modifiers;
};

struct NpcDef {
    std::string id;
    std::string name;
    int         anim  = -1;
    NodeId      greet = NO_NODE;
};

struct QuestDef {
    std::string         id;
    std::string         title;
    std::string         hint;
    EventType           event = EVENT_ENEMY_DIED;
    int                 count = 1;
    std::vector<Effect> rewards;
};

struct Redirect {
    std::vector<Condition> when;
    NodeId                 to = NO_NODE;
};

struct Choice {
    std::string            text;
    std::vector<Condition> when;
    std::vector<Effect>    effects;
    NodeId                 to = NO_NODE;
};

struct DialogueNode {
    std::string           id;
    std::string           speaker;
    std::string           text;
    std::vector<Redirect> redirects;
    std::vector<Effect>   effects;
    std::vector<Choice>   choices;
    NodeId                to = NO_NODE;
};

struct Catalog {
    std::vector<ItemDef>      items;
    std::vector<NpcDef>       npcs;
    std::vector<QuestDef>     quests;
    std::vector<DialogueNode> dialogue;
    std::vector<std::string>  flags;
};

bool catalogLoad(Catalog& out, const AnimationBank& bank, const std::string& directory);

template <class Def>
int catalogIndex(const std::vector<Def>& defs, std::string_view id) {
    for (std::size_t i = 0; i < defs.size(); ++i)
        if (defs[i].id == id) return static_cast<int>(i);
    return -1;
}

inline std::uint8_t catalogItem(const Catalog& c, std::string_view id) {
    return static_cast<std::uint8_t>(catalogIndex(c.items, id));
}

inline NodeId catalogNode(const Catalog& c, std::string_view id) {
    return static_cast<NodeId>(catalogIndex(c.dialogue, id));
}

} // namespace sc
