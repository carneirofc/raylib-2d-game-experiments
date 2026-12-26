#include "scene/Campaign.hpp"
#include "scene/Combat.hpp"
#include "scene/Scene.hpp"
#include "scene/Spawn.hpp"
#include "systems/Animator.hpp"
#include "systems/Collision.hpp"
#include "systems/Lifetime.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <functional>
#include <utility>
#include <vector>

using namespace sc;

namespace {

constexpr float kTick = 1.0f / 60.0f;

double median(std::vector<double> samples) {
    std::nth_element(samples.begin(), samples.begin() + samples.size() / 2, samples.end());
    return samples[samples.size() / 2];
}

double microseconds(const std::function<void()>& work) {
    const auto start = std::chrono::steady_clock::now();
    work();
    return std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start).count();
}

void addStubAnimations(Scene& s) {
    s.bank.sheets.push_back({0, 128, 128, {}, 4, 4});
    for (const char* name : {"idle", "run", "jump"}) {
        s.bank.defs.push_back({name, {0, 1, 2, 3}, 8.0f, true});
        s.bank.defSheet.push_back(0);
    }
    bankBake(s.bank);
    for (RoleDef& role : s.roles) role = {0, 1, 2, {32.0f, 32.0f}};
}

void addStationaryBullets(Scene& s, int bullets) {
    for (int i = 0; i < bullets; ++i) {
        const EntityIndex b = spawnBullet(s, s.playerEntity.index, 1.0f).index;
        worldPlace(s.world, b, {100.0f + static_cast<float>((i * 53) % 6000), 700.0f});
        s.world.vel[b]      = {0.0f, 0.0f};
        s.world.lifetime[b] = -1.0f;
    }
}

struct Load {
    int crowd;
    int enemies;
    int bullets;
};

void setup(Scene& s, const Load& load) {
    addStubAnimations(s);
    sceneStartLevel(s, kSandboxLevel);
    despawnCrowd(s, 1 << 20);
    spawnCrowd(s, load.crowd);
    for (int i = 6; i < load.enemies; ++i)
        spawnEnemy(s, {116.0f + static_cast<float>((i * 37) % 6000), 1132.0f},
                   static_cast<std::uint8_t>(i % AI_COUNT));
    for (auto& health : s.world.health) health = 30000;
    s.combat.contactDamage = 0;
    s.ai.fireRange         = 0.0f;
    addStationaryBullets(s, load.bullets);
}

void measure(const Load& load) {
    Scene s;
    setup(s, load);
    for (int i = 0; i < 150; ++i) sceneFixedUpdate(s, kTick);

    World&            w      = s.world;
    const EntityIndex player = worldResolve(w, s.playerEntity);
    const std::array<std::pair<const char*, std::function<void()>>, 10> systems{{
        {"begin", [&] { worldBeginTick(w); }},
        {"ai", [&] { aiUpdate(w, {player, s.ai, s.level, s.grid, s.flow, s.run.alarm, s.events, kTick}); }},
        {"control", [&] {
             playerIntentUpdate(w, player, s.input, s.motion, s.player, s.events, kTick);
             controlUpdate(w, s.player, s.roles, s.juice);
         }},
        {"weapon", [&] { weaponUpdate(s, kTick); }},
        {"move", [&] { movementUpdate(w, s.phys, kTick); }},
        {"collide", [&] { collisionUpdate(w, s.level, s.grid, s.juice, s.events); }},
        {"combat", [&] { combatUpdate(s); contactUpdate(s); }},
        {"lifetime", [&] { lifetimeUpdate(w, kTick); worldFlushDestroys(w); }},
        {"anim", [&] { animatorUpdate(w, s.bank, kTick); }},
        {"juice", [&] { juiceUpdate(w, s.juice, kTick, s.clock); }},
    }};

    std::array<std::vector<double>, 10> samples;
    std::vector<double>                 totals;
    for (int i = 0; i < 300; ++i) totals.push_back(microseconds([&] { sceneFixedUpdate(s, kTick); }));
    for (int i = 0; i < 300; ++i) {
        for (std::size_t k = 0; k < systems.size(); ++k) {
            samples[k].push_back(microseconds(systems[k].second));
        }
        s.clock += kTick;
        s.events.events.clear();
    }
    std::printf("crowd %6d enemies %4d bullets %4d |", load.crowd, load.enemies, load.bullets);
    for (std::size_t k = 0; k < systems.size(); ++k)
        std::printf(" %s %.0f", systems[k].first, median(samples[k]));
    std::printf(" | FULL TICK %.0f us\n", median(totals));
}

} // namespace

int main() {
    SetTraceLogLevel(LOG_NONE);
    for (const Load& load : {Load{1000, 6, 0}, {10000, 6, 0}, {50000, 6, 0}, {1000, 1000, 1000}}) measure(load);
    return 0;
}
