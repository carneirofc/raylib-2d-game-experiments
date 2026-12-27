#include "systems/Input.hpp"
#include <raylib.h>

namespace sc {

InputBindings defaultBindings() {
    InputBindings b{}; // all slots zero (KEY_NULL = unused)
    b.keys[ACTION_LEFT][0]  = KEY_A;     b.keys[ACTION_LEFT][1]  = KEY_LEFT;
    b.keys[ACTION_RIGHT][0] = KEY_D;     b.keys[ACTION_RIGHT][1] = KEY_RIGHT;
    b.keys[ACTION_JUMP][0]  = KEY_SPACE; b.keys[ACTION_JUMP][1]  = KEY_W; b.keys[ACTION_JUMP][2] = KEY_UP;
    b.keys[ACTION_FIRE][0]  = KEY_J;     b.keys[ACTION_FIRE][1]  = KEY_LEFT_CONTROL;
    b.keys[ACTION_DASH][0]  = KEY_LEFT_SHIFT; b.keys[ACTION_DASH][1] = KEY_K;
    b.keys[ACTION_REWIND][0] = KEY_R;
    b.keys[ACTION_INTERACT][0]  = KEY_E;
    b.keys[ACTION_QUICK_USE][0] = KEY_Q;
    return b;
}

void inputSample(InputState& in, const InputBindings& binds) {
    // One pass over the bindings: record held level-state, and re-arm an action's
    // buffer the instant any of its keys goes down. IsKeyPressed gives the edge at
    // frame rate, so a press can never fall between two fixed steps.
    for (int a = 0; a < ACTION_COUNT; ++a) {
        bool down = false, pressed = false;
        for (int k = 0; k < MAX_KEYS_PER_ACTION; ++k) {
            const int key = binds.keys[a][k];
            if (key == 0) continue;               // empty slot
            if (IsKeyDown(key))    down = true;
            if (IsKeyPressed(key)) pressed = true; // edge this frame
        }
        in.held[a] = down;
        if (pressed) in.buffer[a] = in.bufferWindow; // latch the press
    }
}

void inputStep(InputState& in, float dt) {
    // Decay buffers in sim time. Aging only advances on real steps, so on a
    // high-refresh display a press waits (never dropped) until a step runs, then
    // gets its full window.
    for (int a = 0; a < ACTION_COUNT; ++a)
        if (in.buffer[a] > 0.0f) {
            in.buffer[a] -= dt;
            if (in.buffer[a] < 0.0f) in.buffer[a] = 0.0f;
        }
}

} // namespace sc
