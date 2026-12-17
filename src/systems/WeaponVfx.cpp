// Weapon Expansion (2026-12-15): effects of the seven Shop weapons. Energy is flat colour with a thin additive glow
// (no ink, ART_DIRECTION 9c); rock and crystal debris are the inked solid sprites. Shot kinds follow
// GameSession::ShotKind: 0 Bolt, 1 Orb, 2 Shell, 3 Shard, 4 Wave, 5 Field.
#include "systems/WeaponVfx.h"

#include <cmath>

#include "core/MathUtils.h"
#include "systems/EffectsSystem.h"

namespace elymon {
namespace weaponvfx {

using namespace elymon::math;

Palette Of(WeaponKind w) {
    switch (w) {
        case WeaponKind::HeavyCrossbow: return {{40, 80, 170, 255}, {110, 180, 255, 255}, {220, 240, 255, 255}, {150, 210, 255, 255}};
        case WeaponKind::ArcaneStaff: return {{70, 30, 140, 255}, {160, 90, 255, 255}, {236, 214, 255, 255}, {190, 130, 255, 255}};
        case WeaponKind::CrystalLauncher: return {{60, 40, 150, 255}, {110, 200, 255, 255}, {230, 250, 255, 255}, {200, 140, 255, 255}};
        case WeaponKind::Greatsword: return {{40, 90, 180, 255}, {110, 180, 255, 255}, {235, 245, 255, 255}, {140, 200, 255, 255}};
        case WeaponKind::DualDaggers: return {{90, 30, 140, 255}, {190, 100, 255, 255}, {255, 200, 240, 255}, {255, 110, 210, 255}};
        case WeaponKind::Warhammer: return {{140, 80, 20, 255}, {255, 180, 60, 255}, {255, 240, 190, 255}, {255, 200, 90, 255}};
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

void Slam(EffectsSystem& fx, Vector2 at, float radius, bool charged) {
    const Palette p = Of(WeaponKind::Warhammer);
    // Cracked ground, a golden shock ring, rock chunks and dust, golden sparks.
    Mark(fx, VfxSprite::EarthCracks, at, radius * (charged ? 0.6f : 0.7f), Color{90, 70, 50, 255}, charged ? 4.0f : 2.4f,
         fx.RandomUnit() * 6.28f);
    Wave(fx, at, radius * 0.2f, radius * 1.05f, p.glow, charged ? 22.0f : 16.0f, charged ? 0.45f : 0.3f);
    if (charged) Wave(fx, at, radius * 0.1f, radius * 0.7f, p.mid, 12.0f, 0.35f);
    VfxSpec rocks = Rocks(charged ? 13.0f : 11.0f, 160.0f, charged ? 480.0f : 360.0f, 0.9f);
    rocks.spawnRadius = radius * 0.3f;
    fx.Emit(rocks, at, charged ? 14 : 9);
    VfxSpec chunk;
    chunk.sprite = VfxSprite::RockShard;
    chunk.layer = VfxLayer::Over;
    chunk.sizeMin = 8.0f;
    chunk.sizeMax = charged ? 18.0f : 13.0f;
    chunk.speedMin = 120.0f;
    chunk.speedMax = charged ? 420.0f : 280.0f;
    chunk.gravity = 480.0f;
    chunk.lifeMin = 0.5f;
    chunk.lifeMax = 0.9f;
    chunk.spinMin = -6.0f;
    chunk.spinMax = 6.0f;
    chunk.alpha2 = 0.5f;
    fx.Emit(chunk, at, charged ? 10 : 4);
    VfxSpec dust = DustCloud(Color{200, 184, 156, 255}, charged ? 34.0f : 24.0f, charged ? 260.0f : 170.0f, 0.9f);
    dust.spawnRadius = radius * 0.3f;
    dust.essential = true;
    fx.Emit(dust, at, charged ? 18 : 9);
    VfxSpec sp = Sparks(p, 180.0f, charged ? 480.0f : 360.0f, 7.0f, 0.35f);
    fx.Emit(sp, at, charged ? 16 : 10);
    VfxSpec flash = Glow(p.glow, charged ? 70.0f : 50.0f, 0.2f);
    flash.alpha0 = 0.45f;
    fx.Emit(flash, at, 1);
    if (charged) {
        // Earth spikes bursting up round the heart, as in the reference sheet.
        VfxSpec spike;
        spike.sprite = VfxSprite::StoneSpike;
        spike.layer = VfxLayer::Over;
        spike.randomAngle = false;
        spike.sizeMin = 18.0f;
        spike.sizeMax = 30.0f;
        spike.popIn = 0.25f;
        spike.speedMin = spike.speedMax = 0.0f;
        spike.lifeMin = 0.7f;
        spike.lifeMax = 1.0f;
        spike.alpha1 = 1.0f;
        spike.alpha2 = 0.0f;
        spike.sizeEnd = 0.8f;
        for (int i = 0; i < 8; ++i) {
            const float a = static_cast<float>(i) * kPi / 4.0f + 0.2f;
            spike.delay = 0.03f * static_cast<float>(i % 4);
            fx.Emit(spike, Add(at, Scale(FromAngle(a), radius * (0.45f + 0.2f * fx.RandomUnit()))), 1);
        }
    }
}

void Hit(EffectsSystem& fx, WeaponKind w, Vector2 at, Vector2 dir, bool crit, bool heavy) {
    const Palette p = Of(w);
    const float a = std::atan2(dir.y, dir.x);
    VfxSpec s = Sparks(p, 150.0f, heavy ? 480.0f : 340.0f, crit ? 10.0f : 7.5f, 0.3f);
    s.direction = a;
    s.spread = 1.6f;
    s.essential = true;
    fx.Emit(s, at, crit ? 12 : (heavy ? 10 : 6));
    fx.Emit(Glow(crit ? Color{255, 220, 120, 255} : p.glow, heavy ? 26.0f : 18.0f, 0.16f), at, 1);
    if (crit) Wave(fx, at, 6.0f, 46.0f, Color{255, 220, 130, 255}, 8.0f, 0.2f, VfxLayer::Top);
    if (w == WeaponKind::CrystalLauncher || w == WeaponKind::ArcaneStaff) fx.Emit(Crystals(w, 7.0f, 90.0f, 240.0f, 0.5f), at, 3);
    if (w == WeaponKind::Warhammer) fx.Emit(Rocks(8.0f, 80.0f, 220.0f, 0.5f), at, 3);
}

void Muzzle(EffectsSystem& fx, WeaponKind w, Vector2 at, Vector2 dir, bool charged) {
    const Palette p = Of(w);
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
            fx.Emit(smoke, at, charged ? 7 : 4);
            fx.Emit(Crystals(w, 6.0f, 60.0f, 180.0f, 0.4f), at, 3);
        }
    }
}

void Trail(EffectsSystem& fx, WeaponKind w, int kind, bool charged, Vector2 at, Vector2 velocity, float dt, float& acc) {
    const Palette p = Of(w);
    const float a = std::atan2(velocity.y, velocity.x);
    switch (kind) {
        case 0: {  // bolt: a thin energy streak
            VfxSpec s = Sparks(p, 20.0f, 80.0f, charged ? 8.0f : 6.0f, 0.22f);
            s.direction = a + kPi;
            s.spread = 0.3f;
            fx.EmitRate(s, at, charged ? 70.0f : 45.0f, dt, acc);
            break;
        }
        case 1: {  // arcane orb: violet motes and twinkles
            VfxSpec m = Twinkle(p, charged ? 11.0f : 8.0f, 0.45f);
            m.spawnRadius = charged ? 14.0f : 9.0f;
            fx.EmitRate(m, at, charged ? 60.0f : 38.0f, dt, acc);
            break;
        }
        case 2: {  // crystal shell: glints and small crystals breaking off
            VfxSpec m = Twinkle(p, charged ? 12.0f : 9.0f, 0.5f);
            m.spawnRadius = charged ? 16.0f : 12.0f;
            fx.EmitRate(m, at, charged ? 55.0f : 36.0f, dt, acc);
            if (fx.RandomUnit() < dt * 8.0f) fx.Emit(Crystals(w, 6.0f, 30.0f, 90.0f, 0.45f), at, 1);
            break;
        }
        case 3: {  // shard
            VfxSpec s = Sparks(p, 10.0f, 40.0f, 5.0f, 0.18f);
            s.direction = a + kPi;
            s.spread = 0.4f;
            fx.EmitRate(s, at, 24.0f, dt, acc);
            break;
        }
        case 4: {  // sword wave: blue sparks shed along its width
            VfxSpec s = Sparks(Of(WeaponKind::Greatsword), 40.0f, 140.0f, 8.0f, 0.3f);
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
        fx.Emit(Crystals(w, charged ? 16.0f : 12.0f, 180.0f, charged ? 620.0f : 440.0f, 0.9f), at, charged ? 22 : 12);
        VfxSpec purple = Crystals(WeaponKind::ArcaneStaff, charged ? 14.0f : 10.0f, 160.0f, charged ? 560.0f : 380.0f, 0.9f);
        fx.Emit(purple, at, charged ? 14 : 7);
        // Crystal spikes bursting out of the ground round the blast.
        VfxSpec spike;
        spike.sprite = VfxSprite::CelestialSpireGlacial;
        spike.layer = VfxLayer::Over;
        spike.randomAngle = false;
        spike.sizeMin = charged ? 26.0f : 18.0f;
        spike.sizeMax = charged ? 40.0f : 28.0f;
        spike.popIn = 0.3f;
        spike.speedMin = spike.speedMax = 0.0f;
        spike.lifeMin = 0.6f;
        spike.lifeMax = 0.9f;
        spike.alpha2 = 0.0f;
        spike.sizeEnd = 0.7f;
        const int n = charged ? 9 : 5;
        for (int i = 0; i < n; ++i) {
            const float a = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(n) + fx.RandomUnit() * 0.4f;
            fx.Emit(spike, Add(at, Scale(FromAngle(a), radius * (0.35f + 0.35f * fx.RandomUnit()))), 1);
        }
        Mark(fx, VfxSprite::FrostCrack, at, radius * 0.7f, Color{170, 210, 255, 255}, charged ? 3.5f : 2.2f, fx.RandomUnit() * 6.28f);
    } else {
        // Arcane: a violet rune scorch and rising motes.
        Mark(fx, VfxSprite::Scorch, at, radius * 0.6f, Color{120, 70, 200, 255}, charged ? 2.5f : 1.5f, fx.RandomUnit() * 6.28f);
        VfxSpec rise = Twinkle(p, 9.0f, 0.9f);
        rise.gravity = -120.0f;
        rise.spawnRadius = radius * 0.6f;
        fx.Emit(rise, at, charged ? 14 : 7);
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
    fx.EmitRate(m, at, 40.0f, dt, acc);
    if (fx.RandomUnit() < dt * 2.5f) Wave(fx, at, radius * 0.3f, radius, p.mid, 10.0f, 0.5f, VfxLayer::Under);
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

void Charge(EffectsSystem& fx, WeaponKind w, Vector2 at, float level, float dt, float& acc) {
    const Palette p = Of(w);
    VfxSpec m = Twinkle(p, 6.0f + 4.0f * level, 0.4f);
    m.spawnRadius = 46.0f;
    m.speedMin = 10.0f;
    m.speedMax = 40.0f;
    fx.EmitRate(m, at, 14.0f + 26.0f * level, dt, acc);
}

void ChargeReady(EffectsSystem& fx, WeaponKind w, Vector2 at) {
    const Palette p = Of(w);
    Wave(fx, at, 60.0f, 12.0f, p.glow, 10.0f, 0.25f, VfxLayer::Top);
    fx.Emit(Glow(p.glow, 40.0f, 0.25f), at, 1);
    fx.Emit(Twinkle(p, 11.0f, 0.5f), at, 8);
}

}  // namespace weaponvfx
}  // namespace elymon
