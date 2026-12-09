// Base Pet signatures (owner review 2026-12-07), drawn by WorldRenderer:
//  * storm feathers (Golden Eagle, Peregrine Falcon) and the Electric Eel's plasma pulse,
//  * the Tarantula's silk ball and its orb web on the ground (GroundZone::style 1),
//  * the Poison Dart Frog's Toxic Monsoon: azure toxin drops and spotted splats (GroundZone::style 2).
// Visual only: everything reads projectile / zone state and the shared FrogRain schedule.
#include <algorithm>
#include <cmath>
#include <cstdint>

#include "core/MathUtils.h"
#include "gfx/Shapes.h"
#include "render/WorldRenderer.h"
#include "systems/BeastVfx.h"
#include "systems/CombatSystem.h"
#include "systems/EffectsSystem.h"

namespace elymon {
using namespace math;

namespace {
const Color kBoltBlue{90, 170, 255, 255};
const Color kBoltWhite{239, 252, 255, 255};
const Color kSilk{242, 242, 248, 255};
const Color kSilkShadow{22, 18, 32, 255};

float Hash(int a, int b) {
    std::uint32_t h = static_cast<std::uint32_t>(a) * 374761393u + static_cast<std::uint32_t>(b) * 668265263u + 0x9E3779B9u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return static_cast<float>(h & 0xFFFFFFu) / static_cast<float>(0xFFFFFF);
}

float Ease(float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
}

// A jagged electric arc between two points: wide blue under a thin white core (energy group, no ink).
void Arc(Vector2 a, Vector2 b, int seed, float jag, float width, float alpha) {
    const Vector2 d = Sub(b, a);
    const float len = Length(d);
    if (len < 1.0f) return;
    const Vector2 n{-d.y / len, d.x / len};
    Vector2 prev = a;
    constexpr int kSteps = 4;
    for (int k = 1; k <= kSteps; ++k) {
        const float t = static_cast<float>(k) / kSteps;
        const float off = k == kSteps ? 0.0f : (Hash(seed, k) - 0.5f) * 2.0f * jag;
        const Vector2 pt = Add(Add(a, Scale(d, t)), Scale(n, off));
        DrawLineEx(prev, pt, width * 2.2f, gfx::WithAlpha(kBoltBlue, 0.35f * alpha));
        DrawLineEx(prev, pt, width, gfx::WithAlpha(kBoltBlue, alpha));
        DrawLineEx(prev, pt, width * 0.45f, gfx::WithAlpha(kBoltWhite, alpha));
        prev = pt;
    }
}

// Orb web geometry: irregular spokes, a spiral of capture rings, deterministic per zone.
struct WebGeo {
    static constexpr int kMaxSpokes = 13;
    static constexpr int kMaxRings = 14;
    int spokes = 10;
    int rings = 8;
    float angle[kMaxSpokes]{};
    float reach[kMaxSpokes]{};
    float ring[kMaxRings][kMaxSpokes]{};  // radius of ring j on spoke i
};

WebGeo BuildWeb(Vector2 c, float radius) {
    WebGeo g;
    const int seed = static_cast<int>(std::fabs(c.x * 3.1f + c.y * 7.7f)) % 100000;
    g.spokes = radius > 180.0f ? 12 : 10;
    g.rings = std::clamp(static_cast<int>(radius / 17.0f), 6, WebGeo::kMaxRings);
    const float rot = Hash(seed, 1) * kTau;
    for (int i = 0; i < g.spokes; ++i) {
        g.angle[i] = rot + static_cast<float>(i) * kTau / static_cast<float>(g.spokes) + (Hash(seed, 10 + i) - 0.5f) * 0.32f;
        g.reach[i] = radius * (0.94f + 0.06f * Hash(seed, 40 + i));
        for (int j = 0; j < g.rings; ++j) {
            const float f = 0.13f + 0.81f * static_cast<float>(j) / static_cast<float>(g.rings - 1);
            g.ring[j][i] = g.reach[i] * std::min(0.97f, f + (Hash(seed, 100 + i * 17 + j) - 0.5f) * 0.035f);
        }
    }
    return g;
}

Vector2 On(Vector2 c, float angle, float r) { return Add(c, Scale(FromAngle(angle), r)); }

// Quadratic strand from a to b sagging toward the hub; returns the point at t = 0.5.
Vector2 Strand(Vector2 c, Vector2 a, Vector2 b, float sag, float width, float alpha, bool shadow) {
    const Vector2 mid = Scale(Add(a, b), 0.5f);
    const Vector2 ctrl = Add(c, Scale(Sub(mid, c), 1.0f - sag));
    if (shadow) {
        const Vector2 o{2.0f, 3.0f};
        DrawSplineSegmentBezierQuadratic(Add(a, o), Add(ctrl, o), Add(b, o), width * 1.7f, gfx::WithAlpha(kSilkShadow, 0.28f * alpha));
    } else {
        DrawSplineSegmentBezierQuadratic(a, ctrl, b, width, gfx::WithAlpha(kSilk, 0.95f * alpha));
    }
    return Add(Scale(Add(a, b), 0.25f), Scale(ctrl, 0.5f));
}
}  // namespace

void WorldRenderer::DrawStormProjectile(const Projectile& p, float time) {
    (void)time;
    const bool plasma = p.look == ProjectileLook::Plasma;
    const float t = p.age;
    const int frame = static_cast<int>(t * 30.0f);
    const float r = p.radius;
    const float angle = std::atan2(p.velocity.y, p.velocity.x);
    const Vector2 f = FromAngle(angle);

    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < p.trailCount; ++i) {
        const float k = static_cast<float>(i + 1) / static_cast<float>(p.trail.size());
        DrawVfxSprite(VfxSprite::SoftGlow, p.trail[static_cast<std::size_t>(i)], r * (plasma ? 2.6f : 1.9f) * (1.0f - 0.7f * k), 0.0f,
                      gfx::WithAlpha(kBoltBlue, (plasma ? 0.42f : 0.3f) * (1.0f - k)));
    }
    DrawVfxSprite(VfxSprite::SoftGlow, p.position, r * (plasma ? 4.4f : 3.2f) * (1.0f + 0.1f * std::sin(t * 40.0f)), 0.0f,
                  gfx::WithAlpha(kBoltBlue, plasma ? 0.6f : 0.6f));
    if (plasma) {
        // The pulse drags a crackling bolt behind it through its recent path.
        for (int i = 1; i < p.trailCount; ++i) {
            const Vector2 a = p.trail[static_cast<std::size_t>(i - 1)];
            const Vector2 b = p.trail[static_cast<std::size_t>(i)];
            const float k = static_cast<float>(i) / static_cast<float>(p.trail.size());
            Arc(i == 1 ? p.position : a, b, frame * 31 + i, r * 0.7f, 2.6f * (1.0f - 0.6f * k), 0.85f * (1.0f - k));
        }
        for (int k = 0; k < 3; ++k) {
            const float a = Hash(frame, k) * kTau;
            const float len = r * (1.6f + Hash(frame, k + 7));
            Arc(p.position, On(p.position, a, len), frame * 7 + k, r * 0.4f, 2.0f, 0.9f);
        }
    } else {
        // Two crackles licking back from the feather.
        const Vector2 tail = Sub(p.position, Scale(f, r * 1.8f));
        for (int k = 0; k < 2; ++k) {
            const float a = angle + kPi + (Hash(frame, k) - 0.5f) * 1.6f;
            Arc(tail, On(tail, a, r * (1.2f + Hash(frame, k + 3))), frame * 5 + k, r * 0.35f, 1.6f, 0.85f);
        }
    }
    EndBlendMode();

