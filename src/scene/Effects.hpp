#pragma once
#include "rpg/Rules.hpp"
#include <vector>

namespace sc {

struct Scene;

void effectApply(Scene& s, const Effect& effect);
void effectsApply(Scene& s, const std::vector<Effect>& effects);

bool effectUseful(const Scene& s, const Effect& effect);

} // namespace sc
