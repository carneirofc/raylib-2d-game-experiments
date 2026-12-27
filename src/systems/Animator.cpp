#include "systems/Animator.hpp"

namespace sc {

void stepAnim(AnimState& st, const AnimClip& clip, float dt) {
    if (clip.length == 0) return;
    if (st.finished && !clip.loop) return;

    st.timer += dt;
    while (st.timer >= clip.duration) {
        st.timer -= clip.duration;
        if (st.frameIdx + 1 < clip.length) {
            ++st.frameIdx;
        } else if (clip.loop) {
            st.frameIdx = 0;
        } else {
            st.frameIdx = static_cast<std::uint16_t>(clip.length - 1);
            st.finished = true;
            break;
        }
    }
}

void animatorUpdate(World& w, const AnimationBank& bank, float dt) {
    for (std::size_t k = 0; k < w.aliveCount; ++k) {
        AnimState& st = w.anim[w.dense[k]];
        if (bankValid(bank, st.animId)) stepAnim(st, bank.clips[st.animId], dt);
    }
}

void playAnim(World& w, EntityIndex e, int animId) {
    if (!worldAliveIndex(w, e) || animId < 0) return;
    AnimState& st = w.anim[e];
    if (st.animId == animId) return; // already playing
    st.animId   = static_cast<std::uint16_t>(animId);
    st.frameIdx = 0;
    st.timer    = 0.0f;
    st.finished = false;
}

} // namespace sc
