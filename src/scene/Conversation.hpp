#pragma once
#include "rpg/Catalog.hpp"
#include <vector>

namespace sc {

struct Scene;

NodeId conversationEnter(Scene& s, NodeId node);

std::vector<const Choice*> conversationChoices(const Scene& s, NodeId node);

NodeId conversationPick(Scene& s, const Choice& choice);

} // namespace sc
