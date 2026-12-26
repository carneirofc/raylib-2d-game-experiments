#include "audio/Synth.hpp"
#include "check.hpp"
#include <cstdint>
#include <cstdlib>

using namespace sc;

static void synthesizedSoundIsAudibleBoundedAndFadesOut() {
    const Wave wave = synthesizeWave({440.0f, 880.0f, 0.2f, 0.3f, 0.5f});
    const auto* samples = static_cast<const std::int16_t*>(wave.data);
    int peak = 0;
    for (unsigned i = 0; i < wave.frameCount; ++i) peak = std::max(peak, std::abs(samples[i]));
    CHECK(wave.frameCount == 4410);
    CHECK(peak > 8000);
    CHECK(peak <= 16384);
    CHECK(std::abs(samples[wave.frameCount - 1]) < 10);
    UnloadWave(wave);
}

int main() {
    return check::run({{"synthesized sound is audible, bounded and fades out", synthesizedSoundIsAudibleBoundedAndFadesOut}});
}
