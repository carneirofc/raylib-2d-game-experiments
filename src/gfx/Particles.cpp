#include "gfx/Particles.hpp"
#include <algorithm>
#include <cmath>

namespace sc {

static float nextUnit(std::uint32_t& seed) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return static_cast<float>(seed >> 8) / 16777216.0f;
}

static void removeAt(Particles& p, std::size_t i) {
    const std::size_t last = --p.count;
    p.pos[i]         = p.pos[last];
    p.vel[i]         = p.vel[last];
    p.life[i]        = p.life[last];
    p.lifeInverse[i] = p.lifeInverse[last];
    p.gravity[i]     = p.gravity[last];
    p.size[i]        = p.size[last];
    p.color[i]       = p.color[last];
}

void particlesInit(Particles& p) {
    p.pos.resize(Particles::kCapacity);
    p.vel.resize(Particles::kCapacity);
    p.life.resize(Particles::kCapacity);
    p.lifeInverse.resize(Particles::kCapacity);
    p.gravity.resize(Particles::kCapacity);
    p.size.resize(Particles::kCapacity);
    p.color.resize(Particles::kCapacity);
    p.count = 0;
}

void particlesBurst(Particles& p, const BurstDef& def, Vector2 at) {
    const std::size_t room  = p.pos.size() - p.count;
    const std::size_t spawn = std::min(room, static_cast<std::size_t>(std::max(0, def.count)));
    for (std::size_t n = 0; n < spawn; ++n) {
        const std::size_t i     = p.count++;
        const float       angle = nextUnit(p.seed) * 2.0f * PI;
        const float       speed = def.speedMin + (def.speedMax - def.speedMin) * nextUnit(p.seed);
        const float       life  = def.life * (0.6f + 0.4f * nextUnit(p.seed));
        p.pos[i]         = at;
        p.vel[i]         = {std::cos(angle) * speed, std::sin(angle) * speed - def.lift};
        p.life[i]        = life;
        p.lifeInverse[i] = 1.0f / life;
        p.gravity[i]     = def.gravity;
        p.size[i]        = def.size * (0.6f + 0.4f * nextUnit(p.seed));
        p.color[i]       = def.color;
    }
}

void particlesUpdate(Particles& p, float dt) {
    for (std::size_t i = 0; i < p.count;) {
        p.life[i] -= dt;
        if (p.life[i] <= 0.0f) {
            removeAt(p, i);
            continue;
        }
        p.vel[i].y += p.gravity[i] * dt;
        p.pos[i].x += p.vel[i].x * dt;
        p.pos[i].y += p.vel[i].y * dt;
        ++i;
    }
}

void particlesDraw(const Particles& p) {
    for (std::size_t i = 0; i < p.count; ++i) {
        const float left = p.life[i] * p.lifeInverse[i];
        const float side = p.size[i] * (0.4f + 0.6f * left);
        DrawRectangleRec({p.pos[i].x - side * 0.5f, p.pos[i].y - side * 0.5f, side, side},
                         Fade(p.color[i], left));
    }
}

} // namespace sc
