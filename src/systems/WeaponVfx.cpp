// Weapon Expansion (2026-12-15): effects of the seven Shop weapons. Energy is flat colour with a thin additive glow
// (no ink, ART_DIRECTION 9c); rock and crystal debris are the inked solid sprites. Shot kinds follow
// GameSession::ShotKind: 0 Bolt, 1 Orb, 2 Shell, 3 Shard, 4 Wave, 5 Field.
#include "systems/WeaponVfx.h"

#include <cmath>

#include "core/MathUtils.h"
#include "gfx/Shapes.h"
#include "systems/BossVfx.h"
#include "systems/EffectsSystem.h"
#include "systems/VfxKit.h"

namespace elymon {
namespace weaponvfx {

using namespace elymon::math;

Palette Of(WeaponKind w, int variant) {
    if (w == WeaponKind::ElemenStaff) {  // dark, main, light, glow of each element (owner's colours, 2026-12-21)
        static constexpr Palette kElem[kStaffElements] = {
            {{36, 110, 40, 255}, {95, 203, 74, 255}, {214, 250, 170, 255}, {140, 240, 110, 255}},    // Nature green
            {{140, 30, 22, 255}, {232, 67, 46, 255}, {255, 200, 140, 255}, {255, 110, 60, 255}},     // Fire red
            {{76, 143, 200, 255}, {159, 220, 255, 255}, {236, 250, 255, 255}, {190, 235, 255, 255}}, // Ice pale blue
            {{22, 60, 140, 255}, {46, 111, 224, 255}, {156, 198, 255, 255}, {80, 150, 255, 255}},    // Water deep blue
            {{78, 78, 76, 255}, {142, 142, 138, 255}, {214, 214, 208, 255}, {175, 175, 168, 255}},   // Earth stone grey
            {{154, 116, 20, 255}, {245, 196, 49, 255}, {255, 244, 170, 255}, {255, 220, 80, 255}},   // Lightning gold
            {{23, 80, 42, 255}, {47, 138, 69, 255}, {170, 230, 140, 255}, {90, 200, 90, 255}},       // Poison dark green
        };
        return kElem[variant >= 0 && variant < kStaffElements ? variant : 0];
    }
    switch (w) {
        case WeaponKind::HeavyCrossbow: return {{40, 80, 170, 255}, {110, 180, 255, 255}, {220, 240, 255, 255}, {150, 210, 255, 255}};
        case WeaponKind::ArcaneStaff: return {{70, 30, 140, 255}, {160, 90, 255, 255}, {236, 214, 255, 255}, {190, 130, 255, 255}};
        case WeaponKind::CrystalLauncher: return {{60, 40, 150, 255}, {110, 200, 255, 255}, {230, 250, 255, 255}, {200, 140, 255, 255}};
        case WeaponKind::Greatsword: return {{40, 90, 180, 255}, {110, 180, 255, 255}, {235, 245, 255, 255}, {140, 200, 255, 255}};
        case WeaponKind::DualDaggers: return {{90, 30, 140, 255}, {190, 100, 255, 255}, {255, 200, 240, 255}, {255, 110, 210, 255}};
        case WeaponKind::Warhammer: return {{140, 80, 20, 255}, {255, 180, 60, 255}, {255, 240, 190, 255}, {255, 200, 90, 255}};
        case WeaponKind::StarfallGlaive: return {{26, 84, 176, 255}, {70, 200, 255, 255}, {226, 250, 255, 255}, {96, 214, 255, 255}};
        case WeaponKind::Spear: return {{40, 100, 190, 255}, {110, 200, 255, 255}, {230, 248, 255, 255}, {120, 210, 255, 255}};
        default: return {{90, 90, 90, 255}, {200, 200, 200, 255}, {255, 255, 255, 255}, {255, 255, 255, 255}};
    }
}

namespace {

VfxSpec Glow(Color c, float size, float life) {
    VfxSpec s;
    s.sprite = VfxSprite::SoftGlow;
    s.blend = VfxBlend::Additive;
    s.layer = VfxLayer::Top;
    s.color0 = s.color1 = s.color2 = c;
    s.alpha0 = 0.7f;
    s.alpha1 = 0.4f;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = 1.3f;
    s.speedMin = s.speedMax = 0.0f;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    return s;
}

VfxSpec Sparks(const Palette& p, float speedMin, float speedMax, float size, float life) {
    VfxSpec s;
    s.sprite = VfxSprite::Spark;
    s.blend = VfxBlend::Additive;
    s.layer = VfxLayer::Top;
    s.color0 = p.light;
    s.color1 = p.mid;
    s.color2 = p.dark;
    s.alpha0 = 1.0f;
    s.alpha1 = 0.8f;
    s.sizeMin = size * 0.6f;
    s.sizeMax = size;
    s.speedMin = speedMin;
    s.speedMax = speedMax;
    s.lifeMin = life * 0.6f;
    s.lifeMax = life;
    s.drag = 3.5f;
    s.alignToVelocity = true;
    s.stretch = 0.006f;
    s.randomAngle = false;
    return s;
}

VfxSpec Twinkle(const Palette& p, float size, float life) {
    VfxSpec s;
    s.sprite = VfxSprite::Star4;
    s.blend = VfxBlend::Additive;
    s.layer = VfxLayer::Top;
    s.color0 = p.light;
    s.color1 = p.glow;
    s.color2 = p.mid;
    s.sizeMin = size * 0.5f;
    s.sizeMax = size;
    s.speedMin = 10.0f;
    s.speedMax = 70.0f;
    s.lifeMin = life * 0.5f;
    s.lifeMax = life;
    s.spinMin = -3.0f;
    s.spinMax = 3.0f;
    return s;
}

VfxSpec Crystals(WeaponKind w, float size, float speedMin, float speedMax, float life) {
    VfxSpec s;
    s.sprite = w == WeaponKind::ArcaneStaff ? VfxSprite::CelestialShardShadow : VfxSprite::CelestialShardGlacial;
    s.frames = 1;
    s.layer = VfxLayer::Top;
    s.sizeMin = size * 0.55f;
    s.sizeMax = size;
    s.speedMin = speedMin;
    s.speedMax = speedMax;
    s.lifeMin = life * 0.6f;
    s.lifeMax = life;
    s.gravity = 260.0f;
    s.drag = 1.4f;
    s.spinMin = -9.0f;
    s.spinMax = 9.0f;
    s.alpha0 = s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    return s;
}

// Crystal Launcher (rework 2026-12-19): prism colours for glitter, shards and spikes.
constexpr Color kPrism[4] = {{140, 230, 255, 255}, {200, 150, 255, 255}, {255, 170, 230, 255}, {235, 250, 255, 255}};

VfxSpec Prism(int i, float size, float speedMin, float speedMax, float life) {
    VfxSpec s;
    s.sprite = VfxSprite::Star4;
    s.blend = VfxBlend::Additive;
    s.layer = VfxLayer::Top;
    s.color0 = WHITE;
    s.color1 = kPrism[i & 3];
    s.color2 = kPrism[(i + 1) & 3];
    s.sizeMin = size * 0.45f;
    s.sizeMax = size;
    s.speedMin = speedMin;
    s.speedMax = speedMax;
    s.lifeMin = life * 0.5f;
    s.lifeMax = life;
    s.drag = 2.2f;
    s.spinMin = -4.0f;
    s.spinMax = 4.0f;
    return s;
}

VfxSpec Shards(int i, float size, float speedMin, float speedMax, float life) {
    static constexpr VfxSprite kKinds[4] = {VfxSprite::CelestialShardGlacial, VfxSprite::CelestialShardShadow,
                                            VfxSprite::CelestialShardTidal, VfxSprite::CelestialShardGlacial};
    VfxSpec s = Crystals(WeaponKind::CrystalLauncher, size, speedMin, speedMax, life);
    s.sprite = kKinds[i & 3];
    return s;
}

VfxSpec Rocks(float size, float speedMin, float speedMax, float life) {
    VfxSpec s;
    s.sprite = VfxSprite::Debris;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = s.color2 = Color{176, 160, 140, 255};
    s.sizeMin = size * 0.5f;
    s.sizeMax = size;
    s.speedMin = speedMin;
    s.speedMax = speedMax;
    s.direction = -kPi * 0.5f;
    s.spread = 2.4f;
    s.lifeMin = life * 0.6f;
    s.lifeMax = life;
    s.gravity = 520.0f;
    s.drag = 0.8f;
    s.spinMin = -8.0f;
    s.spinMax = 8.0f;
    s.alpha2 = 0.6f;
    return s;
}

VfxSpec DustCloud(Color c, float size, float speed, float life) {
    VfxSpec s;
    s.sprite = VfxSprite::Dust;
    s.layer = VfxLayer::Under;
    s.color0 = c;
    s.color1 = c;
    s.color2 = c;
    s.alpha0 = 0.55f;
    s.alpha1 = 0.35f;
    s.sizeMin = size * 0.6f;
    s.sizeMax = size;
    s.sizeEnd = 1.9f;
    s.speedMin = speed * 0.4f;
    s.speedMax = speed;
    s.lifeMin = life * 0.7f;
    s.lifeMax = life;
    s.drag = 2.5f;
    return s;
}

void Wave(EffectsSystem& fx, Vector2 at, float r0, float r1, Color c, float thickness, float life, VfxLayer layer = VfxLayer::Under,
          float arcCenter = 0.0f, float arcSpread = 0.0f) {
    VfxShockwave w;
    w.position = at;
    w.radiusStart = r0;
    w.radiusEnd = r1;
    w.thickness = thickness;
    w.color = c;
    w.alpha = 0.5f;
    w.blend = VfxBlend::Additive;
    w.layer = layer;
    w.life = w.maxLife = life;
    w.arcCenter = arcCenter;
    w.arcSpread = arcSpread;
    fx.Shockwave(w);
}

void Mark(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, Color c, float life, float rotation) {
    VfxDecal d;
    d.sprite = sprite;
    d.position = at;
    d.size = size;
    d.rotation = rotation;
    d.color = c;
    d.alpha = 0.9f;
    d.life = d.maxLife = life;
    fx.Decal(d);
}

constexpr Palette kStarGold{{170, 110, 30, 255}, {255, 206, 96, 255}, {255, 246, 206, 255}, {255, 220, 120, 255}};  // Starfall Glaive accents

}  // namespace

void Swing(EffectsSystem& fx, WeaponKind w, Vector2 origin, float angle, float reach, float arc, bool charged) {
    const Palette p = Of(w);
    // Sparks thrown off along the blade's path, sweeping the arc.
    VfxSpec s = Sparks(p, 120.0f, 300.0f, charged ? 7.0f : 5.5f, 0.28f);
    s.color0 = p.light;
    s.alpha0 = 0.8f;
    const int n = w == WeaponKind::Greatsword ? (charged ? 18 : 12) : 7;
    for (int i = 0; i < n; ++i) {
        const float a = angle + arc * (static_cast<float>(i) / static_cast<float>(n - 1) - 0.5f);
        const Vector2 at = Add(origin, Scale(FromAngle(a), reach * (0.75f + 0.25f * fx.RandomUnit())));
        s.direction = a + kPi * 0.5f;  // along the sweep
        s.spread = 0.6f;
        fx.Emit(s, at, 1);
    }
    VfxSpec t = Twinkle(p, w == WeaponKind::DualDaggers ? 7.0f : 9.0f, 0.4f);
    fx.Emit(t, Add(origin, Scale(FromAngle(angle), reach * 0.8f)), w == WeaponKind::Greatsword ? 6 : 3);
    if (w == WeaponKind::Greatsword) {
        Wave(fx, origin, reach * 0.55f, reach * 1.05f, p.mid, charged ? 20.0f : 14.0f, 0.22f, VfxLayer::Over, angle, arc);
        VfxSpec dust = DustCloud(Color{214, 206, 190, 255}, 14.0f, 90.0f, 0.5f);
        dust.direction = angle;
        dust.spread = arc;
        fx.Emit(dust, Add(origin, Scale(FromAngle(angle), reach * 0.7f)), 4);
    } else if (w == WeaponKind::StarfallGlaive) {
        // Celestial Slash: gold stars and crystal glitter shed along the whole sweep, thin light running outward.
        const bool spin = arc > 6.0f;
        VfxSpec star = Twinkle(kStarGold, 11.0f, 0.5f);
        VfxSpec glint = Twinkle(p, 9.0f, 0.55f);
        const int m = spin ? 14 : 8;
        for (int i = 0; i < m; ++i) {
            const float a = angle + arc * ((static_cast<float>(i) + fx.RandomUnit()) / static_cast<float>(m) - 0.5f);
            VfxSpec& k = i % 3 == 0 ? star : glint;
            k.direction = a;
            k.spread = 0.8f;
            fx.Emit(k, Add(origin, Scale(FromAngle(a), reach * (0.6f + 0.4f * fx.RandomUnit()))), 1);
        }
        VfxSpec chip = Crystals(w, 6.0f, 90.0f, 220.0f, 0.5f);
        chip.direction = angle;
        chip.spread = arc;
        fx.Emit(chip, Add(origin, Scale(FromAngle(angle), spin ? 0.0f : reach * 0.6f)), spin ? 6 : 4);
        if (spin) Wave(fx, origin, reach * 0.7f, reach * 1.08f, p.mid, 12.0f, 0.22f, VfxLayer::Over, angle, arc);
    } else if (w == WeaponKind::DualDaggers) {
        Wave(fx, origin, reach * 0.4f, reach, fx.RandomUnit() < 0.5f ? p.glow : p.mid, 12.0f, 0.16f, VfxLayer::Over, angle, arc);
    }
}

void Thrust(EffectsSystem& fx, Vector2 from, Vector2 dir, float length, bool charged) {
    const Palette p = Of(WeaponKind::Spear);
    const float a = std::atan2(dir.y, dir.x);
    VfxSpec s = Sparks(p, 380.0f, 760.0f, charged ? 10.0f : 8.0f, 0.24f);
    s.direction = a;
    s.spread = 0.18f;
    for (int i = 0; i < (charged ? 16 : 8); ++i) fx.Emit(s, Add(from, Scale(dir, length * fx.RandomUnit())), 1);
    VfxSpec g = Glow(p.glow, charged ? 30.0f : 20.0f, 0.18f);
    fx.Emit(g, Add(from, Scale(dir, length)), 1);
    VfxSpec wind = DustCloud(Color{220, 236, 250, 255}, 10.0f, 120.0f, 0.4f);
    wind.direction = a;
    wind.spread = 0.5f;
    wind.layer = VfxLayer::Over;
    wind.alpha0 = 0.35f;
    fx.Emit(wind, Add(from, Scale(dir, length * 0.6f)), charged ? 6 : 3);
}

// Warhammer (rebuilt 2026-12-23): weight. Light is squeezed out flat from under the head, the dust follows it, stones
// come down last. Earthshatter is the one blow that really breaks the ground, and it answers with a second shock.
void Slam(EffectsSystem& fx, Vector2 at, float radius, bool charged) {
    using namespace vfx::kit;
    constexpr VfxRamp gold = VfxRamp::HammerGold;
    constexpr float kTau = 2.0f * kPi;
    const float turn = Rnd(fx, 0.0f, kTau);
    const auto spears = [&](int count, float from, float to, float width, float life) {  // the shock running off along the ground
        for (int i = 0; i < count; ++i) {
            const float a = turn + kTau * static_cast<float>(i) / static_cast<float>(count) + Rnd(fx, -0.14f, 0.14f);
            Jet(fx, At(at, a, from), a, to * Rnd(fx, 0.7f, 1.1f) - from, width * Rnd(fx, 0.8f, 1.2f), gold, {life * Rnd(fx, 0.8f, 1.2f), 0.6f, 1.0f, 0.4f, 0.6f, 1}, 0.55f);
        }
    };
    if (!charged) {
        Flash(fx, at, radius * 0.8f, gold, 0.15f);
        Front(fx, at, radius * 1.3f, VfxRamp::Dust, {0.45f, 0.0f, 0.8f, 0.0f, 0.85f, 1}, 0.0f, 0.0f, 0.5f);
        Front(fx, at, radius * 1.08f, gold, {0.28f, 0.65f, 1.0f, 0.6f, 0.65f, 1}, 0.0f, 0.0f, 0.4f);
        spears(8, radius * 0.25f, radius * 1.15f, 13.0f, 0.26f);
        Blast(fx, at, radius * 0.6f, gold, {0.3f, 0.6f, 1.0f, 0.7f, 0.4f, 2}, 0.8f);
        Trace(fx, at, radius * 0.6f, VfxRamp::Dust, 1.5f);
        Throw(fx, at, 8, Matter::Stone, VfxRamp::RhinoStone, {6.0f, radius * 2.0f, 250.0f, 0.0f, kTau, radius * 0.2f, 1.5f});
        Throw(fx, at, 14, Matter::Ember, gold, {3.4f, radius * 2.8f, 210.0f, 0.0f, kTau, radius * 0.25f, 0.7f});
        for (int i = 0; i < 4; ++i) {
            const float a = turn + 1.7f * static_cast<float>(i);
            Cloud(fx, At(at, a, radius * 0.6f), radius * Rnd(fx, 0.26f, 0.38f), VfxRamp::Dust, {0.8f, 0.0f, 0.6f, 0.0f, 0.6f, 1}, Scale(FromAngle(a), 70.0f));
        }
        return;
    }
    Flash(fx, at, radius * 0.8f, gold, 0.24f);
    Shatter(fx, at, radius * 0.5f, {1.7f, 3.8f, Alpha(gold, 1, 1.0f), {}, 0.0f, 0.0f});
    Front(fx, at, radius * 1.05f, gold, {0.42f, 0.65f, 1.0f, 0.9f, 0.65f, 1}, 0.0f, 0.0f, 0.42f);
    spears(15, radius * 0.18f, radius * 1.02f, 30.0f, 0.42f);
    Blast(fx, at, radius * 0.52f, gold, {0.45f, 0.6f, 1.0f, 1.0f, 0.4f, 2}, 0.85f);
    Toss boulder{15.0f, radius * 1.2f, 430.0f, 0.0f, kTau, radius * 0.12f, 2.4f, true, VfxSprite::QuakeBoulder};
    Throw(fx, at, 9, Matter::Stone, VfxRamp::RhinoStone, boulder);
    Throw(fx, at, 26, Matter::Stone, VfxRamp::RhinoStone, {8.0f, radius * 1.7f, 380.0f, 0.0f, kTau, radius * 0.2f, 2.2f});
    Throw(fx, at, 46, Matter::Ember, gold, {4.4f, radius * 2.3f, 400.0f, 0.0f, kTau, radius * 0.25f, 1.1f, true});
    {
        Beat dust(fx, 0.06f);
        Front(fx, at, radius * 1.2f, VfxRamp::Dust, {0.7f, 0.0f, 0.85f, 0.0f, 0.9f, 1}, 0.0f, 0.0f, 0.6f);
        for (int i = 0; i < 10; ++i) {
            const float a = turn + 2.4f * static_cast<float>(i);
            Cloud(fx, At(at, a, radius * Rnd(fx, 0.5f, 0.85f)), radius * Rnd(fx, 0.16f, 0.26f), VfxRamp::Dust, {1.3f, 0.0f, 0.65f, 0.0f, 0.6f, 2}, Scale(FromAngle(a), 90.0f));
        }
    }
    {
        Beat answer(fx, 0.2f);  // the ground rings back: gold bursts out of it all round
        Front(fx, at, radius * 0.98f, gold, {0.5f, 0.6f, 0.8f, 0.6f, 0.8f, 1}, 0.0f, 0.0f, 0.26f);
        for (int i = 0; i < 7; ++i) {
            Beat beat(fx, 0.03f * static_cast<float>(i));
            const Vector2 p = At(at, turn + 2.4f * static_cast<float>(i), radius * Rnd(fx, 0.45f, 0.78f));
            Blast(fx, p, radius * Rnd(fx, 0.13f, 0.19f), gold, {0.34f, 0.65f, 1.0f, 0.4f, 0.4f, 2}, 0.7f);
            Throw(fx, p, 3, Matter::Stone, VfxRamp::RhinoStone, {6.0f, 120.0f, 280.0f, 0.0f, kTau, 6.0f, 1.6f});
        }
    }
    for (int i = 0; i < 6; ++i) {  // light seeping out of the hole while it cools
        Beat beat(fx, 0.35f + 0.22f * static_cast<float>(i));
        Motes(fx, at, radius * 0.42f, 6, gold, 3.8f, 90.0f);
    }
}

void Hit(EffectsSystem& fx, WeaponKind w, Vector2 at, Vector2 dir, bool crit, bool heavy, int variant) {
    const Palette p = Of(w, variant);
    const float a = std::atan2(dir.y, dir.x);
    VfxSpec s = Sparks(p, 150.0f, heavy ? 480.0f : 340.0f, crit ? 10.0f : 7.5f, 0.3f);
    s.direction = a;
    s.spread = 1.6f;
    s.essential = true;
    fx.Emit(s, at, crit ? 12 : (heavy ? 10 : 6));
    fx.Emit(Glow(crit ? Color{255, 220, 120, 255} : p.glow, heavy ? 26.0f : 18.0f, 0.16f), at, 1);
    if (crit) Wave(fx, at, 6.0f, 46.0f, Color{255, 220, 130, 255}, 8.0f, 0.2f, VfxLayer::Top);
    if (w == WeaponKind::CrystalLauncher || w == WeaponKind::ArcaneStaff) fx.Emit(Crystals(w, 7.0f, 90.0f, 240.0f, 0.5f), at, 3);
    if (w == WeaponKind::ArcaneStaff || w == WeaponKind::ElemenStaff) fx.Emit(Twinkle(p, 9.0f, 0.45f), at, 4);
    if (w == WeaponKind::Warhammer) {  // the head goes through: a flat gold burst, chips flying on
        vfx::kit::Blast(fx, at, heavy ? 40.0f : 30.0f, VfxRamp::HammerGold, {0.24f, 0.7f, 1.0f, 0.5f, 0.4f, 2}, 0.9f);
        vfx::kit::Throw(fx, at, 4, vfx::kit::Matter::Stone, VfxRamp::RhinoStone, {5.0f, 170.0f, 200.0f, a, 1.8f, 4.0f, 1.0f});
    }
    if (w == WeaponKind::StarfallGlaive) {  // a gold star flares where the edge bites, crystal chips fly on
        VfxSpec star = Twinkle(kStarGold, 26.0f, 0.24f);
        star.sizeMin = star.sizeMax;
        star.speedMin = star.speedMax = 0.0f;
        star.essential = true;
        fx.Emit(star, at, 1);
        VfxSpec chip = Crystals(w, 7.0f, 120.0f, 300.0f, 0.45f);
        chip.direction = a;
        chip.spread = 1.8f;
        fx.Emit(chip, at, 3);
        fx.Emit(Twinkle(p, 8.0f, 0.4f), at, 3);
    }
}

void Muzzle(EffectsSystem& fx, WeaponKind w, Vector2 at, Vector2 dir, bool charged, int variant) {
    const Palette p = Of(w, variant);
    const float a = std::atan2(dir.y, dir.x);
    fx.Emit(Glow(p.glow, charged ? 34.0f : 22.0f, 0.18f), at, 1);
    VfxSpec s = Sparks(p, 200.0f, 520.0f, 8.0f, 0.25f);
    s.direction = a;
    s.spread = 0.9f;
    fx.Emit(s, at, charged ? 14 : 7);
    if (w == WeaponKind::HeavyCrossbow) {
        Wave(fx, at, 4.0f, charged ? 60.0f : 38.0f, p.light, 8.0f, 0.18f, VfxLayer::Top, a, 1.6f);
        VfxSpec puff = DustCloud(Color{230, 236, 246, 255}, 9.0f, 80.0f, 0.4f);
        puff.direction = a + kPi;
        puff.spread = 1.2f;
        puff.layer = VfxLayer::Over;
        fx.Emit(puff, at, 3);
    } else {
        fx.Emit(Twinkle(p, 10.0f, 0.4f), at, charged ? 8 : 4);
        if (w == WeaponKind::CrystalLauncher) {
            VfxSpec smoke = DustCloud(Color{190, 180, 230, 255}, 14.0f, 110.0f, 0.6f);
            smoke.direction = a + kPi;
            smoke.spread = 1.0f;
            smoke.layer = VfxLayer::Over;
            fx.Emit(smoke, at, charged ? 9 : 5);
            // A prism flash: a cone of glitter in four crystal colours, shards spat forward, a bright ring.
            for (int i = 0; i < 4; ++i) {
                VfxSpec g = Prism(i, charged ? 12.0f : 9.0f, 120.0f, charged ? 460.0f : 340.0f, 0.45f);
                g.direction = a;
                g.spread = 0.8f;
                fx.Emit(g, at, charged ? 6 : 4);
            }
            for (int i = 0; i < 3; ++i) {
                VfxSpec sh = Shards(i, charged ? 9.0f : 7.0f, 120.0f, 300.0f, 0.5f);
                sh.direction = a;
                sh.spread = 1.0f;
                fx.Emit(sh, at, charged ? 3 : 2);
            }
            Wave(fx, at, 4.0f, charged ? 70.0f : 46.0f, kPrism[0], 7.0f, 0.22f, VfxLayer::Top, a, 1.9f);
            fx.Emit(Glow(kPrism[1], charged ? 30.0f : 20.0f, 0.2f), at, 1);
        }
    }
}

void Trail(EffectsSystem& fx, WeaponKind w, int kind, bool charged, Vector2 at, Vector2 velocity, float dt, float& acc, int variant) {
    const Palette p = Of(w, variant);
    const float a = std::atan2(velocity.y, velocity.x);
    switch (kind) {
        case 0: {  // bolt: a thin energy streak
            VfxSpec s = Sparks(p, 20.0f, 80.0f, charged ? 8.0f : 6.0f, 0.22f);
            s.direction = a + kPi;
            s.spread = 0.3f;
            fx.EmitRate(s, at, charged ? 70.0f : 45.0f, dt, acc);
            break;
        }
        case 1: {  // arcane / element orb: twinkles, a spiral of sparks shed behind, a soft wake
            VfxSpec m = Twinkle(p, charged ? 11.0f : 8.0f, 0.45f);
            m.spawnRadius = charged ? 14.0f : 9.0f;
            fx.EmitRate(m, at, charged ? 70.0f : 46.0f, dt, acc);
            if (fx.RandomUnit() < dt * 40.0f) {  // sparks peeling off in a spiral (polish 2026-12-21)
                VfxSpec sp = Sparks(p, 60.0f, 160.0f, charged ? 7.0f : 5.5f, 0.32f);
                sp.direction = a + kPi + std::sin(fx.RandomUnit() * 40.0f) * 1.2f;
                sp.spread = 0.5f;
                fx.Emit(sp, at, 1);
            }
            if (fx.RandomUnit() < dt * 22.0f) {
                VfxSpec wake = Glow(p.mid, charged ? 18.0f : 12.0f, 0.35f);
                wake.alpha0 = 0.35f;
                wake.essential = false;
                fx.Emit(wake, at, 1);
            }
            if (w == WeaponKind::ElemenStaff && fx.RandomUnit() < dt * (charged ? 30.0f : 14.0f)) {
                switch (variant) {  // a touch of the element itself
                    case 0: bossvfx::Leaves(fx, at, 8.0f, 1, a + kPi, 1.2f); break;
                    case 1: bossvfx::Flames(fx, at, 6.0f, 1); break;
                    case 2: bossvfx::Snow(fx, at, 8.0f, 1, a + kPi, 1.0f); break;
                    case 3: bossvfx::Bubbles(fx, at, 8.0f, 1); break;
                    case 4: bossvfx::RockChips(fx, at, 1, 90.0f, a + kPi, 1.0f); break;
                    case 5: vfx::kit::Forks(fx, at, 1, charged ? 60.0f : 38.0f, 2.4f, VfxRamp::StaffVolt, 0.14f); break;
                    default: bossvfx::Venom(fx, at, 8.0f, 1); break;
                }
            }
            break;
        }
        case 2: {  // crystal shell: a prismatic comet tail, glitter and crystals breaking off
            const int k = static_cast<int>(fx.RandomUnit() * 4.0f);
            VfxSpec m = Prism(k, charged ? 13.0f : 10.0f, 10.0f, 70.0f, 0.6f);
            m.spawnRadius = charged ? 18.0f : 13.0f;
            m.direction = a + kPi;
            m.spread = 1.2f;
            fx.EmitRate(m, at, charged ? 110.0f : 75.0f, dt, acc);
            if (fx.RandomUnit() < dt * 30.0f) {
                VfxSpec tail = Glow(kPrism[k], charged ? 16.0f : 12.0f, 0.3f);
                tail.alpha0 = 0.5f;
                tail.essential = false;
                fx.Emit(tail, at, 1);
            }
            if (fx.RandomUnit() < dt * 18.0f) {
                VfxSpec sh = Shards(k, charged ? 7.0f : 6.0f, 30.0f, 110.0f, 0.55f);
                sh.direction = a + kPi;
                sh.spread = 1.6f;
                fx.Emit(sh, at, 1);
            }
            break;
        }
        case 3: {  // crystal spark of the cluster: a firework star's tail of glitter in its prism colour
            VfxSpec s = Prism(variant, charged ? 8.0f : 6.5f, 5.0f, 40.0f, 0.35f);
            s.direction = a + kPi;
            s.spread = 0.5f;
            s.gravity = 60.0f;
            fx.EmitRate(s, at, charged ? 90.0f : 70.0f, dt, acc);
            break;
        }
        case 4: {  // sword wave / Astral Wave: sparks shed along its width
            if (w == WeaponKind::StarfallGlaive) {  // crystals and gold stars tumbling behind the arc
                const Vector2 side{-std::sin(a), std::cos(a)};
                const Vector2 q = Add(at, Scale(side, (fx.RandomUnit() - 0.5f) * 190.0f));
                if (fx.RandomUnit() < dt * 26.0f) {
                    VfxSpec c = Crystals(w, 9.0f, 30.0f, 120.0f, 0.55f);
                    c.gravity = 60.0f;
                    fx.Emit(c, q, 1);
                }
                if (fx.RandomUnit() < dt * 40.0f) fx.Emit(Twinkle(kStarGold, 10.0f, 0.5f), q, 1);
            }
            VfxSpec s = Sparks(Of(w), 40.0f, 140.0f, 8.0f, 0.3f);
            s.direction = a + kPi;
            s.spread = 2.4f;
            s.spawnRadius = 30.0f;
            fx.EmitRate(s, at, 80.0f, dt, acc);
            break;
        }
        default: break;
    }
}

void Explode(EffectsSystem& fx, WeaponKind w, Vector2 at, float radius, bool charged) {
    const Palette p = Of(w);
    VfxSpec flash = Glow(p.light, radius * 0.5f, 0.16f);
    flash.alpha0 = 0.45f;
    fx.Emit(flash, at, 1);
    VfxSpec bloom = Glow(p.glow, radius * (charged ? 0.9f : 0.75f), 0.4f);
    bloom.alpha0 = 0.35f;
    fx.Emit(bloom, at, 1);
    Wave(fx, at, radius * 0.15f, radius, p.glow, charged ? 26.0f : 18.0f, charged ? 0.5f : 0.35f, VfxLayer::Top);
    Wave(fx, at, radius * 0.1f, radius * 0.7f, p.light, 10.0f, 0.3f, VfxLayer::Top);
    VfxSpec s = Sparks(p, 200.0f, charged ? 700.0f : 480.0f, 9.0f, 0.45f);
    fx.Emit(s, at, charged ? 34 : 18);
    VfxSpec t = Twinkle(p, 12.0f, 0.7f);
    t.speedMax = radius * 1.4f;
    t.spawnRadius = radius * 0.3f;
    fx.Emit(t, at, charged ? 20 : 10);
    if (w == WeaponKind::CrystalLauncher) {
        // Rework 2026-12-21 (owner): no crystals rising from the ground. A firework shell: a white core flash, a
        // peony of sharp prism streaks thrown out round, glitter that hangs and falls; the crystal sparks it scatters
        // (GameSession::CrystalSpark) then burst one after another.
        VfxSpec core = Glow(WHITE, radius * 0.4f, 0.14f);
        core.alpha0 = 0.95f;
        fx.Emit(core, at, 1);
        for (int i = 0; i < 4; ++i) {
            VfxSpec bloom = Glow(kPrism[i], radius * (0.5f + 0.12f * static_cast<float>(i)), 0.35f + 0.05f * static_cast<float>(i));
            bloom.alpha0 = 0.3f;
            fx.Emit(bloom, Add(at, Scale(FromAngle(static_cast<float>(i) * 1.6f), radius * 0.1f)), 1);
            VfxSpec streak = Sparks(Palette{kPrism[(i + 1) & 3], kPrism[i], WHITE, kPrism[i]}, radius * 1.6f,
                                    radius * (charged ? 3.6f : 3.0f), charged ? 11.0f : 9.0f, 0.55f);
            streak.drag = 4.0f;
            streak.stretch = 0.012f;
            streak.gravity = 90.0f;
            streak.essential = i < 2;
            fx.Emit(streak, at, charged ? 16 : 10);
            fx.Emit(Prism(i, charged ? 13.0f : 10.0f, 90.0f, radius * (charged ? 2.4f : 1.9f), 0.75f), at, charged ? 10 : 6);
            VfxSpec hang = Prism(i, 7.0f, 8.0f, radius * 0.6f, charged ? 1.6f : 1.2f);  // glitter that lingers, then drifts down
            hang.spawnRadius = radius * 0.8f;
            hang.gravity = 40.0f;
            fx.Emit(hang, at, charged ? 9 : 5);
            fx.Emit(Shards(i, charged ? 9.0f : 7.0f, 200.0f, charged ? 560.0f : 420.0f, 0.6f), at, charged ? 3 : 2);
        }
        Wave(fx, at, radius * 0.2f, radius * 1.15f, kPrism[1], charged ? 14.0f : 10.0f, 0.4f, VfxLayer::Top);
        Wave(fx, at, radius * 0.1f, radius * 0.8f, WHITE, 6.0f, 0.25f, VfxLayer::Top);
        Mark(fx, VfxSprite::Scorch, at, radius * 0.45f, Color{150, 130, 220, 255}, charged ? 2.0f : 1.4f, fx.RandomUnit() * 6.28f);
    } else if (w == WeaponKind::ArcaneStaff) {
        // Arcane (polish 2026-12-21): a rune scorch, two counter-turning arcs of light, a star of violet streaks
        // and motes spiralling up.
        Mark(fx, VfxSprite::Scorch, at, radius * 0.6f, Color{120, 70, 200, 255}, charged ? 2.5f : 1.5f, fx.RandomUnit() * 6.28f);
        const float turn = fx.RandomUnit() * 6.28f;
        for (int i = 0; i < 3; ++i) {
            const float c = turn + static_cast<float>(i) * 2.094f;
            Wave(fx, at, radius * 0.35f, radius * 0.95f, p.glow, charged ? 12.0f : 9.0f, 0.4f, VfxLayer::Top, c, 1.1f);
            Wave(fx, at, radius * 0.6f, radius * 0.2f, p.light, 6.0f, 0.35f, VfxLayer::Top, c + 1.05f, 0.8f);
        }
        VfxSpec star = Sparks(p, radius * 1.4f, radius * (charged ? 3.0f : 2.4f), charged ? 10.0f : 8.0f, 0.4f);
        star.stretch = 0.01f;
        star.drag = 4.5f;
        for (int i = 0; i < 8; ++i) {  // eight rays
            star.direction = turn + static_cast<float>(i) * kPi * 0.25f;
            star.spread = 0.12f;
            fx.Emit(star, at, charged ? 3 : 2);
        }
        VfxSpec rise = Twinkle(p, 9.0f, 1.0f);
        rise.gravity = -140.0f;
        rise.spawnRadius = radius * 0.6f;
        fx.Emit(rise, at, charged ? 18 : 9);
    }
    VfxSpec dust = DustCloud(Color{210, 200, 230, 255}, 18.0f, radius * 1.2f, 0.7f);
    dust.spawnRadius = radius * 0.2f;
    fx.Emit(dust, at, charged ? 12 : 6);
}

void Field(EffectsSystem& fx, Vector2 at, float radius, float dt, float& acc) {
    const Palette p = Of(WeaponKind::ArcaneStaff);
    VfxSpec m = Twinkle(p, 9.0f, 0.8f);
    m.spawnRadius = radius;
    m.gravity = -90.0f;
    m.speedMax = 30.0f;
    fx.EmitRate(m, at, 50.0f, dt, acc);
    if (fx.RandomUnit() < dt * 2.5f) Wave(fx, at, radius * 0.3f, radius, p.mid, 10.0f, 0.5f, VfxLayer::Under);
    if (fx.RandomUnit() < dt * 6.0f) {  // little arcane flares popping inside the field
        VfxSpec f = Glow(p.glow, 14.0f, 0.3f);
        f.alpha0 = 0.5f;
        f.spawnRadius = radius * 0.8f;
        f.essential = false;
        fx.Emit(f, at, 1);
    }
}

void Dash(EffectsSystem& fx, WeaponKind w, Vector2 at, Vector2 dir, float dt, float& acc) {
    const Palette p = Of(w);
    VfxSpec s = Sparks(p, 30.0f, 120.0f, 8.0f, 0.3f);
    s.direction = std::atan2(dir.y, dir.x) + kPi;
    s.spread = 0.8f;
    s.spawnRadius = 18.0f;
    fx.EmitRate(s, at, 90.0f, dt, acc);
    if (fx.RandomUnit() < dt * 20.0f) {
        VfxSpec ghost = Glow(w == WeaponKind::DualDaggers ? p.glow : p.mid, 26.0f, 0.25f);
        ghost.alpha0 = 0.45f;
        ghost.layer = VfxLayer::Under;
        fx.Emit(ghost, at, 1);
    }
}

void Charge(EffectsSystem& fx, WeaponKind w, Vector2 at, float level, float dt, float& acc, int variant) {
    const Palette p = Of(w, variant);
    VfxSpec m = Twinkle(p, 6.0f + 4.0f * level, 0.4f);
    m.spawnRadius = 46.0f;
    m.speedMin = 10.0f;
    m.speedMax = 40.0f;
    fx.EmitRate(m, at, 14.0f + 26.0f * level, dt, acc);
    if (w == WeaponKind::Warhammer && fx.RandomUnit() < dt * (6.0f + 18.0f * level)) {  // the ground feels the weight: grit jumps off it
        vfx::kit::Throw(fx, vfx::kit::Around(fx, at, 74.0f, 0.4f), 1, vfx::kit::Matter::Stone, VfxRamp::RhinoStone, {3.0f + 2.0f * level, 14.0f, 120.0f + 130.0f * level, 0.0f, 6.28f, 0.0f, 0.7f});
    }
}

void ChargeReady(EffectsSystem& fx, WeaponKind w, Vector2 at, int variant) {
    const Palette p = Of(w, variant);
    Wave(fx, at, 60.0f, 12.0f, p.glow, 10.0f, 0.25f, VfxLayer::Top);
    fx.Emit(Glow(p.glow, 40.0f, 0.25f), at, 1);
    fx.Emit(Twinkle(p, 11.0f, 0.5f), at, 8);
}

void CrystalPop(EffectsSystem& fx, Vector2 at, int color, bool charged) {
    // A firework star bursting: flash, a sphere of sharp streaks in its colour that slow and droop, then a
    // crackle of white glitter a beat later.
    const Color c = kPrism[color & 3];
    const Color c2 = kPrism[(color + 1) & 3];
    VfxSpec flash = Glow(WHITE, charged ? 34.0f : 26.0f, 0.12f);
    flash.alpha0 = 0.9f;
    fx.Emit(flash, at, 1);
    VfxSpec halo = Glow(c, charged ? 60.0f : 46.0f, 0.3f);
    halo.alpha0 = 0.4f;
    fx.Emit(halo, at, 1);
    VfxSpec streak = Sparks(Palette{c2, c, WHITE, c}, 260.0f, charged ? 520.0f : 430.0f, charged ? 8.0f : 7.0f, 0.5f);
    streak.drag = 4.2f;
    streak.stretch = 0.014f;
    streak.gravity = 120.0f;
    streak.essential = true;
    fx.Emit(streak, at, charged ? 22 : 16);
    fx.Emit(Prism(color, 7.0f, 60.0f, 220.0f, 0.6f), at, charged ? 8 : 5);
    Wave(fx, at, 6.0f, charged ? 80.0f : 64.0f, c, 6.0f, 0.22f, VfxLayer::Top);
    fx.SetEmitDelay(0.14f);  // the crackle
    VfxSpec crackle = Twinkle(Palette{c, WHITE, WHITE, c}, 6.0f, 0.3f);
    crackle.color0 = WHITE;
    crackle.spawnRadius = charged ? 60.0f : 48.0f;
    crackle.speedMin = 5.0f;
    crackle.speedMax = 30.0f;
    crackle.gravity = 50.0f;
    fx.Emit(crackle, at, charged ? 12 : 8);
    fx.SetEmitDelay(0.0f);
}

void ElemenAura(EffectsSystem& fx, int element, Vector2 at, float dt, float& acc) {
    // Round the player while the ElemenStaff is in hand: motes of the element orbiting low, plus its own touch.
    const Palette p = Of(WeaponKind::ElemenStaff, element);
    VfxSpec m = Twinkle(p, 6.0f, 0.9f);
    m.spawnRadius = 46.0f;
    m.speedMin = 8.0f;
    m.speedMax = 26.0f;
    m.gravity = -45.0f;
    m.essential = false;
    fx.EmitRate(m, at, 12.0f, dt, acc);
    const float roll = fx.RandomUnit();
    const Vector2 q = Add(at, Scale(FromAngle(fx.RandomUnit() * 6.28f), 26.0f + 22.0f * fx.RandomUnit()));
    switch (element) {
        case 0: if (roll < dt * 3.0f) bossvfx::Leaves(fx, q, 6.0f, 1); break;
        case 1: if (roll < dt * 5.0f) bossvfx::Cinders(fx, q, 6.0f, 1); break;
        case 2: if (roll < dt * 5.0f) bossvfx::Snow(fx, q, 6.0f, 1); break;
        case 3: if (roll < dt * 4.0f) bossvfx::Bubbles(fx, q, 6.0f, 1); break;
        case 4: if (roll < dt * 3.0f) bossvfx::Dust(fx, q, 8.0f, 1); break;
        case 5: if (roll < dt * 6.0f) { VfxSpec z = Sparks(p, 60.0f, 160.0f, 5.0f, 0.16f); z.essential = false; fx.Emit(z, q, 2); } break;
        default: if (roll < dt * 4.0f) bossvfx::Venom(fx, q, 6.0f, 1); break;
    }
}

void Resonance(EffectsSystem& fx, Vector2 at, bool full) {
    const Palette p = Of(WeaponKind::StarfallGlaive);
    VfxSpec m = Twinkle(p, full ? 12.0f : 8.0f, full ? 0.8f : 0.5f);
    m.spawnRadius = 40.0f;
    m.gravity = -120.0f;
    fx.Emit(m, at, full ? 12 : 3);
    if (!full) return;
    fx.Emit(Twinkle(kStarGold, 14.0f, 0.8f), at, 6);
    Wave(fx, at, 78.0f, 20.0f, p.glow, 10.0f, 0.28f, VfxLayer::Top);  // drawn in: the core is full
    VfxSpec g = Glow(p.glow, 54.0f, 0.35f);
    g.alpha0 = 0.4f;
    fx.Emit(g, at, 1);
}

void AstralWave(EffectsSystem& fx, Vector2 at, Vector2 dir) {
    const Palette p = Of(WeaponKind::StarfallGlaive);
    const float a = std::atan2(dir.y, dir.x);
    VfxSpec g = Glow(p.glow, 60.0f, 0.22f);
    g.alpha0 = 0.5f;
    fx.Emit(g, at, 1);
    VfxSpec s = Sparks(p, 260.0f, 620.0f, 10.0f, 0.35f);
    s.direction = a;
    s.spread = 1.8f;
    fx.Emit(s, at, 16);
    s = Sparks(kStarGold, 220.0f, 480.0f, 8.0f, 0.35f);
    s.direction = a;
    s.spread = 2.2f;
    fx.Emit(s, at, 8);
    VfxSpec c = Crystals(WeaponKind::StarfallGlaive, 11.0f, 160.0f, 380.0f, 0.6f);
    c.direction = a;
    c.spread = 1.6f;
    fx.Emit(c, at, 7);
}

void NovaGather(EffectsSystem& fx, Vector2 at, float radius, float seconds) {
    const Palette p = Of(WeaponKind::StarfallGlaive);
    // Light runs in along the ground, then stars fall into the circle one after another until the burst.
    Wave(fx, at, radius * 0.8f, 40.0f, p.glow, 9.0f, 0.5f);
    VfxSpec fall = Sparks(kStarGold, 1250.0f, 1250.0f, 13.0f, 0.2f);
    fall.lifeMin = fall.lifeMax;
    fall.drag = 0.0f;
    fall.stretch = 0.012f;
    fall.direction = 1.9f;  // down and a little to the left, like a meteor shower
    fall.spread = 0.0f;
    const Vector2 path = Scale(FromAngle(fall.direction), 1250.0f * fall.lifeMax);
    for (int i = 0; i < 9; ++i) {
        const float when = 0.12f + (seconds - 0.36f) * static_cast<float>(i) / 8.0f;
        const Vector2 land = Add(at, Scale(FromAngle(static_cast<float>(i) * 2.4f), radius * (0.3f + 0.5f * fx.RandomUnit())));
        fx.SetEmitDelay(when);
        fx.Emit(fall, Sub(land, path), 1);
        fx.SetEmitDelay(when + fall.lifeMax);
        VfxSpec g = Glow(i % 2 == 0 ? p.glow : kStarGold.glow, 24.0f, 0.22f);
        fx.Emit(g, land, 1);
        fx.Emit(Twinkle(i % 2 == 0 ? p : kStarGold, 12.0f, 0.45f), land, 4);
    }
    // The last breath before the burst: every light near is pulled into the blade.
    constexpr float kPull = 0.17f;
    for (int i = 0; i < 34; ++i) {
        const float a = (static_cast<float>(i) + fx.RandomUnit()) * 2.0f * kPi / 34.0f, from = radius * (0.45f + 0.5f * fx.RandomUnit());
        VfxSpec in = Sparks(i % 3 == 1 ? kStarGold : p, (from - 30.0f) / kPull, (from - 30.0f) / kPull, 11.0f, kPull);
        in.lifeMin = in.lifeMax;
        in.drag = 0.0f;
        in.spread = 0.0f;
        in.alpha0 = 0.2f;
        in.alpha1 = in.alpha2 = 1.0f;
        fx.SetEmitDelay(std::max(0.0f, seconds - kPull));
        fx.Emit(in, Add(at, Scale(FromAngle(a), from)), 1, a + kPi);
    }
    fx.SetEmitDelay(0.0f);
}

Color Soil(Biome biome) {
    switch (biome) {
        case Biome::FrozenTundra: return {146, 168, 198, 255};
        case Biome::ShadowWoods: return {82, 64, 92, 255};
        case Biome::GoldenDunes: return {186, 134, 80, 255};
        case Biome::AzureCoast: return {190, 158, 106, 255};
        case Biome::InfernoHighlands: return {78, 60, 60, 255};
        default: return {126, 90, 60, 255};
    }
}

// Starfall Nova bursts (reworked 2026-12-22: a dying star, no crystal). The broken ground and the shells and rays of
// light are drawn by render/NovaRenderer.cpp; here are its particles, in beats: burst, star chain, comets, stardust.
void Nova(EffectsSystem& fx, Vector2 at, float radius, Color soil, bool ground) {
    const Palette p = Of(WeaponKind::StarfallGlaive);
    constexpr Palette violet{{44, 30, 120, 255}, {126, 92, 255, 255}, {226, 214, 255, 255}, {150, 116, 255, 255}};
    const Palette* tones[3] = {&p, &kStarGold, &violet};
    auto ring = [&](float a, float r) { return Add(at, Scale(FromAngle(a), radius * r)); };
    Wave(fx, at, radius * 0.2f, radius * 1.15f, p.light, 5.0f, 0.4f, VfxLayer::Under);  // bends the picture as it passes

    // Beat 1, the burst. Clouds of star matter roll outwards: dark ones low, bright ones above them.
    VfxSpec cloud;
    cloud.sprite = VfxSprite::Smoke;
    cloud.drag = 3.4f;
    cloud.spinMin = 0.3f;
    cloud.spinMax = 1.6f;
    cloud.sizeEnd = 1.7f;
    cloud.popIn = 0.18f;
    cloud.spread = 0.5f;
    struct Matter { int count; float from, size, speed, life, alpha; Color hot, cool; VfxLayer layer; bool add; };
    const Matter kMatter[4] = {
        {20, 0.26f, 58.0f, 760.0f, 1.25f, 0.62f, {70, 58, 180, 255}, {24, 20, 70, 255}, VfxLayer::Under, false},
        {18, 0.22f, 44.0f, 900.0f, 0.95f, 0.55f, {110, 190, 255, 255}, {40, 70, 190, 255}, VfxLayer::Under, false},
        {14, 0.32f, 34.0f, 1050.0f, 0.70f, 0.36f, {210, 250, 255, 255}, {60, 150, 255, 255}, VfxLayer::Over, true},
        {9, 0.30f, 30.0f, 760.0f, 0.65f, 0.34f, {255, 232, 170, 255}, {220, 130, 40, 255}, VfxLayer::Over, true},
    };
    for (const Matter& m : kMatter) {
        cloud.layer = m.layer;
        cloud.blend = m.add ? VfxBlend::Additive : VfxBlend::Alpha;
        cloud.color0 = m.hot;
        cloud.color1 = gfx::Mix(m.hot, m.cool, 0.6f);
        cloud.color2 = m.cool;
        cloud.alpha0 = m.alpha;
        cloud.alpha1 = m.alpha * 0.7f;
        cloud.sizeMin = m.size * 0.5f;
        cloud.sizeMax = m.size;
        cloud.speedMin = m.speed * 0.35f;
        cloud.speedMax = m.speed;
        cloud.lifeMin = m.life * 0.6f;
        cloud.lifeMax = m.life;
        for (int i = 0; i < m.count; ++i) {
            const float a = (static_cast<float>(i) + fx.RandomUnit()) * 2.0f * kPi / static_cast<float>(m.count);
            fx.Emit(cloud, ring(a, m.from), 1, a);
        }
    }
    // Three depths of sparks: long needles, tumbling stars, fine glitter that hangs in the air.
    for (int i = 0; i < 60; ++i) {
        const float a = (static_cast<float>(i) + fx.RandomUnit()) * 2.0f * kPi / 60.0f;
        const Palette& tone = *tones[i % 4 == 1 ? 1 : i % 4 == 3 ? 2 : 0];
        VfxSpec s = Sparks(tone, 620.0f, 1500.0f, 13.0f, 0.55f);
        s.spread = 0.08f;
        fx.Emit(s, ring(a, 0.24f + 0.16f * fx.RandomUnit()), 1, a);
        VfxSpec star = Twinkle(tone, 15.0f, 0.95f);
        star.speedMin = 220.0f;
        star.speedMax = 980.0f;
        star.drag = 2.8f;
        star.spread = 0.3f;
        fx.Emit(star, ring(a, 0.20f + 0.2f * fx.RandomUnit()), 1, a);
        VfxSpec dust = Twinkle(tone, 6.5f, 1.7f);
        dust.speedMin = 120.0f;
        dust.speedMax = 1150.0f;
        dust.drag = 3.6f;
        dust.gravity = 16.0f;
        dust.spread = 0.5f;
        fx.Emit(dust, ring(a, 0.18f + 0.2f * fx.RandomUnit()), 3, a);
    }
    // What the blow tears out of the ground - or out of the water.
    if (ground) {
        VfxSpec rock = Rocks(13.0f, 260.0f, 760.0f, 1.0f);
        rock.color0 = rock.color1 = rock.color2 = gfx::Mix(soil, WHITE, 0.30f);
        rock.spread = 0.6f;
        VfxSpec clod = Rocks(24.0f, 160.0f, 430.0f, 0.95f);
        clod.color0 = clod.color1 = clod.color2 = gfx::Mix(soil, WHITE, 0.18f);
        clod.spread = 0.5f;
        VfxSpec dirt = DustCloud(gfx::Mix(soil, WHITE, 0.35f), 40.0f, 560.0f, 1.3f);
        dirt.spread = 0.5f;
        for (int i = 0; i < 26; ++i) {
            const float a = (static_cast<float>(i) + fx.RandomUnit()) * 2.0f * kPi / 26.0f;
            const Vector2 from = ring(a, 0.18f + 0.30f * fx.RandomUnit());
            // Thrown up as much as out: aim a little above the outward direction.
            const Vector2 up = Add(FromAngle(a), Vector2{0.0f, -0.75f});
            fx.Emit(rock, from, 2, std::atan2(up.y, up.x));
            if (i % 3 == 0) fx.Emit(clod, from, 1, std::atan2(up.y, up.x));
            fx.Emit(dirt, from, 1, a);
        }
        // The plates come down again: dust from under every edge and one last thud.
        fx.SetEmitDelay(0.62f);
        VfxSpec land = DustCloud(gfx::Mix(soil, WHITE, 0.35f), 26.0f, 150.0f, 0.9f);
        for (int i = 0; i < 16; ++i) fx.Emit(land, ring(static_cast<float>(i) * 2.4f, 0.28f + 0.3f * fx.RandomUnit()), 1);
        fx.Shake(0.16f);
    } else {
        VfxSpec drop = Sparks({{90, 170, 230, 255}, {150, 215, 250, 255}, {235, 250, 255, 255}, {200, 240, 255, 255}}, 220.0f, 760.0f, 9.0f, 0.9f);
        drop.sprite = VfxSprite::Droplet;
        drop.blend = VfxBlend::Alpha;
        drop.gravity = 620.0f;
        drop.drag = 1.0f;
        fx.Emit(drop, at, 70);
    }

    // Beat 2, a chain of small stars going off in a spiral, from the middle to the rim.
    constexpr int kStars = 13;
    for (int i = 0; i < kStars; ++i) {
        const float u = static_cast<float>(i) / static_cast<float>(kStars - 1);
        const Vector2 c = ring(static_cast<float>(i) * 2.4f + 0.4f * fx.RandomUnit(), 0.42f + 0.50f * u);
        const Palette& tone = *tones[i % 3];
        fx.SetEmitDelay(0.10f + 0.40f * u);
        VfxSpec heart = Twinkle(tone, 58.0f, 0.34f);
        heart.color0 = WHITE;
        heart.sizeMin = 42.0f;
        heart.lifeMin = 0.26f;
        heart.popIn = 0.25f;
        heart.sizeEnd = 0.25f;
        heart.speedMin = heart.speedMax = 0.0f;
        heart.randomAngle = false;
        heart.angle = 0.35f * (fx.RandomUnit() - 0.5f);
        heart.spinMin = heart.spinMax = 0.0f;
        heart.essential = true;
        fx.Emit(heart, c, 1);
        fx.Emit(Glow(tone.glow, 46.0f, 0.24f), c, 1);
        fx.Emit(Sparks(tone, 180.0f, 560.0f, 9.0f, 0.42f), c, 11);
        VfxSpec bits = Twinkle(tone, 8.0f, 0.9f);
        bits.speedMax = 260.0f;
        fx.Emit(bits, c, 6);
        cloud.layer = VfxLayer::Under;
        cloud.blend = VfxBlend::Alpha;
        cloud.color0 = tone.mid;
        cloud.color1 = tone.dark;
        cloud.color2 = Color{24, 20, 70, 255};
        cloud.alpha0 = 0.45f;
        cloud.alpha1 = 0.30f;
        cloud.sizeMin = 14.0f;
        cloud.sizeMax = 26.0f;
        cloud.speedMin = 30.0f;
        cloud.speedMax = 130.0f;
        cloud.lifeMin = 0.5f;
        cloud.lifeMax = 0.8f;
        cloud.spread = 2.0f * kPi;
        fx.Emit(cloud, c, 3);
        if (i % 3 == 0) fx.Shake(0.10f);
    }

    // Beat 3, comets thrown high: each climbs, bends over and comes down with a tail of light behind it.
    constexpr int kComets = 15, kTail = 13;
    for (int i = 0; i < kComets; ++i) {
        const float a = (static_cast<float>(i) + 0.8f * fx.RandomUnit()) * 2.0f * kPi / kComets;
        const float far = 0.55f + 0.55f * fx.RandomUnit(), high = 70.0f + 110.0f * fx.RandomUnit(), flight = 0.55f + 0.40f * fx.RandomUnit();
        const Palette& tone = *tones[i % 3];
        auto place = [&](float u) {
            const Vector2 g = ring(a, 0.12f + far * (1.0f - (1.0f - u) * (1.0f - u)));
            return Vector2{g.x, g.y - high * 4.0f * u * (1.0f - u)};
        };
        VfxSpec head = Glow(tone.glow, 15.0f, 0.30f);
        head.sizeEnd = 0.2f;
        head.alpha0 = 0.9f;
        head.essential = false;
        VfxSpec crumb = Twinkle(tone, 8.0f, 0.75f);
        crumb.gravity = 90.0f;
        for (int k = 1; k <= kTail; ++k) {
            const float u = static_cast<float>(k) / kTail;
            const Vector2 q = place(u), step = Sub(q, place(u - 1.0f / kTail));
            fx.SetEmitDelay(0.04f + flight * u);
            fx.Emit(head, q, 1);
            VfxSpec tail = Sparks(tone, 60.0f, 90.0f, 12.0f, 0.36f);
            tail.stretch = 0.02f;
            tail.spread = 0.05f;
            fx.Emit(tail, q, 1, std::atan2(step.y, step.x));
            if (k % 2 == 0) fx.Emit(crumb, q, 1);
        }
        const Vector2 end = place(1.0f);
        fx.Emit(Glow(tone.glow, 26.0f, 0.22f), end, 1);
        fx.Emit(Sparks(tone, 120.0f, 380.0f, 7.0f, 0.34f), end, 7);
        fx.Emit(Twinkle(tone, 10.0f, 0.7f), end, 3);
    }

    // Beat 4, stardust: it seeps out of the broken ground and drifts up for a while.
    for (int i = 0; i < 26; ++i) {
        VfxSpec mote = Twinkle(*tones[i % 5 == 4 ? 1 : i % 5 == 2 ? 2 : 0], 9.0f, 1.8f);
        mote.gravity = -46.0f;
        mote.speedMax = 26.0f;
        mote.drag = 0.8f;
        mote.alpha0 = 0.0f;
        fx.SetEmitDelay(0.35f + 0.10f * static_cast<float>(i));
        fx.Emit(mote, ring(fx.RandomUnit() * 2.0f * kPi, 0.62f * std::sqrt(fx.RandomUnit())), 2);
    }
    fx.SetEmitDelay(0.0f);
}

}  // namespace weaponvfx
}  // namespace elymon
