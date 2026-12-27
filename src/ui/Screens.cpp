#include "ui/Screens.hpp"
#include "scene/Campaign.hpp"
#include "ui/Hud.hpp"
#include <raylib.h>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace sc {

namespace {

constexpr Color kHint{150, 156, 176, 255};

struct MenuItem {
    std::function<std::string()> label;
    std::function<void()>        activate;
};

struct MenuLayout {
    std::string title;
    std::string hint;
    Color       shade;
};

std::function<std::string()> fixedLabel(std::string text) {
    return [text = std::move(text)] { return text; };
}

void drawMenu(const MenuLayout& layout, const std::vector<MenuItem>& items, int selected) {
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), layout.shade);
    const int top = GetScreenHeight() / 2 - 60;
    drawCentered(layout.title.c_str(), top - 110, 60, RAYWHITE);
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        const bool        on   = i == selected;
        const std::string line = (on ? ">  " : "   ") + items[i].label();
        drawCentered(line.c_str(), top + i * 46, on ? 30 : 26,
                     on ? Color{255, 224, 120, 255} : Color{190, 194, 210, 255});
    }
    drawCentered(layout.hint.c_str(), top + static_cast<int>(items.size()) * 46 + 30, 18, kHint);
}

GameState makeMenu(MenuLayout layout, std::vector<MenuItem> items, std::function<void()> onBack) {
    auto selected = std::make_shared<int>(0);
    auto entries  = std::make_shared<const std::vector<MenuItem>>(std::move(items));
    GameState st;
    st.render      = [=](float) { drawMenu(layout, *entries, *selected); };
    st.handleInput = [=] {
        const int count = static_cast<int>(entries->size());
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) *selected = (*selected + 1) % count;
        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) *selected = (*selected + count - 1) % count;
        if (IsKeyPressed(KEY_ENTER)) (*entries)[*selected].activate();
        else if (IsKeyPressed(KEY_ESCAPE) && onBack) onBack();
    };
    return st;
}

GameState makePlayScreen(GameContext& game);

void startLevel(GameContext& game, const std::string& path) {
    if (sceneStartLevel(game.scene, path)) stackRequestReset(game.stack, makePlayScreen(game));
}

void startCampaignLevel(GameContext& game, std::size_t index) {
    game.campaignIndex = index;
    startLevel(game, kCampaignLevels[index]);
}

void returnToMenu(GameContext& game) { stackRequestReset(game.stack, makeMenuScreen(game)); }

GameState makeOptionsScreen(GameContext& game) {
    const auto toggle = [](std::string name, bool& flag) {
        return MenuItem{[name, &flag] { return name + (flag ? "ON" : "OFF"); },
                        [&flag] { flag = !flag; }};
    };
    const auto back = [&game] { stackRequestPop(game.stack); };
    return makeMenu({"OPTIONS", "Enter toggles    ESC back", {20, 22, 32, 235}},
                    {toggle("Squash & stretch:  ", game.scene.juice.enabled),
                     toggle("Camera shake:  ", game.scene.juice.shake),
                     {fixedLabel("Back"), back}},
                    back);
}

GameState makePauseScreen(GameContext& game) {
    const auto resume = [&game] { stackRequestPop(game.stack); };
    GameState st = makeMenu({"PAUSED", "ESC to resume", {0, 0, 0, 150}},
                            {{fixedLabel("Resume"), resume},
                             {fixedLabel("Restart level"), [&game] { startLevel(game, game.scene.levelPath); }},
                             {fixedLabel("Options"), [&game] { stackRequestPush(game.stack, makeOptionsScreen(game)); }},
                             {fixedLabel("Main menu"), [&game] { returnToMenu(game); }}},
                            resume);
    // Drop held keys and buffered presses so none can fire the instant play resumes.
    st.onEnter = [&game] { inputReleaseAll(game.scene.input); };
    return st;
}

GameState makeResultsScreen(GameContext& game) {
    const RunState& run = game.scene.run;
    const std::string summary =
        TextFormat("Score %d    Coins %d/%d    Enemies %d    Deaths %d    Time %.1fs", run.score,
                   run.coins, run.coinsTotal, run.kills, run.deaths, run.elapsed);
    std::vector<MenuItem> items;
    if (game.campaignIndex + 1 < kCampaignLevels.size())
        items.push_back({fixedLabel("Next level"),
                         [&game] { startCampaignLevel(game, game.campaignIndex + 1); }});
    items.push_back({fixedLabel("Play again"), [&game] { startLevel(game, game.scene.levelPath); }});
    items.push_back({fixedLabel("Main menu"), [&game] { returnToMenu(game); }});
    return makeMenu({"LEVEL CLEAR!", summary, {16, 40, 34, 170}}, std::move(items), nullptr);
}

GameState makePlayScreen(GameContext& game) {
    auto celebration = std::make_shared<float>(1.2f);
    GameState st;
    st.handleInput = [&game] {
        // Sample the keyboard ONCE per frame (here, at render rate) — the fixed
        // step consumes the snapshot, so presses are never dropped or doubled.
        inputSample(game.scene.input, game.scene.binds);
        if (IsKeyPressed(KEY_ESCAPE)) stackRequestPush(game.stack, makePauseScreen(game));
    };
    st.update = [&game, celebration](float dt) {
        sceneFixedUpdate(game.scene, dt);
        if (game.scene.run.phase != RUN_WON || *celebration <= 0.0f) return;
        *celebration -= dt;
        if (*celebration <= 0.0f) stackRequestPush(game.stack, makeResultsScreen(game));
    };
    st.render = [&game](float alpha) {
        sceneCameraFollow(game.scene, alpha, GetScreenWidth(), GetScreenHeight(), GetFrameTime());
        const RenderStats stats = sceneRender(game.scene, alpha);
        hudDraw(game.scene);
        if (game.drawOverlay) game.drawOverlay(stats);
    };
    return st;
}

} // namespace

GameState makeMenuScreen(GameContext& game) {
    return makeMenu({"SIDESCROLER",
                     "A/D move   SPACE jump (twice!)   SHIFT dash   J fire   R rewind   ESC pause",
                     {30, 32, 44, 255}},
                    {{fixedLabel("Play"), [&game] { startCampaignLevel(game, 0); }},
                     {fixedLabel("Sandbox"), [&game] { startLevel(game, kSandboxLevel); }},
                     {fixedLabel("Options"), [&game] { stackRequestPush(game.stack, makeOptionsScreen(game)); }},
                     {fixedLabel("Quit"), [&game] { game.quit = true; }}},
                    nullptr);
}

} // namespace sc
