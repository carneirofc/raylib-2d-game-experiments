#pragma once
#include "scene/Level.hpp"
#include <raylib.h>
#include <cstdint>
#include <vector>

namespace sc {

// Uniform-grid broad-phase over the level's STATIC solids. Built once at load:
// each solid is bucketed into every cell its AABB overlaps. Collision then only
// tests the candidate solids in the cells an entity overlaps, turning the
// per-entity cost from O(allSolids) into O(fewLocalSolids).
struct SpatialGrid {
    float invCellSize = 1.0f / 128.0f;
    int   cols = 0, rows = 0;
    float originX = 0.0f, originY = 0.0f;  // world coords of cell (0,0)
    std::vector<std::uint32_t> cellStart;
    std::vector<std::uint32_t> cellItems;
};

struct CellRange {
    int c0, r0, c1, r1;
};

inline int gridClamp(int v, int count) { return v < 0 ? 0 : (v >= count ? count - 1 : v); }

inline CellRange gridCells(const SpatialGrid& g, Rectangle box) {
    const float x = (box.x - g.originX) * g.invCellSize;
    const float y = (box.y - g.originY) * g.invCellSize;
    return {
        gridClamp(static_cast<int>(x), g.cols),
        gridClamp(static_cast<int>(y), g.rows),
        gridClamp(static_cast<int>(x + box.width * g.invCellSize), g.cols),
        gridClamp(static_cast<int>(y + box.height * g.invCellSize), g.rows),
    };
}

// Bucket the level's solids. Safe to call again if the level changes.
void gridBuild(SpatialGrid& g, const Level& lv, float cellSize = 128.0f);

// Invoke fn(solidIndex) for the solids whose cells overlap `box`. A solid that
// spans several of those cells is reported once per cell: fn must be idempotent.
template <class Fn>
inline void gridQuery(const SpatialGrid& g, Rectangle box, Fn&& fn) {
    if (g.cellStart.empty()) return;
    const CellRange range = gridCells(g, box);
    for (int r = range.r0; r <= range.r1; ++r) {
        const std::uint32_t* start = &g.cellStart[static_cast<std::size_t>(r) * g.cols];
        for (int c = range.c0; c <= range.c1; ++c)
            for (std::uint32_t i = start[c]; i < start[c + 1]; ++i) fn(g.cellItems[i]);
    }
}

} // namespace sc
