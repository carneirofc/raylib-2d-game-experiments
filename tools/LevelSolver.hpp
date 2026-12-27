#pragma once
#include "scene/Rewind.hpp"
#include "scene/Scene.hpp"
#include <array>
#include <cstdint>
#include <queue>
#include <unordered_set>
#include <vector>

namespace sc {

struct Move {
    std::int8_t direction = 0;
    bool        hold      = false;
    bool        press     = false;
    bool        dash      = false;
};

inline constexpr int         kTicksPerMove    = 8;
inline constexpr std::size_t kSolverNodeLimit = 30000;

inline void applyMove(Scene& s, const Move& m) {
    s.input.held[ACTION_LEFT]  = m.direction < 0;
    s.input.held[ACTION_RIGHT] = m.direction > 0;
    s.input.held[ACTION_JUMP]  = m.hold;
    s.input.held[ACTION_FIRE]  = true;
    if (m.press) s.input.buffer[ACTION_JUMP] = s.input.bufferWindow;
    if (m.dash) s.input.buffer[ACTION_DASH] = s.input.bufferWindow;
}

struct SolverNode {
    Snapshot state;
    int      parent = -1;
    Move     move{};
};

struct SolverResult {
    bool              solved   = false;
    float             furthest = 0.0f;
    std::size_t       explored = 0;
    std::vector<Move> route;
};

inline std::uint64_t solverKey(const Scene& s, EntityIndex player) {
    const auto bucket = [](float v, float size) {
        return static_cast<std::uint64_t>(static_cast<std::int64_t>(v / size) & 0xFFFF);
    };
    const Vector2 p = s.world.pos[player];
    return bucket(p.x, 14.0f) | bucket(p.y + 2000.0f, 14.0f) << 16 |
           bucket(s.world.vel[player].y + 2000.0f, 180.0f) << 32 |
           static_cast<std::uint64_t>(s.motion.airJumps) << 48 |
           static_cast<std::uint64_t>(s.motion.dashCooldown <= 0.0f) << 52;
}

inline Snapshot solverSave(const Scene& s) { return {s.world, s.motion, s.run, s.clock}; }

inline void solverLoad(Scene& s, const Snapshot& state) {
    s.world  = state.world;
    s.motion = state.motion;
    s.run    = state.run;
    s.clock  = state.clock;
    inputReleaseAll(s.input);
}

inline std::vector<Move> solverRoute(const std::vector<SolverNode>& nodes, int last) {
    std::vector<Move> route;
    for (int i = last; nodes[i].parent >= 0; i = nodes[i].parent) route.insert(route.begin(), nodes[i].move);
    return route;
}

inline SolverResult solveLevel(Scene& s, std::size_t nodeLimit = kSolverNodeLimit) {
    constexpr std::array<Move, 7> kMoves{{
        {1, false, false, false}, {1, true, true, false}, {1, true, false, false}, {1, false, false, true},
        {0, true, true, false}, {-1, false, false, false}, {-1, true, true, false},
    }};
    const EntityIndex player = worldResolve(s.world, s.playerEntity);
    SolverResult      result;

    std::vector<SolverNode>                   nodes{{solverSave(s)}};
    std::unordered_set<std::uint64_t>         seen{solverKey(s, player)};
    std::priority_queue<std::pair<float, int>> frontier;
    frontier.push({0.0f, 0});

    while (!frontier.empty() && nodes.size() < nodeLimit) {
        const int current = frontier.top().second;
        frontier.pop();
        for (const Move& move : kMoves) {
            solverLoad(s, nodes[current].state);
            applyMove(s, move);
            for (int t = 0; t < kTicksPerMove && s.run.phase == RUN_PLAYING; ++t)
                sceneFixedUpdate(s, 1.0f / 60.0f);
            if (s.run.phase == RUN_DEAD) continue;

            const float x = s.world.pos[player].x;
            if (s.run.phase == RUN_PLAYING && !seen.insert(solverKey(s, player)).second) continue;
            nodes.push_back({solverSave(s), current, move});
            const int added = static_cast<int>(nodes.size()) - 1;
            result.furthest = x > result.furthest ? x : result.furthest;
            result.explored = nodes.size();
            if (s.run.phase == RUN_WON) {
                result.solved = true;
                result.route  = solverRoute(nodes, added);
                return result;
            }
            frontier.push({x + 0.25f * s.world.health[player], added});
        }
        nodes[current].state = {};
    }
    return result;
}

} // namespace sc
