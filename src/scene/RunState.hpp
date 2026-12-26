#pragma once
#include "rpg/Adventure.hpp"
#include "world/Alarm.hpp"
#include <raylib.h>
#include <cstdint>

namespace sc {

enum RunPhase : std::uint8_t { RUN_PLAYING = 0, RUN_DEAD, RUN_WON };

struct RunState {
    RunPhase phase      = RUN_PLAYING;
    int      coins      = 0;
    int      coinsTotal = 0;
    int      kills      = 0;
    int      deaths     = 0;
    int      score      = 0;
    int      combo      = 0;
    float    comboLeft  = 0.0f;
    float    elapsed    = 0.0f;
    Vector2  respawn    = {0.0f, 0.0f};
    Alarm    alarm{};
    Adventure adventure{};
};

} // namespace sc
