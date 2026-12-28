#include "ui/UI.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/MathUtils.h"
#include "gfx/Shapes.h"
#include "rlgl.h"

namespace elymon::ui {

using namespace elymon::math;

namespace {

float Spacing(float size) { return size * 0.02f; }

Rectangle ScaleAroundCenter(Rectangle r, float k) {
    const float w = r.width * k;
    const float h = r.height * k;
    return {r.x + (r.width - w) * 0.5f, r.y + (r.height - h) * 0.5f, w, h};
}

}  // namespace

FitScale::FitScale(Context& c, float w, float h) : ctx_(c), saved_(c.scale) {
    c.scale = std::min({c.scale, static_cast<float>(c.screenWidth) / w, static_cast<float>(c.screenHeight) / h});
}

float Roundness(Rectangle r, float radiusPx) {
    const float shortest = std::max(1.0f, std::min(r.width, r.height));
    return Clamp(radiusPx * 2.0f / shortest, 0.0f, 1.0f);
}

void DrawRoundedBorder(Rectangle r, float radiusPx, float thickness, Color color) {
#if (RAYLIB_VERSION_MAJOR > 5) || (RAYLIB_VERSION_MAJOR == 5 && RAYLIB_VERSION_MINOR >= 5)
    gfx::RoundedLines(r, Roundness(r, radiusPx), 16, thickness, color);
#else
    DrawRectangleRoundedLines(r, Roundness(r, radiusPx), 16, thickness, color);
#endif
}

void DrawPanel(Rectangle r, float radiusPx, float borderPx, Color fill, Color border) {
    gfx::FillRounded(r, Roundness(r, radiusPx), 16, fill);
    if (borderPx > 0.0f) DrawRoundedBorder(r, radiusPx, borderPx, border);
}

Vector2 MeasureText(const Font& font, const std::string& text, float size) {
    return MeasureTextEx(font, text.c_str(), size, Spacing(size));
}

std::vector<std::string> WrapText(const Font& font, const std::string& text, float size, float width) {
    std::vector<std::string> lines;
    std::string line, word;
    const auto flush = [&]() {
        if (word.empty()) return;
        const std::string candidate = line.empty() ? word : line + " " + word;
        if (!line.empty() && MeasureText(font, candidate, size).x > width) {
            lines.push_back(line);
            line = word;
        } else {
            line = candidate;
        }
        word.clear();
    };
    for (char c : text) {
        if (c == ' ') flush();
        else word.push_back(c);
    }
    flush();
    if (!line.empty()) lines.push_back(line);
    return lines;
}

void DrawTextOutlined(const Font& font, const std::string& text, Vector2 position, float size, Color fill,
                      Color outline, float thickness) {
    position = {std::round(position.x), std::round(position.y)};
    if (thickness <= 0.0f || outline.a == 0) {
        DrawTextEx(font, text.c_str(), position, size, Spacing(size), fill);
        return;
    }
    // The same quads as DrawTextEx for every copy, but the glyphs are looked up (a linear search) and laid out once, not
    // 9 or 17 times, and sent in one go. The order of the float operations follows raylib's, so the picture is the same.
    struct Glyph {
        float u0, v0, u1, v1;
        float x, y;        // pen
        float offX, offY;  // glyph offset
        float w, h;
    };
    static std::vector<Glyph> glyphs;  // UI thread only
    glyphs.clear();
    const float scale = size / static_cast<float>(font.baseSize);
    const float pad = static_cast<float>(font.glyphPadding);
    const float texW = static_cast<float>(font.texture.width), texH = static_cast<float>(font.texture.height);
    float penX = 0.0f, penY = 0.0f;
    for (const char* p = text.c_str(); *p != '\0';) {
        int bytes = 0;
        const int codepoint = GetCodepointNext(p, &bytes);
        p += bytes;
        if (codepoint == '\n') {
            penY += size + 2.0f;  // raylib's default line spacing
            penX = 0.0f;
            continue;
        }
        const int index = GetGlyphIndex(font, codepoint);
        const Rectangle& rec = font.recs[index];
        const GlyphInfo& info = font.glyphs[index];
        if (codepoint != ' ' && codepoint != '\t') {
            const Rectangle src{rec.x - pad, rec.y - pad, rec.width + 2.0f * pad, rec.height + 2.0f * pad};
            glyphs.push_back({src.x / texW, src.y / texH, (src.x + src.width) / texW, (src.y + src.height) / texH, penX, penY,
                              static_cast<float>(info.offsetX) * scale, static_cast<float>(info.offsetY) * scale,
                              src.width * scale, src.height * scale});
        }
        penX += (info.advanceX == 0 ? rec.width : static_cast<float>(info.advanceX)) * scale + Spacing(size);
    }
    rlSetTexture(font.texture.id);
    rlBegin(RL_QUADS);
    rlNormal3f(0.0f, 0.0f, 1.0f);
    auto draw = [&](Vector2 at, Color color) {
        rlColor4ub(color.r, color.g, color.b, color.a);
        for (const Glyph& g : glyphs) {
            const float x = at.x + g.x + g.offX - pad * scale, y = at.y + g.y + g.offY - pad * scale;
            rlTexCoord2f(g.u0, g.v0);
            rlVertex2f(x, y);
            rlTexCoord2f(g.u0, g.v1);
            rlVertex2f(x, y + g.h);
            rlTexCoord2f(g.u1, g.v1);
            rlVertex2f(x + g.w, y + g.h);
            rlTexCoord2f(g.u1, g.v0);
            rlVertex2f(x + g.w, y);
        }
    };
    const int directions = thickness > 3.0f ? 16 : 8;
    for (int i = 0; i < directions; ++i) {
        const float angle = kTau * static_cast<float>(i) / static_cast<float>(directions);
        draw(Add(position, Scale(FromAngle(angle), thickness)), outline);
    }
    draw(position, fill);
    rlEnd();
    rlSetTexture(0);
}

void DrawTextCentered(const Font& font, const std::string& text, Vector2 center, float size, Color fill,
                      Color outline, float thickness) {
    const Vector2 m = MeasureText(font, text, size);
    DrawTextOutlined(font, text, {center.x - m.x * 0.5f, center.y - m.y * 0.5f}, size, fill, outline, thickness);
}

bool Button(Context& ctx, Rectangle rect, const std::string& label, ButtonAnim& anim, bool focused, bool enabled,
            const char* tooltip, float fontSize) {
    const bool hovered = CheckCollisionPointRec(ctx.mouse, rect);
    const bool active = enabled && (hovered || focused);
    anim.hover = Approach(anim.hover, active ? 1.0f : 0.0f, ctx.dt * 8.0f);
    anim.press = Approach(anim.press, 0.0f, ctx.dt * 5.0f);

    if (hovered && enabled) ctx.wantsHandCursor = true;
    if (hovered && tooltip != nullptr) ctx.tooltip = tooltip;

    const bool clicked = enabled && hovered && ctx.mousePressed;
    if (clicked) {
        anim.press = 1.0f;
        ctx.sound = Sound::Click;
    }

    const float grow = 1.0f + 0.035f * anim.hover - 0.04f * anim.press;
    const Rectangle r = ScaleAroundCenter(rect, grow);
    const float radius = ctx.S(14.0f);

    // Drop shadow, body, accent border.
    gfx::FillRounded({r.x, r.y + ctx.S(5.0f), r.width, r.height}, Roundness(r, radius), 16, Color{0, 0, 0, 90});
    const Color fill = gfx::Mix(theme::kPanel, theme::kPanelHover, anim.hover);
    gfx::FillRounded(r, Roundness(r, radius), 16, fill);
    const Color border = enabled ? gfx::Mix(theme::kBorder, theme::kBorderHover, anim.hover)
                                 : gfx::Mix(theme::kBorder, theme::kTextDisabled, 0.7f);
    DrawRoundedBorder(r, radius, ctx.S(2.0f + anim.hover), border);

    // Small gold gem on the left edge when highlighted.
    if (anim.hover > 0.01f) {
        const Vector2 gem{r.x + ctx.S(22.0f), r.y + r.height * 0.5f};
        const float g = ctx.S(6.0f) * anim.hover;
        gfx::FillTriangle({gem.x, gem.y - g}, {gem.x - g, gem.y}, {gem.x + g, gem.y}, theme::kGold);
        gfx::FillTriangle({gem.x - g, gem.y}, {gem.x, gem.y + g}, {gem.x + g, gem.y}, theme::kGold);
    }

    const Color textColor = enabled ? gfx::Mix(theme::kText, theme::kGoldLight, anim.hover) : theme::kTextDisabled;
    DrawTextCentered(*ctx.font, label, {r.x + r.width * 0.5f, r.y + r.height * 0.5f}, ctx.S(fontSize) * grow,
                     textColor, theme::kOutline, enabled ? ctx.S(2.0f) : 0.0f);
    return clicked;
}

void DrawBar(Context& ctx, Rectangle rect, float ratio, Color fill, Color back, const std::string& label,
             float fontSize, float shieldRatio) {
    shieldRatio = std::max(0.0f, shieldRatio);
    const float capacity = std::max(1.0f, ratio + shieldRatio);
    ratio /= capacity; shieldRatio /= capacity;
    ratio = Clamp(ratio, 0.0f, 1.0f);
    const float radius = rect.height * 0.5f;
    const float pad = ctx.S(3.0f);
    gfx::FillRounded(Expand(rect, pad), Roundness(Expand(rect, pad), radius + pad), 16, theme::kOutline);
    gfx::FillRounded(rect, Roundness(rect, radius), 16, back);
    if (shieldRatio > 0.0f) {
        const Rectangle combined{rect.x, rect.y, rect.width * (ratio + shieldRatio), rect.height};
        gfx::FillSplitCapsule(combined, rect.x + rect.width * ratio, fill, Color{171,181,195,255});
        const Rectangle gloss{combined.x + radius * 0.5f, combined.y + combined.height * 0.14f,
                              std::max(0.0f, combined.width - radius), combined.height * 0.26f};
        gfx::FillRounded(gloss, 1.0f, 8, Color{255,255,255,60});
    } else if (ratio > 0.0f) {
        const Rectangle f{rect.x, rect.y, std::max(rect.height, rect.width * ratio), rect.height};
        gfx::FillRounded(f, Roundness(f, radius), 16, fill);
        // Glossy top highlight.
        const Rectangle gloss{f.x + radius * 0.5f, f.y + f.height * 0.14f, std::max(0.0f, f.width - radius),
                              f.height * 0.26f};
        gfx::FillRounded(gloss, 1.0f, 8, Color{255, 255, 255, 60});
    }
    if (!label.empty()) {
        DrawTextCentered(*ctx.font, label, {rect.x + rect.width * 0.5f, rect.y + rect.height * 0.5f},
                         ctx.S(fontSize), theme::kText, theme::kOutline, ctx.S(2.0f));
    }
}

bool Slider(Context& ctx, Rectangle rect, float& value, bool& dragging, bool focused, bool stepLeft, bool stepRight,
            float step) {
    const float before = value;
    const float trackH = ctx.S(10.0f);
    const float knobR = ctx.S(13.0f);
    const Rectangle track{rect.x + knobR, rect.y + rect.height * 0.5f - trackH * 0.5f, rect.width - knobR * 2.0f, trackH};
    const bool hovered = CheckCollisionPointRec(ctx.mouse, rect);
    if (hovered) ctx.wantsHandCursor = true;
    if (hovered && ctx.mousePressed) dragging = true;
    if ((hovered && ctx.mousePressed) || (focused && (stepLeft || stepRight))) ctx.sound = Sound::Click;
    if (!ctx.mouseDown) dragging = false;
    if (dragging) value = (ctx.mouse.x - track.x) / std::max(1.0f, track.width);
    if (focused && stepLeft) value -= step;
    if (focused && stepRight) value += step;
    value = Clamp(value, 0.0f, 1.0f);

    // Track, fill, knob (gold), percentage.
    gfx::FillRounded(Expand(track, ctx.S(2.5f)), 1.0f, 12, theme::kOutline);
    gfx::FillRounded(track, 1.0f, 12, Color{44, 46, 54, 255});
    if (value > 0.0f) {
        gfx::FillRounded({track.x, track.y, std::max(trackH, track.width * value), trackH}, 1.0f, 12,
                             focused || dragging ? theme::kGold : Color{214, 170, 70, 255});
    }
    const Vector2 knob{track.x + track.width * value, track.y + trackH * 0.5f};
    DrawCircleV({knob.x, knob.y + ctx.S(2.0f)}, knobR, Color{0, 0, 0, 90});
    DrawCircleV(knob, knobR, theme::kOutline);
    DrawCircleV(knob, knobR - ctx.S(2.5f), focused || dragging ? theme::kGoldLight : theme::kText);
    return std::fabs(value - before) > 1e-5f;
}

bool UpdateScroll(Context& ctx, Rectangle view, Scroll& scroll, float content, float step) {
    const bool over = CheckCollisionPointRec(ctx.mouse, view);
    if (over) scroll.target -= GetMouseWheelMove() * step;
    scroll.target = Clamp(scroll.target, 0.0f, std::max(0.0f, content - view.height / ctx.scale));
    scroll.pos += (scroll.target - scroll.pos) * std::min(1.0f, ctx.dt * 14.0f);
    if (std::fabs(scroll.pos - scroll.target) < 0.5f) scroll.pos = scroll.target;
    return over;
}

void DrawScrollbar(Rectangle track, const Scroll& scroll, float content, float viewH) {
    if (content <= viewH) return;
    const float thumb = track.height * viewH / content;
    const float y = track.y + (track.height - thumb) * Clamp(scroll.pos / (content - viewH), 0.0f, 1.0f);
    DrawRectangleRounded(track, 1.0f, 6, Color{255, 255, 255, 30});
    DrawRectangleRounded({track.x, y, track.width, thumb}, 1.0f, 6, theme::kGoldLight);
}

void DrawTooltip(Context& ctx) {
    if (ctx.tooltip.empty()) return;
    const float size = ctx.S(20.0f);
    const Vector2 m = MeasureText(*ctx.font, ctx.tooltip, size);
    const float pad = ctx.S(12.0f);
    Rectangle r{ctx.mouse.x + ctx.S(30.0f), ctx.mouse.y + ctx.S(30.0f), m.x + pad * 2.0f, m.y + pad * 1.4f};
    r.x = std::min(r.x, static_cast<float>(ctx.screenWidth) - r.width - ctx.S(8.0f));
    r.y = std::min(r.y, static_cast<float>(ctx.screenHeight) - r.height - ctx.S(8.0f));
    DrawPanel(r, ctx.S(8.0f), ctx.S(1.5f), theme::kPanelSolid, theme::kBorder);
    DrawTextOutlined(*ctx.font, ctx.tooltip, {r.x + pad, r.y + pad * 0.7f}, size, theme::kText, theme::kOutline, 0.0f);
}

void DimScreen(const Context& ctx, float alpha) {
    DrawRectangle(0, 0, ctx.screenWidth, ctx.screenHeight, gfx::WithAlpha(BLACK, alpha));
}

}  // namespace elymon::ui
