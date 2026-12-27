#include "systems/Control.hpp"
#include "systems/Animator.hpp"
#include <algorithm>

namespace sc {

namespace {

void tickTimers(PlayerMotion& m, bool grounded, const PlayerConfig& cfg, float dt) {
    m.dashLeft     = std::max(0.0f, m.dashLeft - dt);
    m.dashCooldown = std::max(0.0f, m.dashCooldown - dt);
    m.invulnerable = std::max(0.0f, m.invulnerable - dt);
    if (grounded) {
        m.coyote   = cfg.coyoteTime;
        m.airJumps = cfg.airJumps;
    } else {
        m.coyote = std::max(0.0f, m.coyote - dt);
    }
}

bool grantJump(PlayerMotion& m, bool& fromAir) {
    fromAir = m.coyote <= 0.0f;
    if (fromAir && m.airJumps <= 0) return false;
    if (fromAir) --m.airJumps;
    m.coyote     = 0.0f;
    m.dashLeft   = 0.0f;
    m.jumpRising = true;
    return true;
}

void startDash(PlayerMotion& m, const PlayerConfig& cfg, float moveX, bool facingLeft) {
    m.dashLeft     = cfg.dashTime;
    m.dashCooldown = cfg.dashCooldown;
    const bool left = moveX != 0.0f ? moveX < 0.0f : facingLeft;
    m.dashDir       = left ? -1.0f : 1.0f;
}

void cutJumpOnRelease(PlayerMotion& m, float& velY, bool held, const PlayerConfig& cfg) {
    if (velY >= 0.0f) m.jumpRising = false;
    if (!m.jumpRising || held) return;
    velY         = std::max(velY, -cfg.jumpCutSpeed);
    m.jumpRising = false;
}

} // namespace

void playerIntentUpdate(World& w, EntityIndex player, InputState& in, PlayerMotion& motion,
                        const PlayerConfig& cfg, EventQueue& events, float dt) {
    if (player == INVALID_INDEX) return;
    const Vector2 center = worldCenter(w, player);
    const Vector2 feet{center.x, w.pos[player].y + w.size[player].y};

    tickTimers(motion, w.flags[player] & FLAG_GROUNDED, cfg, dt);
    cutJumpOnRelease(motion, w.vel[player].y, inputHeld(in, ACTION_JUMP), cfg);

    Intent intent;
    intent.moveX = inputAxis(in, ACTION_LEFT, ACTION_RIGHT) * cfg.runScale;
    intent.fire  = inputHeld(in, ACTION_FIRE);

    if (inputBuffered(in, ACTION_DASH) && motion.dashCooldown <= 0.0f) {
        inputConsume(in, ACTION_DASH);
        startDash(motion, cfg, intent.moveX, w.flags[player] & FLAG_FLIP_X);
        eventEmit(events, EVENT_DASH, center);
    }

    bool fromAir = false;
    if (inputBuffered(in, ACTION_JUMP) && grantJump(motion, fromAir)) {
        inputConsume(in, ACTION_JUMP);
        intent.jump = true;
        eventEmit(events, fromAir ? EVENT_AIR_JUMP : EVENT_JUMP, feet);
    }

    if (motionDashing(motion)) {
        intent.moveX = motion.dashDir * cfg.dashSpeed / std::max(1.0f, cfg.moveSpeed);
        w.flags[player] |= FLAG_NOGRAVITY;
    } else {
        w.flags[player] &= ~FLAG_NOGRAVITY;
    }
    w.intent[player] = intent;
}

void controlUpdate(World& w, const PlayerConfig& cfg, const RoleTable& roles,
                   const JuiceConfig& juice) {
    for (const EntityIndex e : w.actors) {
        const Intent& in = w.intent[e];
        const float   vx = in.moveX * cfg.moveSpeed;
        w.vel[e].x = vx;

        if (vx < 0.0f) w.flags[e] |= FLAG_FLIP_X;
        else if (vx > 0.0f) w.flags[e] &= ~FLAG_FLIP_X;

        if (w.flags[e] & FLAG_NOGRAVITY) {
            w.vel[e].y = in.moveY * cfg.moveSpeed;
        } else if (in.jump) {
            w.vel[e].y = -cfg.jumpSpeed;
            juiceKick(w.fx[e], juice.jumpStretch, /*stretchTall=*/true); // push off: tall & thin
        }

        const RoleDef& role = roles[w.role[e]];
        if (!(w.flags[e] & FLAG_GROUNDED)) playAnim(w, e, role.jump);
        else if (vx != 0.0f)               playAnim(w, e, role.run);
        else                               playAnim(w, e, role.idle);
    }
}

} // namespace sc
