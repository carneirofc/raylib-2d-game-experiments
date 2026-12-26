#pragma once
#include "scene/Scene.hpp"
#include <raylib.h>
#include <string>
#include <vector>

namespace sc {

inline constexpr Color kPanel{22, 26, 42, 235};
inline constexpr Color kPanelEdge{96, 110, 160, 255};
inline constexpr Color kAccent{255, 224, 120, 255};
inline constexpr Color kMuted{160, 168, 192, 255};

void drawLabel(const char* text, int x, int y, int size, Color c);
void drawCentered(const char* text, int y, int size, Color c);
void drawPanel(Rectangle area);
void drawSprite(const Scene& s, int anim, Rectangle area, Color tint = WHITE);

std::vector<std::string> wrapText(const std::string& text, int size, int maxWidth);

} // namespace sc
