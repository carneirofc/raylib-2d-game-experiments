#include "scene/AssetManifest.hpp"
#include <nlohmann/json.hpp>
#include <raylib.h>
#include <array>
#include <fstream>

using nlohmann::json;

namespace sc {

// --- Generate a placeholder sheet (PNG + JSON) so the demo runs unconfigured.
// Moved verbatim from the old Game.cpp bootstrap; driven by the manifest's
// "generateIfMissing" flag rather than hardcoded paths.
static void generatePlaceholder(const std::string& pngPath, const std::string& jsonPath) {
    if (FileExists(pngPath.c_str()) && FileExists(jsonPath.c_str())) return;

    constexpr int kFrame = 32, kCols = 4, kRows = 4;
    Image img = GenImageColor(kCols * kFrame, kRows * kFrame, BLANK);
    for (int r = 0; r < kRows; ++r) {
        for (int c = 0; c < kCols; ++c) {
            int idx = r * kCols + c;
            float h = (idx / static_cast<float>(kCols * kRows)) * 360.0f;
            Color body = ColorFromHSV(h, 0.6f, 0.9f);
            int x0 = c * kFrame, y0 = r * kFrame;
            ImageDrawRectangle(&img, x0 + 4, y0 + 4, kFrame - 8, kFrame - 8, body);
            int mx = x0 + 8 + (idx % 3) * 6;
            ImageDrawRectangle(&img, mx, y0 + 10, 5, 5, RAYWHITE);
        }
    }
    ExportImage(img, pngPath.c_str());
    UnloadImage(img);

    std::ofstream out(jsonPath);
    out << R"({
  "texture": "player.png",
  "grid": { "frameW": 32, "frameH": 32, "margin": 0, "spacing": 0 },
  "animations": {
    "idle": { "frames": [0, 1, 2, 3], "fps": 6, "loop": true },
    "run":  { "frames": [4, 5, 6, 7], "fps": 12, "loop": true },
    "jump": { "frames": [8, 9], "fps": 8, "loop": false }
  }
})" << '\n';
    TraceLog(LOG_INFO, "Generated placeholder assets at %s", pngPath.c_str());
}

// Derive the placeholder PNG path from a sheet's JSON path: same dir, .png ext.
static std::string pngFromJson(const std::string& jsonPath) {
    std::string p = jsonPath;
    if (auto dot = p.find_last_of('.'); dot != std::string::npos) p = p.substr(0, dot);
    return p + ".png";
}

static constexpr std::array<const char*, ROLE_COUNT> kRoleNames{
    "player", "crowd",  "bullet",
    "patrol", "chaser", "sentry", "flyer",  "coward", "guard", "seeker", "mender", "warden",
    "coin",   "heart",  "spikes", "spring", "checkpoint", "goal",
    "item",   "npc",
};

static RoleDef parseRole(const json& r, const AnimationBank& bank) {
    const auto animOr = [&](const char* key, int fallback) {
        const int id = bankAnimId(bank, r.value(key, std::string{}));
        return id >= 0 ? id : fallback;
    };
    RoleDef def;
    def.idle = animOr("idle", -1);
    def.run  = animOr("run", def.idle);
    def.jump = animOr("jump", def.run);
    if (r.contains("size")) {
        const auto size = r.at("size").get<std::array<float, 2>>();
        def.size = {size[0], size[1]};
    }
    def.health = r.value("health", 0);
    if (r.contains("light")) {
        const json& light = r.at("light");
        const auto  color = light.at("color").get<std::array<float, 3>>();
        def.lightRadius   = light.at("radius").get<float>();
        def.lightColor    = {color[0], color[1], color[2]};
    }
    return def;
}

static json readManifest(const char* path) {
    std::ifstream f(path);
    if (!f) TraceLog(LOG_WARNING, "manifest: cannot open %s", path);
    return f ? json::parse(f) : json::object();
}

bool manifestLoadSheets(AnimationBank& bank, TextureCache& textures, const char* manifestPath) {
    try {
        const json        j        = readManifest(manifestPath);
        const std::string assetDir = j.value("assetDir", std::string{});
        bool              loaded   = j.contains("sheets");
        for (const auto& sh : j.value("sheets", json::array())) {
            const std::string name     = sh.value("name", std::string{});
            const std::string jsonPath = sh.value("json", std::string{});
            if (name.empty() || jsonPath.empty()) continue;
            if (sh.value("generateIfMissing", false))
                generatePlaceholder(pngFromJson(jsonPath), jsonPath);
            loaded = bankLoadSheet(bank, name, jsonPath, assetDir, textures) && loaded;
        }
        return loaded;
    } catch (const json::exception& e) {
        TraceLog(LOG_WARNING, "manifest: bad data in %s: %s", manifestPath, e.what());
        return false;
    }
}

bool manifestLoadRoles(const AnimationBank& bank, const char* manifestPath, RoleTable& roles) {
    try {
        const json j = readManifest(manifestPath);
        if (!j.contains("roles")) return false;
        const json& named = j.at("roles");
        for (std::size_t i = 0; i < roles.size(); ++i)
            if (named.contains(kRoleNames[i])) roles[i] = parseRole(named.at(kRoleNames[i]), bank);
        return true;
    } catch (const json::exception& e) {
        TraceLog(LOG_WARNING, "manifest: bad data in %s: %s", manifestPath, e.what());
        return false;
    }
}

} // namespace sc
