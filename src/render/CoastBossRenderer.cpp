// Phase 4G Azure Coast drawing: Reefbreaker (tide ray), the Abyssal Kraken in its pool, its tentacles, the coral
// arena, ink, and the sea art laid over each red telegraph. Reads state only (WorldRenderer members).
#include <algorithm>
#include <array>
#include <cmath>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/Palette.h"
#include "gfx/Shapes.h"
#include "render/SpriteDraw.h"
#include "render/WorldRenderer.h"
#include "systems/BossSystem.h"

namespace elymon {

using namespace elymon::math;

namespace {
constexpr Color kTide{125, 240, 255, 255};
constexpr Color kFoam{244, 253, 255, 255};
constexpr Color kPoolDeep{20, 78, 124, 255};
constexpr Color kPoolMid{34, 116, 160, 255};
constexpr Color kPoolLit{110, 200, 226, 255};
constexpr Color kSeaWater{70, 190, 226, 255};
constexpr Color kSafe{236, 255, 248, 255};
constexpr Color kInkDark{18, 22, 48, 255};
constexpr Color kFlesh{36, 52, 108, 255};
constexpr Color kFleshLit{70, 96, 170, 255};
constexpr Color kSucker{236, 200, 214, 255};
constexpr Color kSuckerRim{150, 104, 136, 255};
constexpr Color kWetSand{150, 160, 150, 255};

float Hash(float n) {
    const float s = std::sin(n * 127.1f) * 43758.5453f;
    return s - std::floor(s);
}
float PopOut(float t) {
    const float u = Clamp(t, 0.0f, 1.0f) - 1.0f;
    return 1.0f + 2.70158f * u * u * u + 1.70158f * u * u;
}
float Smooth01(float x) {
    x = Clamp(x, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}
Color Tinted(Color c, float alpha) {
    c.a = static_cast<unsigned char>(Clamp(static_cast<float>(c.a) * alpha, 0.0f, 255.0f));
    return c;
}
Color Times(Color a, Color b) {  // multiply two colours (tint a flesh colour by the body tint)
    return Color{static_cast<unsigned char>(a.r * b.r / 255), static_cast<unsigned char>(a.g * b.g / 255),
                 static_cast<unsigned char>(a.b * b.b / 255), static_cast<unsigned char>(a.a * b.a / 255)};
}

struct Look {
    Color tint = WHITE;
    float alpha = 1.0f;
    float scale = 1.0f;
    Vector2 jitter{0.0f, 0.0f};
};
Look BodyLook(const Boss& b, const Unit& u, float time) {
    Look k;
    if (u.status.Has(StatusType::Petrify)) k.tint = Color{176, 172, 164, 255};
    else if (u.status.Has(StatusType::Freeze)) k.tint = Color{176, 214, 255, 255};
    if (b.state == BossState::Dying) {
        const float t = Clamp(b.stateTime / std::max(0.1f, b.stateLength), 0.0f, 1.0f);
        const unsigned char v = static_cast<unsigned char>(255.0f - 110.0f * t);
        k.tint = Color{v, v, v, 255};
        k.alpha = Clamp((1.0f - t) / 0.22f, 0.0f, 1.0f);
        k.scale = 1.0f - 0.06f * t;
    }
    const float s = b.pose.shake * 4.0f;
    k.jitter = {std::sin(time * 71.0f) * s, std::cos(time * 83.0f) * s};
    return k;
}

// The lower half of an ellipse (the water in front of something standing in a pool).
void FillLowerHalf(Vector2 c, float rx, float ry, Color color) {
    std::vector<Vector2> ring;
    ring.reserve(26);
    for (int i = 0; i <= 24; ++i) {
        const float a = kPi * static_cast<float>(i) / 24.0f;
        ring.push_back({c.x + std::cos(a) * rx, c.y + std::sin(a) * ry});
    }
    ring.push_back({c.x - rx, c.y});
    gfx::FillFan({c.x, c.y + ry * 0.4f}, ring, color);
}

void FoamArc(Vector2 c, float rx, float ry, float a0, float a1, float width, float alpha, float time) {
    const int n = 22;
    Vector2 prev{};
    for (int i = 0; i <= n; ++i) {
        const float a = Lerp(a0, a1, static_cast<float>(i) / static_cast<float>(n));
        const float wob = 1.0f + 0.04f * std::sin(a * 7.0f + time * 3.0f);
        const Vector2 q{c.x + std::cos(a) * rx * wob, c.y + std::sin(a) * ry * wob};
        if (i > 0) DrawLineEx(prev, q, width, gfx::WithAlpha(kFoam, alpha));
        prev = q;
    }
}
}  // namespace

bool IsCoastLook(StrikeLook look) {
    switch (look) {
        case StrikeLook::TideWing:
        case StrikeLook::TideWave:
        case StrikeLook::Undertow:
        case StrikeLook::Breach:
        case StrikeLook::Ripple:
        case StrikeLook::TentacleSlam:
        case StrikeLook::TentacleSweep:
        case StrikeLook::InkSplash:
        case StrikeLook::Whirlpool:
        case StrikeLook::Geyser:
        case StrikeLook::Tsunami: return true;
        default: return false;
    }
}

// ---------------------------------------------------------------------------------------------
// Pieces
// ---------------------------------------------------------------------------------------------
void WorldRenderer::DrawTentacle(const Vector2* p, int count, float baseWidth, float tipWidth, Color tint, float glow, float time) {
    if (count < 2) return;
    const float alpha = static_cast<float>(tint.a) / 255.0f;
    if (alpha <= 0.01f) return;
    auto width = [&](int i) { return Lerp(baseWidth, tipWidth, static_cast<float>(i) / static_cast<float>(count - 1)); };
    const Color ink = gfx::WithAlpha(palette::kInk, alpha);
    const Color flesh = Times(kFlesh, tint);
    const Color lit = Times(kFleshLit, tint);
    for (int i = 0; i < count; ++i) {  // one ink pass under the whole limb so it reads as one shape
        DrawCircleV(p[i], width(i) + 3.5f, ink);
        if (i > 0) DrawLineEx(p[i - 1], p[i], width(i - 1) + width(i) + 7.0f, ink);
    }
    for (int i = 0; i < count; ++i) {
        DrawCircleV(p[i], width(i), flesh);
        if (i > 0) DrawLineEx(p[i - 1], p[i], width(i - 1) + width(i), flesh);
    }
    for (int i = 0; i < count; ++i) {  // light from the top-left along the upper edge
        const float w = width(i);
        const Vector2 q{p[i].x - w * 0.2f, p[i].y - w * 0.3f};
        DrawCircleV(q, w * 0.5f, lit);
        if (i > 0) {
            const float wp = width(i - 1);
            DrawLineEx({p[i - 1].x - wp * 0.2f, p[i - 1].y - wp * 0.3f}, q, (wp + w) * 0.5f, lit);
        }
    }
    for (int i = 1; i < count - 1; i += 2) {  // a row of suckers along one edge
        const Vector2 d = Sub(p[i + 1], p[i - 1]);
        const float len = Length(d);
        if (len < 0.5f) continue;
        const Vector2 n{-d.y / len, d.x / len};
        const float w = width(i);
        const Vector2 s = Add(p[i], Scale(n, w * 0.58f));
        gfx::FillCircleOutlined(s, std::max(2.0f, w * 0.27f), 1.5f, Times(kSucker, tint), gfx::WithAlpha(kSuckerRim, alpha));
    }
    if (glow > 0.01f) {  // abyssal runes glowing along the back
        BeginBlendMode(BLEND_ADDITIVE);
        for (int i = 2; i < count - 1; i += 3) {
            const float w = width(i);
            const float pulse = 0.6f + 0.4f * std::sin(time * 3.0f + static_cast<float>(i));
            DrawSprite(assets_->Get(softGlow_), p[i], w * 0.9f, 0.0f, gfx::WithAlpha(kTide, 0.3f * glow * pulse * alpha));
            DrawCircleV(p[i], std::max(1.5f, w * 0.16f), gfx::WithAlpha(kTide, 0.8f * glow * alpha));
        }
        EndBlendMode();
    }
}

void WorldRenderer::DrawKrakenPool(Vector2 at, float radius, float grow, float time) {
    if (grow <= 0.01f || !CheckCollisionCircleRec(at, radius + 60.0f, view_)) return;
    const float r = radius * (0.25f + 0.75f * Smooth01(grow));
    const float a = Smooth01(grow * 1.5f);
    DrawCircleV(at, r + 34.0f, gfx::WithAlpha(kWetSand, 0.35f * a));  // the wet sand round it
    for (int i = 0; i < 44; ++i) {  // a lumpy rim of foam
        const float fi = static_cast<float>(i);
        const float ang = kTau * fi / 44.0f;
        const float rr = r + 4.0f * std::sin(fi * 1.7f + time * 1.3f);
        DrawCircleV(Add(at, Scale(FromAngle(ang), rr)), 13.0f + 5.0f * std::sin(fi * 2.3f + time * 2.0f), gfx::WithAlpha(kFoam, 0.85f * a));
    }
    DrawCircleV(at, r, gfx::WithAlpha(kPoolMid, a));
    DrawCircleV(at, r * 0.84f, gfx::WithAlpha(kPoolDeep, a));
    DrawCircleV({at.x - r * 0.25f, at.y - r * 0.28f}, r * 0.42f, gfx::WithAlpha(kPoolLit, 0.18f * a));
    for (int j = 0; j < 3; ++j) {  // slow rings spreading out from the head
        const float rr = std::fmod(time * 36.0f + static_cast<float>(j) * r / 3.0f, r * 0.95f);
        const float fade = 1.0f - rr / (r * 0.95f);
        DrawRing(at, rr - 2.5f, rr + 2.5f, 0.0f, 360.0f, 64, gfx::WithAlpha(kPoolLit, 0.45f * fade * a));
    }
    BeginBlendMode(BLEND_ADDITIVE);  // a faint rune circle under the surface
    DrawRing(at, r * 0.66f - 3.0f, r * 0.66f + 3.0f, 0.0f, 360.0f, 72, gfx::WithAlpha(kTide, (0.1f + 0.05f * std::sin(time * 2.0f)) * a));
    EndBlendMode();
}

void WorldRenderer::DrawCoastArena(Vector2 home, float r, float grow, float time) {
    DrawRing(home, r - 7.0f, r + 7.0f, 0.0f, 360.0f, 120, gfx::WithAlpha(Color{24, 70, 90, 255}, 0.45f * grow));
    DrawRing(home, r - 2.5f, r + 2.5f, 0.0f, 360.0f, 120, gfx::WithAlpha(kTide, (0.35f + 0.12f * std::sin(time * 2.4f)) * grow));
    const int n = 46;
    for (int i = 0; i < n; ++i) {
        const float fi = static_cast<float>(i);
        const Vector2 p = Add(home, Scale(FromAngle(kTau * fi / static_cast<float>(n)), r + (Hash(fi * 3.7f) - 0.5f) * 34.0f));
        if (!CheckCollisionCircleRec(p, 70.0f, view_)) continue;
        const float k = PopOut(grow * 1.8f - 0.8f * Hash(fi));
        if (k <= 0.02f) continue;
        if (i % 3 == 0) {  // a wet rock crusted with barnacles
            const float size = (20.0f + 12.0f * Hash(fi * 1.9f)) * k;
            DrawShadow({p.x + 4.0f, p.y + 5.0f}, size * 1.1f, 0.25f);
            gfx::FillCircleOutlined(p, size, 3.0f, Color{98, 116, 124, 255}, palette::kInk);
            DrawCircleV({p.x - size * 0.25f, p.y - size * 0.3f}, size * 0.55f, Color{140, 160, 166, 255});
            for (int j = 0; j < 3; ++j) {
                const float a = fi + static_cast<float>(j) * 2.1f;
                DrawCircleV(Add(p, Scale(FromAngle(a), size * 0.55f)), size * 0.16f, Color{226, 222, 206, 255});
            }
        } else {
            const float sway = 5.0f * std::sin(time * 1.4f + fi);
            DrawSpriteEx(assets_->Get(coastCoral_), p, 34.0f + 18.0f * Hash(fi * 1.3f), sway, Hash(fi * 2.9f) > 0.5f ? WHITE : Color{255, 220, 236, 255},
                         k, k, Hash(fi * 5.1f) > 0.5f);
        }
    }
}

void WorldRenderer::DrawCoastPatch(const BossPatch& p, float k, float fade, float time) {
    DrawSprite(assets_->Get(coastInkPool_), p.position, p.radius * 1.15f * k, p.rotation * kRadToDeg, Tinted(WHITE, 0.72f * fade));
    BeginBlendMode(BLEND_ADDITIVE);  // a slow oily sheen
    const Vector2 g{p.position.x + std::cos(time * 0.7f + p.rotation) * p.radius * 0.3f, p.position.y - p.radius * 0.2f};
    DrawSprite(assets_->Get(softGlow_), g, p.radius * 0.45f, 0.0f, gfx::WithAlpha(Color{120, 140, 230, 255}, 0.12f * fade));
    EndBlendMode();
}

void WorldRenderer::DrawCoastShot(const BossShot& s, float time) {
    const float t = Clamp(s.age / s.life, 0.0f, 1.0f);
    const float height = std::sin(kPi * t) * 200.0f;
    const float grow = 1.0f + 0.3f * std::sin(kPi * t);
    DrawShadow({s.position.x + 5.0f, s.position.y + 7.0f}, s.radius * 1.2f, 0.2f + 0.2f * t);
    const Vector2 q{s.position.x, s.position.y - height};
    const Vector2 v = Sub(s.to, s.from);
    const float dir = std::atan2(v.y - std::cos(kPi * t) * 600.0f, v.x);  // along the arc
    for (int i = 1; i <= 3; ++i) {  // drips trailing behind
        const Vector2 back = Sub(q, Scale(FromAngle(dir), s.radius * 0.9f * static_cast<float>(i)));
        DrawCircleV(back, s.radius * (0.42f - 0.1f * static_cast<float>(i)), Tinted(kInkDark, 0.9f));
    }
    DrawSprite(assets_->Get(coastInkBlob_), q, s.radius * 1.9f * grow, s.spin * s.age * kRadToDeg + std::sin(time * 9.0f) * 6.0f, WHITE);
}

// ---------------------------------------------------------------------------------------------
// Tentacles (Kraken minions)
// ---------------------------------------------------------------------------------------------
void WorldRenderer::DrawCoastExtras(const Boss& b, const BossDef& d, const GameSession& session, float time) {
    (void)d;
    constexpr int kN = 18;
    for (const BossMinion& m : b.minions) {
        if (m.kind != BossMinion::Kind::Tentacle) continue;
        const Unit* n = session.Units().Get(m.unit);
        if (n == nullptr || !CheckCollisionCircleRec(m.from, m.length + 200.0f, view_)) continue;
        const Vector2 f = FromAngle(m.angle), side{-f.y, f.x};
        const float seed = static_cast<float>(m.unit) * 1.37f;
        // The hole it comes out of: dark water ringed with foam.
        const float holeR = 46.0f * Smooth01(m.age / 0.25f) * (m.step == 2 ? 0.5f + 0.5f * Smooth01(m.timer / 0.5f) : 1.0f);
        DrawCircleV(m.from, holeR + 9.0f, gfx::WithAlpha(kFoam, 0.85f));
        DrawCircleV(m.from, holeR, Color{12, 36, 66, 255});
        DrawCircleV({m.from.x - holeR * 0.2f, m.from.y - holeR * 0.25f}, holeR * 0.5f, gfx::WithAlpha(kPoolMid, 0.8f));
        const float ripple = std::fmod(time * 1.6f + seed, 1.0f);
        DrawRing(m.from, holeR + 10.0f + 30.0f * ripple, holeR + 14.0f + 30.0f * ripple, 0.0f, 360.0f, 40, gfx::WithAlpha(kFoam, 0.5f * (1.0f - ripple)));
        std::array<Vector2, kN> pts{};
        float baseW = 34.0f;
        if (m.step == 0) {  // rising: stands up out of the hole, curling, then topples over onto its lane
            const float rise = Smooth01(m.age / 0.55f);
            const float fall = Smooth01(1.0f - m.timer / 0.16f);
            for (int k = 0; k < kN; ++k) {
                const float u = static_cast<float>(k) / static_cast<float>(kN - 1);
                const float curl = std::max(0.0f, u - 0.6f) * 2.5f;
                const float sway = std::sin(time * 3.2f + u * 4.0f + seed) * 22.0f * u;
                const Vector2 up{m.from.x + sway + curl * curl * 40.0f * (Hash(seed) > 0.5f ? 1.0f : -1.0f), m.from.y - 250.0f * rise * u + curl * curl * 50.0f};
                const Vector2 down = Add(m.from, Scale(f, m.length * u));
                pts[static_cast<std::size_t>(k)] = Lerp(up, down, fall);
            }
            baseW = 30.0f + 4.0f * rise;
        } else if (m.step == 1) {  // lying along the lane: twitching, the tip curling
            const float settle = std::exp(-m.age * 7.0f);
            for (int k = 0; k < kN; ++k) {
                const float u = static_cast<float>(k) / static_cast<float>(kN - 1);
                const float wave = std::sin(u * 7.0f - time * 5.0f + seed) * (5.0f + 16.0f * settle) * u;
                const float curl = std::max(0.0f, u - 0.78f) * 4.5f;
                Vector2 q = Add(Add(m.from, Scale(f, m.length * (u - 0.06f * curl * curl))), Scale(side, wave + curl * curl * 34.0f));
                if (k > 0 && n->hitFlash > 0.05f) q = Add(q, Scale(side, std::sin(time * 60.0f) * 4.0f * n->hitFlash));
                pts[static_cast<std::size_t>(k)] = q;
            }
            DrawShadow(Add(m.from, Scale(f, m.length * 0.5f)), m.length * 0.32f, 0.2f);
        } else {  // sinking back: slides into its hole
            const float len = m.length * Smooth01(m.timer / 0.5f);
            for (int k = 0; k < kN; ++k) {
                const float u = static_cast<float>(k) / static_cast<float>(kN - 1);
                pts[static_cast<std::size_t>(k)] = Add(Add(m.from, Scale(f, len * u)), Scale(side, std::sin(u * 6.0f + time * 8.0f) * 8.0f * u));
            }
        }
        Color tint = n->hitFlash > 0.1f ? Color{255, 214, 214, 255} : WHITE;
        if (b.state == BossState::Dying) tint = Tinted(tint, Clamp((b.stateLength - b.stateTime) / 1.0f, 0.0f, 1.0f));
        DrawTentacle(pts.data(), kN, baseW, 7.0f, tint, b.pose.core, time);
        FoamArc(m.from, holeR + 6.0f, (holeR + 6.0f) * 0.7f, 0.15f, kPi - 0.15f, 7.0f, 0.9f, time);  // the water closing round it in front
    }
}

// ---------------------------------------------------------------------------------------------
// Reefbreaker: drawn top-down, turned with its facing.
// ---------------------------------------------------------------------------------------------
void WorldRenderer::DrawReefbreaker(const Boss& b, const BossDef& d, const Unit& u, float time) {
    const BossPose& p = b.pose;
    const Look look = BodyLook(b, u, time);
    const float alt = Clamp(b.altitude, 0.0f, 1.0f);
    const float r = d.artRadius * look.scale * (1.0f + 0.04f * p.roar) * (1.0f + 0.16f * alt);
    const float unit = r / 120.0f;
    const float sink = Clamp(p.sink, 0.0f, 1.0f);
    const float angle = u.facing + p.lean * 0.5f;
    const float deg = angle * kRadToDeg;
    const float glide = std::sin(time * 1.7f) * 2.0f * (1.0f - Clamp(p.moving, 0.0f, 1.0f)) * (1.0f - sink);
    const Vector2 pos = Add(Add(u.position, look.jitter), {0.0f, -alt * 120.0f + glide});
    Color tint = Tinted(look.tint, look.alpha);
    if (u.hitFlash > 0.1f) tint = Tinted({255, 214, 214, 255}, look.alpha);
    // Lying in the wet sand: the body takes the colour of the damp sand it is pressed into.
    const Color sand{206, 198, 172, 255};
    auto wet = [&](Color c, float amount) {
        return Color{static_cast<unsigned char>(Lerp(c.r, sand.r, amount)), static_cast<unsigned char>(Lerp(c.g, sand.g, amount)),
                     static_cast<unsigned char>(Lerp(c.b, sand.b, amount)), c.a};
    };
    tint = wet(tint, 0.5f * sink);
    const float squash = 1.0f - 0.06f * p.crouch;
    auto at = [&](float x, float y) { return Add(pos, Rotate({x * unit, y * unit}, angle)); };

    // Ground: the wet patch it lies in / lands on, and its shadow (smaller and lighter while it is high up).
    if (sink > 0.02f || b.state == BossState::Stagger) {
        const float wetA = std::max(sink * 2.0f, b.state == BossState::Stagger ? 0.8f : 0.0f);
        DrawCircleV(u.position, r * 1.35f, gfx::WithAlpha(kWetSand, 0.3f * Clamp(wetA, 0.0f, 1.0f) * look.alpha));
    }
    DrawShadow(Add(u.position, {8.0f, 16.0f}), r * 1.35f * (1.0f - 0.35f * alt), 0.34f * look.alpha * (1.0f - 0.5f * alt) * (1.0f - 0.6f * sink));

    // Tail under everything, swinging; wings under the body.
    DrawSpriteEx(assets_->Get(ray_.tail), at(-54.0f, 0.0f), r, deg + p.tail * 22.0f + std::sin(time * 2.4f) * 5.0f, tint, 1.0f, 1.0f, false);
    for (float s : {-1.0f, 1.0f}) {
        const float spread = p.wingSpread;
        const float span = Clamp(1.0f + 0.24f * spread, 0.55f, 1.35f);
        const float chord = 1.0f - 0.08f * std::fabs(spread);
        const float sweep = -s * p.armAngle[0] * 40.0f;
        Color wt = tint;
        if (spread > 0.0f) wt = gfx::Mix(tint, Tinted(WHITE, look.alpha), 0.14f * spread);     // raised towards the light
        else wt = gfx::Mix(tint, Tinted(Color{150, 170, 180, 255}, look.alpha), -0.2f * spread);  // slammed flat
        DrawSpriteEx(assets_->Get(ray_.wing), at(0.0f, s * 40.0f), r, deg + sweep, wt, chord, span * squash, s > 0.0f);
    }
    DrawSpriteEx(assets_->Get(ray_.body), at(p.headReach * 60.0f, 0.0f), r, deg, tint, squash, squash);
    // Glowing eyes and runes.
    BeginBlendMode(BLEND_ADDITIVE);
    for (float s : {-1.0f, 1.0f}) {
        DrawSprite(assets_->Get(softGlow_), at(70.0f + p.headReach * 60.0f, s * 31.0f), 10.0f + 16.0f * p.core, 0.0f,
                   gfx::WithAlpha(kTide, (0.25f + 0.55f * p.core) * look.alpha * (1.0f - 0.6f * sink)));
    }
    for (float x : {50.0f, 15.0f, -20.0f, -46.0f}) {
        DrawSprite(assets_->Get(softGlow_), at(x + p.headReach * 60.0f, 0.0f), 9.0f + 10.0f * p.core, 0.0f, gfx::WithAlpha(kTide, 0.22f * p.core * look.alpha));
    }
    // Wing slam: two arcs of spray where the wing tips come down.
    if (b.move == "wing_slam" && b.state == BossState::Recover && b.stateTime < 0.22f) {
        const float k = 1.0f - b.stateTime / 0.22f;
        const float reach = 150.0f * unit;
        for (float s : {-1.0f, 1.0f}) {
            const float a0 = deg + s * 70.0f, a1 = deg + s * 12.0f;
            DrawRing(u.position, reach - 8.0f, reach + 8.0f, std::min(a0, a1), std::max(a0, a1), 16, gfx::WithAlpha(kFoam, 0.7f * k));
        }
    }
    EndBlendMode();
    // Half buried in the wet sand at its lair: little drifts heaped round the wing edges, foam in the hollows.
    if (sink > 0.03f) {
        const float heap = Smooth01(sink / 0.3f);
        for (int i = 0; i < 9; ++i) {
            const float a = angle + kTau * static_cast<float>(i) / 9.0f;
            const Vector2 q = Add(u.position, Rotate({std::cos(a - angle) * r * 0.95f, std::sin(a - angle) * r * 1.2f}, angle));
            DrawSandHeap(q, a + kPi * 0.5f, r * 0.28f * heap, look.alpha);
        }
        FoamArc(u.position, r * 1.15f, r * 0.9f, 0.3f, kPi - 0.3f, 5.0f, 0.5f * heap * look.alpha, time);
    }
    if (b.state == BossState::Stagger) {  // BEACHED: puddles and foam round the gasping ray
        FoamArc(u.position, r * 1.25f, r * 1.0f, 0.0f, kTau, 5.0f, 0.55f * look.alpha, time);
    }
}

// ---------------------------------------------------------------------------------------------
// Abyssal Kraken: drawn upright in its pool (never rotated); its eyes and arms show where it looks.
// ---------------------------------------------------------------------------------------------
void WorldRenderer::DrawKraken(const Boss& b, const BossDef& d, const Unit& u, float time) {
    const BossPose& p = b.pose;
    const Look look = BodyLook(b, u, time);
    const float r = d.artRadius * look.scale;
    const float unit = r / 120.0f;
    const float sink = Clamp(p.sink, 0.0f, 1.0f);
    const float gone = 1.0f - Smooth01((sink - 0.82f) / 0.18f);
    Color tint = Tinted(look.tint, look.alpha * gone);
    if (u.hitFlash > 0.1f) tint = Tinted({255, 214, 214, 255}, look.alpha * gone);
    const Vector2 base = Add(u.position, look.jitter);
    const float bodyY = (-74.0f + 84.0f * sink + 10.0f * p.crouch) * unit;
    const float sx = 1.0f + 0.1f * p.breath + 0.02f * std::sin(time * 1.5f);
    const float sy = 1.0f - 0.16f * sink + 0.05f * p.breath - 0.06f * p.crouch;
    auto bodyAt = [&](float x, float y) { return Vector2{base.x + x * unit * sx, base.y + bodyY + y * unit * sy}; };

    // The two great arms behind the head: raised and curling, or slapped flat on the water.
    constexpr int kN = 18;
    for (float s : {-1.0f, 1.0f}) {
        const std::size_t i = s < 0.0f ? 0 : 1;
        const float lift = p.armLift[i];
        const Vector2 root{base.x + s * 0.62f * r, base.y - 0.06f * r};
        const float length = r * (1.2f + 0.35f * std::max(0.0f, lift));
        const float curl = std::max(0.35f, 1.1f + 1.5f * lift);
        float a = s > 0.0f ? -0.35f - 0.6f * lift : kPi + 0.35f + 0.6f * lift;
        std::array<Vector2, kN> pts{};
        Vector2 q = root;
        const float seg = length / static_cast<float>(kN - 1);
        for (int k = 0; k < kN; ++k) {
            const float uk = static_cast<float>(k) / static_cast<float>(kN - 1);
            const Vector2 sway = Scale(FromAngle(a + kPi * 0.5f), std::sin(time * 1.6f + uk * 4.0f + s) * 9.0f * uk);
            pts[static_cast<std::size_t>(k)] = Add(q, sway);
            q = Add(q, Scale(FromAngle(a), seg));
            a += (s > 0.0f ? -1.0f : 1.0f) * curl / static_cast<float>(kN - 1) * (0.5f + uk);
        }
        DrawTentacle(pts.data(), kN, 0.25f * r, 0.05f * r, tint, p.core, time);
    }
    // Sweep: a great arm scythes across the cone in front.
    if (b.move == "sweep" && b.state == BossState::Recover && b.stateTime < 0.7f) {
        const BossMove* m = d.Move("sweep");
        const float spread = (m != nullptr ? m->spread : 170.0f) * kDegToRad;
        const float reach = m != nullptr ? m->range : 520.0f;
        const Vector2 to = Sub(b.aim, u.position);
        const float aim = std::atan2(to.y, to.x);
        const float dirSign = b.arm == 1 ? -1.0f : 1.0f;
        const float sweepA = aim + dirSign * spread * (Smooth01(b.stateTime / 0.22f) - 0.5f);
        const float fade = 1.0f - Smooth01((b.stateTime - 0.4f) / 0.3f);
        std::array<Vector2, kN> pts{};
        for (int k = 0; k < kN; ++k) {
            const float uk = static_cast<float>(k) / static_cast<float>(kN - 1);
            const float bend = -dirSign * 0.35f * uk * uk;
            pts[static_cast<std::size_t>(k)] = Add(base, Scale(FromAngle(sweepA + bend), r * 0.4f + (reach - r * 0.4f) * uk));
        }
        DrawTentacle(pts.data(), kN, 0.24f * r, 0.05f * r, Tinted(tint, fade), p.core, time);
    }

    // Head: mantle, face, eyes.
    DrawSpriteEx(assets_->Get(kraken_.mantle), bodyAt(0.0f, 0.0f), r, 0.0f, tint, sx, sy);
    BeginBlendMode(BLEND_ADDITIVE);
    for (const Vector2 rune : {Vector2{0.0f, -62.0f}, Vector2{-56.0f, -100.0f}, Vector2{56.0f, -100.0f}, Vector2{0.0f, -138.0f}}) {
        const float pulse = 0.7f + 0.3f * std::sin(time * 2.6f + rune.x * 0.05f + rune.y * 0.02f);
        DrawSprite(assets_->Get(softGlow_), bodyAt(rune.x, rune.y), (12.0f + 18.0f * p.core) * unit, 0.0f,
                   gfx::WithAlpha(kTide, (0.15f + 0.45f * p.core) * pulse * look.alpha * gone));
    }
    EndBlendMode();
    DrawSpriteEx(assets_->Get(kraken_.face), bodyAt(0.0f, 0.0f), r, 0.0f, tint, sx, sy);
    const bool dazed = b.state == BossState::Stagger;
    const float blink = std::fmod(time + 1.3f, 4.3f) < 0.12f ? 0.15f : 1.0f;
    const float lid = dazed ? 0.45f : blink;
    for (float s : {-1.0f, 1.0f}) {
        const Vector2 e = bodyAt(s * 45.0f + p.head * 7.0f, -14.0f + p.headReach * 4.0f);
        DrawSpriteEx(assets_->Get(kraken_.eye), e, r, dazed ? s * 12.0f * std::sin(time * 3.0f) : 0.0f, tint, 1.0f, lid * sy, s > 0.0f);
        BeginBlendMode(BLEND_ADDITIVE);
        DrawSprite(assets_->Get(softGlow_), e, (16.0f + 14.0f * p.core) * unit, 0.0f, gfx::WithAlpha(kTide, (0.3f + 0.4f * p.core) * lid * look.alpha * gone));
        EndBlendMode();
    }

    // Water in front of the head: whatever sits below the waterline is under the surface.
    const float rx = r * 1.12f, ry = r * 0.55f;
    FillLowerHalf(base, rx, ry, gfx::WithAlpha(kPoolMid, 0.82f * look.alpha));
    FillLowerHalf({base.x, base.y + ry * 0.12f}, rx * 0.9f, ry * 0.85f, gfx::WithAlpha(kPoolDeep, 0.55f * look.alpha));
    for (int j = 0; j < 2; ++j) {  // ripples rolling off the body
        const float t = std::fmod(time * 0.8f + 0.5f * static_cast<float>(j), 1.0f);
        FoamArc({base.x, base.y + 4.0f}, r * (0.8f + 0.3f * t), r * (0.2f + 0.2f * t), 0.15f, kPi - 0.15f, 3.0f, 0.35f * (1.0f - t) * look.alpha, time);
    }
    FoamArc({base.x, base.y + 2.0f}, r * 0.82f * sx, r * 0.15f, 0.0f, kPi, 9.0f, 0.9f * look.alpha, time);  // foam collar at the waterline
    // Two small arms curling up out of the water in front.
    for (float s : {-1.0f, 1.0f}) {
        const std::size_t i = s < 0.0f ? 0 : 1;
        const float lift = std::max(-0.3f, p.armLift[i]);
        std::array<Vector2, 10> pts{};
        Vector2 q{base.x + s * 0.42f * r, base.y + 0.3f * r};
        float a = -kPi * 0.5f + s * 0.4f;
        const float seg = r * (0.06f + 0.03f * lift);
        for (int k = 0; k < 10; ++k) {
            pts[static_cast<std::size_t>(k)] = q;
            q = Add(q, Scale(FromAngle(a), seg));
            a += s * (0.22f + 0.05f * std::sin(time * 2.0f + s));
        }
        DrawTentacle(pts.data(), 10, 0.1f * r, 0.03f * r, tint, p.core, time);
        FoamArc(pts[0], 0.12f * r, 0.05f * r, 0.0f, kPi, 4.0f, 0.8f * look.alpha, time);
    }
}

// ---------------------------------------------------------------------------------------------
// Telegraph art (over the red warning) and what each attack leaves for a moment.
// ---------------------------------------------------------------------------------------------
void WorldRenderer::DrawCoastWarning(const BossStrike& s, float t, float in, float time) {
    const Vector2 f = FromAngle(s.angle), n{-f.y, f.x};
    switch (s.look) {
        case StrikeLook::TideWing: {  // water drawn in under the raised wings
            for (int i = 0; i < 12; ++i) {
                const float fi = static_cast<float>(i);
                const float a = s.angle + (Hash(fi * 3.1f + s.seed) - 0.5f) * s.spread * 0.9f;
                const float x = std::fmod(time * 1.4f + Hash(fi * 7.3f), 1.0f);
                const float d0 = Lerp(s.radius * 0.95f, s.radius * 0.35f, x);
                DrawLineEx(Add(s.position, Scale(FromAngle(a), d0)), Add(s.position, Scale(FromAngle(a), d0 - 36.0f)), 4.0f,
                           gfx::WithAlpha(kFoam, 0.55f * in * std::sin(kPi * x)));
            }
            break;
        }
        case StrikeLook::TideWave: {  // a band of sea water with its foam crest; the next band to break is the brightest
            const float a0 = (s.angle - s.spread * 0.5f) * kRadToDeg, a1 = (s.angle + s.spread * 0.5f) * kRadToDeg;
            const float next = Clamp(1.0f - (s.delay - 0.05f) / 0.6f, 0.0f, 1.0f);
            DrawRing(s.position, s.inner, s.radius, a0, a1, 40, gfx::WithAlpha(kSeaWater, (0.12f + 0.2f * next) * in));
            DrawRing(s.position, s.radius - 9.0f, s.radius - 2.0f, a0, a1, 40, gfx::WithAlpha(kFoam, (0.25f + 0.6f * next) * in));
            break;
        }
        case StrikeLook::Undertow:
        case StrikeLook::Whirlpool: {
            if (s.part == 1) {  // the current: spiral arms of foam turning inward over darkening water
                const bool big = s.look == StrikeLook::Whirlpool;
                if (big) DrawCircleV(s.position, s.radius * (0.3f + 0.6f * t), gfx::WithAlpha(kPoolMid, 0.35f * in));
                DrawRing(s.position, s.radius - 4.0f, s.radius + 2.0f, 0.0f, 360.0f, 72, gfx::WithAlpha(kFoam, 0.45f * in));
                const int arms = big ? 7 : 9;
                for (int j = 0; j < arms; ++j) {
                    float a = s.seed + kTau * static_cast<float>(j) / static_cast<float>(arms) - time * (big ? 2.4f : 1.8f);
                    Vector2 prev = Add(s.position, Scale(FromAngle(a), s.radius * 0.97f));
                    for (int k = 1; k <= 9; ++k) {
                        const float rr = s.radius * (0.97f - 0.08f * static_cast<float>(k));
                        a += 0.22f;
                        const Vector2 q = Add(s.position, Scale(FromAngle(a), rr));
                        DrawLineEx(prev, q, 7.0f - 0.4f * static_cast<float>(k), gfx::WithAlpha(kFoam, (0.45f + 0.4f * t) * in * (1.0f - 0.07f * static_cast<float>(k))));
                        prev = q;
                    }
                }
            } else {  // the crash point: a dark eye of water opening
                DrawCircleV(s.position, s.radius * (0.25f + 0.65f * t), gfx::WithAlpha(kPoolDeep, 0.35f * in));
                DrawRing(s.position, s.radius * 0.6f * t, s.radius * 0.6f * t + 4.0f, 0.0f, 360.0f, 40, gfx::WithAlpha(kFoam, 0.6f * in));
            }
            break;
        }
        case StrikeLook::Breach: {  // where it will land: rings of water spreading, its shadow swelling
            for (int j = 0; j < 3; ++j) {
                const float k = std::fmod(time * 1.5f + static_cast<float>(j) / 3.0f, 1.0f);
                DrawRing(s.position, s.radius * k, s.radius * k + 4.0f, 0.0f, 360.0f, 48, gfx::WithAlpha(kFoam, 0.5f * (1.0f - k) * in));
            }
            DrawShadow(s.position, s.radius * (0.4f + 0.7f * t), 0.25f * t * in);
            break;
        }
        case StrikeLook::Ripple:
            DrawRing(s.position, (s.radius + s.inner) * 0.5f - 3.0f, (s.radius + s.inner) * 0.5f + 3.0f, 0.0f, 360.0f, 72, gfx::WithAlpha(kFoam, 0.5f * in));
            break;
        case StrikeLook::TentacleSlam: {  // wet streaks along the lane, darker as the tentacle comes over
            const float deg = s.angle * kRadToDeg;
            DrawRectanglePro({s.position.x, s.position.y, s.length, s.half * 1.2f}, {0.0f, s.half * 0.6f}, deg, gfx::WithAlpha(kPoolDeep, 0.18f * t * in));
            for (float x = std::fmod(time * 180.0f, 90.0f); x < s.length; x += 90.0f) {
                const Vector2 c = Add(s.position, Scale(f, x));
                DrawLineEx(Sub(c, Scale(n, s.half * 0.5f)), Add(c, Scale(n, s.half * 0.5f)), 3.0f, gfx::WithAlpha(kFoam, 0.35f * in));
            }
            break;
        }
        case StrikeLook::TentacleSweep: {  // arrows of foam running round the arc the arm will sweep
            const float mid = s.radius * 0.72f;
            for (int i = 0; i < 6; ++i) {
                const float u = std::fmod(static_cast<float>(i) / 6.0f + time * 0.8f, 1.0f);
                const float a = s.angle + (u - 0.5f) * s.spread;
                const Vector2 tip = Add(s.position, Scale(FromAngle(a), mid));
                const Vector2 tan = FromAngle(a + kPi * 0.5f);
                for (float sd : {-1.0f, 1.0f}) {
                    DrawLineEx(tip, Add(Sub(tip, Scale(tan, 26.0f)), Scale(FromAngle(a), sd * 18.0f)), 6.0f, gfx::WithAlpha(kFoam, 0.5f * in * std::sin(kPi * u)));
                }
            }
            break;
        }
        case StrikeLook::InkSplash:  // the ink's shadow swelling as it falls
            DrawCircleV(s.position, s.radius * (0.3f + 0.6f * t), gfx::WithAlpha(kInkDark, 0.3f * in));
            break;
        case StrikeLook::Geyser: {  // the ground bubbles before the spout
            DrawCircleV(s.position, s.radius * 0.6f * t, gfx::WithAlpha(kSeaWater, 0.35f * in));
            for (int i = 0; i < 6; ++i) {
                const float fi = static_cast<float>(i);
                const float k = std::fmod(time * 2.2f + Hash(fi + s.seed), 1.0f);
                const Vector2 q = Add(s.position, Scale(FromAngle(fi * 1.7f + s.seed), s.radius * 0.5f * Hash(fi * 2.3f + s.seed)));
                DrawCircleLinesV(q, 4.0f + 8.0f * k, gfx::WithAlpha(kFoam, 0.7f * (1.0f - k) * t * in));
            }
            break;
        }
        case StrikeLook::Tsunami: {
            const float deg = s.angle * kRadToDeg;
            if (s.part == 99) {  // the way through: a pale lane with chevrons running outwards
                DrawRectanglePro({s.position.x, s.position.y, s.length, s.half * 2.0f}, {0.0f, s.half}, deg, gfx::WithAlpha(kSafe, 0.16f * in));
                for (float sd : {-1.0f, 1.0f}) {
                    const Vector2 a = Add(s.position, Scale(n, s.half * sd));
                    DrawLineEx(a, Add(a, Scale(f, s.length)), 4.0f, gfx::WithAlpha(kSafe, 0.6f * in));
                }
                for (float x = std::fmod(time * 220.0f, 140.0f) + 120.0f; x < s.length - 40.0f; x += 140.0f) {
                    const Vector2 tip = Add(s.position, Scale(f, x + 36.0f));
                    for (float sd : {-1.0f, 1.0f}) {
                        DrawLineEx(Add(Add(s.position, Scale(f, x)), Scale(n, sd * s.half * 0.5f)), tip, 8.0f, gfx::WithAlpha(kSafe, 0.7f * in));
                    }
                }
                break;
            }
            // The wall: sea water rising in the slice, its foam crest at the leading edge as the front arrives.
            const float next = Clamp(1.0f - (s.delay - 0.05f) / 0.7f, 0.0f, 1.0f);
            DrawRectanglePro({s.position.x, s.position.y, s.length, s.half * 2.0f}, {0.0f, s.half}, deg, gfx::WithAlpha(kSeaWater, (0.1f + 0.2f * next) * in));
            const Vector2 crest = Add(s.position, Scale(f, s.length * next));
            DrawLineEx(Sub(crest, Scale(n, s.half)), Add(crest, Scale(n, s.half)), 8.0f, gfx::WithAlpha(kFoam, 0.6f * next * in));
            break;
        }
        default: break;
    }
}

void WorldRenderer::DrawCoastAfter(const BossStrike& s, float k, float age, float time) {
    (void)time;
    const float fade = Clamp((s.linger - age) / std::max(0.05f, s.linger * 0.7f), 0.0f, 1.0f);
    if (fade <= 0.01f || s.damage <= 0.0f) return;
    const Vector2 f = FromAngle(s.angle), n{-f.y, f.x};
    switch (s.shape) {
        case StrikeShape::Circle: {  // a wet splat on the ground, foam flecks round its rim
            const Color film = s.look == StrikeLook::InkSplash ? kInkDark : kSeaWater;
            DrawCircleV(s.position, s.radius * 0.9f * k, gfx::WithAlpha(film, 0.2f * fade));
            for (int i = 0; i < 10; ++i) {
                const float fi = static_cast<float>(i);
                const float a = s.seed + kTau * fi / 10.0f;
                DrawCircleV(Add(s.position, Scale(FromAngle(a), s.radius * (0.85f + 0.2f * Hash(fi + s.seed)) * k)), 5.0f + 5.0f * Hash(fi * 1.7f),
                            gfx::WithAlpha(kFoam, 0.7f * fade));
            }
            break;
        }
        case StrikeShape::Ring:
        case StrikeShape::Cone: {
            const float mid = s.inner > 0.0f ? (s.radius + s.inner) * 0.5f : s.radius * 0.75f;
            const float span = s.shape == StrikeShape::Ring ? kTau : s.spread;
            const int count = std::max(6, static_cast<int>(mid * span / 60.0f));
            for (int i = 0; i < count; ++i) {
                const float fi = static_cast<float>(i);
                const float a = s.angle - span * 0.5f + span * (fi + 0.5f) / static_cast<float>(count);
                DrawCircleV(Add(s.position, Scale(FromAngle(a), mid + (Hash(fi + s.seed) - 0.5f) * 30.0f)), 5.0f + 6.0f * Hash(fi * 1.3f + s.seed),
                            gfx::WithAlpha(kFoam, 0.7f * fade));
            }
            break;
        }
        case StrikeShape::Lane: {
            for (int i = 0; i < 10; ++i) {
                const float fi = static_cast<float>(i);
                const Vector2 c = Add(Add(s.position, Scale(f, s.length * (fi + 0.5f) / 10.0f)), Scale(n, (Hash(fi + s.seed) - 0.5f) * s.half * 1.6f));
                DrawCircleV(c, 6.0f + 6.0f * Hash(fi * 2.1f + s.seed), gfx::WithAlpha(kFoam, 0.7f * fade));
            }
            break;
        }
    }
}

}  // namespace elymon
