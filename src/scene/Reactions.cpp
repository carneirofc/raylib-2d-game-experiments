#include "scene/Reactions.hpp"
#include "scene/Scene.hpp"
#include <algorithm>
#include <array>

namespace sc {

namespace {

struct Reaction {
    const char* soundFile;
    SfxPatch    sound;
    BurstDef    burst;
    float       shake     = 0.0f;
    int         score     = 0;
    float       recharge  = 0.0f;
};

constexpr Color kDust{236, 226, 208, 255};
constexpr Color kGold{255, 214, 79, 255};
constexpr Color kEmber{255, 122, 66, 255};
constexpr Color kSky{120, 214, 255, 255};
constexpr Color kRose{255, 92, 108, 255};
constexpr Color kMint{130, 255, 180, 255};

constexpr std::array<Reaction, EVENT_COUNT> kReactions{{
    {"assets/sounds/jump.wav", {260, 520, 0.12f, 0.0f, 0.16f}, {6, 20, 70, 10, 120, 0.30f, 5, kDust}},
    {"assets/sounds/air_jump.wav", {380, 760, 0.12f, 0.0f, 0.16f}, {12, 60, 130, 0, 0, 0.30f, 5, kSky}},
    {"assets/sounds/land.wav", {150, 60, 0.07f, 0.6f, 0.18f}, {10, 30, 110, 20, 260, 0.35f, 5, kDust}},
    {"assets/sounds/dash.wav", {900, 180, 0.16f, 0.7f, 0.18f}, {16, 30, 140, 0, 0, 0.35f, 6, kSky}},
    {"assets/sounds/shoot.wav", {880, 220, 0.09f, 0.1f, 0.14f}, {}},
    {"assets/sounds/hit.wav", {320, 90, 0.08f, 0.5f, 0.20f}, {6, 60, 160, 0, 200, 0.25f, 4, kGold}, 0.12f},
    {"assets/sounds/hurt.wav", {300, 70, 0.22f, 0.4f, 0.26f}, {14, 60, 200, 40, 400, 0.45f, 5, kRose}, 0.45f},
    {"assets/sounds/player_die.wav", {420, 40, 0.60f, 0.3f, 0.28f}, {40, 80, 320, 80, 500, 0.80f, 7, kRose}, 0.90f},
    {"assets/sounds/enemy_die.wav", {240, 40, 0.24f, 0.6f, 0.24f}, {24, 60, 260, 60, 500, 0.55f, 6, kEmber}, 0.30f, 100},
    {"assets/sounds/stomp.wav", {180, 420, 0.10f, 0.2f, 0.22f}, {8, 60, 160, 0, 300, 0.30f, 5, kDust}, 0.15f, 50},
    {"assets/sounds/coin.wav", {990, 1480, 0.12f, 0.0f, 0.14f}, {8, 30, 110, 20, 0, 0.35f, 4, kGold}, 0.0f, 10, 0.06f},
    {"assets/sounds/heart.wav", {520, 1040, 0.22f, 0.0f, 0.16f}, {14, 30, 120, 40, 0, 0.55f, 5, kRose}, 0.0f, 25},
    {"assets/sounds/spring.wav", {180, 900, 0.20f, 0.0f, 0.18f}, {10, 40, 120, 60, 200, 0.35f, 5, kDust}},
    {"assets/sounds/checkpoint.wav", {440, 880, 0.30f, 0.0f, 0.16f}, {24, 60, 180, 80, 160, 0.70f, 5, kGold}, 0.0f, 50, 1.0f},
    {"assets/sounds/goal.wav", {520, 1560, 0.60f, 0.0f, 0.18f}, {80, 100, 380, 120, 300, 1.20f, 7, kGold}, 0.0f, 500},
    {"assets/sounds/item.wav", {620, 1240, 0.16f, 0.0f, 0.16f}, {12, 30, 120, 40, 0, 0.45f, 5, kSky}, 0.0f, 25},
    {"assets/sounds/shard.wav", {440, 1760, 0.55f, 0.0f, 0.18f}, {60, 80, 320, 60, 60, 1.10f, 6, kSky}, 0.0f, 250, 1.0f},
    {"assets/sounds/use.wav", {700, 980, 0.14f, 0.0f, 0.14f}, {14, 40, 120, 60, 0, 0.45f, 5, kMint}},
    {"assets/sounds/denied.wav", {190, 120, 0.14f, 0.1f, 0.16f}, {}},
    {"assets/sounds/quest.wav", {392, 784, 0.35f, 0.0f, 0.15f}, {20, 40, 160, 60, 0, 0.70f, 5, kGold}},
    {"assets/sounds/quest_done.wav", {523, 1568, 0.50f, 0.0f, 0.17f}, {50, 80, 280, 100, 200, 1.00f, 6, kGold}, 0.0f, 300},
    {"assets/sounds/alert.wav", {740, 1100, 0.10f, 0.1f, 0.18f}, {}},
    {"assets/sounds/mend.wav", {500, 760, 0.18f, 0.0f, 0.10f}, {8, 20, 70, 50, 0, 0.50f, 4, kMint}},
}};

bool startsCombo(EventType type) {
    return type == EVENT_COIN || type == EVENT_ENEMY_DIED || type == EVENT_STOMP;
}

void addScore(RunState& run, EventType type, int points) {
    constexpr int   kMaxCombo    = 8;
    constexpr float kComboWindow = 2.5f;
    if (startsCombo(type)) {
        run.combo     = std::min(run.combo + 1, kMaxCombo);
        run.comboLeft = kComboWindow;
    }
    run.score += points * std::max(1, run.combo);
}

} // namespace

void reactionsLoadSounds(Scene& s) {
    for (std::size_t i = 0; i < kReactions.size(); ++i)
        s.eventSounds[i] = sfxLoadOr(s.sounds, kReactions[i].soundFile, kReactions[i].sound);
}

void reactionsUpdate(Scene& s) {
    std::array<bool, EVENT_COUNT> heard{};
    for (const GameEvent& event : s.events.events) {
        const Reaction& reaction = kReactions[event.type];
        particlesBurst(s.particles, reaction.burst, event.at);
        if (reaction.shake > 0.0f) sceneShake(s, reaction.shake);
        if (reaction.score > 0) addScore(s.run, event.type, reaction.score);
        s.rewindEnergy   = std::min(1.0f, s.rewindEnergy + reaction.recharge);
        heard[event.type] = true;
    }
    for (std::size_t i = 0; i < heard.size(); ++i)
        if (heard[i]) sfxPlay(s.sounds, s.eventSounds[i]);
    s.events.events.clear();
}

} // namespace sc
