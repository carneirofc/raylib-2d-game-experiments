#include "scene/TileMap.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace sc {

namespace {

constexpr int   kAtlasColumns = 20;
constexpr float kAtlasTile    = 18.0f;
constexpr float kBleedInset   = 0.02f;

struct ThemeArt {
    std::int16_t openTop;
    std::int16_t thinTop;
    int          backdropColumn;
    int          backdropColumns;
    Color        sky;
    Color        ground;
    Color        scenery = WHITE;
};

constexpr std::array<ThemeArt, THEME_COUNT> kThemes{{
    {20, 0, 6, 2, {127, 240, 165, 255}, {46, 176, 130, 255}},
    {60, 40, 4, 2, {251, 201, 123, 255}, {203, 129, 94, 255}},
    {100, 80, 0, 4, {223, 246, 245, 255}, {194, 227, 232, 255}},
    {100, 80, 0, 4, {98, 112, 150, 255}, {85, 103, 142, 255}, {112, 116, 156, 255}},
}};
constexpr std::int16_t kBody       = 120;
constexpr std::int16_t kBodyBottom = 140;

bool solidAt(const std::vector<std::string>& rows, int c, int r) {
    if (r < 0) return false;
    if (r >= static_cast<int>(rows.size())) return true;
    const int width = static_cast<int>(rows[r].size());
    if (c < 0 || c >= width) return true;
    return rows[r][c] == '#';
}

std::int16_t edgeVariant(bool left, bool right) {
    if (left && right) return 2;
    if (right) return 1;
    if (left) return 3;
    return 0;
}

std::int16_t solidFrame(const std::vector<std::string>& rows, int c, int r, const ThemeArt& art) {
    const std::int16_t edge  = edgeVariant(solidAt(rows, c - 1, r), solidAt(rows, c + 1, r));
    const bool         above = solidAt(rows, c, r - 1);
    const bool         below = solidAt(rows, c, r + 1);
    if (!above) return static_cast<std::int16_t>((below ? art.openTop : art.thinTop) + edge);
    return static_cast<std::int16_t>((below ? kBody : kBodyBottom) + edge);
}

std::int16_t decorationFrame(char tile) {
    switch (tile) {
        case ',': return 124;
        case ';': return 125;
        case 'T': return 126;
        case 't': return 127;
        case 'm': return 128;
        case '>': return 88;
        default:  return TileMap::kEmpty;
    }
}

Rectangle atlasRect(int frame) {
    return {(frame % kAtlasColumns) * kAtlasTile + kBleedInset,
            static_cast<float>(frame / kAtlasColumns) * kAtlasTile + kBleedInset,
            kAtlasTile - 2.0f * kBleedInset, kAtlasTile - 2.0f * kBleedInset};
}

} // namespace

Theme themeFromName(const std::string& name) {
    if (name == "sand") return THEME_SAND;
    if (name == "snow") return THEME_SNOW;
    if (name == "cave") return THEME_CAVE;
    return THEME_GRASS;
}

TileMap tilemapBuild(const std::vector<std::string>& rows, float tileSize, Theme theme) {
    TileMap map;
    map.tileSize = tileSize;
    map.theme    = theme;
    map.rows     = static_cast<int>(rows.size());
    map.cols     = rows.empty() ? 0 : static_cast<int>(rows.front().size());
    map.frames.assign(static_cast<std::size_t>(map.cols) * map.rows, TileMap::kEmpty);
    for (int r = 0; r < map.rows; ++r)
        for (int c = 0; c < map.cols; ++c)
            map.frames[r * map.cols + c] = rows[r][c] == '#'
                ? solidFrame(rows, c, r, kThemes[theme])
                : decorationFrame(rows[r][c]);
    return map;
}

std::vector<Rectangle> tilemapSolids(const std::vector<std::string>& rows, float tileSize) {
    std::vector<Rectangle>         solids;
    std::vector<std::vector<bool>> taken;
    for (const std::string& row : rows) taken.emplace_back(row.size(), false);

    const auto isFree = [&](std::size_t c, std::size_t r) {
        return rows[r][c] == '#' && !taken[r][c];
    };
    for (std::size_t r = 0; r < rows.size(); ++r) {
        for (std::size_t c = 0; c < rows[r].size(); ++c) {
            if (!isFree(c, r)) continue;
            std::size_t right = c;
            while (right < rows[r].size() && isFree(right, r)) ++right;
            std::size_t bottom = r + 1;
            const auto  rowMatches = [&](std::size_t y) {
                for (std::size_t x = c; x < right; ++x)
                    if (!isFree(x, y)) return false;
                return true;
            };
            while (bottom < rows.size() && rowMatches(bottom)) ++bottom;
            for (std::size_t y = r; y < bottom; ++y)
                std::fill(taken[y].begin() + c, taken[y].begin() + right, true);
            solids.push_back({c * tileSize, r * tileSize, (right - c) * tileSize, (bottom - r) * tileSize});
        }
    }
    return solids;
}

void tilemapDraw(const TileMap& map, const Texture2D& tiles, Rectangle view) {
    const int c0 = std::max(0, static_cast<int>(std::floor(view.x / map.tileSize)));
    const int r0 = std::max(0, static_cast<int>(std::floor(view.y / map.tileSize)));
    const int c1 = std::min(map.cols - 1, static_cast<int>((view.x + view.width) / map.tileSize));
    const int r1 = std::min(map.rows - 1, static_cast<int>((view.y + view.height) / map.tileSize));
    for (int r = r0; r <= r1; ++r) {
        for (int c = c0; c <= c1; ++c) {
            const std::int16_t frame = map.frames[r * map.cols + c];
            if (frame == TileMap::kEmpty) continue;
            const Rectangle dst{c * map.tileSize, r * map.tileSize, map.tileSize, map.tileSize};
            DrawTexturePro(tiles, atlasRect(frame), dst, {0.0f, 0.0f}, 0.0f, WHITE);
        }
    }
}

void backdropDraw(Theme theme, const Texture2D& backgrounds, Rectangle view, Vector2 worldSize) {
    constexpr float kCell     = 24.0f;
    constexpr float kScale    = 8.0f;
    constexpr float kParallax = 0.7f;
    constexpr float kHaze     = 0.55f;
    const ThemeArt& art       = kThemes[theme];
    const float     side      = kCell * kScale;
    const float     sceneryY  = view.y + view.height * 0.42f + (worldSize.y - view.y - view.height) * 0.15f;

    DrawRectangleRec(view, art.sky);
    DrawRectangleRec({view.x, sceneryY + side - 1.0f, view.width, view.y + view.height - sceneryY}, art.ground);

    const float drift = view.x * kParallax;
    const int   first = static_cast<int>(std::floor((view.x - drift) / side));
    const int   last  = static_cast<int>(std::floor((view.x + view.width - drift) / side));
    for (int i = first; i <= last; ++i) {
        const int column = art.backdropColumn + ((i % art.backdropColumns) + art.backdropColumns) % art.backdropColumns;
        const Rectangle src{column * kCell + kBleedInset, kCell + kBleedInset,
                            kCell - 2.0f * kBleedInset, kCell - 2.0f * kBleedInset};
        DrawTexturePro(backgrounds, src, {drift + i * side, sceneryY, side, side}, {0.0f, 0.0f}, 0.0f, art.scenery);
    }
    DrawRectangleRec(view, Fade(art.sky, kHaze));
}

} // namespace sc
