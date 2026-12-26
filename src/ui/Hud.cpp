#include "ui/Hud.hpp"
#include <algorithm>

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

void drawLabel(const char* text, int x, int y, int size, Color c) {
    DrawText(text, x + 2, y + 2, size, Color{0, 0, 0, 110});
    DrawText(text, x, y, size, c);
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
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{70, 120, 255, 60});
    for (int y = 0; y < GetScreenHeight(); y += 6)
        DrawRectangle(0, y, GetScreenWidth(), 2, Color{10, 20, 60, 50});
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

} // namespace

void drawCentered(const char* text, int y, int size, Color c) {
    drawLabel(text, (GetScreenWidth() - MeasureText(text, size)) / 2, y, size, c);
}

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
              1.0f - s.motion.dashCooldown / s.player.dashCooldown, Color{140, 240, 190, 255});
    drawDeathPrompt(s);
}

} // namespace sc
