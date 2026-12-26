#include "scene/Scene.hpp"
#include "scene/Spawn.hpp"
#include "scene/Combat.hpp"
#include "scene/AssetManifest.hpp"
#include "scene/Lights.hpp"
#include "scene/Quests.hpp"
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

void sceneNotify(Scene& s, const std::string& text) {
    constexpr float       kSeconds = 3.0f;
    constexpr std::size_t kVisible = 4;
    for (Notice& notice : s.notices) {
        if (notice.text != text) continue;
        notice.timeLeft = kSeconds;
        return;
    }
    if (s.notices.size() == kVisible) s.notices.erase(s.notices.begin());
    s.notices.push_back({text, kSeconds});
}

static void ageNotices(Scene& s, float dt) {
    for (Notice& notice : s.notices) notice.timeLeft -= dt;
    std::erase_if(s.notices, [](const Notice& notice) { return notice.timeLeft <= 0.0f; });
}

static void refreshStats(Scene& s) {
    s.stats = statsWithGear({s.player, s.combat.bulletDamage, s.roles[ROLE_PLAYER].lightRadius},
                            s.run.adventure.bag, s.catalog);
}

bool sceneLoadContent(Scene& s, const char* manifestPath) {
    const bool roles = manifestLoadRoles(s.bank, manifestPath, s.roles);
    return catalogLoad(s.catalog, s.bank, "assets/data") && roles;
}

void sceneLoadAssets(Scene& s, const char* manifestPath) {
    manifestLoadSheets(s.bank, s.textures, manifestPath);
    sceneLoadContent(s, manifestPath);
    postLoad(s.post);
    s.tilesTex    = texLoad(s.textures, "assets/sprites/tiles.png");
    s.backdropTex = texLoad(s.textures, "assets/sprites/backgrounds.png");
    if (IsAudioDeviceReady()) reactionsLoadSounds(s);
}

template <class Def, class Fn>
static void spawnNamed(const std::vector<Def>& defs, const NamedSpawn& at, Fn&& spawn) {
    const int id = catalogIndex(defs, at.id);
    if (id >= 0) spawn(at.feet, static_cast<std::uint8_t>(id));
    else         TraceLog(LOG_WARNING, "level: unknown id %s", at.id.c_str());
}

bool sceneStartLevel(Scene& s, const std::string& levelPath, const Adventure& adventure) {
    if (!levelLoad(s.level, s.spawn, levelPath.c_str())) return false;
    s.levelPath = levelPath;
    gridBuild(s.grid, s.level, s.spawn.cellSize);
    flowInit(s.flow, s.level);

    if (worldCapacity(s.world) == 0) worldInit(s.world);
    worldClear(s.world);
    particlesInit(s.particles);
    rewindClear(s.history);
    s.events.events.clear();
    inputReleaseAll(s.input);
    s.motion       = {};
    s.run          = {};
    s.run.respawn  = s.spawn.player;
    s.run.adventure = adventure;
    s.entry        = adventure;
    s.goalItem     = catalogItem(s.catalog, s.spawn.goalItem);
    s.nearNpc      = NO_ID;
    s.talk         = NO_NODE;
    s.notices.clear();
    s.commands.pending.clear();
    refreshStats(s);
    s.rewindEnergy = 1.0f;
    s.rewinding    = false;
    s.shakeTrauma  = 0.0f;

    s.playerEntity = spawnPlayer(s, s.spawn.player);
    spawnCrowd(s, s.spawn.crowd);
    for (const EnemySpawn& en : s.spawn.enemies)
        spawnEnemy(s, en.feet, en.behavior, catalogItem(s.catalog, en.drop));
    for (const NamedSpawn& at : s.spawn.items)
        spawnNamed(s.catalog.items, at, [&](Vector2 feet, std::uint8_t id) { spawnItem(s, feet, id); });
    for (const NamedSpawn& at : s.spawn.npcs)
        spawnNamed(s.catalog.npcs, at, [&](Vector2 feet, std::uint8_t id) { spawnNpc(s, feet, id); });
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
    ageNotices(s, dt);
    questsUpdate(s);
    reactionsUpdate(s);
}

