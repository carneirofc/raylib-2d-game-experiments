#pragma once
#include <raylib.h>

namespace sc {

struct SfxPatch {
    float startHz = 440.0f;
    float endHz   = 440.0f;
    float seconds = 0.1f;
    float noise   = 0.0f;
    float volume  = 0.3f;
};

Wave synthesizeWave(const SfxPatch& patch);

} // namespace sc
