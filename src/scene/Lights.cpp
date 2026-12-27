#include "scene/Lights.hpp"
#include "scene/Scene.hpp"
#include <cmath>

namespace sc {

void lightsCollect(const Scene& s, const Camera2D& cam, float alpha, std::vector<Light>& lights) {
    lights.clear();
    const World&      w      = s.world;
    const EntityIndex player = worldResolve(w, s.playerEntity);
    const float       width  = static_cast<float>(GetScreenWidth());
    const float       height = static_cast<float>(GetScreenHeight());

    const auto add = [&](EntityIndex e, float radius) {
        const Vector2 at{w.prevPos[e].x + (w.pos[e].x - w.prevPos[e].x) * alpha + w.size[e].x * 0.5f,
                         w.prevPos[e].y + (w.pos[e].y - w.prevPos[e].y) * alpha + w.size[e].y * 0.5f};
        const Vector2 p       = GetWorldToScreen2D(at, cam);
        const float   flicker = 1.0f + 0.04f * std::sin(s.clock * 9.0f + static_cast<float>(e) * 1.7f);
        const float   reach   = radius * cam.zoom * flicker;
        if (p.x < -reach || p.y < -reach || p.x > width + reach || p.y > height + reach) return;
        lights.push_back({{p.x, p.y, reach}, s.roles[w.role[e]].lightColor});
    };

    if (player != INVALID_INDEX) add(player, s.stats.lightRadius);
    for (std::size_t k = 0; k < w.aliveCount && lights.size() < kMaxLights; ++k) {
        const EntityIndex e      = w.dense[k];
        const float       radius = s.roles[w.role[e]].lightRadius;
        if (e != player && radius > 0.0f) add(e, radius);
    }
}

} // namespace sc
