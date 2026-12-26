#pragma once
#include "systems/AI.hpp"

namespace sc {

void aiPatrol(World& w, EntityIndex e, const AIContext& ctx);
void aiGuard(World& w, EntityIndex e, const AIContext& ctx);
void aiSeeker(World& w, EntityIndex e, const AIContext& ctx);
void aiMender(World& w, EntityIndex e, const AIContext& ctx);
void aiWarden(World& w, EntityIndex e, const AIContext& ctx);

bool    groundAhead(const World& w, EntityIndex e, float dir, const AIContext& ctx);
bool    canAim(Vector2 toPlayer, const AIConfig& cfg);
void    faceToward(World& w, EntityIndex e, float dx);
float   facing(const World& w, EntityIndex e);
Vector2 offsetToPlayer(const World& w, EntityIndex e, EntityIndex player);

void walkToward(World& w, EntityIndex e, float targetX, float pace, const AIContext& ctx);

bool lineOfSight(const AIContext& ctx, Vector2 from, Vector2 to);

enum GuardState : std::uint8_t { GUARD_PATROL = 0, GUARD_ALERT, GUARD_CHASE, GUARD_SEARCH, GUARD_STATE_COUNT };

enum WardenPhase : std::uint8_t { WARDEN_FREE = 0, WARDEN_WINDUP, WARDEN_CHARGE, WARDEN_RECOVER };

} // namespace sc
