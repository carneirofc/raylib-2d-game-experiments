#pragma once
#include <cstdint>

namespace sc {

struct Scene;

void questStart(Scene& s, std::uint8_t quest);

void questsUpdate(Scene& s);

} // namespace sc
