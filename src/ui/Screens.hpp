#pragma once
#include "core/StateStack.hpp"
#include "scene/Scene.hpp"
#include <cstddef>
#include <functional>

namespace sc {

struct GameContext {
    Scene&                                   scene;
    StateStack&                              stack;
    std::function<void(const RenderStats&)>  drawOverlay;
    std::size_t                              campaignIndex = 0;
    bool                                     quit          = false;
};

GameState makeMenuScreen(GameContext& game);

} // namespace sc
