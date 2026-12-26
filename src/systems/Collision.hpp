#pragma once
#include "world/Events.hpp"
#include "world/World.hpp"
#include "scene/Level.hpp"
#include "scene/SpatialGrid.hpp"
#include "systems/Juice.hpp" // JuiceConfig, juiceKick (landing squash)
#include <raylib.h>

namespace sc {

// Consumes bullets that touch a solid, then resolves every body's AABB against the level solids, using the grid
// broad-phase to test only nearby solids. Pushes out
// along the smaller overlap axis, except that a body whose feet were above a solid
// last tick always lands on it (no snagging on seams between solids), sets/clears
// FLAG_GROUNDED, and zeroes velocity on the contact axis. The downward impact
// speed at first floor contact kicks the squash/stretch spring (juice).
void collisionUpdate(World& w, const Level& lv, const SpatialGrid& grid,
                     const JuiceConfig& juice, EventQueue& events);

} // namespace sc
