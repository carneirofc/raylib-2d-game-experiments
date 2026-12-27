#pragma once
#include "rpg/Inventory.hpp"
#include <array>
#include <cstdint>

namespace sc {

enum QuestStatus : std::uint8_t { QUEST_UNKNOWN = 0, QUEST_ACTIVE, QUEST_DONE };

struct QuestProgress {
    QuestStatus  status = QUEST_UNKNOWN;
    std::uint8_t count  = 0;
};

struct Adventure {
    static constexpr int kMaxQuests = 8;
    static constexpr int kMaxFlags  = 64;

    Bag                                   bag;
    std::uint64_t                         flags = 0;
    std::array<QuestProgress, kMaxQuests> quests{};
};

inline bool adventureFlag(const Adventure& a, std::uint8_t flag) { return a.flags >> flag & 1u; }
inline void adventureRaise(Adventure& a, std::uint8_t flag) { a.flags |= std::uint64_t{1} << flag; }

} // namespace sc
