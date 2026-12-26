#pragma once
#include "scene/Scene.hpp"
#include <raylib.h>

namespace sc {

// Entity factory over a scene's world. Body size and animations come from the
// role's RoleDef; `feet` is the bottom-center of the body.
Entity spawnPlayer(Scene& s, Vector2 feet);
Entity spawnTrigger(Scene& s, Vector2 feet, TriggerKind kind);
Entity spawnItem(Scene& s, Vector2 feet, std::uint8_t item);
Entity spawnNpc(Scene& s, Vector2 feet, std::uint8_t npc);

// Create one AI-driven enemy at `feet` (FLAG_ENEMY, TEAM_ENEMY, full health) with
// the given brain (see AIBehavior). Flyers also get FLAG_NOGRAVITY.
Entity spawnEnemy(Scene& s, Vector2 feet, std::uint8_t behavior = AI_CHASER,
                  std::uint8_t drop = NO_PAYLOAD);

// Fire a bullet from `shooter` travelling in `dir` (-1 left / +1 right). The
// bullet inherits the shooter's team so it can't hit its own side.
Entity spawnBullet(Scene& s, EntityIndex shooter, float dir);

// Deterministic scatter of n crowd entities (index hash, no RNG).
void   spawnCrowd(Scene& s, int n);

// Destroy up to n crowd entities.
void   despawnCrowd(Scene& s, int n);

} // namespace sc
