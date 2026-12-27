#include "systems/Render.hpp"

namespace sc {

static inline Color unpack(std::uint32_t c) {
    return Color{
        static_cast<unsigned char>((c >> 24) & 0xFF),
        static_cast<unsigned char>((c >> 16) & 0xFF),
        static_cast<unsigned char>((c >> 8) & 0xFF),
        static_cast<unsigned char>(c & 0xFF),
    };
}

// Lerp a colour toward white by amount a (0..1) for the hit-flash. Alpha is left
// untouched so a flashing sprite doesn't change its transparency.
static inline Color flashed(Color c, float a) {
    if (a <= 0.0f) return c;
    if (a > 1.0f)  a = 1.0f;
    auto up = [&](unsigned char ch) {
        return static_cast<unsigned char>(ch + (255 - ch) * a);
    };
    return Color{up(c.r), up(c.g), up(c.b), c.a};
}

Rectangle cameraView(const Camera2D& cam, float margin) {
    const float width  = GetScreenWidth() / cam.zoom;
    const float height = GetScreenHeight() / cam.zoom;
    return {cam.target.x - cam.offset.x / cam.zoom - margin,
            cam.target.y - cam.offset.y / cam.zoom - margin,
            width + 2.0f * margin, height + 2.0f * margin};
}

static Vector2 interpolated(Vector2 from, Vector2 to, float alpha) {
    return {from.x + (to.x - from.x) * alpha, from.y + (to.y - from.y) * alpha};
}

static bool visible(Vector2 p, Vector2 s, const Rectangle& view) {
    return p.x + s.x >= view.x && p.x <= view.x + view.width &&
           p.y + s.y >= view.y && p.y <= view.y + view.height;
}

static SpriteCommand makeCommand(const World& w, EntityIndex e, Vector2 p, Vector2 drawSize) {
    // Squash & stretch: scale the sprite by the entity's SpriteFx around a pivot
    // at its feet (bottom-center), so a squash plants on the ground and a
    // stretch grows upward. Lean rotates about the same pivot; flash tints it.
    // Clamp the scale to a small positive floor: a kick amount >= 1 can drive
    // the scale <= 0, and DrawTexturePro flips a negative dest size but NOT the
    // origin we pass — which would un-plant the feet pivot. Keep it positive.
    const SpriteFx& fx = w.fx[e];
    const Vector2   s  = w.size[e];
    const float     dw = drawSize.x * (fx.drawX > 0.02f ? fx.drawX : 0.02f);
    const float     dh = drawSize.y * (fx.drawY > 0.02f ? fx.drawY : 0.02f);
    SpriteCommand cmd{};
    cmd.dst      = {p.x + s.x * 0.5f, p.y + s.y, dw, dh};
    cmd.origin   = {dw * 0.5f, dh};
    cmd.rotation = fx.lean;
    cmd.tint     = flashed(unpack(w.tint[e]), fx.flash);
    return cmd;
}

static void clearQueue(RenderQueue& queue, std::size_t textureCount) {
    queue.byTexture.resize(textureCount);
    for (auto& bucket : queue.byTexture) bucket.clear();
    queue.untextured.clear();
}

static RenderStats submit(const RenderQueue& queue, const TextureCache& textures) {
    RenderStats stats;
    for (std::size_t tex = 0; tex < queue.byTexture.size(); ++tex) {
        const auto& bucket = queue.byTexture[tex];
        if (bucket.empty()) continue;
        const Texture2D& texture = texGet(textures, static_cast<std::uint16_t>(tex));
        for (const SpriteCommand& c : bucket)
            DrawTexturePro(texture, c.src, c.dst, c.origin, c.rotation, c.tint);
        stats.drawn += static_cast<int>(bucket.size());
        ++stats.batches;
    }
    for (const SpriteCommand& c : queue.untextured)
        DrawRectanglePro(c.dst, c.origin, c.rotation, c.tint);
    stats.drawn += static_cast<int>(queue.untextured.size());
    stats.batches += queue.untextured.empty() ? 0 : 1;
    return stats;
}

RenderStats renderEntities(const World& w,
                           const AnimationBank& bank,
                           const TextureCache& textures,
                           Rectangle view,
                           float alpha,
                           RenderQueue& queue) {
    clearQueue(queue, textures.textures.size());
    for (std::size_t k = 0; k < w.aliveCount; ++k) {
        const EntityIndex e = w.dense[k];
        const Vector2     p = interpolated(w.prevPos[e], w.pos[e], alpha);
        if (!visible(p, w.size[e], view)) continue;

        const AnimState& st = w.anim[e];
        if (!bankValid(bank, st.animId) || bank.clips[st.animId].length == 0) {
            queue.untextured.push_back(makeCommand(w, e, p, w.size[e]));
            continue;
        }
        const AnimClip& clip = bank.clips[st.animId];
        SpriteCommand   cmd  = makeCommand(w, e, p, clip.drawSize.x > 0.0f ? clip.drawSize : w.size[e]);
        cmd.src = bankFrame(bank, clip, st.frameIdx);
        const bool facesLeft = w.flags[e] & FLAG_FLIP_X;
        if (facesLeft != clip.facesLeft) cmd.src.width = -cmd.src.width;
        queue.byTexture[clip.texId].push_back(cmd);
    }
    return submit(queue, textures);
}

} // namespace sc
