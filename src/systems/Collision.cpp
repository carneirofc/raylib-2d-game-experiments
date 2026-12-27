#include "systems/Collision.hpp"
#include <algorithm> // std::min

namespace sc {

namespace {

inline bool overlaps(const Rectangle& a, const Rectangle& b) {
    return a.x < b.x + b.width && a.x + a.width > b.x &&
           a.y < b.y + b.height && a.y + a.height > b.y;
}

void consumeBullets(World& w, const Level& lv, const SpatialGrid& grid) {
    for (const EntityIndex e : w.bullets) {
        const Rectangle box = worldBox(w, e);
        bool hit = false;
        gridQuery(grid, box, [&](std::uint32_t si) { hit = hit || overlaps(box, lv.solids[si]); });
        if (hit) worldQueueDestroy(w, e);
    }
}

void land(World& w, EntityIndex e, float impact, const JuiceConfig& juice, EventQueue& events) {
    w.flags[e] |= FLAG_GROUNDED;
    if (impact <= juice.landVelMin) return;
    juiceKick(w.fx[e], std::min(juice.landMax, juice.landBase + impact * juice.landPerVel),
              /*stretchTall=*/false);
    if (w.flags[e] & FLAG_PLAYER)
        eventEmit(events, EVENT_LAND, {w.pos[e].x + w.size[e].x * 0.5f, w.pos[e].y + w.size[e].y});
}

void resolveBody(World& w, EntityIndex e, const Level& lv, const SpatialGrid& grid,
                 const JuiceConfig& juice, EventQueue& events) {
    constexpr float kLandingTolerance = 0.5f;
    Vector2& v = w.vel[e];
    Rectangle   box         = worldBox(w, e);
    const float feetBefore  = w.prevPos[e].y + box.height;
    bool        grounded    = false;

    gridQuery(grid, box, [&](std::uint32_t si) {
        const Rectangle& solid = lv.solids[si];
        if (!overlaps(box, solid)) return;

        const float overlapX = std::min(box.x + box.width, solid.x + solid.width) - std::max(box.x, solid.x);
        const float overlapY = std::min(box.y + box.height, solid.y + solid.height) - std::max(box.y, solid.y);
        const bool  cameFromAbove = v.y >= 0.0f && feetBefore <= solid.y + kLandingTolerance;

        if (cameFromAbove || overlapX >= overlapY) {
            if (cameFromAbove || box.y < solid.y) {
                box.y = solid.y - box.height;
                if (!grounded) land(w, e, v.y, juice, events);
                grounded = true;
            } else {
                box.y += overlapY;
            }
            v.y = 0.0f;
        } else {
            box.x += box.x < solid.x ? -overlapX : overlapX;
            v.x = 0.0f;
        }
    });
    w.pos[e] = {box.x, box.y};
}

} // namespace

void collisionUpdate(World& w, const Level& lv, const SpatialGrid& grid,
                     const JuiceConfig& juice, EventQueue& events) {
    consumeBullets(w, lv, grid);
    for (std::size_t k = 0; k < w.aliveCount; ++k) {
        const EntityIndex e = w.dense[k];
        if (w.flags[e] & (FLAG_BULLET | FLAG_TRIGGER)) continue;
        w.flags[e] &= ~FLAG_GROUNDED;
        resolveBody(w, e, lv, grid, juice, events);
    }
}

} // namespace sc
