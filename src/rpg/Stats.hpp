#pragma once
#include "systems/Control.hpp"
#include <array>
#include <cstdint>

namespace sc {

struct Bag;
struct Catalog;

enum Stat : std::uint8_t {
    STAT_RUN = 0,
    STAT_AIR_JUMPS,
    STAT_DASH_COOLDOWN,
    STAT_DAMAGE,
    STAT_LIGHT,
    STAT_COUNT,
};

inline constexpr std::array<const char*, STAT_COUNT> kStatNames{
    "run", "air_jumps", "dash_cooldown", "damage", "light",
};

struct Modifier {
    Stat  stat  = STAT_RUN;
    float add   = 0.0f;
    float scale = 1.0f;
};

struct PlayerStats {
    PlayerConfig motion{};
    int          bulletDamage = 10;
    float        lightRadius  = 0.0f;
};

PlayerStats statsWithGear(PlayerStats base, const Bag& bag, const Catalog& catalog);

} // namespace sc
