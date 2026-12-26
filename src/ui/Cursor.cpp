#include "ui/Cursor.h"

#include <algorithm>
#include <cmath>

#include "render/SpriteDraw.h"

namespace elymon::ui {

namespace {
constexpr Color kCelestial{96, 220, 255, 255};
constexpr float kRadius = 24.0f;  // 16 art units: the arrow is about 37 px tall at 1080p, 100 % interface scale
constexpr float kBarRadius = 17.0f;  // the attack bar is about 66 px wide
constexpr float kBladeFrom = 0.18f, kBladeTo = 0.97f;  // the blade inside its sprite (tools/gen_cursor_svg.py: bar())
}  // namespace

void Cursor::Init(const AssetManager& assets) {
    const SpriteHandle n = assets.Find(kCursorSprite), b = assets.Find(kCursorHoverSprite);
    if (n == kInvalidSprite || b == kInvalidSprite) return;
    normal_ = assets.Get(n);
    bright_ = assets.Get(b);
    const SpriteHandle bar = assets.Find(kAttackBarSprite), fill = assets.Find(kAttackBarFillSprite);
    if (bar == kInvalidSprite || fill == kInvalidSprite) return;
    bar_ = assets.Get(bar);
    barFill_ = assets.Get(fill);
}

void Cursor::DrawAttackBar(const Context& ctx, bool always, float ready) {
    barFlash_ = ready < 1.0f ? 0.0f : std::min(1.0f, barFlash_ + ctx.dt / 0.22f);
    if (barFlash_ >= 1.0f || bar_.texture.id == 0 || (!always && !(IsWindowFocused() && IsCursorOnScreen()))) return;

    const float s = std::max(0.7f, ctx.scale);
    const float r = kBarRadius * s * (1.0f + 0.10f * barFlash_), k = r / bar_.baseRadius;
    Vector2 c{ctx.mouse.x + 10.0f * s, ctx.mouse.y + 53.0f * s};
    if (c.y + 11.0f * s > static_cast<float>(ctx.screenHeight)) c.y = ctx.mouse.y - 16.0f * s;  // bottom edge: above instead
    const float alpha = 1.0f - barFlash_;
    DrawSprite(bar_, c, r, 0.0f, Fade(WHITE, alpha));

    // The lit blade, cut at the fill level.
    const float w = barFill_.worldWidth * k, h = barFill_.worldHeight * k;
    const float cut = kBladeFrom + (kBladeTo - kBladeFrom) * ready;
    const Rectangle src{0.0f, 0.0f, static_cast<float>(barFill_.texture.width) * cut, static_cast<float>(barFill_.texture.height)};
    const Rectangle dst{c.x - w * 0.5f, c.y - h * 0.5f, w * cut, h};
    DrawTexturePro(barFill_.texture, src, dst, {0.0f, 0.0f}, 0.0f, Fade(WHITE, alpha));
    if (ready >= 1.0f) {
        BeginBlendMode(BLEND_ADDITIVE);
        DrawTexturePro(barFill_.texture, src, dst, {0.0f, 0.0f}, 0.0f, Fade(WHITE, alpha));
        EndBlendMode();
    }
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
