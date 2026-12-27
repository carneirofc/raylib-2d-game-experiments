#include "scene/Conversation.hpp"
#include "scene/Effects.hpp"
#include "scene/Scene.hpp"

namespace sc {

static NodeId followRedirects(const Scene& s, NodeId node) {
    for (std::size_t hops = 0; node != NO_NODE && hops < s.catalog.dialogue.size(); ++hops) {
        const NodeId before = node;
        for (const Redirect& r : s.catalog.dialogue[node].redirects) {
            if (!conditionsHold(r.when, s.run.adventure, s.run.coins)) continue;
            node = r.to;
            break;
        }
        if (node == before) return node;
    }
    return node;
}

NodeId conversationEnter(Scene& s, NodeId node) {
    node = followRedirects(s, node);
    if (node != NO_NODE) effectsApply(s, s.catalog.dialogue[node].effects);
    return node;
}

std::vector<const Choice*> conversationChoices(const Scene& s, NodeId node) {
    std::vector<const Choice*> open;
    for (const Choice& choice : s.catalog.dialogue[node].choices)
        if (conditionsHold(choice.when, s.run.adventure, s.run.coins)) open.push_back(&choice);
    return open;
}

NodeId conversationPick(Scene& s, const Choice& choice) {
    effectsApply(s, choice.effects);
    return conversationEnter(s, choice.to);
}

} // namespace sc
