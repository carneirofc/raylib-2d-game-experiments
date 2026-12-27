#include "scene/SpatialGrid.hpp"
#include <algorithm>
#include <cmath>

namespace sc {

template <class Fn>
static void forEachCell(const SpatialGrid& g, const Rectangle& solid, Fn&& fn) {
    const CellRange range = gridCells(g, solid);
    for (int r = range.r0; r <= range.r1; ++r)
        for (int c = range.c0; c <= range.c1; ++c)
            fn(static_cast<std::size_t>(r) * g.cols + c);
}

void gridBuild(SpatialGrid& g, const Level& lv, float cellSize) {
    const float size = cellSize > 0.0f ? cellSize : 128.0f;
    g.invCellSize = 1.0f / size;

    // Bound the grid to the level's world extent, with a margin for the off-screen
    // side walls that sit at x = -32 and x = worldW.
    g.originX = -size;
    g.originY = -size;
    g.cols = std::max(1, static_cast<int>(std::ceil((lv.worldW + 2.0f * size) / size)));
    g.rows = std::max(1, static_cast<int>(std::ceil((lv.worldH + 2.0f * size) / size)));

    const std::size_t cellCount = static_cast<std::size_t>(g.cols) * g.rows;
    g.cellStart.assign(cellCount + 1, 0);
    for (const Rectangle& solid : lv.solids)
        forEachCell(g, solid, [&](std::size_t cell) { ++g.cellStart[cell + 1]; });
    for (std::size_t cell = 0; cell < cellCount; ++cell)
        g.cellStart[cell + 1] += g.cellStart[cell];

    g.cellItems.resize(g.cellStart.back());
    std::vector<std::uint32_t> cursor(g.cellStart.begin(), g.cellStart.end() - 1);
    for (std::size_t i = 0; i < lv.solids.size(); ++i)
        forEachCell(g, lv.solids[i], [&](std::size_t cell) {
            g.cellItems[cursor[cell]++] = static_cast<std::uint32_t>(i);
        });
}

} // namespace sc
