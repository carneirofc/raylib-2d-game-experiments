#pragma once
#include "gfx/PostFx.hpp"
#include <vector>

namespace sc {

struct Scene;

void lightsCollect(const Scene& s, const Camera2D& cam, float alpha, std::vector<Light>& lights);

} // namespace sc
