#include "ui/Hud.hpp"
#include "ui/Widgets.hpp"
#include <algorithm>
#include <cmath>

namespace sc {

namespace {

constexpr int kCoinFrame      = 151;
constexpr int kHeartFull      = 44;
constexpr int kHeartHalf      = 45;
constexpr int kHeartEmpty     = 46;
constexpr int kHeartCount     = 5;
constexpr int kAtlasColumns   = 20;
constexpr float kAtlasTile    = 18.0f;

void drawIcon(const Texture2D& tiles, int frame, float x, float y, float side) {
    const Rectangle src{(frame % kAtlasColumns) * kAtlasTile,
                        static_cast<float>(frame / kAtlasColumns) * kAtlasTile, kAtlasTile, kAtlasTile};
    DrawTexturePro(tiles, src, {x, y, side, side}, {0.0f, 0.0f}, 0.0f, WHITE);
}

void drawHearts(const Texture2D& tiles, int health, int maxHealth) {
    const float halves = 2.0f * kHeartCount * static_cast<float>(std::max(0, health)) / maxHealth;
    for (int i = 0; i < kHeartCount; ++i) {
        const float left  = halves - 2.0f * i;
        const int   frame = left > 1.0f ? kHeartFull : (left > 0.0f ? kHeartHalf : kHeartEmpty);
        drawIcon(tiles, frame, 16.0f + i * 38.0f, 12.0f, 36.0f);
    }
}

void drawMeter(const char* label, Rectangle bar, float fraction, Color fill) {
    DrawRectangleRec({bar.x - 3, bar.y - 3, bar.width + 6, bar.height + 6}, Color{20, 24, 38, 200});
    DrawRectangleRec({bar.x, bar.y, bar.width * std::clamp(fraction, 0.0f, 1.0f), bar.height}, fill);
    drawLabel(label, static_cast<int>(bar.x + bar.width) + 12, static_cast<int>(bar.y) - 3, 18, RAYWHITE);
}

void drawRewindTint(const Scene& s) {
    if (!s.rewinding) return;
    if (!s.post.enabled) DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{70, 120, 255, 60});
    drawCentered("<<  REWIND", 90, 40, RAYWHITE);
}

void drawDeathPrompt(const Scene& s) {
    if (s.run.phase != RUN_DEAD || s.rewinding) return;
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{60, 10, 20, 130});
    const int middle = GetScreenHeight() / 2;
    drawCentered("OUCH!", middle - 70, 60, RAYWHITE);
    if (s.rewindEnergy > 0.0f && s.history.count > 0)
        drawCentered("Hold R to rewind time", middle + 10, 28, Color{150, 205, 255, 255});
    drawCentered("Jump to restart from the last checkpoint", middle + 48, 22, Color{225, 215, 220, 255});
}

void drawQuickItem(const Scene& s) {
    for (const ItemStack& slot : s.run.adventure.bag.slots) {
        if (slot.item == NO_ID || s.catalog.items[slot.item].kind != ITEM_CONSUMABLE) continue;
        drawSprite(s, s.catalog.items[slot.item].anim, {16.0f, 108.0f, 36.0f, 36.0f});
        drawLabel(TextFormat("x%d  [Q]", slot.count), 58, 118, 18, RAYWHITE);
        return;
    }
}

void drawQuestTracker(const Scene& s, int x, int y) {
    for (std::size_t i = 0; i < s.catalog.quests.size(); ++i) {
        const QuestProgress& progress = s.run.adventure.quests[i];
        const QuestDef&      quest    = s.catalog.quests[i];
        if (progress.status != QUEST_ACTIVE) continue;
        const char* line = TextFormat("%s  %d/%d", quest.hint.c_str(), progress.count, quest.count);
        drawLabel(line, x - MeasureText(line, 18), y, 18, Color{214, 222, 245, 255});
        y += 24;
    }
}

void drawNotices(const Scene& s) {
    int y = 150;
    for (const Notice& notice : s.notices) {
        const float alpha = std::clamp(notice.timeLeft * 2.0f, 0.0f, 1.0f);
        drawCentered(notice.text.c_str(), y, 24, Fade(kAccent, alpha));
        y += 32;
    }
}

void drawTalkPrompt(const Scene& s) {
    if (s.nearNpc == NO_ID || s.run.phase != RUN_PLAYING) return;
    drawCentered(TextFormat("[E] Talk to %s", s.catalog.npcs[s.nearNpc].name.c_str()),
                 GetScreenHeight() - 70, 24, RAYWHITE);
}

void drawBossBar(const Scene& s, EntityIndex player) {
    constexpr float kNear = 700.0f;
    if (player == INVALID_INDEX) return;
    for (std::size_t k = 0; k < s.world.aliveCount; ++k) {
        const EntityIndex e = s.world.dense[k];
        if (!(s.world.flags[e] & FLAG_ENEMY) || s.world.ai[e].behavior != AI_WARDEN) continue;
        if (std::fabs(s.world.pos[e].x - s.world.pos[player].x) > kNear) continue;
        const float width = GetScreenWidth() * 0.4f;
        const Rectangle bar{(GetScreenWidth() - width) * 0.5f, 52.0f, width, 14.0f};
        drawCentered("THE WARDEN", 20, 24, RAYWHITE);
        drawMeter("", bar, static_cast<float>(s.world.health[e]) / s.world.maxHealth[e], Color{255, 96, 84, 255});
        return;
    }
}

} // namespace

void hudDraw(const Scene& s) {
    const Texture2D&  tiles  = texGet(s.textures, s.tilesTex);
    const EntityIndex player = worldResolve(s.world, s.playerEntity);
    drawRewindTint(s);
    drawHearts(tiles, player == INVALID_INDEX ? 0 : s.world.health[player], s.combat.playerMaxHealth);

    const int right = GetScreenWidth() - 210;
    drawIcon(tiles, kCoinFrame, static_cast<float>(right), 8.0f, 40.0f);
    drawLabel(TextFormat("%d / %d", s.run.coins, s.run.coinsTotal), right + 46, 16, 26, RAYWHITE);
    drawLabel(TextFormat("%06d", s.run.score), right + 6, 50, 26, Color{255, 224, 120, 255});
    if (s.run.combo > 1)
        drawLabel(TextFormat("x%d", s.run.combo), right + 124, 48, 30, Color{255, 146, 96, 255});

    drawMeter("REWIND [R]", {20.0f, 62.0f, 150.0f, 12.0f},
              rewindSupports(s.world) ? s.rewindEnergy : 0.0f, Color{120, 190, 255, 255});
    drawMeter("DASH [SHIFT]", {20.0f, 88.0f, 150.0f, 12.0f},
              1.0f - s.motion.dashCooldown / s.stats.motion.dashCooldown, Color{140, 240, 190, 255});
    drawQuickItem(s);
    drawQuestTracker(s, GetScreenWidth() - 20, 88);
    drawBossBar(s, player);
    drawNotices(s);
    drawTalkPrompt(s);
    drawDeathPrompt(s);
}

} // namespace sc
