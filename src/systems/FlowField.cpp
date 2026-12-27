#include "systems/FlowField.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace sc {

namespace {

int cellAt(const FlowField& f, Vector2 p) {
    const int c = std::clamp(static_cast<int>(std::floor(p.x / f.cellSize)), 0, f.cols - 1);
    const int r = std::clamp(static_cast<int>(std::floor(p.y / f.cellSize)), 0, f.rows - 1);
    return r * f.cols + c;
}

template <class Fn>
void forEachOpenNeighbor(const FlowField& f, int cell, Fn&& fn) {
    constexpr std::array<std::array<int, 2>, 4> kSteps{{{1, 0}, {-1, 0}, {0, 1}, {0, -1}}};
    const int c = cell % f.cols;
    const int r = cell / f.cols;
    for (const auto& [dc, dr] : kSteps) {
        const int nc = c + dc;
        const int nr = r + dr;
        if (nc < 0 || nr < 0 || nc >= f.cols || nr >= f.rows) continue;
        const int next = nr * f.cols + nc;
        if (!f.blocked[next]) fn(next);
    }
}

} // namespace

void flowInit(FlowField& f, const Level& level) {
    constexpr float kTouch = 1.0f;
    f.cellSize = level.tiles.cols > 0 ? level.tiles.tileSize : 36.0f;
    f.cols     = std::max(1, static_cast<int>(std::ceil(level.worldW / f.cellSize)));
    f.rows     = std::max(1, static_cast<int>(std::ceil(level.worldH / f.cellSize)));
    f.goal     = -1;
    f.blocked.assign(static_cast<std::size_t>(f.cols) * f.rows, false);
    f.distance.assign(f.blocked.size(), FlowField::kUnreached);

    for (const Rectangle& solid : level.solids) {
        const int c0 = std::max(0, static_cast<int>(std::floor((solid.x + kTouch) / f.cellSize)));
        const int r0 = std::max(0, static_cast<int>(std::floor((solid.y + kTouch) / f.cellSize)));
        const int c1 = std::min(f.cols - 1, static_cast<int>(std::floor((solid.x + solid.width - kTouch) / f.cellSize)));
        const int r1 = std::min(f.rows - 1, static_cast<int>(std::floor((solid.y + solid.height - kTouch) / f.cellSize)));
        for (int r = r0; r <= r1; ++r)
            for (int c = c0; c <= c1; ++c) f.blocked[static_cast<std::size_t>(r) * f.cols + c] = true;
    }
}

void flowToward(FlowField& f, Vector2 target) {
    if (f.blocked.empty()) return;
    const int goal = cellAt(f, target);
    if (goal == f.goal) return;
    f.goal = goal;

    std::fill(f.distance.begin(), f.distance.end(), FlowField::kUnreached);
    f.frontier.assign(1, goal);
    f.distance[goal] = 0;
    for (std::size_t head = 0; head < f.frontier.size(); ++head) {
        const int           cell = f.frontier[head];
        const std::uint16_t next = static_cast<std::uint16_t>(f.distance[cell] + 1);
        if (next > FlowField::kReach) break;
        forEachOpenNeighbor(f, cell, [&](int neighbor) {
            if (f.distance[neighbor] != FlowField::kUnreached) return;
            f.distance[neighbor] = next;
            f.frontier.push_back(neighbor);
        });
    }
}

Vector2 flowDirection(const FlowField& f, Vector2 from) {
    if (f.blocked.empty()) return {0.0f, 0.0f};
    const int     here = cellAt(f, from);
    int           best = here;
    forEachOpenNeighbor(f, here, [&](int neighbor) {
        if (f.distance[neighbor] < f.distance[best]) best = neighbor;
    });
    if (best == here) return {0.0f, 0.0f};
    const Vector2 center{(static_cast<float>(best % f.cols) + 0.5f) * f.cellSize,
                         (static_cast<float>(best / f.cols) + 0.5f) * f.cellSize};
    const Vector2 d{center.x - from.x, center.y - from.y};
    const float   length = std::sqrt(d.x * d.x + d.y * d.y);
    return length > 0.0f ? Vector2{d.x / length, d.y / length} : Vector2{0.0f, 0.0f};
}

} // namespace sc
