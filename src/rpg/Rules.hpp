#pragma once
#include "rpg/Adventure.hpp"
#include <algorithm>
#include <cstdint>
#include <vector>

namespace sc {

enum ConditionKind : std::uint8_t {
    CONDITION_HAS_ITEM = 0,
    CONDITION_FLAG_UP,
    CONDITION_FLAG_DOWN,
    CONDITION_COINS,
    CONDITION_QUEST_IS,
};

struct Condition {
    ConditionKind kind   = CONDITION_FLAG_UP;
    std::uint8_t  id     = NO_ID;
    int           amount = 0;
};

enum EffectKind : std::uint8_t {
    EFFECT_GIVE = 0,
    EFFECT_TAKE,
    EFFECT_RAISE_FLAG,
    EFFECT_START_QUEST,
    EFFECT_COINS,
    EFFECT_HEAL,
    EFFECT_REWIND,
    EFFECT_SHIELD,
    EFFECT_COUNT,
};

struct Effect {
    EffectKind   kind   = EFFECT_RAISE_FLAG;
    std::uint8_t id     = NO_ID;
    float        amount = 0.0f;
};

inline bool conditionHolds(const Condition& c, const Adventure& a, int coins) {
    switch (c.kind) {
        case CONDITION_HAS_ITEM:  return bagCount(a.bag, c.id) >= c.amount;
        case CONDITION_FLAG_UP:   return adventureFlag(a, c.id);
        case CONDITION_FLAG_DOWN: return !adventureFlag(a, c.id);
        case CONDITION_COINS:     return coins >= c.amount;
        case CONDITION_QUEST_IS:  return a.quests[c.id].status == c.amount;
    }
    return false;
}

inline bool conditionsHold(const std::vector<Condition>& all, const Adventure& a, int coins) {
    return std::all_of(all.begin(), all.end(),
                       [&](const Condition& c) { return conditionHolds(c, a, coins); });
}

} // namespace sc
