#pragma once
#include "systems/Input.hpp"
#include "systems/Juice.hpp"
#include "world/Events.hpp"
#include "world/World.hpp"
#include <array>

namespace sc {

struct RoleDef {
    int     idle = -1;
    int     run  = -1;
    int     jump = -1;
    Vector2 size = {32.0f, 32.0f};
    int     health      = 0;
    float   lightRadius = 0.0f;
    Vector3 lightColor  = {1.0f, 1.0f, 1.0f};
};
using RoleTable = std::array<RoleDef, ROLE_COUNT>;

struct PlayerConfig {
    float moveSpeed    = 220.0f; // px/s horizontal, shared by every actor
    float runScale     = 1.0f;   // the player's own multiple of moveSpeed
    float jumpSpeed    = 520.0f; // px/s initial upward
    int   airJumps     = 1;
    float coyoteTime   = 0.09f;
    float jumpCutSpeed = 200.0f;
    float dashSpeed    = 640.0f;
    float dashTime     = 0.16f;
    float dashCooldown = 0.55f;
};

struct PlayerMotion {
    float coyote       = 0.0f;
    int   airJumps     = 0;
    bool  jumpRising   = false;
    float dashLeft     = 0.0f;
    float dashCooldown = 0.0f;
    float dashDir      = 1.0f;
    float invulnerable = 0.0f;
};

inline bool motionDashing(const PlayerMotion& m) { return m.dashLeft > 0.0f; }
inline bool motionUntouchable(const PlayerMotion& m) {
    return m.invulnerable > 0.0f || motionDashing(m);
}

void playerIntentUpdate(World& w, EntityIndex player, InputState& in, PlayerMotion& motion,
                        const PlayerConfig& cfg, EventQueue& events, float dt);

// Intent -> effects, identically for the player and AI-driven enemies: velocity,
// jump, facing flip, and animation selection. Whoever writes Intent.jump has
// already checked that a jump is allowed.
void controlUpdate(World& w, const PlayerConfig& cfg, const RoleTable& roles,
                   const JuiceConfig& juice);

} // namespace sc
