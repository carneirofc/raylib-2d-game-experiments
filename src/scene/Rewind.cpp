#include "scene/Rewind.hpp"
#include <algorithm>

namespace sc {

void rewindClear(RewindBuffer& r) {
    r.next  = 0;
    r.count = 0;
}

Snapshot& rewindPushSlot(RewindBuffer& r) {
    if (r.ring.empty()) r.ring.resize(RewindBuffer::kTicks);
    Snapshot& slot = r.ring[r.next];
    r.next  = (r.next + 1) % r.ring.size();
    r.count = std::min(r.count + 1, r.ring.size());
    return slot;
}

const Snapshot* rewindPop(RewindBuffer& r) {
    if (r.count == 0) return nullptr;
    r.next = (r.next + r.ring.size() - 1) % r.ring.size();
    --r.count;
    return &r.ring[r.next];
}

} // namespace sc