    if (plasma) {
        DrawVfxSprite(VfxSprite::Plasma, p.position, r * 3.6f, t * 520.0f, WHITE);
        DrawVfxSprite(VfxSprite::Plasma, p.position, r * 2.0f, -t * 380.0f + 30.0f, gfx::WithAlpha(WHITE, 0.85f));
        DrawCircleV(p.position, r * 0.42f, kBoltWhite);
        return;
    }
    // Fading storm-feather echoes, then the feather itself with a white-hot spark at its tip.
    for (int i = p.trailCount - 1; i >= 2; i -= 3) {
        const float k = static_cast<float>(i) / static_cast<float>(p.trail.size());
        DrawVfxSprite(VfxSprite::StormFeather, p.trail[static_cast<std::size_t>(i)], r * 1.7f * (1.0f - k * 0.4f), angle * kRadToDeg,
                      gfx::WithAlpha(Color{170, 215, 255, 255}, 0.28f * (1.0f - k)));
    }
    DrawVfxSprite(VfxSprite::StormFeather, p.position, r * 2.4f, angle * kRadToDeg, WHITE);
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::Star4, Add(p.position, Scale(f, r * 2.6f)), 8.0f + 3.0f * std::sin(t * 30.0f), t * 200.0f,
                  gfx::WithAlpha(kBoltWhite, 0.9f));
    EndBlendMode();
}

