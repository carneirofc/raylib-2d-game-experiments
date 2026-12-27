#include "ui/Widgets.hpp"
#include <algorithm>
#include <sstream>

namespace sc {

void drawLabel(const char* text, int x, int y, int size, Color c) {
    DrawText(text, x + 2, y + 2, size, Color{0, 0, 0, 110});
    DrawText(text, x, y, size, c);
}

void drawCentered(const char* text, int y, int size, Color c) {
    drawLabel(text, (GetScreenWidth() - MeasureText(text, size)) / 2, y, size, c);
}

void drawPanel(Rectangle area) {
    DrawRectangleRounded(area, 0.06f, 6, kPanel);
    DrawRectangleRoundedLinesEx(area, 0.06f, 6, 3.0f, kPanelEdge);
}

void drawSprite(const Scene& s, int anim, Rectangle area, Color tint) {
    if (!bankValid(s.bank, anim) || s.bank.clips[anim].length == 0) return;
    const AnimClip& clip  = s.bank.clips[anim];
    const Rectangle src   = bankFrame(s.bank, clip, 0);
    const float     scale = std::min(area.width / src.width, area.height / src.height);
    const Vector2   size{src.width * scale, src.height * scale};
    DrawTexturePro(texGet(s.textures, clip.texId), src,
                   {area.x + (area.width - size.x) * 0.5f, area.y + (area.height - size.y) * 0.5f, size.x, size.y},
                   {0.0f, 0.0f}, 0.0f, tint);
}

std::vector<std::string> wrapText(const std::string& text, int size, int maxWidth) {
    std::vector<std::string> lines;
    std::istringstream       words(text);
    std::string              line, word;
    while (words >> word) {
        const std::string longer = line.empty() ? word : line + " " + word;
        if (!line.empty() && MeasureText(longer.c_str(), size) > maxWidth) {
            lines.push_back(line);
            line = word;
        } else {
            line = longer;
        }
    }
    if (!line.empty()) lines.push_back(line);
    return lines;
}

} // namespace sc
