// Phase 4G Azure Coast effects (presentation only): spray, foam, ripples, bubbles, ink, water spouts, and what
// each Reefbreaker / Abyssal Kraken attack throws when it lands. Water is the liquid group of ART_DIRECTION:
// flat tones and a little soft light, no ink outline; foam stays white so it reads on sand and on water.
#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossSystem.h"
#include "systems/BossArt.h"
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

void WaterRing(EffectsSystem& fx, Vector2 at, float from, float to, float life) {  // the swell of something big moving: torn, with foam on it
    using namespace art;
    Front(fx, at, to, R::BossReef, {life, 0.12f, 0.8f, 0.2f, 0.7f, 1}, 0.0f, 0.0f, 0.35f);
    for (int i = 0; i < 10; ++i) {
        const float a = kTau * (static_cast<float>(i) + Rnd(fx, -0.3f, 0.3f)) / 10.0f, len = (to - from) * Rnd(fx, 0.35f, 0.6f);
        Beat beat(fx, Rnd(fx, 0.0f, 0.1f));
        Jet(fx, At(at, a, from), a, len, len * 0.32f, i % 3 == 1 ? R::Foam : R::BossReef, {life * Rnd(fx, 0.6f, 0.9f), 0.12f, 0.9f, 0.2f, 0.65f, 1}, 0.35f);
    }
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
    using namespace art;
    for (int i = 0; i < std::max(1, count / 3); ++i) Cloud(fx, Around(fx, at, radius * 0.8f), radius * Rnd(fx, 0.4f, 0.65f), R::OctoInk, {Rnd(fx, 0.8f, 1.3f), 0.0f, 0.65f, 0.0f, 0.7f, 1}, {Rnd(fx, -20.0f, 20.0f), -20.0f});
    Throw(fx, at, count, Matter::Slime, R::OctoInk, {4.6f, radius * 2.2f, 200.0f, 0.0f, kTau, radius * 0.3f, 0.8f});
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

// The sound and the shake of each blow (the pictures: systems/bosses/CoastArt.cpp).
void CoastImpact(EffectsSystem& fx, const BossStrike& s) {
    if (s.damage <= 0.0f) return;  // a pull zone or a safe-lane marker: nothing lands
    const char* sound = "boss/wave_crash";
    float shake = 0.2f;
    switch (s.look) {
        case StrikeLook::TideWing: sound = "boss/wing_slap", shake = 0.22f; break;
        case StrikeLook::TideWave:
            if (s.part > 0) return;  // one crash sound for the whole wave
            shake = 0.16f;
            break;
        case StrikeLook::Undertow: sound = "boss/splash_land", shake = 0.32f; break;
        case StrikeLook::Whirlpool: sound = "boss/whirlpool", shake = 0.4f; break;
        case StrikeLook::Breach: sound = "boss/splash_land", shake = 0.45f; break;
        case StrikeLook::Ripple: shake = 0.18f; break;
        case StrikeLook::TentacleSlam:
        case StrikeLook::TentacleSweep: sound = "boss/tentacle_slam", shake = 0.3f; break;
        case StrikeLook::InkSplash: sound = "boss/ink_splat", shake = 0.12f; break;
        case StrikeLook::Geyser: sound = "boss/geyser", shake = s.part >= 100 ? 0.2f : 0.16f; break;
        case StrikeLook::Tsunami:
            if (s.part != 0) return;
            sound = "boss/tsunami", shake = 0.4f;
            break;
        default: return;
    }
    const Vector2 at = s.shape == StrikeShape::Lane ? Add(s.position, Scale(FromAngle(s.angle), s.length * 0.5f)) : s.position;
    fx.Sound(sound, at, 4, 0.92f, 0.15f);
    fx.Shake(shake);
}

}  // namespace elymon::bossvfx
