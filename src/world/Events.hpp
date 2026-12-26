#pragma once
#include <raylib.h>
#include <cstdint>
#include <vector>

namespace sc {

enum EventType : std::uint8_t {
    EVENT_JUMP = 0,
    EVENT_AIR_JUMP,
    EVENT_LAND,
    EVENT_DASH,
    EVENT_SHOOT,
    EVENT_BULLET_HIT,
    EVENT_PLAYER_HURT,
    EVENT_PLAYER_DIED,
    EVENT_ENEMY_DIED,
    EVENT_STOMP,
    EVENT_COIN,
    EVENT_HEART,
    EVENT_SPRING,
    EVENT_CHECKPOINT,
    EVENT_GOAL,
    EVENT_COUNT,
};

struct GameEvent {
    EventType type;
    Vector2   at;
};

struct EventQueue {
    std::vector<GameEvent> events;
};

inline void eventEmit(EventQueue& q, EventType type, Vector2 at) {
    q.events.push_back({type, at});
}

} // namespace sc
