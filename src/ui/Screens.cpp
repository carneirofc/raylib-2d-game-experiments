#include "ui/Screens.hpp"
#include "rpg/SaveGame.hpp"
#include "scene/Campaign.hpp"
#include "ui/Hud.hpp"
#include "ui/Widgets.hpp"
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

bool startLevel(GameContext& game, const std::string& path, const Adventure& adventure) {
    if (!sceneStartLevel(game.scene, path, adventure)) return false;
    stackRequestReset(game.stack, makePlayScreen(game));
    return true;
}

void restartLevel(GameContext& game) {
    const Adventure entry = game.scene.entry;
    startLevel(game, game.scene.levelPath, entry);
}

void startCampaignLevel(GameContext& game, std::size_t index, const Adventure& adventure) {
    Scene& scene       = game.scene;
    game.campaignIndex = index;
    if (!startLevel(game, kCampaignLevels[index], adventure)) return;
    saveWrite({index, adventure}, scene.catalog, game.savePath);
    const NodeId intro = catalogNode(scene.catalog, scene.level.intro);
    if (intro == NO_NODE) return;
    stackRequestPush(game.stack, makeDialogueScreen(game, intro, [&scene] { scene.entry = scene.run.adventure; }));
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
                     toggle("Shaders:  ", game.scene.post.enabled),
                     toggle("CRT screen:  ", game.scene.post.crt),
                     {fixedLabel("Back"), back}},
                    back);
}

GameState makePauseScreen(GameContext& game) {
    const auto resume = [&game] { stackRequestPop(game.stack); };
    GameState st = makeMenu({"PAUSED", "ESC to resume", {0, 0, 0, 150}},
                            {{fixedLabel("Resume"), resume},
                             {fixedLabel("Restart level"), [&game] { restartLevel(game); }},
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
                         [&game] {
                             const Adventure carried = game.scene.run.adventure;
                             startCampaignLevel(game, game.campaignIndex + 1, carried);
                         }});
    items.push_back({fixedLabel("Play again"), [&game] { restartLevel(game); }});
    items.push_back({fixedLabel("Main menu"), [&game] { returnToMenu(game); }});
    return makeMenu({"LEVEL CLEAR!", summary, {16, 40, 34, 170}}, std::move(items), nullptr);
}

void finishLevel(GameContext& game) {
    const auto   results = [&game] { stackRequestPush(game.stack, makeResultsScreen(game)); };
    const NodeId outro   = catalogNode(game.scene.catalog, game.scene.level.outro);
    if (outro == NO_NODE) results();
    else                  stackRequestPush(game.stack, makeDialogueScreen(game, outro, results));
}

GameState makePlayScreen(GameContext& game) {
    auto celebration = std::make_shared<float>(1.2f);
    GameState st;
    st.handleInput = [&game] {
        // Sample the keyboard ONCE per frame (here, at render rate) — the fixed
        // step consumes the snapshot, so presses are never dropped or doubled.
        inputSample(game.scene.input, game.scene.binds);
        if (IsKeyPressed(KEY_ESCAPE)) stackRequestPush(game.stack, makePauseScreen(game));
        else if ((IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_I)) && game.scene.run.phase == RUN_PLAYING)
            stackRequestPush(game.stack, makeBagScreen(game));
    };
    st.update = [&game, celebration](float dt) {
        sceneFixedUpdate(game.scene, dt);
        if (game.scene.talk != NO_NODE)
            stackRequestPush(game.stack, makeDialogueScreen(game, std::exchange(game.scene.talk, NO_NODE), nullptr));
        if (game.scene.run.phase != RUN_WON || *celebration <= 0.0f) return;
        *celebration -= dt;
        if (*celebration <= 0.0f) finishLevel(game);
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
    std::vector<MenuItem> items;
    const auto save = saveRead(game.scene.catalog, game.savePath);
    if (save && save->level < kCampaignLevels.size())
        items.push_back({fixedLabel("Continue"),
                         [&game, save] { startCampaignLevel(game, save->level, save->adventure); }});
    items.push_back({fixedLabel("New game"), [&game] { startCampaignLevel(game, 0, {}); }});
    items.push_back({fixedLabel("Sandbox"), [&game] { startLevel(game, kSandboxLevel, {}); }});
    items.push_back({fixedLabel("Options"), [&game] { stackRequestPush(game.stack, makeOptionsScreen(game)); }});
    items.push_back({fixedLabel("Quit"), [&game] { game.quit = true; }});
    return makeMenu({"SIDESCROLER",
                     "A/D move  SPACE jump  SHIFT dash  J fire  R rewind  E talk  Q use  TAB bag  ESC pause",
                     {30, 32, 44, 255}},
                    std::move(items), nullptr);
}

} // namespace sc
