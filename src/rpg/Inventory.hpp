#pragma once
#include <array>
#include <cstdint>

namespace sc {

inline constexpr std::uint8_t NO_ID = 0xFF;

struct ItemStack {
    std::uint8_t item     = NO_ID;
    std::uint8_t count    = 0;
    bool         equipped = false;
};

struct Bag {
    static constexpr int kSlots       = 12;
    static constexpr int kMaxEquipped = 2;

    std::array<ItemStack, kSlots> slots{};
};

int bagCount(const Bag& bag, std::uint8_t item);

int bagEquipped(const Bag& bag);

int bagAdd(Bag& bag, std::uint8_t item, int count, int maxStack);

bool bagRemove(Bag& bag, std::uint8_t item, int count);

void bagTakeOne(Bag& bag, int slot);

void bagMove(Bag& bag, int from, int to, int maxStack);

} // namespace sc
