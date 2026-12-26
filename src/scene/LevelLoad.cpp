#include "scene/LevelLoad.hpp"
#include "systems/AI.hpp"   // aiBehaviorFromName
#include <nlohmann/json.hpp>
#include <raylib.h>
#include <algorithm>
#include <array>
#include <fstream>
#include <string>
#include <utility>

using nlohmann::json;

namespace sc {

namespace {

constexpr float kLegacyBody = 32.0f;

Vector2 feetFromCorner(const json& at) {
    return {at.value("x", 0.0f) + kLegacyBody * 0.5f, at.value("y", 0.0f) + kLegacyBody};
}

void parseSolids(const json& j, Level& lv) {
    if (!j.contains("solids")) return;
    for (const auto& s : j.at("solids"))
        levelAddSolid(lv, Rectangle{s.value("x", 0.0f), s.value("y", 0.0f),
                                    s.value("w", 0.0f), s.value("h", 0.0f)});
}

void parseSpawns(const json& j, LevelSpawn& sp) {
    if (!j.contains("spawn")) return;
    const auto& s = j.at("spawn");
    if (s.contains("player")) sp.player = feetFromCorner(s.at("player"));
    sp.crowd = s.value("crowd", 0);
    if (!s.contains("enemies")) return;
    for (const auto& en : s.at("enemies"))
        sp.enemies.push_back({feetFromCorner(en), aiBehaviorFromName(en.value("type", std::string{})), {}});
}

void placeSymbol(char symbol, Vector2 feet, LevelSpawn& sp) {
    switch (symbol) {
        case 'P': sp.player = feet; break;
        case 'p': sp.enemies.push_back({feet, AI_PATROL, {}}); break;
        case 'c': sp.enemies.push_back({feet, AI_CHASER, {}}); break;
        case 's': sp.enemies.push_back({feet, AI_SENTRY, {}}); break;
        case 'f': sp.enemies.push_back({feet, AI_FLYER, {}}); break;
        case 'r': sp.enemies.push_back({feet, AI_COWARD, {}}); break;
        case 'g': sp.enemies.push_back({feet, AI_GUARD, {}}); break;
        case 'k': sp.enemies.push_back({feet, AI_SEEKER, {}}); break;
        case 'n': sp.enemies.push_back({feet, AI_MENDER, {}}); break;
        case 'W': sp.enemies.push_back({feet, AI_WARDEN, {}}); break;
        case 'o': sp.triggers.push_back({feet, TRIGGER_COIN}); break;
        case '+': sp.triggers.push_back({feet, TRIGGER_HEART}); break;
        case '^': sp.triggers.push_back({feet, TRIGGER_SPIKES}); break;
        case '!': sp.triggers.push_back({feet, TRIGGER_SPRING}); break;
        case 'C': sp.triggers.push_back({feet, TRIGGER_CHECKPOINT}); break;
        case 'G': sp.triggers.push_back({feet, TRIGGER_GOAL}); break;
        default: break;
    }
}

void placeNamed(const json& entry, Vector2 feet, LevelSpawn& sp) {
    if (entry.contains("item")) sp.items.push_back({feet, entry.at("item").get<std::string>()});
    if (entry.contains("npc")) sp.npcs.push_back({feet, entry.at("npc").get<std::string>()});
    if (entry.contains("enemy"))
        sp.enemies.push_back({feet, aiBehaviorFromName(entry.at("enemy").get<std::string>()),
                              entry.value("drop", std::string{})});
}

void parseStory(const json& j, Level& lv, LevelSpawn& sp) {
    lv.intro    = j.value("intro", std::string{});
    lv.outro    = j.value("outro", std::string{});
    sp.goalItem = j.value("goalItem", std::string{});
    if (!j.contains("ambient")) return;
    const auto light = j.at("ambient").get<std::array<float, 3>>();
    lv.ambient = {light[0], light[1], light[2]};
}

void addSideWalls(Level& lv, float thickness) {
    const float reach = lv.worldH;
    levelAddSolid(lv, {-thickness, -reach, thickness, lv.worldH + 2.0f * reach});
    levelAddSolid(lv, {lv.worldW, -reach, thickness, lv.worldH + 2.0f * reach});
}

void parseTiles(const json& j, Level& lv, LevelSpawn& sp) {
    if (!j.contains("tiles")) return;
    const auto& t    = j.at("tiles");
    const float size = t.value("size", 36.0f);
    auto        rows = t.at("rows").get<std::vector<std::string>>();
    std::size_t cols = 0;
    for (const std::string& row : rows) cols = std::max(cols, row.size());
    for (std::string& row : rows) row.resize(cols, '.');

    lv.tiles  = tilemapBuild(rows, size, themeFromName(t.value("theme", std::string{})));
    lv.worldW = static_cast<float>(cols) * size;
    lv.worldH = static_cast<float>(rows.size()) * size;
    for (const Rectangle& solid : tilemapSolids(rows, size)) levelAddSolid(lv, solid);
    addSideWalls(lv, size);

    const json legend = t.value("legend", json::object());
    for (std::size_t r = 0; r < rows.size(); ++r)
        for (std::size_t c = 0; c < cols; ++c) {
            const Vector2 feet{(c + 0.5f) * size, (r + 1.0f) * size};
            const auto    named = legend.find(std::string(1, rows[r][c]));
            if (named != legend.end()) placeNamed(*named, feet, sp);
            else                       placeSymbol(rows[r][c], feet, sp);
        }
}

} // namespace

bool levelLoad(Level& out, LevelSpawn& spawn, const char* path) {
    std::ifstream f(path);
    if (!f) {
        TraceLog(LOG_WARNING, "levelLoad: cannot open %s", path);
        return false;
    }
    Level      lv;
    LevelSpawn sp;
    try {
        const json j = json::parse(f);
        lv.name = j.value("name", std::string{});
        if (j.contains("world")) {
            lv.worldW = j.at("world").value("width", 0.0f);
            lv.worldH = j.at("world").value("height", 0.0f);
        }
        if (j.contains("grid")) sp.cellSize = j.at("grid").value("cellSize", 128.0f);
        parseSolids(j, lv);
        parseSpawns(j, sp);
        parseTiles(j, lv, sp);
        parseStory(j, lv, sp);
    } catch (const json::exception& e) {
        TraceLog(LOG_WARNING, "levelLoad: bad data in %s: %s", path, e.what());
        return false;
    }
    out   = std::move(lv);
    spawn = std::move(sp);
    TraceLog(LOG_INFO, "levelLoad: %s (%zu solids, crowd %d)", path, out.solids.size(), spawn.crowd);
    return true;
}

} // namespace sc