void WorldRenderer::DrawWebBall(const Projectile& p, float time) {
    (void)time;
    const float r = p.radius;
    // A silk line still runs back toward the spinnerets.
    for (int i = 1; i < p.trailCount; ++i) {
        const float k = static_cast<float>(i) / static_cast<float>(p.trail.size());
        DrawLineEx(i == 1 ? p.position : p.trail[static_cast<std::size_t>(i - 1)], p.trail[static_cast<std::size_t>(i)], 1.6f,
                   gfx::WithAlpha(kSilk, 0.6f * (1.0f - k)));
    }
    const float spin = p.age * 5.0f;
    for (int k = 0; k < 7; ++k) {
        const float a = spin + static_cast<float>(k) * kTau / 7.0f;
        const Vector2 tip = On(p.position, a, r * (1.5f + 0.25f * std::sin(p.age * 12.0f + k)));
        DrawLineEx(p.position, tip, 1.6f, gfx::WithAlpha(kSilk, 0.85f));
        DrawLineEx(tip, On(p.position, a + 0.9f, r * 1.25f), 1.1f, gfx::WithAlpha(kSilk, 0.6f));
    }
    DrawCircleV(p.position, r * 0.95f, Color{94, 84, 120, 255});
    DrawCircleV(p.position, r * 0.82f, Color{226, 224, 236, 255});
    DrawCircleV(Add(p.position, {r * 0.18f, r * 0.2f}), r * 0.5f, Color{188, 182, 206, 255});
    DrawCircleV(Add(p.position, {-r * 0.3f, -r * 0.3f}), r * 0.22f, WHITE);
    DrawCircleV(Add(p.position, {r * 0.35f, -r * 0.1f}), r * 0.16f, Color{182, 240, 90, 255});
}

