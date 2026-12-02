#include "systems/BossVfx.h"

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

}  // namespace elymon::bossvfx
