#include "core/App.hpp"
#include "core/StateStack.hpp"
#include "scene/Scene.hpp"
#include "ui/Screens.hpp"
#ifdef SC_ENABLE_DEBUG
#include "debug/DebugLayer.hpp"
#include <rlImGui.h>
#endif
#include <raylib.h>

int main() {
    sc::Scene       scene;
    sc::StateStack  stack;
    sc::GameContext game{scene, stack, {}};

    sc::AppConfig    cfg{1280, 720, "sidescroler"};
    sc::AppCallbacks cb;

#ifdef SC_ENABLE_DEBUG
    sc::DebugLayer debug;
    game.drawOverlay = [&](const sc::RenderStats& stats) { sc::debugDraw(debug, scene, stats); };
#endif

    cb.init = [&] {
#ifdef SC_ENABLE_DEBUG
        rlImGuiSetup(true);
#endif
        sc::sceneLoadAssets(scene, "assets/sprites/manifest.json");
        sc::stackPush(stack, sc::makeMenuScreen(game));
    };

    cb.onFrameStart = [&] {
#ifdef SC_ENABLE_DEBUG
        sc::debugHotkeys(debug);
        sc::debugApplyRequests(debug, scene);
#endif
        sc::stackFrameStart(stack);
    };

    cb.fixedUpdate = [&](float dt) { sc::stackUpdate(stack, dt); };

    cb.render = [&](float alpha) {
        BeginDrawing();
        ClearBackground(Color{30, 32, 44, 255});
        sc::stackRender(stack, alpha);
        EndDrawing();
    };

    cb.shutdown = [&] {
        sc::sceneShutdown(scene);
#ifdef SC_ENABLE_DEBUG
        rlImGuiShutdown();
#endif
    };

    cb.shouldQuit = [&] { return game.quit; };

    sc::appRun(cfg, cb);
    return 0;
}
