# sidescroler

[![Latest release](https://img.shields.io/github/v/release/carneirofc/raylib-2d-game-experiments)](https://github.com/carneirofc/raylib-2d-game-experiments/releases)
![C++23](https://img.shields.io/badge/C%2B%2B23-00599C?logo=cplusplus&logoColor=white)
![CMake 3.20+](https://img.shields.io/badge/CMake%203.20%2B-064F8C?logo=cmake&logoColor=white)
![raylib](https://img.shields.io/badge/raylib-000000)

A 2D sprite-based sidescroller written from scratch in **C++23** — no game engine.
Built as a data-oriented (ECS-lite) sandbox aimed at thousands of entities at 60fps, and as
a reference for studying game programming patterns.

> **Here to learn?** Start with the [pattern study guide](docs/patterns.md).

## What it is

- **Struct-of-arrays world.** Entities are indices; their components live in parallel
  arrays (`pos`, `vel`, `anim`, `intent`, …). No per-entity objects, no inheritance,
  no virtual dispatch in the hot loops.
- **Generational handles.** Stored references use `Entity{index, generation}`; a
  recycled slot can't alias a stale reference (`worldResolve` validates the generation).
- **Dense iteration.** A sparse-set lets systems iterate only the *live* entities, so a
  tick scales with population, not array capacity.
- **Spatial-grid collision.** The level's static solids are bucketed into a uniform grid
  once at load; each entity only tests nearby solids.
- **Data-driven.** Levels (`assets/levels/*.json`) and sprite sheets + animations
  (`assets/sprites/*.json` + `manifest.json`) load from disk — no recompile to tweak.
- **Game feel ("juice").** A per-entity spring (`SpriteFx`) drives squash & stretch,
  a velocity lean, idle breathing, a hit-flash, and camera shake — kicked by gameplay
  events (jump, land, fire, hit) and tunable live. See [Juice](#juice--squash-stretch--game-feel).
- **A small campaign.** Three tile levels with coins, hearts, springs, spikes, checkpoints,
  a boss and a goal, plus the original level as a crowd sandbox.
- **A story.** Characters to talk to, branching dialogue, quests and three endings, all in
  `assets/data/*.json`. Progress is saved at the start of each level.
- **An inventory.** Consumables, wearable gear that changes your stats, and quest items.
- **Four kinds of enemy AI.** A state machine, a behaviour tree, utility scoring and a flow
  field, next to the simpler brains. F3 draws what they are thinking.
- **Shaders.** Dynamic lights in dark levels, a rewind effect, a low-health pulse and an
  optional CRT look.
- **Time rewind.** Hold R to run the last seconds backwards, even after dying. See
  [Time rewind](#time-rewind).
- **Game states + menu.** A small state *stack* (menu → play → pause) with a navigable
  main menu and an Options screen; only the top state updates, the whole stack renders.
- **In-game tools.** ImGui debug HUD (F1) and a live sprite/animation editor (F2).

## Stack

- **C++23**, g++ 15.1.0 (MinGW) on Windows
- **raylib 5.5** — window / render / input / audio
- **Dear ImGui 1.92.1** + **rlImGui** (pinned to commit `ef129d1`) — debug UI + sprite editor
- **nlohmann/json 3.11.3** — sprite/level sidecar files
- **CMake 4.x** + FetchContent — all deps fetched at configure time, no manual installs
- **Art:** [Pixel Platformer](https://kenney.nl/assets/pixel-platformer) by Kenney, CC0
  ([licence](assets/sprites/LICENSE-kenney-pixel-platformer.txt)); sound effects are synthesized at startup

## Build

```sh
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build -j
```

Binary: `build/sidescroler.exe`. Assets are copied to `build/assets/` post-build.

> First configure clones raylib / imgui / rlImGui / json — slow once, cached after.

### Build options

| Option | Default | Effect |
|--------|---------|--------|
| `-DSC_ENABLE_DEBUG=ON\|OFF` | `ON` | Compile in the ImGui HUD + sprite editor pass. `OFF` neither fetches nor links ImGui. |
| `-DSC_BUILD_TESTS=ON\|OFF` | `ON` | Build the headless test suites. |
| `-DSC_BUILD_TOOLS=ON\|OFF` | `OFF` | Build `tools/bench` (tick timings) and `tools/capture` (level screenshots). |
| `-DCMAKE_BUILD_TYPE=Release\|Debug` | `Release` | Standard CMake build type. |

Example release build:
```sh
cmake -S . -B build -G "MinGW Makefiles" -DSC_ENABLE_DEBUG=OFF
cmake --build build -j
```

> See [docs/references.md](docs/references.md) for the exact dependency pins, the
> tag-driven release pipeline, dependency-upgrade notes, and curated references for the
> techniques used here.

## Test and measure

```sh
ctest --test-dir build -j
build/tools/bench
build/tools/capture assets/levels/meadow.json shots/meadow 120
```

The tests need no window, GPU or audio device. The `campaign` suite searches the real
simulation for a route to each level's goal, so a level that can't be finished fails the
build. `bench` prints the median time of every system; run it from the repo root.

## Run

```sh
build/sidescroler.exe        # run from the repo root (assets resolve relative to cwd)
```

- **Move:** ← / → or A / D
- **Jump:** Space / W / ↑ (hold for height, press again in the air for a double jump)
- **Dash:** Left-Shift / K (passes through enemies and bullets)
- **Rewind:** hold R (coins and checkpoints refill the meter)
- **Stomp:** land on an enemy
- **Fire:** J / Left-Ctrl (held = autofire)
- **Talk:** E next to a character
- **Bag:** Tab / I (Enter uses or wears, M moves, X drops); **Q** uses the first consumable
- **Menu / pause:** Enter confirms, ↑/↓ select, **Esc** pauses in-game / backs out of menus
- **F1:** toggle debug HUD (FPS, entity counts, spawn/despawn, physics + **juice** tuning, inspector)
- **F2:** toggle sprite/animation editor (re-slice grid, edit anims, live preview, save to JSON)
- **F3:** toggle the AI overlay (sight cones, states, flow field)

## Layout

| Dir | Responsibility |
|-----|----------------|
| `src/core/`    | `App` (window + main loop + fixed timestep, driven by `AppCallbacks`), `StateStack`, `Time`, `Types` (entity handle). Generic — no dependency on the layers below. |
| `src/world/`   | `World` struct-of-arrays (generational handles + sparse-set) and POD `Components`. |
| `src/scene/`   | `Scene` (owns gameplay state + the system schedule), `Level`, `TileMap`, `SpatialGrid`, `LevelLoad`, `AssetManifest`, `Spawn`, `Combat`, `Triggers`, `Reactions`, `Rewind`, `Commands`, `Effects`, `Quests`, `Conversation`, `Lights`. |
| `src/systems/` | Plain functions over the arrays: `Input`, `Control`, `AI`, `Movement`, `Collision`, `Lifetime`, `Animator`, `Juice` (squash & stretch), `Render`, `Camera`. |
| `src/gfx/`     | `TextureCache`, `SpriteSheet`, `AnimationDef` / `AnimationBank`, `Particles`, `PostFx` (shader chain). |
| `src/rpg/`     | `Catalog` (items, characters, dialogue, quests), `Inventory`, `Rules`, `Stats`, `SaveGame`. No dependency on `Scene`. |
| `src/ui/`      | `Screens` (menu, options, pause, play, results), `BagScreen`, `DialogueScreen`, `Widgets` and the in-game `Hud`. |
| `src/debug/`   | `DebugLayer` (injectable pass), `DebugUI`, `SpriteEditor`. |
| `src/main.cpp` | Composition root — wires `Scene` + `DebugLayer` into the `App` callbacks. |
| `assets/`      | `levels/*.json` (world bounds, solids, spawn, grid) and `sprites/` (PNGs, JSON sidecars, `manifest.json`). |

## Architecture in one breath

`main.cpp` builds a `Scene` and a `DebugLayer`, then hands the `App` five callbacks
(`init`, `onFrameStart`, `fixedUpdate`, `render`, `shutdown`). `App` owns the window and
the fixed-timestep loop and knows nothing about gameplay. Each tick, `sceneFixedUpdate`
runs the systems in a fixed order:

```
snapshot -> begin -> commands -> ai -> intent -> control -> weapon -> support -> movement
  -> collision -> triggers -> combat -> contact -> lifetime -> flush -> animator -> juice
  -> particles -> quests -> reactions
```

Systems communicate only through the `World` arrays. The `Intent` component is the seam
between "who decides" (keyboard, AI, network) and "what happens" (locomotion, physics) —
see below.

`worldBeginTick` groups the live entities into `actors`, `bullets` and `triggers` once per
tick, so AI, control, weapons and combat never scan the crowd. Rendering draws `alpha` of
the way between an entity's previous and current position, which keeps motion smooth on
displays faster than the 60 Hz simulation.

### Events and reactions

Systems report *what happened* (`EVENT_COIN`, `EVENT_STOMP`, …) to an `EventQueue`.
`reactionsUpdate` drains it once per tick and looks each event up in one table
(`src/scene/Reactions.cpp`) that holds its sound, particle burst, camera shake, score and
rewind refill. A new effect is a table edit; gameplay code never touches audio or particles.

### Time rewind

Before each tick the scene copies the `World`, `PlayerMotion` and `RunState` into a ring of
300 snapshots (5 s). Holding R pops one per tick and restores it. The struct-of-arrays world
has no pointers, so a snapshot is a handful of `memcpy`s and entity handles stay valid.
Above 1,024 live entities recording switches off to bound memory.

### Levels

A level is JSON whose `tiles.rows` are drawn in text, one character per 36 px tile:

| Char | Meaning | Char | Meaning |
|------|---------|------|---------|
| `#` | solid | `P` | player start |
| `o` | coin | `+` | heart |
| `^` | spikes | `!` | spring |
| `C` | checkpoint | `G` | goal |
| `p` | patrol | `c` | chaser |
| `s` | sentry | `f` | flyer |
| `r` | coward | `g` | guard |
| `k` | seeker | `n` | mender |
| `W` | warden | `, ; T t m >` | decoration |

`tiles.legend` gives other characters a meaning, for example `"1": { "enemy": "guard", "drop":
"meadow_shard" }`, `{ "item": "glowcap" }` or `{ "npc": "mossa" }`. A level can also set `intro`
and `outro` dialogue, a `goalItem` the goal asks for, and an `ambient` light colour below 1 to
make it dark.

Tile edges are picked from their neighbours, and touching solids are merged into large
rectangles before they reach the collision grid. `theme` is `grass`, `sand`, `snow` or `cave`. Add
the file to `src/scene/Campaign.hpp` to put it in the game and under the `campaign` test.

### Input under a fixed timestep

The sim runs at a fixed 60 Hz, but the render loop runs at the monitor's refresh — so the
fixed-update body runs **0, 1, or several times per rendered frame**. `IsKeyPressed` is an
*edge*: true for exactly one rendered frame. Read it *inside* the fixed step and you drop
presses on frames that run zero steps (common on a 144 Hz display) and repeat them on
catch-up frames — jumps that randomly don't fire or double-fire.

The input layer (`src/systems/Input.*`) is a small, reusable three-stage pattern you can
lift into any fixed-timestep project — redefine the actions, keep the rest:

1. **Bind** — `InputBindings` maps logical **actions** (`ACTION_LEFT`, `ACTION_JUMP`, …) to
   physical keys (several keys per action, rebindable, trivially loadable from JSON). No
   key codes anywhere but here.
2. **Sample** — `inputSample` runs **once per frame** (`onFrameStart`, render rate). The
   *only* hardware read: it records each action's held state and latches edge presses into a
   per-action **buffer**. A press is never missed, whatever the framerate.
3. **Consume** — in the fixed step, `inputStep` ages the buffers (sim time) and `playerIntentUpdate`
   (`Control.cpp`) builds the player's `Intent` from pure queries: `inputAxis(LEFT,RIGHT)` for movement,
   `inputHeld(FIRE)`, and a *buffered* jump consumed only when one is allowed (grounded, just
   off a ledge, or an air jump left) and cleared on consume (one press = one jump).

Rule: **sample edge input at frame rate; consume it in the fixed step.** The jump buffer is
just one use of the generic per-action buffer — the dash buffers the same way, and
the F1 HUD's *Input* panel shows every action's live held/buffer state. Adding gamepad =
extend `inputSample` to read the pad into the same `InputState`; nothing downstream changes.

## Juice — squash, stretch & game feel

The classic "juice" effects (squash & stretch, lean, hit-flash, screen shake) are all
driven by **one mechanism**: a damped spring per entity. The `SpriteFx` component holds a
non-uniform draw scale; gameplay events *kick* it away from rest and `juiceUpdate` springs
it back, overshooting into a jelly wobble. One spring + one set of tunables covers every
effect, and overlapping events (land while still firing) blend automatically.

- **Component** (`world/Components.hpp`): `SpriteFx` — spring scale + velocity, plus the
  per-frame render output (`drawX/drawY` scale, `lean`, `flash`). Plain floats, in the SoA
  arrays like every other component.
- **System** (`systems/Juice.cpp`): `juiceUpdate` integrates the spring toward `(1,1)`,
  layers idle breathing + velocity lean onto grounded actors, and fades the flash. The
  spring is semi-implicit Euler — stable at the fixed step, underdamped for the overshoot.
- **Event kicks** live at the source of each event, so the trigger reads naturally:
  | Event | Where | Effect |
  |-------|-------|--------|
  | Jump  | `controlUpdate` (Control.cpp) | tall & thin stretch |
  | Land  | `collisionUpdate` (Collision.cpp) | flat & wide squash, scaled by impact speed |
  | Fire  | `weaponUpdate` (Combat.cpp) | recoil pop |
  | Hit   | `damageEnemy` / `hurtPlayer` (Combat.cpp) | squash + white flash (shake comes from the reaction table) |
- **Render** (`systems/Render.cpp`): `DrawTexturePro` scales the AABB around a pivot at the
  sprite's **feet** (bottom-center), so a squash plants on the ground and a stretch grows
  upward. Composes with the existing horizontal flip (`FLAG_FLIP_X` → negative `src.width`).
- **Tuning:** every constant lives in `JuiceConfig` (on the `Scene`), editable live in the
  **F1 debug HUD** ("Juice" section, with Squash/Stretch/Flash test buttons), and the in-game
  **Options** menu toggles squash/stretch and camera shake on the fly.

Adding a new effect = add a kick at the event site (`juiceKick`/`juiceFlash`) and, if it
needs a knob, a field in `JuiceConfig`. No new system, no per-entity branching.

## Extending: adding logic / AI to entities

Behavior plugs in by **writing the `Intent` component**, never by touching velocity or
position directly. `controlUpdate` turns intent into motion for *any* controlled entity,
so AI, networking, and replay all share one locomotion path.

Enemy brains are plain functions in a table (`src/systems/AI.cpp`), picked per entity by
`AIState.behavior`:

1. **Name it** — append to `AIBehavior` in `world/Components.hpp`.
2. **Write it** — one function that reads the world and fills `intent[self]`.
3. **Register it** — add it to `kBehaviors`, and its name to `kBehaviorNames`.
4. **Dress it** — add a role with animations, a body size and health to
   `assets/sprites/manifest.json` and its name to `kRoleNames`.

Pickups and hazards work the same way: append to `TriggerKind` and add one function to
`kEffects` in `src/scene/Triggers.cpp`.

Rule of thumb: **AI reads the world and writes only its own `AiState` + `Intent`.**
Everything downstream (movement, collision, render) stays untouched.
