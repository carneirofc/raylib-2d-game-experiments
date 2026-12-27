#pragma once
#include "world/World.hpp"
#include "scene/Level.hpp"
#include "scene/SpatialGrid.hpp"
#include "scene/LevelLoad.hpp"
#include "scene/Rewind.hpp"
#include "scene/RunState.hpp"
#include "gfx/TextureCache.hpp"
#include "gfx/AnimationBank.hpp"
#include "gfx/Particles.hpp"
#include "audio/SoundCache.hpp"
#include "systems/Movement.hpp"   // Physics
#include "systems/Input.hpp"
#include "systems/Control.hpp"    // PlayerConfig, PlayerMotion, RoleTable
#include "systems/Camera.hpp"
#include "systems/Render.hpp"     // RenderQueue
#include "world/Events.hpp"
#include "systems/AI.hpp"         // AIConfig
#include "systems/Juice.hpp"      // JuiceConfig
#include <raylib.h>
#include <algorithm>              // std::clamp
#include <array>
#include <cstdint>
#include <string>

namespace sc {

// Weapon tunables shared by every shooter (player and enemies).
struct Weapon {
    float fireCooldown = 0.18f;  // seconds between shots
    float enemyFireCooldown = 1.3f;
    float bulletSpeed  = 700.0f; // px/s
    float enemyBulletSpeed  = 300.0f;
    float bulletTTL    = 1.5f;   // seconds before a bullet expires
    float muzzleOffset = 22.0f;  // spawn this far ahead of the shooter centre
};

// Damage + hit-point tunables, read by combatUpdate.
struct CombatConfig {
    int bulletDamage    = 10;
    int playerMaxHealth = 100;
    int enemyHealth     = 30;
    int contactDamage   = 20;
    int spikeDamage     = 34;
    int stompDamage     = 30;
    int heartHeal       = 40;
    float stompBounce   = 420.0f;
    float springSpeed   = 860.0f;
    float hurtInvulnerability    = 0.9f;
    float respawnInvulnerability = 1.5f;
};

// Owns all gameplay state and runs the fixed-step system schedule. Knows nothing
// about windowing, ImGui, or the debug UI — those wrap the scene from outside.
struct Scene {
    World         world;
    Level         level;
    SpatialGrid   grid;
    Camera2D      cam{};
    CameraConfig  camera{};
    TextureCache  textures;
    AnimationBank bank;
    SoundCache    sounds;
    Particles     particles;
    RenderQueue   renderQueue;
    EventQueue    events;

    Physics       phys{};
    PlayerConfig  player{};
    PlayerMotion  motion{};
    RoleTable     roles{};
    InputBindings binds = defaultBindings(); // action -> keys (rebindable)
    InputState    input{};                    // frame-sampled input + action buffers
    Weapon        weapon{};
    CombatConfig  combat{};
    AIConfig      ai{};
    JuiceConfig   juice{};
    LevelSpawn    spawn{};               // parsed bootstrap parameters

    Entity        playerEntity = INVALID_ENTITY;
    std::string   levelPath;
    RunState      run{};

    RewindBuffer  history;
    float         rewindEnergy = 1.0f;
    bool          rewinding    = false;
    std::uint16_t tilesTex = 0, backdropTex = 0;

    float         clock        = 0.0f;   // accumulated sim seconds (breathe phase)
    float         shakeTrauma  = 0.0f;   // 0..1 camera-shake energy, decays each tick

    std::array<std::uint16_t, EVENT_COUNT> eventSounds{};
};

// Add camera-shake trauma (clamped to 1). Squared into a screen offset at render
// time and bled off in sceneFixedUpdate, so a hit jolts the view then settles.
inline void sceneShake(Scene& s, float amount) {
    s.shakeTrauma = std::clamp(s.shakeTrauma + amount, 0.0f, 1.0f);
}

// Load sheets, textures, and sounds. Needs the window and audio device.
void sceneLoadAssets(Scene& s, const char* manifestPath);

// Start a level from scratch. Touches no window, GPU, or audio state, so tests
// and benchmarks run it headless. Returns false if the file can't be loaded.
bool sceneStartLevel(Scene& s, const std::string& levelPath);

// One simulation tick: the documented system schedule (see Scene.cpp).
void sceneFixedUpdate(Scene& s, float dt);

void sceneCameraFollow(Scene& s, float alpha, int screenW, int screenH, float frameSeconds);

// Draw the world + level into the camera, `alpha` of the way to the next tick.
RenderStats sceneRender(Scene& s, float alpha);

// Release GPU/audio resources owned by the scene.
void sceneShutdown(Scene& s);

} // namespace sc
