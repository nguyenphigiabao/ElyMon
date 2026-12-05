// Phase 4G Azure Coast effects (presentation only): spray, foam, ripples, bubbles, ink, water spouts, and what
// each Reefbreaker / Abyssal Kraken attack throws when it lands. Water is the liquid group of ART_DIRECTION:
// flat tones and a little soft light, no ink outline; foam stays white so it reads on sand and on water.
#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossSystem.h"
#include "systems/BossVfx.h"
#include "systems/EffectsSystem.h"

namespace elymon::bossvfx {

using namespace elymon::math;

namespace {
constexpr Color kFoamWhite{244, 253, 255, 255};
constexpr Color kSprayLight{176, 242, 252, 255};
constexpr Color kSprayMid{88, 200, 228, 255};
constexpr Color kSprayDeep{36, 128, 176, 255};
constexpr Color kInkDark{20, 26, 56, 255};
constexpr Color kInkMid{40, 50, 96, 255};
constexpr Color kTideGlow{125, 240, 255, 255};

void Main(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float life, float angle, VfxLayer layer, float alpha = 1.0f) {
    VfxSpec s;
    s.sprite = sprite;
    s.layer = layer;
    s.randomAngle = false;
    s.direction = angle;
    s.spread = 0.0f;
    s.speedMin = s.speedMax = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.lifeMin = s.lifeMax = life;
    s.popIn = 0.12f;
    s.sizeEnd = 1.2f;
    s.alpha0 = s.alpha1 = alpha;
    s.essential = true;
    fx.Emit(s, at, 1);
}
}  // namespace

void Splash(EffectsSystem& fx, Vector2 at, float radius, int count, float direction, float spread) {
    VfxSpec d;  // drops flung up and falling back
    d.sprite = VfxSprite::Droplet;
    d.color0 = kFoamWhite;
    d.color1 = kSprayLight;
    d.color2 = kSprayMid;
    d.alpha1 = 0.9f;
    d.sizeMin = 5.0f;
    d.sizeMax = 10.0f;
    d.sizeEnd = 0.6f;
    d.speedMin = 160.0f + radius * 0.8f;
    d.speedMax = 300.0f + radius * 2.2f;
    d.direction = direction;
    d.spread = spread;
    d.lifeMin = 0.35f;
    d.lifeMax = 0.7f;
    d.drag = 1.6f;
    d.gravity = 520.0f;
    d.alignToVelocity = true;
    d.stretch = 0.004f;
    d.spawnRadius = radius * 0.4f;
    d.essential = true;
    fx.Emit(d, at, count);
    VfxSpec m;  // the spray that hangs a moment
    m.sprite = VfxSprite::Smoke;
    m.color0 = kFoamWhite;
    m.color1 = kSprayLight;
    m.color2 = Color{190, 232, 244, 255};
    m.alpha0 = 0.7f;
    m.alpha1 = 0.4f;
    m.sizeMin = 12.0f;
    m.sizeMax = 22.0f;
    m.sizeEnd = 2.0f;
    m.popIn = 0.1f;
    m.speedMin = 30.0f;
    m.speedMax = 110.0f;
    m.direction = direction;
    m.spread = spread;
    m.lifeMin = 0.4f;
    m.lifeMax = 0.75f;
    m.drag = 2.6f;
    m.gravity = -20.0f;
    m.spawnRadius = radius * 0.5f;
    fx.Emit(m, at, std::max(1, count / 4));
}

void Foam(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::Dust;
    s.layer = VfxLayer::Under;
    s.color0 = s.color1 = kFoamWhite;
    s.color2 = Color{210, 240, 248, 255};
    s.alpha0 = 0.0f;
    s.alpha1 = 0.75f;
    s.alpha2 = 0.0f;
    s.sizeMin = 8.0f;
    s.sizeMax = 16.0f;
    s.sizeEnd = 1.5f;
    s.speedMin = 10.0f;
    s.speedMax = 50.0f;
    s.lifeMin = 0.9f;
    s.lifeMax = 1.6f;
    s.drag = 2.0f;
    s.spawnRadius = radius;
    fx.Emit(s, at, count);
}

void WaterRing(EffectsSystem& fx, Vector2 at, float from, float to, float life) {
    VfxShockwave w;
    w.position = at;
    w.radiusStart = from;
    w.radiusEnd = to;
    w.thickness = 16.0f;
    w.color = kFoamWhite;
    w.alpha = 0.6f;
    w.life = w.maxLife = life;
    fx.Shockwave(w);
    VfxShockwave g = w;  // a cool glow just inside the foam line
    g.thickness = 10.0f;
    g.color = kTideGlow;
    g.alpha = 0.3f;
    g.blend = VfxBlend::Additive;
    g.radiusStart = from * 0.9f;
    g.radiusEnd = to * 0.94f;
    fx.Shockwave(g);
}

void Bubbles(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::Droplet;
    s.color0 = kFoamWhite;
    s.color1 = kSprayLight;
    s.color2 = kSprayLight;
    s.alpha1 = 0.8f;
    s.sizeMin = 3.0f;
    s.sizeMax = 7.0f;
    s.sizeEnd = 1.3f;
    s.speedMin = 10.0f;
    s.speedMax = 40.0f;
    s.direction = -kPi * 0.5f;
    s.spread = 0.8f;
    s.gravity = -90.0f;
    s.lifeMin = 0.4f;
    s.lifeMax = 0.9f;
    s.drag = 1.0f;
    s.spawnRadius = radius;
    fx.Emit(s, at, count);
}

void InkCloud(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::Smoke;
    s.color0 = kInkMid;
    s.color1 = kInkDark;
    s.color2 = Color{30, 36, 70, 255};
    s.alpha0 = 0.85f;
    s.alpha1 = 0.6f;
    s.sizeMin = 14.0f;
    s.sizeMax = 28.0f;
    s.sizeEnd = 2.2f;
    s.popIn = 0.1f;
    s.speedMin = radius * 0.6f;
    s.speedMax = radius * 1.8f;
    s.lifeMin = 0.6f;
    s.lifeMax = 1.1f;
    s.drag = 3.0f;
    s.spawnRadius = radius * 0.4f;
    s.essential = true;
    fx.Emit(s, at, count);
}

void Spout(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec c;  // a column: drops thrown almost straight up, stretched, falling back around the base
    c.sprite = VfxSprite::Droplet;
    c.color0 = kFoamWhite;
    c.color1 = kSprayLight;
    c.color2 = kSprayMid;
    c.sizeMin = 6.0f;
    c.sizeMax = 12.0f;
    c.sizeEnd = 0.7f;
    c.speedMin = 420.0f;
    c.speedMax = 720.0f;
    c.direction = -kPi * 0.5f;
    c.spread = 0.45f;
    c.lifeMin = 0.45f;
    c.lifeMax = 0.85f;
    c.drag = 1.2f;
    c.gravity = 980.0f;
    c.alignToVelocity = true;
    c.stretch = 0.006f;
    c.spawnRadius = radius * 0.35f;
    c.essential = true;
    fx.Emit(c, at, count);
    Main(fx, VfxSprite::WaterSplash, {at.x, at.y - radius * 0.3f}, radius * 1.1f, 0.4f, 0.0f, VfxLayer::Over);
    Main(fx, VfxSprite::WaterRipple, at, radius * 1.4f, 0.6f, 0.0f, VfxLayer::Ground);
}

void CoastImpact(EffectsSystem& fx, const BossStrike& s) {
    if (s.damage <= 0.0f) return;  // a pull zone or a safe-lane marker: nothing lands
    const Vector2 f = FromAngle(s.angle);
    const Vector2 n{-f.y, f.x};
    const char* sound = "boss/wave_crash";
    float shake = 0.2f;
    switch (s.look) {
        case StrikeLook::TideWing: {  // the wings come down: a fan of spray thrown forward
            const Vector2 tip = Add(s.position, Scale(f, s.radius * 0.6f));
            for (float side : {-1.0f, 0.0f, 1.0f}) {
                const float a = s.angle + side * s.spread * 0.32f;
                Splash(fx, Add(s.position, Scale(FromAngle(a), s.radius * 0.55f)), 26.0f, 9, a, 0.7f);
            }
            Main(fx, VfxSprite::WaterSplash, tip, 46.0f, 0.35f, 0.0f, VfxLayer::Over);
            Foam(fx, tip, s.radius * 0.35f, 12);
            Bubbles(fx, tip, s.radius * 0.3f, 8);
            WaterRing(fx, tip, 20.0f, s.radius * 0.5f, 0.35f);
            sound = "boss/wing_slap";
            shake = 0.22f;
            break;
        }
        case StrikeLook::TideWave: {  // one band of the travelling wave breaks: foam all along its crest
            const float mid = (s.radius + s.inner) * 0.5f;
            const int n2 = std::max(4, static_cast<int>(mid * s.spread / 80.0f));
            for (int i = 0; i < n2; ++i) {
                const float a = s.angle + (static_cast<float>(i) / static_cast<float>(n2 - 1) - 0.5f) * s.spread * 0.92f;
                const Vector2 at = Add(s.position, Scale(FromAngle(a), mid));
                Splash(fx, at, 16.0f, 5, a, 0.8f);
                Foam(fx, at, 20.0f, i % 2 == 0 ? 3 : 1);
            }
            if (s.part > 0) return;  // one crash sound for the whole wave
            shake = 0.16f;
            break;
        }
        case StrikeLook::Undertow:
        case StrikeLook::Whirlpool: {  // the pull ends in a crash at the centre: a ring of water and a spout
            const bool big = s.look == StrikeLook::Whirlpool;
            Spout(fx, s.position, s.radius * 0.5f, big ? 34 : 24);
            Splash(fx, s.position, s.radius * 0.7f, big ? 30 : 22);
            WaterRing(fx, s.position, s.radius * 0.3f, s.radius * 1.25f, 0.5f);
            Foam(fx, s.position, s.radius * 0.8f, 14);
            sound = big ? "boss/whirlpool" : "boss/splash_land";
            shake = big ? 0.4f : 0.32f;
            break;
        }
        case StrikeLook::Breach:  // Reefbreaker crashes back into the sea: a heavy belly-flop
            Splash(fx, s.position, s.radius * 0.8f, 56);
            Spout(fx, s.position, s.radius * 0.6f, 20);
            Bubbles(fx, s.position, s.radius * 0.7f, 14);
            WaterRing(fx, s.position, s.radius * 0.8f, s.radius * 2.0f, 0.7f);
            WaterRing(fx, s.position, s.radius * 0.4f, s.radius * 1.3f, 0.5f);
            Foam(fx, s.position, s.radius * 0.9f, 16);
            Dust(fx, s.position, s.radius * 0.5f, 6);
            sound = "boss/splash_land";
            shake = 0.45f;
            break;
        case StrikeLook::Ripple: {  // the shock rolls out across the wet sand
            const float mid = (s.radius + s.inner) * 0.5f;
            WaterRing(fx, s.position, s.inner, s.radius, 0.4f);
            for (int i = 0; i < 12; ++i) {
                const float a = s.seed + kTau * static_cast<float>(i) / 12.0f;
                Splash(fx, Add(s.position, Scale(FromAngle(a), mid)), 14.0f, 2, a, 0.6f);
            }
            sound = "boss/wave_crash";
            shake = 0.18f;
            break;
        }
        case StrikeLook::TentacleSlam: {  // a tentacle smacks down along its lane
            for (int i = 0; i < 6; ++i) {
                const float t = (static_cast<float>(i) + 0.5f) / 6.0f;
                const Vector2 at = Add(s.position, Scale(f, s.length * t));
                Splash(fx, Add(at, Scale(n, s.half * 0.9f)), 12.0f, 3, s.angle + kPi * 0.5f, 0.7f);
                Splash(fx, Sub(at, Scale(n, s.half * 0.9f)), 12.0f, 3, s.angle - kPi * 0.5f, 0.7f);
            }
            const Vector2 tip = Add(s.position, Scale(f, s.length * 0.85f));
            Main(fx, VfxSprite::WaterSplash, tip, 54.0f, 0.35f, 0.0f, VfxLayer::Over);
            Foam(fx, Add(s.position, Scale(f, s.length * 0.5f)), s.half * 1.2f, 10);
            sound = "boss/tentacle_slam";
            shake = 0.3f;
            break;
        }
        case StrikeLook::TentacleSweep: {  // a huge tentacle scythes round the pool, a curtain of spray behind it
            const int n2 = 9;
            for (int i = 0; i < n2; ++i) {
                const float a = s.angle + (static_cast<float>(i) / static_cast<float>(n2 - 1) - 0.5f) * s.spread;
                const Vector2 at = Add(s.position, Scale(FromAngle(a), s.radius * 0.72f));
                Splash(fx, at, 18.0f, 4, a + kPi * 0.5f, 0.9f);
            }
            sound = "boss/tentacle_slam";
            shake = 0.3f;
            break;
        }
        case StrikeLook::InkSplash:
            InkCloud(fx, s.position, s.radius * 0.6f, 12);
            Splash(fx, s.position, s.radius * 0.4f, 8);
            sound = "boss/ink_splat";
            shake = 0.12f;
            break;
        case StrikeLook::Geyser:
            if (s.part >= 100) {  // Reefbreaker's spouts: taller, with a ring of foam and bubbles
                Geyser(fx, s.position, s.radius);
                sound = "boss/geyser";
                shake = 0.2f;
                break;
            }
            Spout(fx, s.position, s.radius, 22);
            Foam(fx, s.position, s.radius * 0.7f, 6);
            sound = "boss/geyser";
            shake = 0.16f;
            break;
        case StrikeLook::Tsunami: {  // each slice of the wall breaks as the wave front reaches it
            for (int i = 0; i < 5; ++i) {
                const float t = (static_cast<float>(i) + 0.5f) / 5.0f;
                const Vector2 at = Add(Add(s.position, Scale(f, s.length * 0.9f)), Scale(n, (t - 0.5f) * 2.0f * s.half));
                Splash(fx, at, 22.0f, 5, s.angle, 0.9f);
                Foam(fx, at, 30.0f, 2);
            }
            Main(fx, VfxSprite::WaterWave, Add(s.position, Scale(f, s.length)), std::min(s.half, 160.0f), 0.4f, s.angle, VfxLayer::Over);
            if (s.part != 0) return;
            sound = "boss/tsunami";
            shake = 0.4f;
            break;
        }
        default: return;
    }
    const Vector2 at = s.shape == StrikeShape::Lane ? Add(s.position, Scale(f, s.length * 0.5f)) : s.position;
    fx.Sound(sound, at, 4, 0.92f, 0.15f);
    fx.Shake(shake);
}

}  // namespace elymon::bossvfx
