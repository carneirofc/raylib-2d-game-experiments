#pragma once
#include "scene/Scene.hpp"

namespace sc {

// Turns each actor's Intent.fire into bullets, gated by a per-entity cooldown.
// Lives at scene level (not systems/) because firing allocates entities and
// emits events — it needs the whole Scene, not just the World arrays.
void weaponUpdate(Scene& s, float dt);

// Bullets against opposing-team actors. Actors are sorted by x so each bullet
// only tests the ones in its column. Bullets-vs-static-solids is handled in
// collisionUpdate instead.
void combatUpdate(Scene& s);

// Player touching enemies: landing on one from above stomps it, any other
// contact hurts.
void contactUpdate(Scene& s);

void supportUpdate(Scene& s);

void releaseDrop(Scene& s, EntityIndex e, Vector2 feet);

void hurtPlayer(Scene& s, EntityIndex player, int damage);
void killPlayer(Scene& s, EntityIndex player);

} // namespace sc
