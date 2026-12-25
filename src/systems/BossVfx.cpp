#include "systems/BossVfx.h"

#include <algorithm>

#include "core/MathUtils.h"
#include "systems/BossArt.h"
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

void Slam(EffectsSystem& fx, Vector2 at, float radius) {  // something the weight of a tree comes down on a forest floor
    using namespace art;
    constexpr R ramp = R::BossTreant;
    Flash(fx, at, radius * 0.8f, ramp, 0.16f);
    Blast(fx, at, radius * 0.95f, R::BoarMud, {0.5f, 0.0f, 1.0f, 0.0f, 0.6f, 1}, 0.8f);
    for (int i = 0; i < 11; ++i) {  // earth and green light burst out from under it, long and short
        const float a = kTau * (static_cast<float>(i) + Rnd(fx, -0.3f, 0.3f)) / 11.0f, len = radius * Rnd(fx, 0.65f, 1.15f);
        Beat beat(fx, Rnd(fx, 0.0f, 0.08f));
        Jet(fx, At(at, a, radius * 0.5f), a, len, len * 0.27f, i % 3 == 0 ? ramp : R::BoarMud, {Rnd(fx, 0.4f, 0.6f), i % 3 == 0 ? 0.4f : 0.0f, 1.0f, i % 3 == 0 ? 0.3f : 0.0f, 0.62f, i % 3 == 0 ? 2 : 1}, 0.35f);
    }
    Blast(fx, at, radius * 0.5f, ramp, {0.34f, 0.5f, 0.95f, 0.6f, 0.45f, 2}, 0.7f);
    Front(fx, at, radius * 1.3f, R::Dust, {0.55f, 0.0f, 0.85f, 0.0f, 0.65f, 1}, 0.0f, 0.0f, 0.45f);
    Throw(fx, at, 26, Matter::Clod, R::BoarMud, {8.0f, radius * 2.4f, 390.0f, 0.0f, kTau, radius * 0.4f, 2.2f, true});
    Throw(fx, at, 9, Matter::Stone, R::BoarMud, {10.0f, radius * 2.0f, 340.0f, 0.0f, kTau, radius * 0.3f, 1.9f, true, S::WoodChip});
    for (int i = 0; i < 9; ++i) {
        Beat beat(fx, 0.04f + 0.015f * static_cast<float>(i));
        const float a = kTau * (static_cast<float>(i) + Rnd(fx, -0.3f, 0.3f)) / 9.0f;
        Cloud(fx, At(at, a, radius * Rnd(fx, 0.6f, 1.0f)), radius * Rnd(fx, 0.24f, 0.36f), R::Dust, {Rnd(fx, 0.9f, 1.4f), 0.0f, 0.6f, 0.0f, 0.6f, 1}, {std::cos(a) * 60.0f, std::sin(a) * 60.0f - 14.0f});
    }
    Leaves(fx, at, radius * 0.6f, 24);
    Trace(fx, at, radius * 0.86f, ramp, 2.8f);
    fx.Shake(0.4f);
}

void SpikesRise(EffectsSystem& fx, Vector2 at, float radius, bool sound) {  // the forest floor heaves
    using namespace art;
    Blast(fx, at, radius * 0.8f, R::BoarMud, {0.38f, 0.0f, 1.0f, 0.0f, 0.6f, 1}, 0.8f);
    Throw(fx, at, 7, Matter::Clod, R::BoarMud, {6.0f, radius * 2.4f, 330.0f, 0.0f, kTau, radius * 0.3f, 1.8f, true});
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
    art::Flash(fx, at, 90.0f, VfxRamp::BossColossus, 0.18f);
    art::Blast(fx, at, 84.0f, VfxRamp::BossColossus, {0.46f, 0.5f, 1.0f, 0.8f, 0.5f, 2}, 0.9f);
    art::Front(fx, at, 150.0f, VfxRamp::BossColossus, {0.45f, 0.4f, 0.8f, 0.5f, 0.65f, 1}, 0.0f, 0.0f, 0.4f);
    fx.Shake(0.35f);
}


