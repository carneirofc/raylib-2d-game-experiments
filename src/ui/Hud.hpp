#pragma once
#include "scene/Scene.hpp"

namespace sc {

void drawCentered(const char* text, int y, int size, Color c);

void hudDraw(const Scene& s);

} // namespace sc
