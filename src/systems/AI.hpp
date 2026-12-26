#pragma once
#include "scene/Level.hpp"
#include "scene/SpatialGrid.hpp"
#include "systems/FlowField.hpp"
#include "world/Alarm.hpp"
#include "world/Events.hpp"
#include "world/World.hpp"
#include <string>

namespace sc {

// Shared tunables for the enemy brains. Per-entity behaviour selection lives in
// World.ai[e].behavior; these ranges/speeds are global (move any of them into
// AIState if you want per-enemy tuning). All distances in world pixels.
struct AIConfig {
    float aggroRange = 360.0f; // engage the player within this distance
    float fireRange  = 300.0f; // shoot once at least this close
    float jumpReach  = 48.0f;  // hop if the player is this much higher (grounded brains)
    float aimHeight  = 72.0f;  // hold fire when the player is further above/below than this
    float patrolPace = 0.30f;  // fractions of the shared move speed
    float chasePace  = 0.62f;
    float flyPace    = 0.40f;
    float fleePace   = 0.80f;
    float sightRange   = 460.0f; // guards and the warden notice the player this far away
    float sightCosine  = 0.80f;  // half-width of the view cone (cosine)
    float hearingRange = 70.0f;  // guards notice the player behind them this close
    float alarmRange   = 620.0f; // guards this close to a raised alarm come looking
    float alarmTime    = 0.5f;
    float seekRange    = 640.0f;
    float seekPace     = 0.50f;
    float fearRange    = 240.0f;
    float mendSearch   = 420.0f;
    float mendReach    = 110.0f;
};

struct AIContext {
    EntityIndex        player;
    const AIConfig&    cfg;
    const Level&       level;
    const SpatialGrid& grid;
    FlowField&         flow;
    Alarm&             alarm;
    EventQueue&        events;
    float              dt;
};

// Signature every behaviour implements: read the world + the (already validated)
// player slot, write this enemy's Intent for the tick. Pure over the arrays.
using AIBehaviorFn = void (*)(World& w, EntityIndex self, const AIContext& ctx);

// Enemy brains: clears each enemy's Intent, then dispatches to the function its
// AIState.behavior selects. Runs BEFORE controlUpdate, which turns the Intent
// into motion identically for players and enemies. `player` is the target's raw
// slot (INVALID_INDEX -> behaviours fall back to passive/patrol).
void aiUpdate(World& w, const AIContext& ctx);

// Map a level-file "type" string (see kBehaviorNames) to an AIBehavior.
// Unknown / empty -> AI_CHASER.
std::uint8_t aiBehaviorFromName(const std::string& name);

char aiMood(const AIState& ai);

EntityIndex mostHurtAlly(const World& w, EntityIndex self, float reach);

} // namespace sc
