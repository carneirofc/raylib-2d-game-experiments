#include "scene/Conversation.hpp"
#include "ui/Screens.hpp"
#include "ui/Widgets.hpp"
#include <algorithm>
#include <memory>
#include <utility>

namespace sc {

namespace {

constexpr float kLettersPerSecond = 55.0f;
constexpr int   kTextSize         = 24;
constexpr int   kLineHeight       = 32;

struct Talk {
    NodeId node     = NO_NODE;
    float  letters  = 0.0f;
    int    selected = 0;
};

const DialogueNode& nodeOf(const Scene& s, const Talk& talk) { return s.catalog.dialogue[talk.node]; }

bool finishedTyping(const Scene& s, const Talk& talk) {
    return talk.letters >= static_cast<float>(nodeOf(s, talk).text.size());
}

void showNode(Talk& talk, NodeId node) { talk = {node, 0.0f, 0}; }

void advance(Scene& s, Talk& talk) {
    if (!finishedTyping(s, talk)) {
        talk.letters = static_cast<float>(nodeOf(s, talk).text.size());
        return;
    }
    const auto choices = conversationChoices(s, talk.node);
    showNode(talk, choices.empty() ? conversationEnter(s, nodeOf(s, talk).to)
                                   : conversationPick(s, *choices[talk.selected]));
}

void moveSelection(const Scene& s, Talk& talk) {
    const int count = static_cast<int>(conversationChoices(s, talk.node).size());
    if (count == 0) return;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) talk.selected = (talk.selected + 1) % count;
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) talk.selected = (talk.selected + count - 1) % count;
}

void drawTalk(const Scene& s, const Talk& talk) {
    if (talk.node == NO_NODE) return;
    const DialogueNode& node    = nodeOf(s, talk);
    const auto          choices = conversationChoices(s, talk.node);
    const float         width   = std::min(940.0f, GetScreenWidth() - 40.0f);
    const int           inner   = static_cast<int>(width) - 60;
    const auto          lines   = wrapText(node.text, kTextSize, inner);
    const float         heading = node.speaker.empty() ? 0.0f : 38.0f;
    const float         height  = 74.0f + heading + kLineHeight * static_cast<float>(lines.size() + choices.size());
    const Rectangle     panel{(GetScreenWidth() - width) * 0.5f, GetScreenHeight() - height - 24.0f, width, height};
    const int           x = static_cast<int>(panel.x) + 30;
    int                 y = static_cast<int>(panel.y) + 18;

    drawPanel(panel);
    if (!node.speaker.empty()) drawLabel(node.speaker.c_str(), x, y, 28, kAccent);
    y += static_cast<int>(heading);

    int budget = static_cast<int>(talk.letters);
    for (const std::string& line : lines) {
        const int shown = std::clamp(budget, 0, static_cast<int>(line.size()));
        drawLabel(line.substr(0, shown).c_str(), x, y, kTextSize, RAYWHITE);
        budget -= static_cast<int>(line.size()) + 1;
        y += kLineHeight;
    }
    if (!finishedTyping(s, talk)) return;
    y += 10;
    for (int i = 0; i < static_cast<int>(choices.size()); ++i, y += kLineHeight) {
        const bool on = i == talk.selected;
        drawLabel(((on ? "> " : "   ") + choices[i]->text).c_str(), x, y, kTextSize - 2, on ? kAccent : kMuted);
    }
    if (choices.empty()) drawLabel("Enter", x + inner - 60, y, 18, kMuted);
}

bool confirmPressed() {
    return IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_E) || IsKeyPressed(KEY_SPACE);
}

} // namespace

GameState makeDialogueScreen(GameContext& game, NodeId start, std::function<void()> onDone) {
    auto       talk  = std::make_shared<Talk>();
    const auto close = [&game, onDone = std::move(onDone)] {
        stackRequestPop(game.stack);
        if (onDone) onDone();
    };
    GameState st;
    st.onEnter = [&game, talk, start, close] {
        inputReleaseAll(game.scene.input);
        showNode(*talk, conversationEnter(game.scene, start));
        if (talk->node == NO_NODE) close();
    };
    st.handleInput = [&game, talk, close] {
        if (talk->node == NO_NODE) return;
        moveSelection(game.scene, *talk);
        if (!confirmPressed()) return;
        advance(game.scene, *talk);
        if (talk->node == NO_NODE) close();
    };
    st.update = [&game, talk](float dt) {
        talk->letters += kLettersPerSecond * dt;
        sceneMenuUpdate(game.scene, dt);
    };
    st.render = [&game, talk](float) { drawTalk(game.scene, *talk); };
    return st;
}

} // namespace sc
