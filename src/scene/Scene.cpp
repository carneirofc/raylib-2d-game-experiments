#include "scene/Scene.hpp"
#include "scene/Spawn.hpp"
#include "scene/Combat.hpp"
#include "scene/AssetManifest.hpp"
#include "scene/Reactions.hpp"
#include "scene/Triggers.hpp"
#include "systems/Collision.hpp"
#include "systems/Animator.hpp"
#include "systems/Juice.hpp"
#include "systems/Lifetime.hpp"
#include "systems/Render.hpp"
#include "systems/Camera.hpp"
#include <algorithm> // std::max
#include <cmath>     // std::sin

namespace sc {

static void captureSnapshot(Scene& s) {
    if (!rewindSupports(s.world)) return;
    Snapshot& slot = rewindPushSlot(s.history);
    slot.world  = s.world;
    slot.motion = s.motion;
    slot.run    = s.run;
    slot.clock  = s.clock;
}

static bool restoreSnapshot(Scene& s) {
    const Snapshot* slot = rewindPop(s.history);
    if (!slot) return false;
    s.world  = slot->world;
    s.motion = slot->motion;
    s.run    = slot->run;
    s.clock  = slot->clock;
    return true;
}

void sceneLoadAssets(Scene& s, const char* manifestPath) {
    manifestLoadSheets(s.bank, s.textures, manifestPath);
    manifestLoadRoles(s.bank, manifestPath, s.roles);
    s.tilesTex    = texLoad(s.textures, "assets/sprites/tiles.png");
    s.backdropTex = texLoad(s.textures, "assets/sprites/backgrounds.png");
    if (IsAudioDeviceReady()) reactionsLoadSounds(s);
}

bool sceneStartLevel(Scene& s, const std::string& levelPath) {
    if (!levelLoad(s.level, s.spawn, levelPath.c_str())) return false;
    s.levelPath = levelPath;
    gridBuild(s.grid, s.level, s.spawn.cellSize);

    if (worldCapacity(s.world) == 0) worldInit(s.world);
    worldClear(s.world);
    particlesInit(s.particles);
    rewindClear(s.history);
    s.events.events.clear();
    inputReleaseAll(s.input);
    s.motion       = {};
    s.run          = {};
    s.run.respawn  = s.spawn.player;
    s.rewindEnergy = 1.0f;
    s.rewinding    = false;
    s.shakeTrauma  = 0.0f;

    s.playerEntity = spawnPlayer(s, s.spawn.player);
    spawnCrowd(s, s.spawn.crowd);
    for (const EnemySpawn& en : s.spawn.enemies) spawnEnemy(s, en.feet, en.behavior);
    for (const TriggerSpawn& t : s.spawn.triggers) {
        spawnTrigger(s, t.feet, t.kind);
        if (t.kind == TRIGGER_COIN) ++s.run.coinsTotal;
    }
    s.cam.target = s.spawn.player;
    return true;
}

static void tickEffects(Scene& s, float dt) {
    s.clock += dt;
    juiceUpdate(s.world, s.juice, dt, s.clock);
    particlesUpdate(s.particles, dt);
    s.shakeTrauma = std::max(0.0f, s.shakeTrauma - s.juice.shakeDecay * dt);
    reactionsUpdate(s);
}

static bool tryRewind(Scene& s, float dt) {
    constexpr float kFullMeterSeconds = 4.0f;
    if (!inputHeld(s.input, ACTION_REWIND) || s.rewindEnergy <= 0.0f) return false;
    if (!restoreSnapshot(s)) return false;
    s.rewindEnergy = std::max(0.0f, s.rewindEnergy - dt / kFullMeterSeconds);
    s.shakeTrauma  = 0.0f;
    return true;
}

static void respawnPlayer(Scene& s) {
    const EntityIndex player = worldResolve(s.world, s.playerEntity);
    if (player == INVALID_INDEX) return;
    const Vector2 body = s.world.size[player];
    worldPlace(s.world, player, {s.run.respawn.x - body.x * 0.5f, s.run.respawn.y - body.y});
    s.world.vel[player]    = {0.0f, 0.0f};
    s.world.health[player] = static_cast<std::int16_t>(s.combat.playerMaxHealth);
    s.world.flags[player] &= ~FLAG_NOGRAVITY;
    s.motion = {};
    s.motion.invulnerable = s.combat.respawnInvulnerability;
    s.run.phase = RUN_PLAYING;
    ++s.run.deaths;
}

static void removeFallen(Scene& s) {
    const float       floor  = s.level.worldH + 80.0f;
    const EntityIndex player = worldResolve(s.world, s.playerEntity);
    for (std::size_t k = 0; k < s.world.aliveCount; ++k) {
        const EntityIndex e = s.world.dense[k];
        if (s.world.pos[e].y <= floor) continue;
        if (e == player) killPlayer(s, player);
        else             worldQueueDestroy(s.world, e);
    }
}

static void tickRun(Scene& s, float dt) {
    s.run.elapsed += dt;
    s.run.comboLeft = std::max(0.0f, s.run.comboLeft - dt);
    if (s.run.comboLeft <= 0.0f) s.run.combo = 0;

    const EntityIndex player = worldResolve(s.world, s.playerEntity);
    if (player == INVALID_INDEX) return;
    const bool blink = s.motion.invulnerable > 0.0f && std::fmod(s.motion.invulnerable, 0.16f) > 0.08f;
    s.world.tint[player] = blink ? 0xFFFFFF60u : 0xFFFFFFFFu;
}

void sceneFixedUpdate(Scene& s, float dt) {
    // Schedule order is load-bearing:
    //   begin    -> remember positions, regroup actors / bullets / triggers
    //   ai       -> writes enemy Intent toward the player (patrol when far)
    //   intent   -> consume the per-frame input snapshot into player Intent
    //               (keyboard is sampled once per frame, not here; see systems/Input)
    //   control  -> turns every actor's Intent into velocity / facing / animation
    //   weapon   -> Intent.fire (+ cooldown) spawns bullets
    //   movement -> integrates velocity (gravity) into position
    //   collision-> corrects penetration, sets FLAG_GROUNDED, kills bullets on walls
    //   triggers -> coins, hearts, spikes, springs, checkpoints, goal
    //   combat   -> bullet-vs-actor hits, then player-vs-enemy contact
    //   lifetime -> ticks TTLs, queues expired bullets
    //   flush    -> the ONE safe point that actually destroys queued entities
    //   animator -> advances frames over the now-resolved state
    //   juice    -> springs squash/stretch back to rest and decays camera shake
    //   reactions-> turns this tick's events into sound, particles, shake, score
    inputStep(s.input, dt);
    s.rewinding = tryRewind(s, dt);
    if (s.rewinding) return;

    if (s.run.phase != RUN_PLAYING) {
        const bool respawn = s.run.phase == RUN_DEAD && inputBuffered(s.input, ACTION_JUMP);
        inputReleaseBuffers(s.input);
        if (respawn) respawnPlayer(s);
        s.world.prevPos = s.world.pos;
        tickEffects(s, dt);
        return;
    }

    captureSnapshot(s);
    worldBeginTick(s.world);
    const EntityIndex player = worldResolve(s.world, s.playerEntity);
    aiUpdate(s.world, {player, s.ai, s.level, s.grid});
    playerIntentUpdate(s.world, player, s.input, s.motion, s.player, s.events, dt);
    controlUpdate(s.world, s.player, s.roles, s.juice);
    weaponUpdate(s, dt);
    movementUpdate(s.world, s.phys, dt);
    collisionUpdate(s.world, s.level, s.grid, s.juice, s.events);
    triggersUpdate(s);
    combatUpdate(s);
    contactUpdate(s);
    removeFallen(s);
    lifetimeUpdate(s.world, dt);
    worldFlushDestroys(s.world);
    animatorUpdate(s.world, s.bank, dt);
    tickRun(s, dt);
    tickEffects(s, dt);
}

static float renderAlpha(const Scene& s, float alpha) {
    return s.rewinding ? 1.0f - alpha : alpha;
}

void sceneCameraFollow(Scene& s, float alpha, int screenW, int screenH, float frameSeconds) {
    const EntityIndex player = worldResolve(s.world, s.playerEntity);
    if (player == INVALID_INDEX) return;
    const float   a    = renderAlpha(s, alpha);
    const Vector2 from = s.world.prevPos[player];
    const Vector2 to   = s.world.pos[player];
    const Vector2 half = {s.world.size[player].x * 0.5f, s.world.size[player].y * 0.5f};
    const Vector2 focus{from.x + (to.x - from.x) * a + half.x, from.y + (to.y - from.y) * a + half.y};
    cameraFollow(s.cam, s.camera, focus, {s.level.worldW, s.level.worldH}, screenW, screenH, frameSeconds);
}

RenderStats sceneRender(Scene& s, float alpha) {
    // Apply camera shake to a local copy so it never accumulates into s.cam.
    // trauma^2 (perceptually nicer) drives two out-of-phase sines for a quick,
    // RNG-free jitter that fades as the trauma decays. Phase comes from the sim
    // clock (not GetTime), so it freezes with the simulation while paused — the
    // play layer still renders under the pause overlay, but trauma stops decaying.
    Camera2D cam = s.cam;
    if (s.juice.shake && s.shakeTrauma > 0.0f) {
        const float t = s.shakeTrauma * s.shakeTrauma * s.juice.shakeMaxOffset;
        cam.offset.x += std::sin(s.clock * 47.0f) * t;
        cam.offset.y += std::sin(s.clock * 39.0f) * t;
    }
    const Rectangle view    = cameraView(cam, 64.0f);
    const bool      hasTiles = s.level.tiles.cols > 0;

    BeginMode2D(cam);
    if (hasTiles) {
        backdropDraw(s.level.tiles.theme, texGet(s.textures, s.backdropTex), view,
                     {s.level.worldW, s.level.worldH});
        tilemapDraw(s.level.tiles, texGet(s.textures, s.tilesTex), view);
    } else {
        levelDraw(s.level, Color{70, 74, 92, 255});
    }
    const RenderStats stats =
        renderEntities(s.world, s.bank, s.textures, view, renderAlpha(s, alpha), s.renderQueue);
    particlesDraw(s.particles);
    EndMode2D();
    return stats;
}

void sceneShutdown(Scene& s) {
    texUnloadAll(s.textures);
    sfxUnloadAll(s.sounds);
}

} // namespace sc
