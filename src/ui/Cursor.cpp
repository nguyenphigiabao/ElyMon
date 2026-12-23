#include "ui/Cursor.h"

#include <algorithm>
#include <cmath>

#include "render/SpriteDraw.h"

namespace elymon::ui {

namespace {
constexpr Color kCelestial{96, 220, 255, 255};
constexpr float kRadius = 24.0f;  // 16 art units: the arrow is about 37 px tall at 1080p, 100 % interface scale
}  // namespace

void Cursor::Init(const AssetManager& assets) {
    const SpriteHandle n = assets.Find(kCursorSprite), b = assets.Find(kCursorHoverSprite);
    if (n == kInvalidSprite || b == kInvalidSprite) return;
    normal_ = assets.Get(n);
    bright_ = assets.Get(b);
}

void Cursor::Draw(const Context& ctx, bool always) {
    const bool ours = normal_.texture.id != 0 && (always || (IsWindowFocused() && IsCursorOnScreen()));
    if (!always && ours != IsCursorHidden()) {
        if (ours) HideCursor();
        else ShowCursor();
    }
    auto ease = [&](float& v, bool on, float speed) { v += ((on ? 1.0f : 0.0f) - v) * std::min(1.0f, ctx.dt * speed); };
    ease(hover_, ctx.wantsHandCursor, 14.0f);
    ease(press_, ctx.mouseDown, 30.0f);
    pulse_ = ctx.mousePressed && ctx.wantsHandCursor ? 0.0f : std::min(1.0f, pulse_ + ctx.dt / 0.28f);
    if (!ours) return;

    const float s = std::max(0.7f, ctx.scale);  // stays easy to find on a small window
    const Vector2 tip = ctx.mouse;
    if (pulse_ < 1.0f) {
        const float r = (4.0f + 14.0f * pulse_) * s;
        DrawRing(tip, r - 2.2f * s * (1.0f - pulse_), r, 0.0f, 360.0f, 36, Fade(kCelestial, 0.75f * (1.0f - pulse_)));
    }
    const float size = s * (1.0f + 0.07f * hover_ - 0.13f * press_);  // grows and shrinks around the point
    if (hover_ > 0.02f) {
        DrawCircleGradient({tip.x + 11.7f * size, tip.y + 18.0f * size}, 27.0f * size, Fade(kCelestial, 0.5f * hover_), Fade(kCelestial, 0.0f));
    }
    DrawSprite(normal_, tip, kRadius * size, 0.0f, WHITE);
    const float glint = 0.10f + 0.10f * std::sin(ctx.time * 2.2f);  // the crystal breathes very lightly at rest
    DrawSprite(bright_, tip, kRadius * size, 0.0f, Fade(WHITE, std::min(1.0f, glint + 0.85f * hover_)));
}

}  // namespace elymon::ui
