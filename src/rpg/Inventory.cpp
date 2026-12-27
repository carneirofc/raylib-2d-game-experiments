#include "rpg/Inventory.hpp"
#include <algorithm>
#include <utility>

namespace sc {

static int pour(ItemStack& into, std::uint8_t item, int count, int maxStack) {
    const int moved = std::clamp(maxStack - into.count, 0, count);
    if (moved == 0) return 0;
    into.item  = item;
    into.count = static_cast<std::uint8_t>(into.count + moved);
    return moved;
}

int bagCount(const Bag& bag, std::uint8_t item) {
    int total = 0;
    for (const ItemStack& slot : bag.slots)
        if (slot.item == item) total += slot.count;
    return total;
}

int bagEquipped(const Bag& bag) {
    return static_cast<int>(std::count_if(bag.slots.begin(), bag.slots.end(),
                                          [](const ItemStack& slot) { return slot.equipped; }));
}

int bagAdd(Bag& bag, std::uint8_t item, int count, int maxStack) {
    for (ItemStack& slot : bag.slots)
        if (slot.item == item) count -= pour(slot, item, count, maxStack);
    for (ItemStack& slot : bag.slots)
        if (slot.item == NO_ID) count -= pour(slot, item, count, maxStack);
    return count;
}

bool bagRemove(Bag& bag, std::uint8_t item, int count) {
    if (bagCount(bag, item) < count) return false;
    for (int i = Bag::kSlots - 1; i >= 0; --i)
        while (count > 0 && bag.slots[i].item == item) {
            bagTakeOne(bag, i);
            --count;
        }
    return true;
}

void bagTakeOne(Bag& bag, int slot) {
    ItemStack& stack = bag.slots[slot];
    if (stack.item == NO_ID) return;
    if (--stack.count == 0) stack = {};
}

void bagMove(Bag& bag, int from, int to, int maxStack) {
    if (from == to) return;
    ItemStack& source = bag.slots[from];
    ItemStack& target = bag.slots[to];
    if (source.item == NO_ID) return;
    if (source.item != target.item) {
        std::swap(source, target);
        return;
    }
    source.count = static_cast<std::uint8_t>(source.count - pour(target, source.item, source.count, maxStack));
    if (source.count == 0) source = {};
}

} // namespace sc
