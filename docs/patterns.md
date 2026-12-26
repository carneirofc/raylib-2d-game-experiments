# Pattern study guide

This project is meant to be read. Every pattern below solves a problem the game really has,
lives in a small file, and has a test you can break on purpose. Each entry says what the
problem was, how the code solves it, what it costs, and gives you something to try.

**Suggested order:** start with [Data-oriented world](#data-oriented-world) and
[Strategy table](#strategy-table), then follow one coin or one bullet through
`sceneFixedUpdate` in [Scene.cpp](../src/scene/Scene.cpp). After that, jump to whatever
interests you.

| Area | Patterns |
|------|----------|
| [Structure](#structure) | Data-oriented world · Generational handles · Entity groups · State stack · Composition root |
| [Decoupling](#decoupling) | Intent · Event queue · Observer · Command |
| [Data-driven content](#data-driven-content) | Type object · Interpreter · Stat modifiers · Parse at the boundary |
| [Enemy AI](#enemy-ai) | Strategy table · State machine · Behaviour tree · Utility scoring · Flow field · Blackboard |
| [Time and memory](#time-and-memory) | Fixed timestep · Memento · Save game · Object pool · Spatial partition |
| [Rendering](#rendering) | Render queue · Pipes and filters |
| [Testing](#testing) | Headless simulation · Search as a test |

## Structure

### Data-oriented world
- **Problem:** updating thousands of objects is slow when each one is a separate heap object.
- **Here:** [World.hpp](../src/world/World.hpp) keeps one array per property. A system loops over only the arrays it needs.
- **Cost:** no `enemy.update()`. You think in passes over data, and adding a property means adding a column in `forEachComponent`.
- **Try:** add a `poison` column that drains health, then check that rewind restores it without any extra code.

### Generational handles
- **Problem:** an index saved last second may now point to a different entity.
- **Here:** `Entity{index, gen}`. Destroying a slot bumps its generation, so `worldResolve` rejects old handles.
- **Try:** in `tests/world_test.cpp`, hold a handle across a destroy and create.

### Entity groups
- **Problem:** menders looked through every actor to find a patient. With many menders that is quadratic: 1,000 of them took 2,158 µs per tick.
- **Here:** `worldBeginTick` builds short lists (`actors`, `bullets`, `triggers`, `wounded`) once per tick. Scanning only `wounded` took the same case to 19 µs.
- **Cost:** the lists describe the start of the tick. Something hurt mid-tick is noticed one tick later.

### State stack
- **Problem:** pause, bag and dialogue must freeze the game but keep drawing it.
- **Here:** [StateStack.hpp](../src/core/StateStack.hpp). Only the top state updates, and all of them draw. The [bag](../src/ui/BagScreen.cpp) and [dialogue](../src/ui/DialogueScreen.cpp) are just two more states.
- **Watch for:** changes to the stack are queued and applied at the next frame, so a state never destroys itself while running.
- **Try:** add a map screen on the M key.

### Composition root
- **Here:** [main.cpp](../src/main.cpp) is the only place that knows about both the game and the debug tools. That is why `-DSC_ENABLE_DEBUG=OFF` can drop ImGui completely.

## Decoupling

### Intent
- **Problem:** player, AI and tests all need to move characters.
- **Here:** each of them only fills in an `Intent` (move, jump, fire, mend). `controlUpdate` turns it into motion and doesn't know who asked.

### Event queue
- **Problem:** picking up a coin should make a sound, particles, score and combo, but the pickup code shouldn't know any of that.
- **Here:** systems call `eventEmit`. One table in [Reactions.cpp](../src/scene/Reactions.cpp) maps each event to its effects.
- **Cost:** you can't step from cause to effect in a debugger; you have to look the event up.

### Observer
- **Problem:** quests care about kills, stomps and shards that happen in unrelated files.
- **Here:** [Quests.cpp](../src/scene/Quests.cpp) reads the same event queue. Combat has no idea quests exist, and a new "do X five times" quest is only JSON.
- **Compare:** the textbook version registers callbacks. Reading a queue at one fixed point keeps the order predictable and avoids dangling subscribers.
- **Try:** add a quest for finishing a level without using a spring. What is missing from `QuestDef`?

### Command
- **Problem:** if the bag screen changed the bag directly, every rule (is it useful, is a slot free) would live in the UI.
- **Here:** the UI queues values such as `UseItem{slot}` from [Commands.hpp](../src/scene/Commands.hpp). `commandsRun` checks and executes them with `std::visit`. Tests issue the same commands without any UI.
- **Compare:** the classic version is a class with a virtual `execute()`. A `std::variant` keeps commands as plain data, which you could log or send over a network.
- **Try:** record the commands of a run to a file and play them back.

## Data-driven content

### Type object
- **Problem:** one class per item means recompiling to add a mushroom.
- **Here:** an item is a row in [items.json](../assets/data/items.json), loaded into an `ItemDef`. A bag slot stores only the item's index and a count.
- **Try:** add an item that heals *and* shields. No C++ needed.

### Interpreter
- **Problem:** dialogue needs logic ("only if you have 10 coins"), but a scripting language is a lot to carry.
- **Here:** a tiny vocabulary of conditions and effects in [Rules.hpp](../src/rpg/Rules.hpp). Items, dialogue choices and quest rewards all share it, so an effect written once works in all three.
- **Cost:** it is deliberately weak: no loops, no variables. When you miss them, that is the moment to embed a scripting language.
- **Try:** add a `damage` effect: one enum value, one line in the parser, one function in [Effects.cpp](../src/scene/Effects.cpp).

### Stat modifiers
- **Problem:** if boots change `moveSpeed` when worn and change it back when removed, one missed case corrupts the value for good.
- **Here:** `statsWithGear` in [Stats.cpp](../src/rpg/Stats.cpp) rebuilds the stats from the base values every tick. Nothing is ever undone, so nothing can drift, and rewind needs no special handling.
- **Related:** this does the job of the Decorator pattern without wrapping objects.

### Parse at the boundary
- **Problem:** a typo in a JSON file should be reported at load, not crash the third level.
- **Here:** [Catalog.cpp](../src/rpg/Catalog.cpp) reads everything into typed structs and rejects unknown names. It declares all ids first and fills them in second, so entries can refer to each other in any order.
- **Try:** misspell an item id in `dialogue.json` and run the `story` test.

## Enemy AI

Press **F3** in the game to see sight cones, current states and the flow field.

### Strategy table
[AI.cpp](../src/systems/AI.cpp) holds one function per brain, indexed by an enum. The simple enemies (patrol, chaser, sentry, flyer, coward) stop there. The other four each show a different way to decide:

| Enemy | Technique | Good at | Gets painful when |
|-------|-----------|---------|-------------------|
| [Guard](../src/systems/brains/Guard.cpp) | State machine | Clear modes with clear changes between them | Every state needs an exit to every other |
| [Warden](../src/systems/brains/Warden.cpp) | Behaviour tree | Priorities and multi-step attacks | You need to weigh options against each other |
| [Mender](../src/systems/brains/Mender.cpp) | Utility scoring | Choosing between competing needs | You must guarantee an exact order |
| [Seeker](../src/systems/brains/Seeker.cpp) | Flow field | Many agents, one target | Every agent wants its own target |

### State machine
Patrol → alert → chase → search → patrol. Each state is a table row with what to do, how long to stay, and a function that picks the next state. The guard can only see ahead of it and not through walls ([Senses.cpp](../src/systems/brains/Senses.cpp)), so sneaking up from behind works.
**Try:** add a `flee` state for guards at low health.

### Behaviour tree
[BehaviorTree.hpp](../src/systems/BehaviorTree.hpp) is about 60 lines. A *sequence* stops at its first failure, a *selector* at its first success. The tree is built at compile time as a flat array, with no allocation or pointers. The first three branches ask "am I already winding up, charging or recovering?", which is what makes the Warden commit to an attack you can dodge.
**Try:** add a ground slam that only happens after a leap.

### Utility scoring
Every option returns a score and the highest wins. A mender heals a badly hurt ally, but the closer you get, the more fleeing wins.
**Try:** change the numbers in `scoreMend` until menders are brave. Notice how small changes shift behaviour gradually.

### Flow field
[FlowField.cpp](../src/systems/FlowField.cpp) runs one breadth-first search outward from the player. Each seeker then just steps to the neighbouring cell with the lowest number, so 100 seekers cost about the same search as one. It is recalculated only when the player enters a new cell, and only while a seeker is alive to ask for it. In the F3 view the dots mark where each arrow points, and the arrows freeze once the last seeker is gone.
**Compare:** A\* searches once per agent, and suits agents with different targets.

### Blackboard
A guard that sees you writes your position to a shared `Alarm` in `RunState`. Others nearby read it and come looking. No guard holds a reference to another.

## Time and memory

### Fixed timestep
The simulation always advances by 1/60 s, whatever the monitor does. Rendering blends between the last two ticks. See the README on [input](../README.md#input-under-a-fixed-timestep) for the trap this creates with key presses.

### Memento
[Rewind.cpp](../src/scene/Rewind.cpp) keeps 300 copies of the world and restores one per tick. New state rewinds by itself if you store it in the right place: the bag, quests and story flags live in `RunState`, so rewinding also gives back a mushroom you just ate.
**Cost:** memory and copying, so it switches off above 1,024 entities.

### Save game
Also a memento, but one that must outlive the program. [SaveGame.cpp](../src/rpg/SaveGame.cpp) stores names rather than indices, so reordering `items.json` doesn't corrupt old saves. It has a version number, and writes to a temporary file first so a crash can't leave half a save.

### Object pool
[Particles.cpp](../src/gfx/Particles.cpp) reuses a fixed array, so effects never allocate during play.

### Spatial partition
[SpatialGrid.hpp](../src/scene/SpatialGrid.hpp) buckets the walls, so each body tests only nearby ones. Sight lines reuse it. [Combat.cpp](../src/scene/Combat.cpp) sorts actors by x for the same reason.

## Rendering

### Render queue
[Render.cpp](../src/systems/Render.cpp) collects sprites by texture before drawing, because switching textures is what costs time.

### Pipes and filters
[PostFx.cpp](../src/gfx/PostFx.cpp) draws the scene into a texture, then sends it through a chain of shaders: [lighting](../assets/shaders/lighting.fs), [grade](../assets/shaders/grade.fs) (rewind and low health), and [crt](../assets/shaders/crt.fs). Two textures take turns as input and output. Each filter decides whether it is needed, so a bright level never pays for lighting. A shader that fails to compile is skipped.
**Try:** add a pixelate filter: one `.fs` file and one row in `kPasses`.

## Testing

### Headless simulation
`sceneStartLevel` and `sceneFixedUpdate` touch no window, GPU or sound, so tests run the real game.

### Search as a test
[LevelSolver.hpp](../tools/LevelSolver.hpp) plays each level by saving and restoring snapshots, always continuing from the most promising one. It finds whoever carries the level's shard, beats them and reaches the goal. If a level can't be finished, the `campaign` test fails.

## Further reading

- [Game Programming Patterns](https://gameprogrammingpatterns.com/) by Robert Nystrom, free online. Covers Command, Type Object, Event Queue, Object Pool, Spatial Partition and more.
- [references.md](references.md) for the techniques behind the rest of the project.