void WorldRenderer::DrawWebZone(const GroundZone& z, float fade, float time) {
    const Vector2 c = z.position;
    const WebGeo g = BuildWeb(c, z.radius);
    const float age = z.age;
    // A faint shade on the ground marks the area the web holds.
    DrawCircleV(c, z.radius, gfx::WithAlpha(Color{36, 28, 52, 255}, 0.12f * fade));
    const float spokeGrow = Ease(age / 0.22f);
    for (int pass = 0; pass < 2; ++pass) {
        const bool shadow = pass == 0;
        // Spokes (radials) shoot out first.
        for (int i = 0; i < g.spokes; ++i) {
            const Vector2 a = On(c, g.angle[i], z.radius * 0.03f);
            const Vector2 b = On(c, g.angle[i], g.reach[i] * spokeGrow);
            if (shadow) DrawLineEx(Add(a, {2.0f, 3.0f}), Add(b, {2.0f, 3.0f}), 3.6f, gfx::WithAlpha(kSilkShadow, 0.28f * fade));
            else DrawLineEx(a, b, 2.1f, gfx::WithAlpha(kSilk, 0.95f * fade));
        }
        // Capture spiral, spun from the outside in; the outermost frame thread runs straight.
        for (int j = g.rings - 1; j >= 0; --j) {
            const float appear = Ease((age - 0.16f - 0.035f * static_cast<float>(g.rings - 1 - j)) / 0.1f);
            if (appear <= 0.0f) continue;
            const bool frame = j == g.rings - 1;
            for (int i = 0; i < g.spokes; ++i) {
                const int n = (i + 1) % g.spokes;
                const Vector2 a = On(c, g.angle[i], g.ring[j][i]);
                const Vector2 b = On(c, g.angle[n], g.ring[j][n]);
                Strand(c, a, b, frame ? 0.0f : 0.11f, frame ? 2.2f : 1.5f, appear * fade, shadow);
            }
        }
        // Hub: a small tangle at the centre.
        for (int i = 0; i < g.spokes; ++i) {
            const Vector2 a = On(c, g.angle[i], z.radius * 0.06f);
            const Vector2 b = On(c, g.angle[(i + 1) % g.spokes], z.radius * 0.06f);
            if (shadow) DrawLineEx(Add(a, {2.0f, 3.0f}), Add(b, {2.0f, 3.0f}), 3.0f, gfx::WithAlpha(kSilkShadow, 0.25f * fade));
            else DrawLineEx(a, b, 1.6f, gfx::WithAlpha(kSilk, 0.9f * fade));
        }
    }
    // Venom beads strung on the silk (the tarantula's own poison: beads of dew, not a pool).
    const int seed = static_cast<int>(std::fabs(c.x + c.y * 3.0f)) % 9973;
    for (int j = 1; j < g.rings - 1; ++j) {
        const float appear = Ease((age - 0.3f - 0.035f * static_cast<float>(g.rings - 1 - j)) / 0.15f);
        if (appear <= 0.0f) continue;
        for (int i = 0; i < g.spokes; ++i) {
            const float h = Hash(seed + i, j);
            if (h > 0.3f) continue;
            const int n = (i + 1) % g.spokes;
            const Vector2 a = On(c, g.angle[i], g.ring[j][i]);
            const Vector2 b = On(c, g.angle[n], g.ring[j][n]);
            const Vector2 mid = Scale(Add(a, b), 0.5f);
            const Vector2 ctrl = Add(c, Scale(Sub(mid, c), 0.89f));
            const float u = 0.3f + 0.4f * Hash(seed + i, j + 50);
            const Vector2 pt = Add(Add(Scale(a, (1 - u) * (1 - u)), Scale(ctrl, 2 * u * (1 - u))), Scale(b, u * u));
            const float tw = 0.75f + 0.25f * std::sin(time * 3.0f + h * 40.0f);
            const float s = (3.2f + 1.6f * Hash(seed + i, j + 90)) * appear;
            DrawCircleV(pt, s + 1.2f, gfx::WithAlpha(Color{94, 42, 142, 255}, fade));
            DrawCircleV(pt, s, gfx::WithAlpha(Color{182, 240, 90, 255}, fade * tw));
            DrawCircleV(Add(pt, {-s * 0.35f, -s * 0.35f}), s * 0.35f, gfx::WithAlpha(WHITE, fade * tw));
        }
    }
}

