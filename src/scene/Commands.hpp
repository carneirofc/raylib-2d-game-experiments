#pragma once
#include <variant>
#include <vector>

namespace sc {

struct Scene;

struct UseItem  { int slot; };
struct MoveItem { int from; int to; };
struct DropItem { int slot; };
struct QuickUse {};

using Command = std::variant<UseItem, MoveItem, DropItem, QuickUse>;

struct CommandQueue {
    std::vector<Command> pending;
};

void commandsRun(Scene& s);

} // namespace sc
