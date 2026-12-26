#pragma once
#include <array>
#include <cstddef>

namespace sc {

inline constexpr std::array<const char*, 3> kCampaignLevels{
    "assets/levels/meadow.json",
    "assets/levels/dunes.json",
    "assets/levels/keep.json",
};
inline constexpr const char* kSandboxLevel = "assets/levels/level0.json";

} // namespace sc
