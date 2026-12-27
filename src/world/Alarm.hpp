#pragma once
#include <raylib.h>

namespace sc {

struct Alarm {
    Vector2 at       = {0.0f, 0.0f};
    float   timeLeft = 0.0f;
};

} // namespace sc