void sceneMenuUpdate(Scene& s, float dt) {
    commandsRun(s);
    refreshStats(s);
    ageNotices(s, dt);
    questsUpdate(s);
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
        else {
            releaseDrop(s, e, s.run.respawn);
            worldQueueDestroy(s.world, e);
        }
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
    //   commands -> bag actions queued by the UI, then stats from worn gear
    //   ai       -> writes enemy Intent toward the player (patrol when far)
    //   intent   -> consume the per-frame input snapshot into player Intent
    //               (keyboard is sampled once per frame, not here; see systems/Input)
    //   control  -> turns every actor's Intent into velocity / facing / animation
    //   weapon   -> Intent.fire (+ cooldown) spawns bullets; support heals allies
    //   movement -> integrates velocity (gravity) into position
    //   collision-> corrects penetration, sets FLAG_GROUNDED, kills bullets on walls
    //   triggers -> coins, hearts, items, spikes, springs, NPCs, checkpoints, goal
    //   combat   -> bullet-vs-actor hits, then player-vs-enemy contact
    //   lifetime -> ticks TTLs, queues expired bullets
    //   flush    -> the ONE safe point that actually destroys queued entities
    //   animator -> advances frames over the now-resolved state
    //   juice    -> springs squash/stretch back to rest and decays camera shake
    //   quests   -> advance on this tick's events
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
    if (inputBuffered(s.input, ACTION_QUICK_USE)) {
        inputConsume(s.input, ACTION_QUICK_USE);
        s.commands.pending.push_back(QuickUse{});
    }
    commandsRun(s);
    refreshStats(s);
    aiUpdate(s.world, {player, s.ai, s.level, s.grid, s.flow, s.run.alarm, s.events, dt});
    playerIntentUpdate(s.world, player, s.input, s.motion, s.stats.motion, s.events, dt);
    controlUpdate(s.world, s.player, s.roles, s.juice);
    weaponUpdate(s, dt);
    supportUpdate(s);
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

static void drawMoods(const Scene& s, float alpha) {
    constexpr int kSize = 26;
    const World&  w     = s.world;
    for (std::size_t k = 0; k < w.aliveCount; ++k) {
        const EntityIndex e = w.dense[k];
        if (!(w.flags[e] & FLAG_ENEMY)) continue;
        const char mood = aiMood(w.ai[e]);
        if (mood == '\0') continue;
        const float x = w.prevPos[e].x + (w.pos[e].x - w.prevPos[e].x) * alpha + w.size[e].x * 0.5f;
        const float y = w.prevPos[e].y + (w.pos[e].y - w.prevPos[e].y) * alpha - kSize - 6.0f;
        const char  text[2]{mood, '\0'};
        const int   left = static_cast<int>(x) - MeasureText(text, kSize) / 2;
        DrawText(text, left + 2, static_cast<int>(y) + 2, kSize, Color{0, 0, 0, 160});
        DrawText(text, left, static_cast<int>(y), kSize, mood == '!' ? Color{255, 92, 80, 255} : Color{255, 224, 120, 255});
    }
}

static void updateLook(Scene& s, const Camera2D& cam, float alpha) {
    constexpr float   kDangerBelow = 0.35f;
    const EntityIndex player = worldResolve(s.world, s.playerEntity);
    const float       health = player == INVALID_INDEX
        ? 1.0f : static_cast<float>(s.world.health[player]) / static_cast<float>(s.combat.playerMaxHealth);
    s.look.ambient   = s.level.ambient;
    s.look.rewinding = s.rewinding;
    s.look.danger    = std::clamp((kDangerBelow - health) / kDangerBelow, 0.0f, 1.0f);
    s.look.seconds   = static_cast<float>(std::fmod(GetTime(), 1000.0));
    lightsCollect(s, cam, alpha, s.look.lights);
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

    const bool filtered = postBegin(s.post);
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
    drawMoods(s, renderAlpha(s, alpha));
    EndMode2D();
    if (filtered) {
        updateLook(s, cam, renderAlpha(s, alpha));
        postEnd(s.post, s.look);
    }
    return stats;
}

void sceneShutdown(Scene& s) {
    postUnload(s.post);
    texUnloadAll(s.textures);
    sfxUnloadAll(s.sounds);
}

} // namespace sc
