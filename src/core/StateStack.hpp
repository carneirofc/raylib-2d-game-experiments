#pragma once
#include "core/GameState.hpp"
#include <functional>
#include <utility>
#include <vector>

namespace sc {

struct StateStack {
    std::vector<GameState>             states;
    std::vector<std::function<void()>> pending;
};

inline void stackPop(StateStack& s) {
    if (s.states.empty()) return;
    if (s.states.back().onExit) s.states.back().onExit();
    s.states.pop_back();
}

inline void stackPush(StateStack& s, GameState st) {
    if (st.onEnter) st.onEnter();
    s.states.push_back(std::move(st));
}

inline void stackRequestPush(StateStack& s, GameState st) {
    s.pending.push_back([&s, st = std::move(st)] { stackPush(s, st); });
}

inline void stackRequestPop(StateStack& s) {
    s.pending.push_back([&s] { stackPop(s); });
}

inline void stackRequestReset(StateStack& s, GameState st) {
    s.pending.push_back([&s, st = std::move(st)] {
        while (!s.states.empty()) stackPop(s);
        stackPush(s, st);
    });
}

inline void stackFrameStart(StateStack& s) {
    if (!s.states.empty() && s.states.back().handleInput) s.states.back().handleInput();
    std::vector<std::function<void()>> transitions;
    transitions.swap(s.pending);
    for (auto& apply : transitions) apply();
}

inline void stackUpdate(StateStack& s, float dt) {
    if (!s.states.empty() && s.states.back().update) s.states.back().update(dt);
}

inline void stackRender(const StateStack& s, float alpha) {
    for (std::size_t i = 0; i < s.states.size(); ++i) {
        const bool simulating = i + 1 == s.states.size();
        if (s.states[i].render) s.states[i].render(simulating ? alpha : 1.0f);
    }
}

} // namespace sc
