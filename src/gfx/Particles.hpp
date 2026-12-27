#pragma once
#include <raylib.h>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace sc {

struct BurstDef {
    int   count    = 0;
    float speedMin = 0.0f;
    float speedMax = 0.0f;
    float lift     = 0.0f;
    float gravity  = 0.0f;
    float life     = 0.4f;
    float size     = 4.0f;
    Color color    = WHITE;
};

struct Particles {
    static constexpr std::size_t kCapacity = 2048;

    std::vector<Vector2> pos;
    std::vector<Vector2> vel;
    std::vector<float>   life;
    std::vector<float>   lifeInverse;
    std::vector<float>   gravity;
    std::vector<float>   size;
    std::vector<Color>   color;
    std::size_t          count = 0;
    std::uint32_t        seed  = 0x9E3779B9u;
};

void particlesInit(Particles& p);
void particlesBurst(Particles& p, const BurstDef& def, Vector2 at);
void particlesUpdate(Particles& p, float dt);
void particlesDraw(const Particles& p);
inline void particlesClear(Particles& p) { p.count = 0; }

} // namespace sc
