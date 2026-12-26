#pragma once
#include "scene/Level.hpp"
#include "world/Components.hpp"
#include <raylib.h>
#include <cstdint>
#include <string>
#include <vector>

namespace sc {

// One enemy placement from the level file: where, and which brain.
struct EnemySpawn {
    Vector2      feet{};
    std::uint8_t behavior = 0; // AIBehavior; resolved from the "type" string
    std::string  drop{};       // item id released on death
};

struct TriggerSpawn {
    Vector2     feet{};
    TriggerKind kind = TRIGGER_COIN;
};

struct NamedSpawn {
    Vector2     feet{};
    std::string id;
};

// Parsed bootstrap parameters that live alongside the geometry in a level file.
struct LevelSpawn {
    Vector2                   player   = {116.0f, 132.0f}; // feet, bottom-center
    int                       crowd    = 0;
    std::vector<EnemySpawn>   enemies;
    std::vector<TriggerSpawn> triggers;
    std::vector<NamedSpawn>   items;
    std::vector<NamedSpawn>   npcs;
    std::string               goalItem;
    float                     cellSize = 128.0f;
};

// Load a level's world bounds, solids, and spawn parameters from a JSON file.
// Returns false (and leaves outputs untouched) if the file can't be read/parsed.
bool levelLoad(Level& out, LevelSpawn& spawn, const char* path);

} // namespace sc
