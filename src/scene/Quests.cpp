#include "scene/Quests.hpp"
#include "scene/Effects.hpp"
#include "scene/Scene.hpp"

namespace sc {

namespace {

void finish(Scene& s, std::size_t quest, Vector2 at) {
    s.run.adventure.quests[quest].status = QUEST_DONE;
    sceneNotify(s, "Quest complete: " + s.catalog.quests[quest].title);
    eventEmit(s.events, EVENT_QUEST_DONE, at);
    effectsApply(s, s.catalog.quests[quest].rewards);
}

} // namespace

void questStart(Scene& s, std::uint8_t quest) {
    QuestProgress& progress = s.run.adventure.quests[quest];
    if (progress.status != QUEST_UNKNOWN) return;
    progress = {QUEST_ACTIVE, 0};
    sceneNotify(s, "New quest: " + s.catalog.quests[quest].title);
    const EntityIndex player = worldResolve(s.world, s.playerEntity);
    if (player != INVALID_INDEX) eventEmit(s.events, EVENT_QUEST_STARTED, worldCenter(s.world, player));
}

void questsUpdate(Scene& s) {
    for (std::size_t i = 0; i < s.events.events.size(); ++i) {
        const GameEvent event = s.events.events[i];
        for (std::size_t q = 0; q < s.catalog.quests.size(); ++q) {
            const QuestDef& def      = s.catalog.quests[q];
            QuestProgress&  progress = s.run.adventure.quests[q];
            if (progress.status != QUEST_ACTIVE || def.event != event.type) continue;
            if (++progress.count >= def.count) finish(s, q, event.at);
        }
    }
}

} // namespace sc
