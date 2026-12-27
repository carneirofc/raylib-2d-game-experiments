#include "systems/Lifetime.hpp"

namespace sc {

void lifetimeUpdate(World& w, float dt) {
    for (const EntityIndex e : w.bullets) {
        if (w.lifetime[e] < 0.0f) continue; // persistent
        w.lifetime[e] -= dt;
        if (w.lifetime[e] <= 0.0f) worldQueueDestroy(w, e);
    }
}

} // namespace sc
