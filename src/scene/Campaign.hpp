#pragma once
#include <array>
#include <cstddef>

namespace sc {

inline constexpr std::array<const char*, 2> kCampaignLevels{
    "assets/levels/meadow.json",
    "assets/levels/dunes.json",
};
inline constexpr const char* kSandboxLevel = "assets/levels/level0.json";

} // namespace sc