void WorldRenderer::DrawFrogRainZone(const GroundZone& z, float fade, float time) {
    (void)time;
    const Vector2 c = z.position;
    const float R = z.radius;
    // The toxic cloud overhead throws a shadow; the edge is ringed like the frog's skin (azure / black).
    DrawVfxSprite(VfxSprite::SoftGlow, c, R * 2.3f, 0.0f, gfx::WithAlpha(Color{18, 22, 60, 255}, 0.3f * fade));
    DrawCircleV(c, R, gfx::WithAlpha(Color{47, 111, 224, 255}, 0.06f * fade));
    constexpr int kDashes = 28;
    for (int i = 0; i < kDashes; ++i) {
        const float a0 = 360.0f * static_cast<float>(i) / kDashes + z.age * 6.0f;
        const float a1 = a0 + 360.0f / kDashes * 0.8f;
        const Color col = i % 2 == 0 ? Color{47, 111, 224, 255} : Color{20, 24, 36, 255};
        DrawRing(c, R - 3.0f, R + 1.0f, a0, a1, 6, gfx::WithAlpha(col, 0.8f * fade));
        if (i % 4 == 0) DrawCircleV(On(c, (a0 + a1) * 0.5f * kDegToRad, R + 6.0f), 2.2f, gfx::WithAlpha(Color{255, 224, 74, 255}, 0.8f * fade));
    }
    const int count = vfx::FrogRain::Count(R);
    const float last = z.duration - 0.35f;
    for (int k = 0; k < count; ++k) {
        const float period = vfx::FrogRain::Period(k);
        const float offset = vfx::FrogRain::Offset(k) + vfx::FrogRain::kStart;
        const int now = static_cast<int>(std::floor((z.age - offset) / period));
        // Splats of the last landings, then the drop that is falling now.
        for (int m = now; m >= std::max(0, now - 3); --m) {
            const float landing = offset + static_cast<float>(m) * period;
            const float e = z.age - landing;
            if (e < 0.0f || e >= vfx::FrogRain::kSplat || landing > last) continue;
            const Vector2 spot = vfx::FrogRain::Spot(c, R, k, m);
            const float grow = Ease(e / 0.12f);
            const float alpha = fade * std::min(1.0f, (vfx::FrogRain::kSplat - e) / 0.5f);
            const float size = (15.0f + 9.0f * Hash(k, m)) * (0.55f + 0.45f * grow);
            DrawVfxSprite(VfxSprite::FrogSplat, spot, size * 2.0f, Hash(k + 7, m) * 360.0f, gfx::WithAlpha(WHITE, 0.95f * alpha));
        }
        const int next = std::max(0, now + 1);
        const float landing = offset + static_cast<float>(next) * period;
        const float until = landing - z.age;
        if (until < 0.0f || until > vfx::FrogRain::kFall || landing > last) continue;
        const float fall = 1.0f - until / vfx::FrogRain::kFall;
        const Vector2 spot = vfx::FrogRain::Spot(c, R, k, next);
        DrawEllipse(static_cast<int>(spot.x), static_cast<int>(spot.y), 4.0f + 5.0f * fall, 2.0f + 2.5f * fall,
                    gfx::WithAlpha(Color{12, 14, 40, 255}, 0.35f * fall * fade));
        const Vector2 at{spot.x, spot.y - 130.0f * (1.0f - fall)};
        DrawLineEx({at.x, at.y - 22.0f}, at, 2.0f, gfx::WithAlpha(Color{120, 176, 255, 255}, 0.35f * fade));
        DrawVfxSprite(VfxSprite::FrogDrop, at, 10.0f, 90.0f, gfx::WithAlpha(WHITE, fade));
    }
}


