#pragma once
#include "gfx/TextureCache.hpp"
#include <raylib.h>
#include <cstdint>
#include <string>
#include <vector>

namespace sc {

enum Theme : std::uint8_t { THEME_GRASS = 0, THEME_SAND, THEME_SNOW, THEME_CAVE, THEME_COUNT };

Theme themeFromName(const std::string& name);

struct TileMap {
    static constexpr std::int16_t kEmpty = -1;

    float                     tileSize = 36.0f;
    int                       cols     = 0;
    int                       rows     = 0;
    Theme                     theme    = THEME_GRASS;
    std::vector<std::int16_t> frames;
};

TileMap tilemapBuild(const std::vector<std::string>& rows, float tileSize, Theme theme);

std::vector<Rectangle> tilemapSolids(const std::vector<std::string>& rows, float tileSize);

void tilemapDraw(const TileMap& map, const Texture2D& tiles, Rectangle view);

void backdropDraw(Theme theme, const Texture2D& backgrounds, Rectangle view, Vector2 worldSize);

} // namespace sc
