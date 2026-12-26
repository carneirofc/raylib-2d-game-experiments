#include "systems/brains/Brains.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace sc {

namespace {

struct Situation {
    float       playerDx       = 0.0f;
    float       playerDistance = 1e9f;
    EntityIndex patient        = INVALID_INDEX;
    float       patientDx      = 0.0f;
    float       patientHurt    = 0.0f;
};

struct Option {
    float (*score)(const Situation&, const AIConfig&);
    void  (*act)(World&, EntityIndex, const AIContext&, const Situation&);
};

Situation observe(const World& w, EntityIndex e, const AIContext& ctx) {
    Situation s;
    if (ctx.player != INVALID_INDEX) {
        const Vector2 d  = offsetToPlayer(w, e, ctx.player);
        s.playerDx       = d.x;
        s.playerDistance = std::sqrt(d.x * d.x + d.y * d.y);
    }
    s.patient = mostHurtAlly(w, e, ctx.cfg.mendSearch);
    if (s.patient != INVALID_INDEX) {
        s.patientDx   = worldCenter(w, s.patient).x - worldCenter(w, e).x;
        s.patientHurt = 1.0f - static_cast<float>(w.health[s.patient]) / w.maxHealth[s.patient];
    }
    return s;
}

float scoreFlee(const Situation& s, const AIConfig& cfg) {
    return std::clamp(1.0f - s.playerDistance / cfg.fearRange, 0.0f, 1.0f);
}
float scoreMend(const Situation& s, const AIConfig&) {
    return s.patient == INVALID_INDEX ? 0.0f : 0.25f + 0.4f * s.patientHurt;
}
float scoreWander(const Situation&, const AIConfig&) { return 0.1f; }

void flee(World& w, EntityIndex e, const AIContext& ctx, const Situation& s) {
    const float dir = s.playerDx > 0.0f ? -1.0f : 1.0f;
    walkToward(w, e, worldCenter(w, e).x + dir * 100.0f, ctx.cfg.fleePace, ctx);
}
void mend(World& w, EntityIndex e, const AIContext& ctx, const Situation& s) {
    if (std::fabs(s.patientDx) > ctx.cfg.mendReach * 0.8f)
        walkToward(w, e, worldCenter(w, s.patient).x, ctx.cfg.chasePace, ctx);
    faceToward(w, e, s.patientDx);
    w.intent[e].mend = true;
}
void wander(World& w, EntityIndex e, const AIContext& ctx, const Situation&) { aiPatrol(w, e, ctx); }

constexpr std::array<Option, 3> kOptions{{{scoreFlee, flee}, {scoreMend, mend}, {scoreWander, wander}}};

} // namespace

EntityIndex mostHurtAlly(const World& w, EntityIndex self, float reach) {
    const Vector2 from  = worldCenter(w, self);
    EntityIndex   best  = INVALID_INDEX;
    float         worst = 1.0f;
    for (const EntityIndex a : w.wounded) {
        if (a == self || w.team[a] != w.team[self]) continue;
        if (std::fabs(worldCenter(w, a).x - from.x) > reach || std::fabs(worldCenter(w, a).y - from.y) > reach) continue;
        const float fraction = static_cast<float>(w.health[a]) / w.maxHealth[a];
        if (fraction >= worst) continue;
        worst = fraction;
        best  = a;
    }
    return best;
}

void aiMender(World& w, EntityIndex e, const AIContext& ctx) {
    const Situation s    = observe(w, e, ctx);
    std::size_t     best = 0;
    float           high = -1.0f;
    for (std::size_t i = 0; i < kOptions.size(); ++i) {
        const float score = kOptions[i].score(s, ctx.cfg);
        if (score <= high) continue;
        high = score;
        best = i;
    }
    w.ai[e].state = static_cast<std::uint8_t>(best);
    kOptions[best].act(w, e, ctx, s);
}

} // namespace sc
