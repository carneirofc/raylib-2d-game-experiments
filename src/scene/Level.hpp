#pragma once
#include "scene/TileMap.hpp"
#include <raylib.h>
#include <string>
#include <vector>

namespace sc {

// The level is a list of solid rectangles in world pixels, plus an optional tile
// map that only affects how they look. Owned by the
// scene. Collision resolves entity AABBs against these (broad-phased by the
// SpatialGrid); rendering draws them for visualization.
struct Level {
    std::string            name;
    std::vector<Rectangle> solids;
    TileMap                tiles;
    float worldW = 0.0f;
    float worldH = 0.0f;
    Vector3     ambient = {1.0f, 1.0f, 1.0f};
    std::string intro;
    std::string outro;
};

inline void levelAddSolid(Level& lv, Rectangle r) { lv.solids.push_back(r); }

// Draw the solids (debug / level visualization).
void levelDraw(const Level& lv, Color color);

} // namespace sc
