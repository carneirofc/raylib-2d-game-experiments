#include "LevelSolver.hpp"
#include "scene/Scene.hpp"
#include "ui/Hud.hpp"
#include <raylib.h>
#include <rlgl.h>
#include <algorithm>
#include <cstdlib>
#include <string>

using namespace sc;

namespace {

void renderFrame(Scene& s) {
    sceneCameraFollow(s, 1.0f, GetScreenWidth(), GetScreenHeight(), 1.0f / 60.0f);
    BeginDrawing();
    ClearBackground(Color{30, 32, 44, 255});
    sceneRender(s, 1.0f);
    hudDraw(s);
    EndDrawing();
}

void saveFrame(const char* path) {
    const int width  = GetScreenWidth();
    const int height = GetScreenHeight();
    unsigned char* pixels = rlReadScreenPixels(width, height);
    ExportImage(Image{pixels, width, height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8}, path);
    MemFree(pixels);
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 4) {
        TraceLog(LOG_ERROR, "usage: capture <level.json> <output-prefix> <ticks-between-shots>");
        return 2;
    }
    const std::string level    = argv[1];
    const std::string prefix   = argv[2];
    const int         interval = std::max(1, std::atoi(argv[3]));

    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1280, 720, "capture");
    Scene s;
    sceneLoadAssets(s, "assets/sprites/manifest.json");
    if (!sceneStartLevel(s, level)) return 1;
    const SolverResult result = solveLevel(s);
    sceneStartLevel(s, level);

    int tick = 0;
    for (const Move& move : result.route) {
        inputReleaseAll(s.input);
        applyMove(s, move);
        for (int t = 0; t < kTicksPerMove; ++t, ++tick) {
            sceneFixedUpdate(s, 1.0f / 60.0f);
            renderFrame(s);
            if (tick % interval != 0) continue;
            saveFrame(TextFormat("%s%04d.png", prefix.c_str(), tick));
        }
    }
    sceneShutdown(s);
    CloseWindow();
    return result.solved ? 0 : 1;
}