// Living ground of the Base Pet zones (2026-12-08 round 2): no flat disc, no ring outline. A lumpy patch
// of soft blobs whose edge breathes, then the zone's own matter on top (river crests, cracked shaking
// ground, venom puddles). Particles (bubbles, spurts, jaws, pebbles, geysers) come from BeastStyleZoneTick.
void WorldRenderer::DrawBeastZone(const GroundZone& z, float fade, float time) {
    const Vector2 c = z.position;
    const float R = z.radius;
    const int seed = static_cast<int>(std::fabs(c.x * 0.37f + c.y * 0.71f));
    Color deep{}, mid{}, hi{};
    switch (z.style) {
        case 3: deep = Color{14, 52, 70, 255}; mid = Color{34, 104, 122, 255}; hi = Color{120, 200, 214, 255}; break;
        case 4: deep = Color{70, 50, 30, 255}; mid = Color{128, 98, 64, 255}; hi = Color{196, 166, 120, 255}; break;
        case 6: deep = Color{56, 38, 28, 255}; mid = Color{96, 56, 32, 255}; hi = Color{255, 150, 60, 255}; break;
        default: deep = Color{58, 20, 92, 255}; mid = Color{120, 58, 176, 255}; hi = Color{190, 242, 96, 255}; break;
    }
    // Shadowed heart, then a ring of overlapping blobs that wobble: the outline is never a circle.
    DrawVfxSprite(VfxSprite::SoftGlow, c, R * 2.1f, 0.0f, gfx::WithAlpha(deep, 0.42f * fade));
    constexpr int kBlobs = 11;
    for (int i = 0; i < kBlobs; ++i) {
        const float a = kTau * (static_cast<float>(i) + 0.5f * Hash(seed, i)) / kBlobs;
        const float wob = 0.06f * std::sin(time * 1.7f + static_cast<float>(i) * 2.1f);
        const float d = R * (0.5f + 0.22f * Hash(seed + 3, i) + wob);
        const float s = R * (0.75f + 0.35f * Hash(seed + 5, i));
        DrawVfxSprite(VfxSprite::SoftGlow, On(c, a, d), s, 0.0f, gfx::WithAlpha(deep, 0.32f * fade));
        DrawVfxSprite(VfxSprite::SoftGlow, On(c, a + 0.3f, d * 0.6f), s * 0.6f, 0.0f, gfx::WithAlpha(mid, 0.22f * fade));
    }
    if (z.style == 3) {
        // Murky river: crests drifting round in a slow eddy, glints of light on the surface.
        constexpr int kCrests = 10;
        for (int i = 0; i < kCrests; ++i) {
            const float a = kTau * static_cast<float>(i) / kCrests + z.age * (0.35f + 0.15f * Hash(seed, i + 40)) + Hash(seed, i + 20);
            const float d = R * (0.35f + 0.5f * Hash(seed + 7, i));
            const float pulse = 0.5f + 0.5f * std::sin(time * 2.4f + static_cast<float>(i) * 1.3f);
            DrawVfxSprite(VfxSprite::WaterWave, On(c, a, d), 24.0f + 10.0f * Hash(seed + 9, i), (a + kPi * 0.5f) * kRadToDeg,
                          gfx::WithAlpha(WHITE, (0.45f + 0.35f * pulse) * fade));
        }
        for (int i = 0; i < 7; ++i) {
            const float tw = std::fmod(time * 0.9f + Hash(seed + 11, i), 1.0f);
            const Vector2 p = On(c, kTau * Hash(seed + 13, i), R * 0.75f * std::sqrt(Hash(seed + 17, i)));
            DrawVfxSprite(VfxSprite::Star4, p, 10.0f * std::sin(tw * kPi), 0.0f, gfx::WithAlpha(hi, 0.8f * fade));
        }
    } else if (z.style == 4) {
        // Quake: cracks across the patch and stones that rattle on the shaking ground.
        for (int i = 0; i < 6; ++i) {
            const Vector2 p = On(c, kTau * Hash(seed + 21, i), R * 0.7f * std::sqrt(Hash(seed + 23, i)));
            DrawVfxSprite(VfxSprite::EarthCracks, p, R * (0.45f + 0.2f * Hash(seed + 25, i)), Hash(seed + 27, i) * 360.0f,
                          gfx::WithAlpha(WHITE, 0.7f * fade * Ease(z.age / (0.2f + 0.15f * static_cast<float>(i)))));
        }
        for (int i = 0; i < 14; ++i) {
            const Vector2 p = On(c, kTau * Hash(seed + 31, i), R * 0.88f * std::sqrt(Hash(seed + 33, i)));
            const float jump = std::fabs(std::sin(time * (11.0f + 4.0f * Hash(seed + 35, i)) + static_cast<float>(i)));
            const Vector2 up{p.x + 1.5f * std::sin(time * 23.0f + static_cast<float>(i)), p.y - 5.0f * jump};
            DrawVfxSprite(VfxSprite::SoftGlow, p, 10.0f, 0.0f, gfx::WithAlpha(deep, 0.5f * fade));
            DrawVfxSprite(VfxSprite::Debris, up, 7.0f + 5.0f * Hash(seed + 37, i), Hash(seed + 39, i) * 360.0f + time * 40.0f,
                          gfx::WithAlpha(WHITE, 0.95f * fade));
        }
    } else if (z.style == 6) {
        // Firestorm: burnt ground, not a molten pool. Charred patches, firelight flickering on the ground,
        // embers glowing and dying in the ash (the flames themselves are particles).
        for (int i = 0; i < 7; ++i) {
            const Vector2 p = On(c, kTau * Hash(seed + 61, i), R * 0.7f * std::sqrt(Hash(seed + 63, i)));
            DrawVfxSprite(VfxSprite::Scorch, p, R * (0.35f + 0.15f * Hash(seed + 65, i)), Hash(seed + 67, i) * 360.0f,
                          gfx::WithAlpha(WHITE, 0.55f * fade));
        }
        const float flicker = 0.75f + 0.25f * std::sin(time * 9.0f) * std::sin(time * 5.3f + 1.0f);
        DrawVfxSprite(VfxSprite::SoftGlow, c, R * 1.6f, 0.0f, gfx::WithAlpha(Color{255, 110, 30, 255}, 0.16f * flicker * fade));
        for (int i = 0; i < 16; ++i) {
            const float tw = std::fmod(time * (0.7f + 0.5f * Hash(seed + 71, i)) + Hash(seed + 73, i), 1.0f);
            const Vector2 p = On(c, kTau * Hash(seed + 75, i), R * 0.9f * std::sqrt(Hash(seed + 77, i)));
            DrawVfxSprite(VfxSprite::SoftGlow, p, 9.0f * std::sin(tw * kPi), 0.0f, gfx::WithAlpha(hi, 0.85f * fade));
        }
    } else {
        // Venom: violet puddles with lime glints breathing on their surface.
        for (int i = 0; i < 6; ++i) {
            const Vector2 p = On(c, kTau * Hash(seed + 41, i), R * 0.68f * std::sqrt(Hash(seed + 43, i)));
            const float breathe = 1.0f + 0.05f * std::sin(time * 2.0f + static_cast<float>(i) * 1.9f);
            const float grow = Ease(z.age / (0.25f + 0.08f * static_cast<float>(i)));
            DrawVfxSprite(VfxSprite::Puddle, p, R * (0.15f + 0.1f * Hash(seed + 45, i)) * breathe * grow, Hash(seed + 47, i) * 360.0f,
                          gfx::WithAlpha(WHITE, 0.6f * fade));
        }
        for (int i = 0; i < 9; ++i) {
            const float tw = std::fmod(time * 0.8f + Hash(seed + 51, i), 1.0f);
            const Vector2 p = On(c, kTau * Hash(seed + 53, i), R * 0.8f * std::sqrt(Hash(seed + 55, i)));
            DrawVfxSprite(VfxSprite::SoftGlow, p, 16.0f * std::sin(tw * kPi), 0.0f, gfx::WithAlpha(hi, 0.45f * fade));
        }
    }
}

}  // namespace elymon
