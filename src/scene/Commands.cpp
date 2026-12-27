#include "scene/Commands.hpp"
#include "scene/Effects.hpp"
#include "scene/Scene.hpp"
#include "scene/Spawn.hpp"
#include <algorithm>
#include <utility>

namespace sc {

namespace {

constexpr float kThrow = 52.0f;

bool validSlot(const Bag& bag, int slot) {
    return slot >= 0 && slot < Bag::kSlots && bag.slots[slot].item != NO_ID;
}

struct Executor {
    Scene& s;

    Bag&    bag() const { return s.run.adventure.bag; }
    Vector2 feet() const {
        const EntityIndex player = worldResolve(s.world, s.playerEntity);
        if (player == INVALID_INDEX) return s.run.respawn;
        const Rectangle body = worldBox(s.world, player);
        return {body.x + body.width * 0.5f, body.y + body.height};
    }
    float facing() const {
        const EntityIndex player = worldResolve(s.world, s.playerEntity);
        return player != INVALID_INDEX && (s.world.flags[player] & FLAG_FLIP_X) ? -1.0f : 1.0f;
    }
    void deny(const std::string& reason) const {
        sceneNotify(s, reason);
        eventEmit(s.events, EVENT_DENIED, feet());
    }

    void toggleGear(ItemStack& slot, const ItemDef& def) const {
        if (!slot.equipped && bagEquipped(bag()) >= Bag::kMaxEquipped) {
            deny("You can wear two things at most");
            return;
        }
        slot.equipped = !slot.equipped;
        sceneNotify(s, (slot.equipped ? "Wearing " : "Took off ") + def.name);
        eventEmit(s.events, EVENT_ITEM_USED, feet());
    }

    void consume(int slot, const ItemDef& def) const {
        const bool useful = std::any_of(def.effects.begin(), def.effects.end(),
                                        [&](const Effect& e) { return effectUseful(s, e); });
        if (!useful) {
            deny("You don't need " + def.name + " right now");
            return;
        }
        bagTakeOne(bag(), slot);
        sceneNotify(s, "Used " + def.name);
        eventEmit(s.events, EVENT_ITEM_USED, feet());
        effectsApply(s, def.effects);
    }

    void operator()(const UseItem& c) const {
        if (!validSlot(bag(), c.slot)) return;
        ItemStack&     slot = bag().slots[c.slot];
        const ItemDef& def  = s.catalog.items[slot.item];
        switch (def.kind) {
            case ITEM_CONSUMABLE: consume(c.slot, def); break;
            case ITEM_GEAR:       toggleGear(slot, def); break;
            case ITEM_QUEST:      deny(def.name + " hums, but does nothing yet"); break;
        }
    }

    void operator()(const MoveItem& c) const {
        if (!validSlot(bag(), c.from) || c.to < 0 || c.to >= Bag::kSlots) return;
        bagMove(bag(), c.from, c.to, s.catalog.items[bag().slots[c.from].item].maxStack);
    }

    void operator()(const DropItem& c) const {
        if (!validSlot(bag(), c.slot)) return;
        const std::uint8_t item = bag().slots[c.slot].item;
        if (s.catalog.items[item].kind == ITEM_QUEST) {
            deny("Better keep that");
            return;
        }
        bagTakeOne(bag(), c.slot);
        const Vector2 at  = feet();
        spawnItem(s, {at.x + facing() * kThrow, at.y}, item);
    }

    void operator()(const QuickUse&) const {
        for (int i = 0; i < Bag::kSlots; ++i) {
            if (!validSlot(bag(), i)) continue;
            const ItemDef& def = s.catalog.items[bag().slots[i].item];
            if (def.kind != ITEM_CONSUMABLE) continue;
            consume(i, def);
            return;
        }
        deny("Nothing to use");
    }
};

} // namespace

void commandsRun(Scene& s) {
    std::vector<Command> batch;
    batch.swap(s.commands.pending);
    for (const Command& command : batch) std::visit(Executor{s}, command);
}

} // namespace sc
