// Phase 4G buff round: particles of the boss elements on the player / pet (poison, stun, frost, vines) and the
// Azure Coast regeneration. Presentation only, like the rest of bossvfx.
#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossVfx.h"
#include "systems/EffectsSystem.h"

namespace elymon::bossvfx {

using namespace elymon::math;

namespace {
constexpr Color kVenomLight{176, 236, 96, 255};
constexpr Color kVenomMid{118, 186, 64, 255};
constexpr Color kVenomDark{92, 54, 130, 255};
}  // namespace

void Venom(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec d;  // drops flicked out of the splash
    d.sprite = VfxSprite::Droplet;
    d.color0 = kVenomLight;
    d.color1 = kVenomMid;
    d.color2 = kVenomDark;
    d.alpha1 = 0.9f;
    d.sizeMin = 4.0f;
    d.sizeMax = 8.0f;
    d.sizeEnd = 0.5f;
    d.speedMin = radius * 3.0f;
    d.speedMax = radius * 7.0f;
    d.lifeMin = 0.35f;
    d.lifeMax = 0.6f;
    d.gravity = 420.0f;
    d.drag = 2.0f;
    d.alignToVelocity = true;
    d.stretch = 0.012f;
    d.spawnRadius = radius * 0.4f;
    d.essential = true;
    fx.Emit(d, at, count);
    VfxSpec m;  // sickly mist that hangs a moment
    m.sprite = VfxSprite::Smoke;
    m.color0 = kVenomMid;
    m.color1 = Color{120, 150, 70, 255};
    m.color2 = kVenomDark;
    m.alpha0 = 0.0f;
    m.alpha1 = 0.45f;
    m.sizeMin = 12.0f;
    m.sizeMax = 22.0f;
    m.sizeEnd = 2.0f;
    m.speedMin = 10.0f;
    m.speedMax = 40.0f;
    m.gravity = -30.0f;
    m.lifeMin = 0.6f;
    m.lifeMax = 1.0f;
    m.spawnRadius = radius * 0.6f;
    fx.Emit(m, at, std::max(2, count / 3));
    VfxSpec b;  // toxic bubbles popping up
    b.sprite = VfxSprite::SoftGlow;
    b.blend = VfxBlend::Additive;
    b.color0 = b.color1 = b.color2 = kVenomLight;
    b.alpha0 = 0.0f;
    b.alpha1 = 0.7f;
    b.sizeMin = 3.0f;
    b.sizeMax = 6.0f;
    b.speedMin = 20.0f;
    b.speedMax = 50.0f;
    b.direction = -kPi * 0.5f;
    b.spread = 1.4f;
    b.gravity = -60.0f;
    b.lifeMin = 0.5f;
    b.lifeMax = 0.9f;
    b.spawnRadius = radius;
    fx.Emit(b, at, std::max(2, count / 2));
}

void StunDust(EffectsSystem& fx, Vector2 at, float radius) {
    Dust(fx, at, radius, 6);
    RockChips(fx, at, 6, 260.0f);
    VfxSpec s;  // dizzy stars bursting over the head
    s.sprite = VfxSprite::Star4;
    s.blend = VfxBlend::Additive;
    s.color0 = Color{255, 250, 210, 255};
    s.color1 = Color{255, 214, 110, 255};
    s.color2 = Color{255, 160, 60, 255};
    s.sizeMin = 8.0f;
    s.sizeMax = 13.0f;
    s.sizeEnd = 0.4f;
    s.speedMin = 60.0f;
    s.speedMax = 140.0f;
    s.direction = -kPi * 0.5f;
    s.spread = 2.4f;
    s.gravity = 120.0f;
    s.lifeMin = 0.5f;
    s.lifeMax = 0.8f;
    s.spinMin = -6.0f;
    s.spinMax = 6.0f;
    s.essential = true;
    fx.Emit(s, {at.x, at.y - radius * 1.4f}, 7);
    SandRing(fx, at, radius * 0.4f, radius * 2.4f, 10.0f, Color{240, 206, 148, 255}, 0.35f);
}

void FrostMotes(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::Star4;
    s.blend = VfxBlend::Additive;
    s.color0 = Color{240, 252, 255, 255};
    s.color1 = Color{170, 228, 255, 255};
    s.color2 = Color{110, 170, 230, 255};
    s.alpha0 = 0.0f;
    s.alpha1 = 0.9f;
    s.sizeMin = 4.0f;
    s.sizeMax = 8.0f;
    s.sizeEnd = 0.3f;
    s.speedMin = 20.0f;
    s.speedMax = 70.0f;
    s.gravity = -30.0f;
    s.lifeMin = 0.5f;
    s.lifeMax = 0.9f;
    s.spinMin = -3.0f;
    s.spinMax = 3.0f;
    s.spawnRadius = radius;
    s.essential = true;
    fx.Emit(s, at, count);
    Snow(fx, at, radius, std::max(2, count / 2));
}

void FreezeBurst(EffectsSystem& fx, Vector2 at, float radius) {
    IceBurst(fx, at, radius * 1.2f, 16);
    Frost(fx, at, radius * 2.0f);
    FrostMotes(fx, at, radius, 14);
    VfxSpec g;  // a cold flash
    g.sprite = VfxSprite::SoftGlow;
    g.blend = VfxBlend::Additive;
    g.color0 = g.color1 = g.color2 = Color{190, 236, 255, 255};
    g.alpha0 = 0.8f;
    g.alpha1 = 0.3f;
    g.sizeMin = g.sizeMax = radius * 2.6f;
    g.sizeEnd = 1.3f;
    g.speedMin = g.speedMax = 0.0f;
    g.lifeMin = 0.25f;
    g.lifeMax = 0.3f;
    g.essential = true;
    fx.Emit(g, at, 1);
}

void TideHeal(EffectsSystem& fx, Vector2 at, float radius, bool cut) {
    const Color c0 = cut ? Color{150, 160, 150, 255} : Color{200, 255, 240, 255};
    const Color c1 = cut ? Color{110, 120, 112, 255} : Color{90, 220, 200, 255};
    VfxSpec s;  // healing water beads rising off the body
    s.sprite = VfxSprite::Droplet;
    s.color0 = c0;
    s.color1 = c1;
    s.color2 = c1;
    s.alpha0 = 0.0f;
    s.alpha1 = 0.85f;
    s.sizeMin = 4.0f;
    s.sizeMax = 7.0f;
    s.speedMin = 30.0f;
    s.speedMax = 70.0f;
    s.direction = -kPi * 0.5f;
    s.spread = 0.8f;
    s.gravity = -40.0f;
    s.lifeMin = 0.7f;
    s.lifeMax = 1.1f;
    s.spawnRadius = radius * 0.7f;
    fx.Emit(s, at, cut ? 3 : 8);
    if (!cut) {
        VfxSpec g;
        g.sprite = VfxSprite::SoftGlow;
        g.blend = VfxBlend::Additive;
        g.color0 = g.color1 = g.color2 = Color{110, 236, 214, 255};
        g.alpha0 = 0.0f;
        g.alpha1 = 0.6f;
        g.sizeMin = 5.0f;
        g.sizeMax = 9.0f;
        g.speedMin = 20.0f;
        g.speedMax = 50.0f;
        g.direction = -kPi * 0.5f;
        g.spread = 1.0f;
        g.lifeMin = 0.6f;
        g.lifeMax = 1.0f;
        g.spawnRadius = radius * 0.8f;
        fx.Emit(g, at, 6);
    } else {  // the Serpent Fang's rot holds the wounds open: a few grey flecks instead
        VfxSpec r;
        r.sprite = VfxSprite::Smoke;
        r.color0 = r.color1 = r.color2 = Color{96, 80, 104, 255};
        r.alpha0 = 0.5f;
        r.alpha1 = 0.3f;
        r.sizeMin = 8.0f;
        r.sizeMax = 14.0f;
        r.sizeEnd = 1.8f;
        r.speedMin = 10.0f;
        r.speedMax = 30.0f;
        r.gravity = -20.0f;
        r.lifeMin = 0.6f;
        r.lifeMax = 0.9f;
        r.spawnRadius = radius * 0.6f;
        fx.Emit(r, at, 4);
    }
}

void VineBind(EffectsSystem& fx, Vector2 at, float radius) {
    Leaves(fx, at, radius, 10);
    VfxSpec s;  // torn bark and green sap
    s.sprite = VfxSprite::Debris;
    s.color0 = s.color1 = s.color2 = Color{96, 132, 58, 255};
    s.sizeMin = 4.0f;
    s.sizeMax = 8.0f;
    s.speedMin = 100.0f;
    s.speedMax = 220.0f;
    s.lifeMin = 0.35f;
    s.lifeMax = 0.6f;
    s.gravity = 200.0f;
    s.drag = 2.6f;
    s.spinMin = -8.0f;
    s.spinMax = 8.0f;
    s.essential = true;
    fx.Emit(s, at, 8);
}

void RotBloom(EffectsSystem& fx, Vector2 at, float radius) {
    Spores(fx, at, radius * 0.6f, 14, Color{196, 120, 255, 255});
    Venom(fx, at, radius * 0.3f, 10);
    Soil(fx, at, 8, 240.0f);
}

void Geyser(EffectsSystem& fx, Vector2 at, float radius) {
    Spout(fx, at, radius, 26);
    Splash(fx, at, radius, 22);
    WaterRing(fx, at, radius * 0.3f, radius * 1.4f, 0.45f);
    Foam(fx, at, radius, 10);
    Bubbles(fx, at, radius * 0.8f, 10);
}

// Execution Cleaver: the blade bites into armour - hot iron sparks thrown back along the swing, dark plate
// chips, and a crimson flash that grows with every Armor Crush stack.
void ArmorCrush(EffectsSystem& fx, Vector2 at, float radius, int stacks, Vector2 dir) {
    const float k = static_cast<float>(std::clamp(stacks, 1, 6)) / 6.0f;
    const float back = std::atan2(-dir.y, -dir.x);
    VfxSpec s;  // sparks
    s.sprite = VfxSprite::Spark;
    s.blend = VfxBlend::Additive;
    s.color0 = Color{255, 246, 214, 255};
    s.color1 = Color{255, 170, 90, 255};
    s.color2 = Color{220, 60, 40, 255};
    s.sizeMin = 5.0f;
    s.sizeMax = 9.0f;
    s.sizeEnd = 0.3f;
    s.speedMin = 220.0f;
    s.speedMax = 520.0f;
    s.direction = back;
    s.spread = 2.2f;
    s.gravity = 260.0f;
    s.stretch = 0.035f;
    s.lifeMin = 0.18f;
    s.lifeMax = 0.42f;
    s.essential = true;
    fx.Emit(s, at, 8 + 2 * stacks);
    VfxSpec c;  // dark plate chips
    c.sprite = VfxSprite::Debris;
    c.color0 = Color{108, 102, 118, 255};
    c.color1 = Color{74, 68, 82, 255};
    c.color2 = Color{50, 46, 56, 255};
    c.sizeMin = 4.0f;
    c.sizeMax = 7.0f + 3.0f * k;
    c.sizeEnd = 0.6f;
    c.speedMin = 120.0f;
    c.speedMax = 300.0f;
    c.direction = back;
    c.spread = 2.6f;
    c.gravity = 520.0f;
    c.lifeMin = 0.35f;
    c.lifeMax = 0.65f;
    c.spinMin = -9.0f;
    c.spinMax = 9.0f;
    fx.Emit(c, at, 3 + stacks);
    VfxSpec g;  // the crush glow
    g.sprite = VfxSprite::SoftGlow;
    g.blend = VfxBlend::Additive;
    g.color0 = Color{255, 140, 110, 255};
    g.color1 = Color{230, 60, 50, 255};
    g.color2 = Color{120, 20, 30, 255};
    g.sizeMin = g.sizeMax = radius * (1.0f + 0.8f * k);
    g.sizeEnd = 1.3f;
    g.lifeMin = g.lifeMax = 0.25f;
    g.speedMin = g.speedMax = 0.0f;
    fx.Emit(g, at, 1);
}

// The armour (or a shield) gives way: a ring of shards, a red-hot flash and falling plate pieces.
void ArmorShatter(EffectsSystem& fx, Vector2 at, float radius) {
    VfxSpec c;
    c.sprite = VfxSprite::Debris;
    c.color0 = Color{150, 144, 160, 255};
    c.color1 = Color{96, 88, 104, 255};
    c.color2 = Color{60, 54, 66, 255};
    c.sizeMin = 6.0f;
    c.sizeMax = 13.0f;
    c.sizeEnd = 0.5f;
    c.speedMin = 260.0f;
    c.speedMax = 620.0f;
    c.gravity = 640.0f;
    c.lifeMin = 0.5f;
    c.lifeMax = 0.9f;
    c.spinMin = -10.0f;
    c.spinMax = 10.0f;
    c.spawnRadius = radius * 0.5f;
    c.essential = true;
    fx.Emit(c, at, 26);
    VfxSpec s;
    s.sprite = VfxSprite::Spark;
    s.blend = VfxBlend::Additive;
    s.color0 = Color{255, 250, 230, 255};
    s.color1 = Color{255, 150, 90, 255};
    s.color2 = Color{200, 40, 40, 255};
    s.sizeMin = 6.0f;
    s.sizeMax = 11.0f;
    s.sizeEnd = 0.3f;
    s.speedMin = 380.0f;
    s.speedMax = 820.0f;
    s.stretch = 0.03f;
    s.lifeMin = 0.25f;
    s.lifeMax = 0.5f;
    s.spawnRadius = radius * 0.3f;
    fx.Emit(s, at, 30);
    SandRing(fx, at, radius * 0.5f, radius * 2.2f, 14.0f, Color{255, 120, 96, 255}, 0.4f);
    SandRing(fx, at, radius * 0.3f, radius * 1.5f, 8.0f, Color{230, 226, 236, 255}, 0.3f);
    Dust(fx, at, radius * 0.8f, 8);
}

}  // namespace elymon::bossvfx
