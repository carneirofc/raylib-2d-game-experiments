#include "gfx/AnimationBank.hpp"
#include <nlohmann/json.hpp>
#include <raylib.h>
#include <fstream>

using nlohmann::json;

namespace sc {

static SpriteSheet parseSheet(const json& j, std::uint16_t texId, const Texture2D& tex) {
    SpriteSheet s{};
    s.texId = texId;
    s.texW  = tex.width;
    s.texH  = tex.height;
    if (j.contains("grid")) {
        const auto& g  = j.at("grid");
        s.grid.frameW  = g.value("frameW", 32);
        s.grid.frameH  = g.value("frameH", 32);
        s.grid.margin  = g.value("margin", 0);
        s.grid.spacing = g.value("spacing", 0);
    }
    s.scale     = j.value("scale", 0.0f);
    s.facesLeft = j.value("facesLeft", false);
    sheetRecompute(s);
    return s;
}

static std::vector<AnimationDef> parseAnimations(const json& j) {
    std::vector<AnimationDef> out;
    if (!j.contains("animations")) return out;
    for (const auto& [name, a] : j.at("animations").items()) {
        AnimationDef d;
        d.name   = name;
        d.fps    = a.value("fps", 8.0f);
        d.loop   = a.value("loop", true);
        d.frames = a.value("frames", std::vector<int>{});
        out.push_back(std::move(d));
    }
    return out;
}

static void storeAnimations(AnimationBank& b, std::uint16_t sheetIdx,
                            std::vector<AnimationDef> parsed) {
    for (std::size_t i = 0; i < b.defs.size(); ++i)
        if (b.defSheet[i] == sheetIdx) b.defs[i].frames.clear();

    for (AnimationDef& d : parsed) {
        const std::string key = b.sheetName[sheetIdx] + ":" + d.name;
        if (auto it = b.nameToId.find(key); it != b.nameToId.end()) {
            b.defs[it->second] = std::move(d);
            continue;
        }
        b.nameToId[key] = static_cast<int>(b.defs.size());
        b.defs.push_back(std::move(d));
        b.defSheet.push_back(sheetIdx);
    }
}

static bool bankParseInto(AnimationBank& b, std::uint16_t sheetIdx,
                          const std::string& jsonPath, const std::string& assetDir,
                          TextureCache& textures) {
    std::ifstream f(jsonPath);
    if (!f) {
        TraceLog(LOG_WARNING, "AnimationBank: cannot open %s", jsonPath.c_str());
        return false;
    }
    try {
        const json                j       = json::parse(f);
        std::vector<AnimationDef> parsed  = parseAnimations(j);
        const std::string         texFile = j.value("texture", std::string{});
        const std::uint16_t       texId =
            texLoad(textures, assetDir.empty() ? texFile : assetDir + "/" + texFile);
        b.sheets[sheetIdx] = parseSheet(j, texId, texGet(textures, texId));
        storeAnimations(b, sheetIdx, std::move(parsed));
    } catch (const json::exception& e) {
        TraceLog(LOG_WARNING, "AnimationBank: bad data in %s: %s", jsonPath.c_str(), e.what());
        return false;
    }
    bankBake(b);
    TraceLog(LOG_INFO, "AnimationBank: loaded sheet '%s' (%zu anims)",
             b.sheetName[sheetIdx].c_str(), bankAnimsOfSheet(b, sheetIdx).size());
    return true;
}

static Rectangle insetAgainstBleeding(Rectangle r) {
    constexpr float kInset = 0.02f;
    return {r.x + kInset, r.y + kInset, r.width - 2.0f * kInset, r.height - 2.0f * kInset};
}

void bankBake(AnimationBank& b) {
    b.clips.clear();
    b.clipFrames.clear();
    for (std::size_t i = 0; i < b.defs.size(); ++i) {
        const AnimationDef& d     = b.defs[i];
        const SpriteSheet&  sheet = b.sheets[b.defSheet[i]];
        AnimClip clip;
        clip.firstFrame = static_cast<std::uint32_t>(b.clipFrames.size());
        clip.length     = static_cast<std::uint16_t>(d.frames.size());
        clip.texId      = sheet.texId;
        clip.duration   = animFrameDuration(d);
        clip.drawSize   = {sheet.grid.frameW * sheet.scale, sheet.grid.frameH * sheet.scale};
        clip.loop       = d.loop;
        clip.facesLeft  = sheet.facesLeft;
        for (int frame : d.frames)
            b.clipFrames.push_back(insetAgainstBleeding(sheetFrameRect(sheet, frame)));
        b.clips.push_back(clip);
    }
}

bool bankLoadSheet(AnimationBank& b, const std::string& name,
                   const std::string& jsonPath, const std::string& assetDir,
                   TextureCache& textures) {
    std::uint16_t idx;
    if (auto it = b.nameToSheet.find(name); it != b.nameToSheet.end()) {
        idx = it->second; // reload into existing slot
    } else {
        idx = static_cast<std::uint16_t>(b.sheets.size());
        b.sheets.emplace_back();
        b.sheetName.push_back(name);
        b.sheetJson.push_back(jsonPath);
        b.nameToSheet.emplace(name, idx);
    }
    b.sheetJson[idx] = jsonPath;
    return bankParseInto(b, idx, jsonPath, assetDir, textures);
}

bool bankReloadSheet(AnimationBank& b, const std::string& name, TextureCache& textures) {
    auto it = b.nameToSheet.find(name);
    if (it == b.nameToSheet.end()) return false;
    std::uint16_t idx = it->second;
    std::string jp = b.sheetJson[idx];
    std::string dir;
    if (auto slash = jp.find_last_of("/\\"); slash != std::string::npos)
        dir = jp.substr(0, slash);
    return bankParseInto(b, idx, jp, dir, textures);
}

bool bankSaveSheet(const AnimationBank& b, std::uint16_t idx) {
    if (idx >= b.sheets.size()) return false;
    const SpriteSheet& sh = b.sheets[idx];

    json j;
    {
        std::ifstream in(b.sheetJson[idx]);
        if (in) {
            try { json old; in >> old; j["texture"] = old.value("texture", std::string{}); }
            catch (...) {}
        }
    }
    j["scale"]     = sh.scale;
    j["facesLeft"] = sh.facesLeft;
    j["grid"] = {{"frameW", sh.grid.frameW}, {"frameH", sh.grid.frameH},
                 {"margin", sh.grid.margin}, {"spacing", sh.grid.spacing}};

    json anims = json::object();
    for (std::size_t i = 0; i < b.defs.size(); ++i) {
        if (b.defSheet[i] != idx) continue;
        const AnimationDef& d = b.defs[i];
        anims[d.name] = {{"frames", d.frames}, {"fps", d.fps}, {"loop", d.loop}};
    }
    j["animations"] = anims;

    std::ofstream out(b.sheetJson[idx]);
    if (!out) {
        TraceLog(LOG_WARNING, "AnimationBank: cannot write %s", b.sheetJson[idx].c_str());
        return false;
    }
    out << j.dump(2) << '\n';
    TraceLog(LOG_INFO, "AnimationBank: saved %s", b.sheetJson[idx].c_str());
    return true;
}

int bankAnimId(const AnimationBank& b, const std::string& sheetAnim) {
    auto it = b.nameToId.find(sheetAnim);
    return it == b.nameToId.end() ? -1 : it->second;
}

std::vector<int> bankAnimsOfSheet(const AnimationBank& b, std::uint16_t idx) {
    std::vector<int> out;
    for (std::size_t i = 0; i < b.defSheet.size(); ++i)
        if (b.defSheet[i] == idx) out.push_back(static_cast<int>(i));
    return out;
}

} // namespace sc
