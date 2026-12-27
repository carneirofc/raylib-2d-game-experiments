#include "audio/SoundCache.hpp"

namespace sc {

static std::uint16_t store(SoundCache& c, const std::string& path, Sound s) {
    auto id = static_cast<std::uint16_t>(c.sounds.size());
    c.sounds.push_back(s);
    c.byPath.emplace(path, id);
    return id;
}

std::uint16_t sfxLoad(SoundCache& c, const std::string& path) {
    if (auto it = c.byPath.find(path); it != c.byPath.end()) return it->second;
    return store(c, path, LoadSound(path.c_str())); // missing file -> empty Sound, logged by raylib
}

std::uint16_t sfxLoadOr(SoundCache& c, const std::string& path, const SfxPatch& fallback) {
    if (FileExists(path.c_str())) return sfxLoad(c, path);
    if (auto it = c.byPath.find(path); it != c.byPath.end()) return it->second;
    const Wave  wave  = synthesizeWave(fallback);
    const Sound sound = LoadSoundFromWave(wave);
    UnloadWave(wave);
    return store(c, path, sound);
}

void sfxUnloadAll(SoundCache& c) {
    for (auto& s : c.sounds)
        if (s.frameCount > 0) UnloadSound(s);
    c.sounds.clear();
    c.byPath.clear();
}

} // namespace sc
