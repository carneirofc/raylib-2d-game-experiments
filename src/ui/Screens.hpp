#pragma once
#include "core/StateStack.hpp"
#include "scene/Scene.hpp"
#include <cstddef>
#include <functional>
#include <string>

namespace sc {

struct GameContext {
    Scene&                                   scene;
    StateStack&                              stack;
    std::function<void(const RenderStats&)>  drawOverlay;
    std::size_t                              campaignIndex = 0;
    bool                                     quit          = false;
    std::string                              savePath      = "savegame.json";
};

GameState makeMenuScreen(GameContext& game);

GameState makeBagScreen(GameContext& game);

GameState makeDialogueScreen(GameContext& game, NodeId start, std::function<void()> onDone);

} // namespace sc
