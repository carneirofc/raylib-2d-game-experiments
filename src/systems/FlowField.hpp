#pragma once
#include "scene/Level.hpp"
#include <raylib.h>
#include <cstdint>
#include <vector>

namespace sc {

struct FlowField {
    static constexpr std::uint16_t kUnreached = 0xFFFF;
    static constexpr std::uint16_t kReach     = 48;

    float                      cellSize = 36.0f;
    int                        cols     = 0;
    int                        rows     = 0;
    int                        goal     = -1;
    std::vector<bool>          blocked;
    std::vector<std::uint16_t> distance;
    std::vector<int>           frontier;
};

void flowInit(FlowField& f, const Level& level);

void flowToward(FlowField& f, Vector2 target);

Vector2 flowDirection(const FlowField& f, Vector2 from);

} // namespace sc
