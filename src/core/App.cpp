#include "core/App.hpp"
#include <raylib.h>

namespace sc {

static void enterAssetRoot() {
    if (!DirectoryExists("assets")) ChangeDirectory(GetApplicationDirectory());
}

void appRun(const AppConfig& cfg, const AppCallbacks& cb) {
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(cfg.width, cfg.height, cfg.title);
    enterAssetRoot();
    InitAudioDevice();      // platform resource, like the window; sounds load after this
    SetExitKey(KEY_NULL);   // ESC is gameplay (pause), not quit
    SetTargetFPS(0);        // vsync paces; fixed-timestep handles sim

    if (cb.init) cb.init();

    FixedTimestep clock{};
    while (!WindowShouldClose() && !(cb.shouldQuit && cb.shouldQuit())) {
        if (cb.onFrameStart) cb.onFrameStart();

        timeAdd(clock, GetFrameTime());
        while (timeConsume(clock))
            if (cb.fixedUpdate) cb.fixedUpdate(clock.step);

        if (cb.render) cb.render(timeAlpha(clock));
    }

    if (cb.shutdown) cb.shutdown();
    CloseAudioDevice();
    CloseWindow();
}

} // namespace sc
