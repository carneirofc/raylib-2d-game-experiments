#pragma once
#include "scene/RunState.hpp"
#include "systems/Control.hpp"
#include "world/World.hpp"
#include <cstddef>
#include <vector>

namespace sc {

struct Snapshot {
    World        world;
    PlayerMotion motion;
    RunState     run;
    float        clock = 0.0f;
};

struct RewindBuffer {
    static constexpr std::size_t kTicks       = 300;
    static constexpr std::size_t kMaxEntities = 1024;

    std::vector<Snapshot> ring;
    std::size_t           next  = 0;
    std::size_t           count = 0;
};

void rewindClear(RewindBuffer& r);

inline bool rewindSupports(const World& w) { return w.aliveCount <= RewindBuffer::kMaxEntities; }

Snapshot& rewindPushSlot(RewindBuffer& r);

const Snapshot* rewindPop(RewindBuffer& r);

} // namespace sc
