#pragma once
#include "scene/Scene.hpp"
#include "scene/Spawn.hpp"
#include <cstdio>
#include <functional>
#include <initializer_list>
#include <utility>

namespace check {

inline int failures = 0;

inline void that(bool ok, const char* expression, const char* file, int line) {
    if (ok) return;
    ++failures;
    std::printf("  FAILED %s:%d  %s\n", file, line, expression);
}

inline int run(std::initializer_list<std::pair<const char*, std::function<void()>>> cases) {
    SetTraceLogLevel(LOG_NONE);
    for (const auto& [name, body] : cases) {
        std::printf("- %s\n", name);
        body();
    }
    std::printf("%s\n", failures == 0 ? "ok" : "FAILED");
    return failures == 0 ? 0 : 1;
}

inline constexpr float kTick = 1.0f / 60.0f;

inline void flatScene(sc::Scene& s, float floorY = 400.0f) {
    s.level.worldW = 2000.0f;
    s.level.worldH = 600.0f;
    s.level.solids = {{0.0f, floorY, 2000.0f, 200.0f}};
    sc::gridBuild(s.grid, s.level, 128.0f);
    sc::worldInit(s.world);
    sc::particlesInit(s.particles);
    for (sc::RoleDef& role : s.roles) role.size = {28.0f, 40.0f};
    s.playerEntity = sc::spawnPlayer(s, {500.0f, floorY});
    s.run.respawn  = {500.0f, floorY};
}

inline void ticks(sc::Scene& s, int n) {
    for (int i = 0; i < n; ++i) sc::sceneFixedUpdate(s, kTick);
}

} // namespace check

#define CHECK(expression) check::that((expression), #expression, __FILE__, __LINE__)
