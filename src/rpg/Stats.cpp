#include "rpg/Stats.hpp"
#include "rpg/Catalog.hpp"
#include "rpg/Inventory.hpp"
#include <cmath>

namespace sc {

static float modified(float value, const Modifier& m) { return (value + m.add) * m.scale; }
static int   modified(int value, const Modifier& m) {
    return static_cast<int>(std::lround(modified(static_cast<float>(value), m)));
}

static void apply(PlayerStats& stats, const Modifier& m) {
    const auto change = [&](auto& value) { value = modified(value, m); };
    switch (m.stat) {
        case STAT_RUN:           change(stats.motion.runScale); break;
        case STAT_AIR_JUMPS:     change(stats.motion.airJumps); break;
        case STAT_DASH_COOLDOWN: change(stats.motion.dashCooldown); break;
        case STAT_DAMAGE:        change(stats.bulletDamage); break;
        case STAT_LIGHT:         change(stats.lightRadius); break;
        case STAT_COUNT:         break;
    }
}

PlayerStats statsWithGear(PlayerStats base, const Bag& bag, const Catalog& catalog) {
    for (const ItemStack& slot : bag.slots) {
        if (!slot.equipped || slot.item >= catalog.items.size()) continue;
        for (const Modifier& m : catalog.items[slot.item].modifiers) apply(base, m);
    }
    return base;
}

} // namespace sc
