#include "audio/Synth.hpp"
#include <cmath>
#include <cstdint>

namespace sc {

Wave synthesizeWave(const SfxPatch& patch) {
    constexpr unsigned kSampleRate = 22050;
    const auto frames  = static_cast<unsigned>(patch.seconds * kSampleRate);
    auto*      samples = static_cast<std::int16_t*>(MemAlloc(frames * sizeof(std::int16_t)));

    float         phase = 0.0f;
    std::uint32_t lfsr  = 0xACE1u;
    float         hiss  = 1.0f;
    for (unsigned i = 0; i < frames; ++i) {
        const float progress = static_cast<float>(i) / static_cast<float>(frames);
        const float hz       = patch.startHz * std::pow(patch.endHz / patch.startHz, progress);
        phase += hz / kSampleRate;
        if (phase >= 1.0f) {
            phase -= 1.0f;
            lfsr = (lfsr >> 1) ^ ((lfsr & 1u) ? 0xB400u : 0u);
            hiss = (lfsr & 1u) ? 1.0f : -1.0f;
        }
        const float square   = phase < 0.5f ? 1.0f : -1.0f;
        const float envelope = (1.0f - progress) * (1.0f - progress);
        const float sample   = (square * (1.0f - patch.noise) + hiss * patch.noise) * envelope;
        samples[i] = static_cast<std::int16_t>(sample * patch.volume * 32767.0f);
    }
    return Wave{frames, kSampleRate, 16, 1, samples};
}

} // namespace sc