// ---------------------------------------------------------------------------------------------
// Frozen Tundra
// ---------------------------------------------------------------------------------------------
void Snow(EffectsSystem& fx, Vector2 at, float radius, int count, float direction, float spread) {
    VfxSpec s;
    s.sprite = VfxSprite::Mist;
    s.layer = VfxLayer::Under;  // never a smudge on the body that throws it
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

void Furrow(EffectsSystem& fx, Vector2 at, float angle) {  // the drift it swims under is thrown open to both sides
    using namespace art;
    for (float side : {-1.0f, 1.0f}) {
        const float a = angle + side * 1.9f;
        Cloud(fx, At(at, angle + side * kPi * 0.5f, 34.0f), Rnd(fx, 26.0f, 38.0f), R::Snow, {0.9f, 0.05f, 0.8f, 0.0f, 0.6f, 1}, {std::cos(a) * 60.0f, std::sin(a) * 60.0f - 10.0f});
    }
    VfxField mark = Stain(R::BossRime, at, 52.0f);
    mark.life = 2.6f;
    fx.Field(mark);
}

void IceSlam(EffectsSystem& fx, Vector2 at, float radius) {  // the dragon hits the ground: glass and snow
    using namespace art;
    constexpr R ramp = R::BossFrostwing;
    Flash(fx, at, radius * 0.85f, ramp, 0.18f);
    Blast(fx, at, radius * 0.85f, ramp, {0.5f, 0.35f, 1.0f, 0.7f, 0.45f, 1}, 0.85f);
    for (int w = 0; w < 2; ++w) {
        Beat beat(fx, 0.09f * static_cast<float>(w));
        Front(fx, at, radius * (1.3f + 0.25f * static_cast<float>(w)), w == 0 ? ramp : R::Snow, {0.6f, 0.3f - 0.2f * static_cast<float>(w), 0.95f - 0.25f * static_cast<float>(w), 0.4f, 0.6f, 1}, 0.0f, 0.0f, 0.42f);
    }
    for (int i = 0; i < 12; ++i) {  // splinters of light and tongues of snow, long and short
        const float a = kTau * (static_cast<float>(i) + Rnd(fx, -0.3f, 0.3f)) / 12.0f;
        Beat beat(fx, Rnd(fx, 0.0f, 0.1f));
        const float len = radius * Rnd(fx, 0.7f, 1.2f);
        Jet(fx, At(at, a, radius * 0.45f), a, len, len * 0.22f, i % 2 == 0 ? ramp : R::Snow, {Rnd(fx, 0.4f, 0.6f), i % 2 == 0 ? 0.4f : 0.1f, 0.95f, 0.2f, 0.55f, 1}, 0.35f);
        if (i % 2 == 0) Cloud(fx, At(at, a, radius * 0.8f), radius * 0.28f, R::Snow, {1.2f, 0.1f, 0.6f, 0.0f, 0.6f, 2}, {std::cos(a) * 70.0f, std::sin(a) * 70.0f - 18.0f});
    }
    Throw(fx, at, 26, Matter::Ice, ramp, {9.0f, radius * 2.4f, 400.0f, 0.0f, kTau, radius * 0.4f, 1.8f, true});
    Throw(fx, at, 40, Matter::Snow, R::Snow, {4.6f, radius * 2.0f, 260.0f, 0.0f, kTau, radius * 0.5f, 1.5f});
    Drift(fx, S::Star4, at, 14, {13.0f, 20.0f, 0.0f, kTau, -12.0f, 1.0f, 0.8f, radius, 0.6f, RampTone(ramp, 3), true, 2});
    Trace(fx, at, radius * 0.95f, ramp, 3.4f);
    fx.Shake(0.45f);
}

void FrostGather(EffectsSystem& fx, Vector2 at, float radius, float t) {
    using namespace art;
    for (int i = 0; i < 2; ++i) {
        const float a = Rnd(fx, 0.0f, kTau), from = radius * Rnd(fx, 0.55f, 0.95f);
        Streak(fx, At(at, a, from), At(at, a + 0.25f, from * 0.45f), Rnd(fx, 6.0f, 11.0f), i == 0 ? R::BossFrostwing : R::Snow, {0.32f, 0.4f, 0.4f + 0.4f * t, 0.1f, 0.5f, 1});
    }
    const Vector2 p = Around(fx, at, radius * (0.3f + 0.6f * t));  // the ground whitens and crackles
    Drift(fx, S::Star4, p, 2, {10.0f, 10.0f, 0.0f, kTau, -10.0f, 1.0f, 0.5f, 30.0f, 0.5f, RampTone(R::BossFrostwing, 3), true, 1});
    Throw(fx, p, 2, Matter::Ice, R::BossFrostwing, {4.5f, 50.0f, 130.0f + 90.0f * t, 0.0f, kTau, 20.0f, 0.7f});
}

void Breath(EffectsSystem& fx, Vector2 from, float angle, float range, float spread, int count) {  // between the gusts: what the wind carries
    using namespace art;
    const float a = angle + Rnd(fx, -0.42f, 0.42f) * spread;
    Streak(fx, At(from, a, range * 0.12f), At(from, a, range * Rnd(fx, 0.5f, 0.9f)), Rnd(fx, 8.0f, 14.0f), R::BossFrostwing, {0.26f, 0.55f, 0.8f, 0.2f, 0.45f, 2});
    Drift(fx, S::IceSnow, from, count * 2, {5.0f, range * 1.6f, angle, spread * 0.85f, 10.0f, 1.4f, 0.6f, 14.0f, 3.0f});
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
    s.layer = VfxLayer::Under;  // never a smudge on the King's own cap
    s.color0 = Color{170, 120, 220, 255};
    s.color1 = Color{146, 92, 208, 255};
    s.color2 = Color{74, 48, 122, 255};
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

void Gloomwave(EffectsSystem& fx, Vector2 at, float radius) {  // the dark lets go of the ground
    using namespace art;
    Front(fx, at, radius * 1.3f, R::BossDusk, {0.5f, 0.15f, 0.9f, 0.3f, 0.75f, 1}, 0.0f, 0.0f, 0.45f);
    for (int i = 0; i < 8; ++i) {
        const float a = kTau * (static_cast<float>(i) + Rnd(fx, -0.3f, 0.3f)) / 8.0f, len = radius * Rnd(fx, 0.6f, 1.0f);
        Beat beat(fx, Rnd(fx, 0.0f, 0.08f));
        Jet(fx, At(at, a, radius * 0.4f), a, len, len * 0.28f, R::BossDusk, {Rnd(fx, 0.4f, 0.55f), 0.1f, 0.95f, 0.2f, 0.7f, 1}, 0.35f);
    }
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

void SandRing(EffectsSystem& fx, Vector2 at, float from, float to, float thickness, Color color, float life) {  // sand driven outwards, ragged
    using namespace art;
    (void)color;
    Front(fx, at, to, R::BossSandscar, {life * 1.3f, 0.0f, 0.8f, 0.0f, 0.7f, 1}, 0.0f, 0.0f, Clamp(thickness / 60.0f, 0.3f, 0.6f));
    for (int i = 0; i < 9; ++i) {
        const float a = kTau * (static_cast<float>(i) + Rnd(fx, -0.3f, 0.3f)) / 9.0f, v = (to - from) * 0.8f;
        Cloud(fx, At(at, a, from), (to - from) * Rnd(fx, 0.18f, 0.28f), i % 3 == 0 ? R::Dust : R::BossSandscar, {Rnd(fx, 0.7f, 1.1f), 0.0f, 0.65f, 0.0f, 0.65f, 1}, {std::cos(a) * v, std::sin(a) * v - 12.0f});
    }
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
