#include "systems/BossVfx.h"

#include <algorithm>

#include "core/MathUtils.h"
#include "systems/EffectsSystem.h"

namespace elymon::bossvfx {

using namespace elymon::math;

void Dust(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::Dust;
    s.layer = VfxLayer::Under;
    s.color0 = Color{206, 190, 150, 255};
    s.color1 = Color{186, 168, 128, 255};
    s.color2 = Color{150, 134, 104, 255};
    s.alpha0 = 0.75f;
    s.alpha1 = 0.5f;
    s.sizeMin = 16.0f;
    s.sizeMax = 30.0f;
    s.sizeEnd = 1.7f;
    s.popIn = 0.12f;
    s.speedMin = radius * 0.9f;
    s.speedMax = radius * 2.0f;
    s.lifeMin = 0.5f;
    s.lifeMax = 0.95f;
    s.drag = 3.4f;
    s.spawnRadius = radius * 0.35f;
    s.essential = true;
    fx.Emit(s, at, count);
}

void Leaves(EffectsSystem& fx, Vector2 at, float radius, int count, float direction, float spread) {
    VfxSpec s;
    s.sprite = VfxSprite::Leaf;
    s.color0 = Color{170, 232, 96, 255};
    s.color1 = Color{112, 184, 62, 255};
    s.color2 = Color{70, 128, 48, 255};
    s.sizeMin = 8.0f;
    s.sizeMax = 15.0f;
    s.sizeEnd = 0.8f;
    s.speedMin = 120.0f;
    s.speedMax = 360.0f;
    s.direction = direction;
    s.spread = spread;
    s.lifeMin = 0.7f;
    s.lifeMax = 1.4f;
    s.drag = 2.4f;
    s.gravity = 40.0f;
    s.spinMin = -6.0f;
    s.spinMax = 6.0f;
    s.spawnRadius = radius;
    fx.Emit(s, at, count);
}

void Splinters(EffectsSystem& fx, Vector2 at, int count, float speed) {
    VfxSpec s;
    s.sprite = VfxSprite::WoodChip;
    s.sizeMin = 8.0f;
    s.sizeMax = 15.0f;
    s.speedMin = speed * 0.4f;
    s.speedMax = speed;
    s.lifeMin = 0.5f;
    s.lifeMax = 0.9f;
    s.drag = 2.8f;
    s.gravity = 120.0f;
    s.spinMin = -12.0f;
    s.spinMax = 12.0f;
    s.essential = true;
    fx.Emit(s, at, count);
}

void Soil(EffectsSystem& fx, Vector2 at, int count, float speed) {
    VfxSpec s;
    s.sprite = VfxSprite::Debris;
    s.color0 = s.color1 = s.color2 = Color{150, 112, 76, 255};
    s.sizeMin = 7.0f;
    s.sizeMax = 14.0f;
    s.speedMin = speed * 0.4f;
    s.speedMax = speed;
    s.lifeMin = 0.45f;
    s.lifeMax = 0.85f;
    s.drag = 2.6f;
    s.gravity = 160.0f;
    s.spinMin = -10.0f;
    s.spinMax = 10.0f;
    s.essential = true;
    fx.Emit(s, at, count);
}

void Motes(EffectsSystem& fx, Vector2 at, float radius, int count, Color color) {
    VfxSpec s;
    s.sprite = VfxSprite::SoftGlow;
    s.blend = VfxBlend::Additive;
    s.color0 = s.color1 = s.color2 = color;
    s.alpha0 = 0.0f;
    s.alpha1 = 0.8f;
    s.sizeMin = 4.0f;
    s.sizeMax = 9.0f;
    s.sizeEnd = 0.4f;
    s.speedMin = 10.0f;
    s.speedMax = 60.0f;
    s.gravity = -60.0f;
    s.lifeMin = 0.7f;
    s.lifeMax = 1.4f;
    s.spawnRadius = radius;
    fx.Emit(s, at, count);
}

void Slam(EffectsSystem& fx, Vector2 at, float radius) {
    VfxShockwave w;
    w.position = at;
    w.radiusStart = radius * 0.25f;
    w.radiusEnd = radius * 1.15f;
    w.thickness = 26.0f;
    w.color = Color{232, 214, 170, 255};
    w.alpha = 0.85f;
    w.life = w.maxLife = 0.42f;
    fx.Shockwave(w);
    VfxDecal crack;
    crack.sprite = VfxSprite::EarthCracks;
    crack.position = at;
    crack.size = radius * 0.95f;
    crack.rotation = fx.RandomUnit() * kTau;
    crack.color = Color{74, 54, 38, 255};
    crack.alpha = 0.8f;
    crack.life = crack.maxLife = 2.6f;
    fx.Decal(crack);
    Dust(fx, at, radius, 22);
    Soil(fx, at, 16, radius * 3.0f);
    fx.Shake(0.4f);
}

void SpikesRise(EffectsSystem& fx, Vector2 at, float radius, bool sound) {
    Soil(fx, at, 6, radius * 4.0f);
    Dust(fx, at, radius, 6);
    if (sound) fx.Sound("boss/roots", at, 4, 0.9f, 0.06f);
}

void Roar(EffectsSystem& fx, Vector2 at, float radius, Color color) {
    for (int i = 0; i < 3; ++i) {
        VfxShockwave w;
        w.position = at;
        w.radiusStart = radius * (0.5f + 0.25f * static_cast<float>(i));
        w.radiusEnd = radius * (2.6f + 0.7f * static_cast<float>(i));
        w.thickness = 18.0f;
        w.color = color;
        w.alpha = 0.55f - 0.12f * static_cast<float>(i);
        w.blend = VfxBlend::Additive;
        w.layer = VfxLayer::Over;
        w.life = w.maxLife = 0.7f + 0.15f * static_cast<float>(i);
        fx.Shockwave(w);
    }
    fx.Shake(0.55f);
}

void Amber(EffectsSystem& fx, Vector2 at, bool broken) {
    VfxSpec s;
    s.sprite = VfxSprite::Droplet;
    s.color0 = Color{255, 214, 110, 255};
    s.color1 = Color{240, 160, 44, 255};
    s.color2 = Color{170, 96, 24, 255};
    s.sizeMin = 5.0f;
    s.sizeMax = broken ? 12.0f : 8.0f;
    s.speedMin = 60.0f;
    s.speedMax = broken ? 380.0f : 170.0f;
    s.lifeMin = 0.4f;
    s.lifeMax = broken ? 0.95f : 0.6f;
    s.drag = 2.4f;
    s.gravity = 180.0f;
    s.essential = true;
    fx.Emit(s, at, broken ? 26 : 6);
    if (!broken) return;
    Splinters(fx, at, 14, 360.0f);
    VfxShockwave w;
    w.position = at;
    w.radiusStart = 20.0f;
    w.radiusEnd = 150.0f;
    w.color = Color{255, 196, 84, 255};
    w.alpha = 0.9f;
    w.blend = VfxBlend::Additive;
    w.layer = VfxLayer::Over;
    fx.Shockwave(w);
    fx.Shake(0.35f);
}


// ---------------------------------------------------------------------------------------------
// Frozen Tundra
// ---------------------------------------------------------------------------------------------
void Snow(EffectsSystem& fx, Vector2 at, float radius, int count, float direction, float spread) {
    VfxSpec s;
    s.sprite = VfxSprite::IceMist;
    s.layer = VfxLayer::Over;
    s.color0 = Color{250, 252, 255, 255};
    s.color1 = Color{222, 236, 250, 255};
    s.color2 = Color{190, 214, 238, 255};
    s.alpha0 = 0.85f;
    s.alpha1 = 0.6f;
    s.sizeMin = 12.0f;
    s.sizeMax = 26.0f;
    s.sizeEnd = 1.8f;
    s.popIn = 0.1f;
    s.speedMin = radius * 0.8f;
    s.speedMax = radius * 2.2f;
    s.direction = direction;
    s.spread = spread;
    s.lifeMin = 0.5f;
    s.lifeMax = 1.0f;
    s.drag = 3.2f;
    s.spawnRadius = radius * 0.3f;
    s.essential = true;
    fx.Emit(s, at, count);
    VfxSpec f;
    f.sprite = VfxSprite::IceSnow;
    f.color0 = f.color1 = Color{255, 255, 255, 255};
    f.color2 = Color{200, 228, 255, 255};
    f.sizeMin = 3.0f;
    f.sizeMax = 6.0f;
    f.speedMin = radius * 1.0f;
    f.speedMax = radius * 3.0f;
    f.direction = direction;
    f.spread = spread;
    f.lifeMin = 0.6f;
    f.lifeMax = 1.2f;
    f.drag = 2.6f;
    f.gravity = 30.0f;
    f.spinMin = -3.0f;
    f.spinMax = 3.0f;
    f.spawnRadius = radius * 0.4f;
    fx.Emit(f, at, count / 2 + 1);
}

void IceBurst(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::IceShard;
    s.color0 = Color{236, 250, 255, 255};
    s.color1 = Color{150, 214, 250, 255};
    s.color2 = Color{90, 150, 220, 255};
    s.sizeMin = 7.0f;
    s.sizeMax = 15.0f;
    s.sizeEnd = 0.7f;
    s.speedMin = radius * 1.2f;
    s.speedMax = radius * 3.4f + 120.0f;
    s.lifeMin = 0.4f;
    s.lifeMax = 0.85f;
    s.drag = 2.8f;
    s.gravity = 140.0f;
    s.spinMin = -10.0f;
    s.spinMax = 10.0f;
    s.spawnRadius = radius * 0.4f;
    s.essential = true;
    fx.Emit(s, at, count);
    VfxSpec g;
    g.sprite = VfxSprite::SoftGlow;
    g.blend = VfxBlend::Additive;
    g.color0 = g.color1 = g.color2 = Color{170, 230, 255, 255};
    g.alpha0 = 0.7f;
    g.alpha1 = 0.3f;
    g.sizeMin = radius * 0.5f;
    g.sizeMax = radius * 0.7f;
    g.sizeEnd = 1.4f;
    g.speedMin = g.speedMax = 0.0f;
    g.lifeMin = 0.2f;
    g.lifeMax = 0.3f;
    fx.Emit(g, at, 1);
}

void Frost(EffectsSystem& fx, Vector2 at, float radius) {
    VfxDecal d;
    d.sprite = VfxSprite::IceFrost;
    d.position = at;
    d.size = radius;
    d.rotation = fx.RandomUnit() * kTau;
    d.color = Color{214, 240, 255, 255};
    d.alpha = 0.75f;
    d.life = d.maxLife = 3.0f;
    fx.Decal(d);
}

void Furrow(EffectsSystem& fx, Vector2 at, float angle) {
    // A soft blue-grey groove of broken snow, with a lighter crust thrown up beside it.
    VfxDecal d;
    d.sprite = VfxSprite::SoftGlow;
    d.position = at;
    d.size = 50.0f;
    d.rotation = angle;
    d.color = Color{112, 140, 184, 255};
    d.alpha = 0.34f;
    d.life = d.maxLife = 2.8f;
    fx.Decal(d);
    VfxDecal crust = d;
    crust.size = 30.0f;
    crust.color = Color{255, 255, 255, 255};
    crust.alpha = 0.5f;
    const Vector2 side{-std::sin(angle), std::cos(angle)};
    for (float s : {-1.0f, 1.0f}) {
        crust.position = Add(at, Scale(side, 38.0f * s));
        fx.Decal(crust);
    }
}

void IceSlam(EffectsSystem& fx, Vector2 at, float radius) {
    VfxShockwave w;
    w.position = at;
    w.radiusStart = radius * 0.25f;
    w.radiusEnd = radius * 1.2f;
    w.thickness = 28.0f;
    w.color = Color{200, 236, 255, 255};
    w.alpha = 0.9f;
    w.life = w.maxLife = 0.45f;
    fx.Shockwave(w);
    VfxShockwave g = w;
    g.color = Color{120, 210, 255, 255};
    g.blend = VfxBlend::Additive;
    g.layer = VfxLayer::Over;
    g.thickness = 16.0f;
    g.alpha = 0.6f;
    fx.Shockwave(g);
    Frost(fx, at, radius * 1.05f);
    VfxDecal crack;
    crack.sprite = VfxSprite::EarthCracks;
    crack.position = at;
    crack.size = radius * 0.8f;
    crack.rotation = fx.RandomUnit() * kTau;
    crack.color = Color{70, 110, 160, 255};
    crack.alpha = 0.6f;
    crack.life = crack.maxLife = 2.4f;
    fx.Decal(crack);
    Snow(fx, at, radius, 26);
    IceBurst(fx, at, radius * 0.6f, 18);
    fx.Shake(0.45f);
}

void Breath(EffectsSystem& fx, Vector2 from, float angle, float range, float spread, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::IceMist;
    s.layer = VfxLayer::Over;
    s.color0 = Color{236, 250, 255, 255};
    s.color1 = Color{170, 224, 252, 255};
    s.color2 = Color{120, 180, 236, 255};
    s.alpha0 = 0.85f;
    s.alpha1 = 0.6f;
    s.sizeMin = 18.0f;
    s.sizeMax = 30.0f;
    s.sizeEnd = 3.2f;
    s.popIn = 0.08f;
    s.speedMin = range * 1.3f;
    s.speedMax = range * 1.9f;
    s.direction = angle;
    s.spread = spread * 0.8f;
    s.lifeMin = 0.45f;
    s.lifeMax = 0.6f;
    s.drag = 1.6f;
    s.spinMin = -2.0f;
    s.spinMax = 2.0f;
    s.essential = true;
    fx.Emit(s, from, count);
    VfxSpec g;
    g.sprite = VfxSprite::IceShard;
    g.color0 = Color{255, 255, 255, 255};
    g.color1 = Color{180, 230, 255, 255};
    g.color2 = Color{120, 190, 245, 255};
    g.sizeMin = 4.0f;
    g.sizeMax = 8.0f;
    g.speedMin = range * 1.4f;
    g.speedMax = range * 2.0f;
    g.direction = angle;
    g.spread = spread * 0.9f;
    g.lifeMin = 0.4f;
    g.lifeMax = 0.55f;
    g.drag = 1.2f;
    g.alignToVelocity = true;
    g.stretch = 0.02f;
    fx.Emit(g, from, count / 2 + 1);
}

// ---------------------------------------------------------------------------------------------
// Shadow Woods
// ---------------------------------------------------------------------------------------------
void Shadow(EffectsSystem& fx, Vector2 at, float radius, int count, float direction, float spread) {
    VfxSpec s;
    s.sprite = VfxSprite::Smoke;
    s.layer = VfxLayer::Over;
    s.color0 = Color{92, 58, 138, 255};
    s.color1 = Color{56, 34, 92, 255};
    s.color2 = Color{30, 20, 52, 255};
    s.alpha0 = 0.0f;
    s.alpha1 = 0.78f;
    s.alpha2 = 0.0f;
    s.sizeMin = 14.0f;
    s.sizeMax = 28.0f;
    s.sizeEnd = 1.9f;
    s.popIn = 0.08f;
    s.speedMin = radius * 0.6f;
    s.speedMax = radius * 1.8f;
    s.direction = direction;
    s.spread = spread;
    s.lifeMin = 0.5f;
    s.lifeMax = 1.0f;
    s.drag = 3.0f;
    s.gravity = -20.0f;
    s.spinMin = -1.0f;
    s.spinMax = 1.0f;
    s.spawnRadius = radius * 0.3f;
    s.essential = true;
    fx.Emit(s, at, count);
    VfxSpec g;  // violet sparks in the smoke
    g.sprite = VfxSprite::SoftGlow;
    g.blend = VfxBlend::Additive;
    g.color0 = g.color1 = Color{200, 130, 255, 255};
    g.color2 = Color{120, 70, 220, 255};
    g.alpha0 = 0.9f;
    g.alpha1 = 0.5f;
    g.sizeMin = 3.0f;
    g.sizeMax = 7.0f;
    g.sizeEnd = 0.3f;
    g.speedMin = radius * 0.8f;
    g.speedMax = radius * 2.4f;
    g.direction = direction;
    g.spread = spread;
    g.lifeMin = 0.4f;
    g.lifeMax = 0.8f;
    g.drag = 2.6f;
    g.spawnRadius = radius * 0.3f;
    fx.Emit(g, at, count / 2 + 1);
}

void Spores(EffectsSystem& fx, Vector2 at, float radius, int count, Color glow) {
    VfxSpec s;
    s.sprite = VfxSprite::Mist;
    s.layer = VfxLayer::Over;
    s.color0 = Color{170, 120, 220, 255};
    s.color1 = Color{128, 168, 92, 255};
    s.color2 = Color{90, 70, 120, 255};
    s.alpha0 = 0.0f;
    s.alpha1 = 0.6f;
    s.alpha2 = 0.0f;
    s.sizeMin = 16.0f;
    s.sizeMax = 30.0f;
    s.sizeEnd = 1.8f;
    s.speedMin = radius * 0.5f;
    s.speedMax = radius * 1.5f;
    s.lifeMin = 0.7f;
    s.lifeMax = 1.3f;
    s.drag = 2.4f;
    s.gravity = -12.0f;
    s.spinMin = 0.1f;
    s.spinMax = 0.4f;
    s.spawnRadius = radius * 0.35f;
    s.essential = true;
    fx.Emit(s, at, count / 2 + 1);
    VfxSpec m;  // glowing spore specks drifting up
    m.sprite = VfxSprite::SoftGlow;
    m.blend = VfxBlend::Additive;
    m.color0 = m.color1 = glow;
    m.color2 = Color{170, 255, 140, 255};
    m.alpha0 = 0.0f;
    m.alpha1 = 0.9f;
    m.sizeMin = 3.0f;
    m.sizeMax = 7.0f;
    m.sizeEnd = 0.5f;
    m.speedMin = radius * 0.6f;
    m.speedMax = radius * 2.0f;
    m.lifeMin = 0.8f;
    m.lifeMax = 1.6f;
    m.drag = 2.2f;
    m.gravity = -40.0f;
    m.spawnRadius = radius * 0.4f;
    fx.Emit(m, at, count);
}

void Gloomwave(EffectsSystem& fx, Vector2 at, float radius) {
    VfxShockwave w;
    w.position = at;
    w.radiusStart = radius * 0.3f;
    w.radiusEnd = radius * 1.2f;
    w.thickness = 24.0f;
    w.color = Color{70, 40, 110, 255};
    w.alpha = 0.7f;
    w.life = w.maxLife = 0.45f;
    fx.Shockwave(w);
    VfxShockwave g = w;
    g.color = Color{190, 120, 255, 255};
    g.blend = VfxBlend::Additive;
    g.thickness = 10.0f;
    g.alpha = 0.55f;
    fx.Shockwave(g);
}

void WebSnare(EffectsSystem& fx, Vector2 at) {
    VfxSpec s;
    s.sprite = VfxSprite::Spark;
    s.color0 = s.color1 = Color{240, 236, 255, 255};
    s.color2 = Color{190, 170, 230, 255};
    s.alpha0 = 0.9f;
    s.alpha1 = 0.7f;
    s.sizeMin = 3.0f;
    s.sizeMax = 5.0f;
    s.speedMin = 120.0f;
    s.speedMax = 260.0f;
    s.lifeMin = 0.25f;
    s.lifeMax = 0.45f;
    s.drag = 5.0f;
    s.alignToVelocity = true;
    s.stretch = 0.12f;
    s.spawnRadius = 10.0f;
    s.essential = true;
    fx.Emit(s, at, 12);
}

// ---------------------------------------------------------------------------------------------
// Golden Dunes: thrown sand, sandstone chips, amber light, thorns, dust that settles.
// ---------------------------------------------------------------------------------------------
namespace {
constexpr Color kSandLight{255, 228, 166, 255};
constexpr Color kSand{232, 190, 120, 255};
constexpr Color kSandDark{176, 126, 78, 255};
constexpr Color kAmberHot{255, 196, 84, 255};
}  // namespace

void SandSpray(EffectsSystem& fx, Vector2 at, float direction, float spread, int count, float speed) {
    VfxSpec g;  // grains: short streaks that arc and fall (under the units: never hide a body)
    g.sprite = VfxSprite::Spark;
    g.layer = VfxLayer::Under;
    g.color0 = kSandLight;
    g.color1 = kSand;
    g.color2 = kSandDark;
    g.alpha1 = 0.85f;
    g.sizeMin = 4.0f;
    g.sizeMax = 8.0f;
    g.speedMin = speed * 0.45f;
    g.speedMax = speed;
    g.direction = direction;
    g.spread = spread;
    g.lifeMin = 0.3f;
    g.lifeMax = 0.62f;
    g.drag = 1.8f;
    g.gravity = 260.0f;
    g.alignToVelocity = true;
    g.stretch = 0.006f;
    g.spawnRadius = 10.0f;
    g.essential = true;
    fx.Emit(g, at, count);
    VfxSpec p;  // the cloud the band leaves, low under the units
    p.sprite = VfxSprite::Smoke;
    p.layer = VfxLayer::Under;
    p.color0 = kSandLight;
    p.color1 = kSand;
    p.color2 = Color{196, 160, 112, 255};
    p.alpha0 = 0.7f;
    p.alpha1 = 0.45f;
    p.sizeMin = 14.0f;
    p.sizeMax = 26.0f;
    p.sizeEnd = 1.8f;
    p.popIn = 0.1f;
    p.speedMin = speed * 0.18f;
    p.speedMax = speed * 0.4f;
    p.direction = direction;
    p.spread = spread * 0.8f;
    p.lifeMin = 0.5f;
    p.lifeMax = 0.9f;
    p.drag = 3.0f;
    p.spawnRadius = 14.0f;
    fx.Emit(p, at, std::max(1, count / 4));
}

void SandBurst(EffectsSystem& fx, Vector2 at, float radius, int count, float speed) {
    // Thrown out from the rim of what bursts out, never across its body.
    const int points = 10;
    for (int i = 0; i < points; ++i) {
        const float a = (static_cast<float>(i) + fx.RandomUnit() * 0.6f) * kTau / static_cast<float>(points);
        const Vector2 rim = Add(at, Scale(FromAngle(a), radius));
        SandSpray(fx, rim, a, 0.7f, std::max(1, count / points), speed);
        if (i % 2 == 0) RockChips(fx, rim, 1 + count / 30, speed * 0.85f, a, 0.9f);
    }
}

void RockChips(EffectsSystem& fx, Vector2 at, int count, float speed, float direction, float spread) {
    VfxSpec s;
    s.sprite = VfxSprite::Debris;
    s.color0 = Color{236, 194, 136, 255};
    s.color1 = Color{214, 164, 104, 255};
    s.color2 = Color{170, 118, 72, 255};
    s.sizeMin = 7.0f;
    s.sizeMax = 15.0f;
    s.sizeEnd = 0.8f;
    s.speedMin = speed * 0.4f;
    s.speedMax = speed;
    s.direction = direction;
    s.spread = spread;
    s.lifeMin = 0.5f;
    s.lifeMax = 0.9f;
    s.drag = 2.2f;
    s.gravity = 300.0f;
    s.spinMin = -11.0f;
    s.spinMax = 11.0f;
    s.spawnRadius = 12.0f;
    s.essential = true;
    fx.Emit(s, at, count);
}

void AmberFlash(EffectsSystem& fx, Vector2 at, float radius, int glints) {
    VfxSpec l;  // one short burst of light
    l.sprite = VfxSprite::SoftGlow;
    l.blend = VfxBlend::Additive;
    l.color0 = l.color1 = l.color2 = kAmberHot;
    l.alpha0 = 0.75f;
    l.alpha1 = 0.35f;
    l.sizeMin = l.sizeMax = radius;
    l.sizeEnd = 1.25f;
    l.speedMin = l.speedMax = 0.0f;
    l.lifeMin = 0.22f;
    l.lifeMax = 0.3f;
    l.essential = true;
    fx.Emit(l, at, 1);
    VfxSpec s;  // glints that twinkle as they fly
    s.sprite = VfxSprite::Star4;
    s.blend = VfxBlend::Additive;
    s.color0 = Color{255, 250, 210, 255};
    s.color1 = kAmberHot;
    s.color2 = Color{255, 140, 40, 255};
    s.sizeMin = 7.0f;
    s.sizeMax = 13.0f;
    s.sizeEnd = 0.3f;
    s.speedMin = radius * 1.2f;
    s.speedMax = radius * 3.0f;
    s.lifeMin = 0.3f;
    s.lifeMax = 0.55f;
    s.drag = 3.5f;
    s.spinMin = -4.0f;
    s.spinMax = 4.0f;
    s.spawnRadius = radius * 0.3f;
    fx.Emit(s, at, glints);
    VfxSpec c;  // amber splinters
    c.sprite = VfxSprite::Crystal;
    c.color0 = Color{255, 214, 120, 255};
    c.color1 = Color{255, 168, 60, 255};
    c.color2 = Color{200, 100, 40, 255};
    c.sizeMin = 6.0f;
    c.sizeMax = 11.0f;
    c.sizeEnd = 0.6f;
    c.speedMin = radius * 1.5f;
    c.speedMax = radius * 3.4f;
    c.lifeMin = 0.4f;
    c.lifeMax = 0.7f;
    c.drag = 2.4f;
    c.gravity = 240.0f;
    c.spinMin = -9.0f;
    c.spinMax = 9.0f;
    c.spawnRadius = radius * 0.3f;
    fx.Emit(c, at, std::max(1, glints / 2));
}

void DustSettle(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::Dust;
    s.layer = VfxLayer::Under;
    s.color0 = Color{232, 206, 160, 255};
    s.color1 = Color{214, 186, 140, 255};
    s.color2 = Color{196, 168, 126, 255};
    s.alpha0 = 0.0f;
    s.alpha1 = 0.42f;
    s.alpha2 = 0.0f;
    s.sizeMin = 22.0f;
    s.sizeMax = 40.0f;
    s.sizeEnd = 2.1f;
    s.speedMin = 8.0f;
    s.speedMax = 36.0f;
    s.lifeMin = 1.3f;
    s.lifeMax = 2.1f;
    s.drag = 1.2f;
    s.gravity = 8.0f;
    s.spawnRadius = radius;
    fx.Emit(s, at, count);
}

void SandRing(EffectsSystem& fx, Vector2 at, float from, float to, float thickness, Color color, float life) {
    VfxShockwave w;
    w.position = at;
    w.radiusStart = from;
    w.radiusEnd = to;
    w.thickness = thickness;
    w.color = color;
    w.alpha = 0.55f;
    w.life = w.maxLife = life;
    fx.Shockwave(w);
}

void Thorns(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::Spark;
    s.color0 = Color{250, 236, 170, 255};
    s.color1 = Color{170, 214, 120, 255};
    s.color2 = Color{80, 140, 90, 255};
    s.sizeMin = 3.0f;
    s.sizeMax = 5.0f;
    s.speedMin = 260.0f;
    s.speedMax = 520.0f;
    s.lifeMin = 0.22f;
    s.lifeMax = 0.4f;
    s.drag = 4.0f;
    s.alignToVelocity = true;
    s.stretch = 0.012f;
    s.spawnRadius = radius * 0.4f;
    s.essential = true;
    fx.Emit(s, at, count);
}

void SandSink(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::Spark;
    s.layer = VfxLayer::Under;
    s.color0 = kSandLight;
    s.color1 = kSand;
    s.color2 = kSandDark;
    s.alpha1 = 0.8f;
    s.sizeMin = 3.0f;
    s.sizeMax = 6.0f;
    s.speedMin = radius * 1.4f;
    s.speedMax = radius * 2.2f;
    s.spread = 0.5f;
    s.lifeMin = 0.3f;
    s.lifeMax = 0.45f;
    s.drag = 1.0f;
    s.alignToVelocity = true;
    s.stretch = 0.03f;
    for (int i = 0; i < count; ++i) {  // grains pour in towards the hole, swirling
        const float a = fx.RandomUnit() * kTau;
        s.direction = a + kPi + 0.5f;
        fx.Emit(s, Add(at, Scale(FromAngle(a), radius)), 1);
    }
}

void Steam(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::Smoke;
    s.color0 = Color{255, 236, 200, 255};
    s.color1 = Color{236, 214, 180, 255};
    s.color2 = Color{210, 196, 170, 255};
    s.alpha0 = 0.55f;
    s.alpha1 = 0.35f;
    s.sizeMin = 10.0f;
    s.sizeMax = 18.0f;
    s.sizeEnd = 2.4f;
    s.popIn = 0.15f;
    s.speedMin = 30.0f;
    s.speedMax = 80.0f;
    s.direction = -kPi * 0.5f;
    s.spread = 1.2f;
    s.gravity = -70.0f;
    s.lifeMin = 0.7f;
    s.lifeMax = 1.1f;
    s.drag = 1.5f;
    s.spawnRadius = radius;
    fx.Emit(s, at, count);
}

}  // namespace elymon::bossvfx
