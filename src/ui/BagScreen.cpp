#include "ui/Screens.hpp"
#include "ui/Widgets.hpp"
#include <memory>

namespace sc {

namespace {

constexpr int   kColumns  = 4;
constexpr int   kRows     = Bag::kSlots / kColumns;
constexpr float kSlotSize = 84.0f;
constexpr float kGap      = 10.0f;

struct Cursor {
    int slot = 0;
    int held = -1;
};

void moveCursor(Cursor& cursor) {
    int column = cursor.slot % kColumns;
    int row    = cursor.slot / kColumns;
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) column = (column + 1) % kColumns;
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) column = (column + kColumns - 1) % kColumns;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) row = (row + 1) % kRows;
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) row = (row + kRows - 1) % kRows;
    cursor.slot = row * kColumns + column;
}

void queueCommands(CommandQueue& queue, Cursor& cursor) {
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_E)) queue.pending.push_back(UseItem{cursor.slot});
    if (IsKeyPressed(KEY_X)) queue.pending.push_back(DropItem{cursor.slot});
    if (!IsKeyPressed(KEY_M)) return;
    if (cursor.held < 0) {
        cursor.held = cursor.slot;
        return;
    }
    queue.pending.push_back(MoveItem{cursor.held, cursor.slot});
    cursor.held = -1;
}

void drawSlot(const Scene& s, const ItemStack& stack, Rectangle area, bool selected, bool held) {
    DrawRectangleRounded(area, 0.16f, 4, selected ? Color{62, 72, 112, 255} : Color{36, 42, 66, 255});
    if (selected || held) DrawRectangleRoundedLinesEx(area, 0.16f, 4, 3.0f, held ? Color{130, 255, 180, 255} : kAccent);
    if (stack.item == NO_ID) return;
    drawSprite(s, s.catalog.items[stack.item].anim, {area.x + 16.0f, area.y + 12.0f, area.width - 32.0f, area.height - 32.0f});
    if (stack.count > 1)
        drawLabel(TextFormat("%d", stack.count), static_cast<int>(area.x + area.width) - 22,
                  static_cast<int>(area.y + area.height) - 26, 20, RAYWHITE);
    if (stack.equipped)
        drawLabel("worn", static_cast<int>(area.x) + 8, static_cast<int>(area.y + area.height) - 22, 16, Color{130, 255, 180, 255});
}

int drawParagraph(const std::string& text, int x, int y, int size, int width, Color c) {
    for (const std::string& line : wrapText(text, size, width)) {
        drawLabel(line.c_str(), x, y, size, c);
        y += size + 6;
    }
    return y;
}

void drawDetails(const Scene& s, const ItemStack& stack, int x, int y, int width) {
    if (stack.item == NO_ID) {
        drawLabel("Empty slot", x, y, 22, kMuted);
        return;
    }
    static constexpr const char* kVerb[]{"Enter: use", "Enter: wear or take off", "Kept for the story"};
    const ItemDef& def = s.catalog.items[stack.item];
    drawLabel(def.name.c_str(), x, y, 26, kAccent);
    y = drawParagraph(def.description, x, y + 34, 20, width, RAYWHITE);
    drawLabel(kVerb[def.kind], x, y + 4, 18, kMuted);
}

void drawQuests(const Scene& s, int x, int y, int width) {
    drawLabel("Quests", x, y, 24, kAccent);
    y += 34;
    for (std::size_t i = 0; i < s.catalog.quests.size(); ++i) {
        const QuestProgress& progress = s.run.adventure.quests[i];
        const QuestDef&      def      = s.catalog.quests[i];
        if (progress.status == QUEST_UNKNOWN) continue;
        const bool done = progress.status == QUEST_DONE;
        y = drawParagraph(TextFormat("%s  %s", def.title.c_str(),
                                     done ? "done" : TextFormat("%d/%d", progress.count, def.count)),
                          x, y, 20, width, done ? kMuted : RAYWHITE);
    }
}

void drawBag(const Scene& s, const Cursor& cursor) {
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 120});
    const float     gridWidth = kColumns * (kSlotSize + kGap) - kGap;
    const Rectangle panel{(GetScreenWidth() - 860.0f) * 0.5f, (GetScreenHeight() - 430.0f) * 0.5f, 860.0f, 430.0f};
    const float     left = panel.x + 30.0f;
    const float     top  = panel.y + 74.0f;
    drawPanel(panel);
    drawLabel("BAG", static_cast<int>(left), static_cast<int>(panel.y) + 22, 34, RAYWHITE);
    for (int i = 0; i < Bag::kSlots; ++i)
        drawSlot(s, s.run.adventure.bag.slots[i],
                 {left + (i % kColumns) * (kSlotSize + kGap), top + static_cast<float>(i / kColumns) * (kSlotSize + kGap), kSlotSize, kSlotSize},
                 i == cursor.slot, i == cursor.held);
    const int side  = static_cast<int>(left + gridWidth) + 36;
    const int width = static_cast<int>(panel.x + panel.width) - side - 24;
    drawDetails(s, s.run.adventure.bag.slots[cursor.slot], side, static_cast<int>(top), width);
    drawQuests(s, side, static_cast<int>(top) + 160, width);
    drawLabel("Arrows select    M move    X drop    Tab close", static_cast<int>(left),
              static_cast<int>(panel.y + panel.height) - 38, 18, kMuted);
}

} // namespace

GameState makeBagScreen(GameContext& game) {
    auto      cursor = std::make_shared<Cursor>();
    GameState st;
    st.onEnter     = [&game] { inputReleaseAll(game.scene.input); };
    st.handleInput = [&game, cursor] {
        moveCursor(*cursor);
        queueCommands(game.scene.commands, *cursor);
        if (IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_I) || IsKeyPressed(KEY_ESCAPE)) stackRequestPop(game.stack);
    };
    st.update = [&game](float dt) { sceneMenuUpdate(game.scene, dt); };
    st.render = [&game, cursor](float) { drawBag(game.scene, *cursor); };
    return st;
}

} // namespace sc
