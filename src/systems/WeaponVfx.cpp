// Weapon Expansion (2026-12-15): effects of the seven Shop weapons. Energy is flat colour with a thin additive glow
// (no ink, ART_DIRECTION 9c); rock and crystal debris are the inked solid sprites. Shot kinds follow
// GameSession::ShotKind: 0 Bolt, 1 Orb, 2 Shell, 3 Shard, 4 Wave, 5 Field.
#include "systems/WeaponVfx.h"

#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossVfx.h"
#include "systems/EffectsSystem.h"
#include "systems/ElementVfx.h"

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
    if (w == WeaponKind::Warhammer) fx.Emit(Rocks(8.0f, 80.0f, 220.0f, 0.5f), at, 3);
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
                    case 5: { VfxSpec z = Sparks(p, 160.0f, 320.0f, 6.0f, 0.18f); fx.Emit(z, at, 2); break; }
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

void ElemenBurst(EffectsSystem& fx, int element, Vector2 at, float radius, bool charged) {
    const Palette p = Of(WeaponKind::ElemenStaff, element);
    // Shared core: the element's light and a star of streaks (no generic ring or disc: the element does the rest).
    VfxSpec flash = Glow(p.light, radius * 0.45f, 0.16f);
    flash.alpha0 = 0.55f;
    fx.Emit(flash, at, 1);
    VfxSpec bloom = Glow(p.glow, radius * (charged ? 0.6f : 0.5f), charged ? 0.45f : 0.3f);
    bloom.alpha0 = 0.3f;
    fx.Emit(bloom, at, 1);
    VfxSpec star = Sparks(p, radius * 1.2f, radius * (charged ? 3.0f : 2.2f), charged ? 10.0f : 8.0f, 0.45f);
    star.stretch = 0.01f;
    star.drag = 4.5f;
    fx.Emit(star, at, charged ? 30 : 14);
    fx.Emit(Twinkle(p, 10.0f, 0.7f), at, charged ? 14 : 7);
    const int k = charged ? 3 : 1;
    switch (element) {
        case 0:  // Nature: vines snap shut, leaves burst, grass-green motes
            bossvfx::VineBind(fx, at, radius * (charged ? 0.55f : 0.4f));
            bossvfx::Leaves(fx, at, radius * 0.5f, 8 * k);
            if (charged) {
                for (int i = 0; i < 6; ++i) bossvfx::VineBind(fx, Add(at, Scale(FromAngle(i * 1.047f + 0.3f), radius * 0.6f)), radius * 0.25f);
            }
            break;
        case 1:  // Fire: flames, embers, a heat ring, scorched ground
            bossvfx::Flames(fx, at, radius * 0.5f, 8 * k);
            bossvfx::Cinders(fx, at, radius * 0.5f, 8 * k);
            if (charged) {
                for (int i = 0; i < 8; ++i) bossvfx::Flames(fx, Add(at, Scale(FromAngle(i * 0.785f + 0.2f), radius * 0.6f)), radius * 0.18f, 5);
                bossvfx::MagmaChunks(fx, at, 10, 360.0f);
                bossvfx::Scorched(fx, at, radius * 0.8f, 3.0f);
                bossvfx::AshSmoke(fx, at, radius * 0.6f, 6);
            }
            break;
        case 2:  // Ice: shards, snow, frost on the ground
            bossvfx::IceBurst(fx, at, radius * 0.5f, 6 * k);
            bossvfx::Snow(fx, at, radius * 0.5f, 6 * k);
            if (charged) {
                bossvfx::FreezeBurst(fx, at, radius * 0.6f);
                bossvfx::Frost(fx, at, radius * 0.9f);
                bossvfx::IceSlam(fx, at, radius * 0.8f);
            }
            break;
        case 3:  // Water: splash, foam, ripples
            bossvfx::Splash(fx, at, radius * 0.5f, 8 * k);
            bossvfx::Foam(fx, at, radius * 0.4f, 4 * k);
            if (charged) {
                bossvfx::WaterRing(fx, at, radius * 0.2f, radius * 1.05f, 0.6f);
                bossvfx::Spout(fx, at, radius * 0.3f, 10);
            }
            break;
        case 4:  // Earth: rock chips, dust, a stun jolt
            bossvfx::RockChips(fx, at, 6 * k, charged ? 460.0f : 300.0f);
            bossvfx::Dust(fx, at, radius * 0.5f, 5 * k);
            if (charged) {
                bossvfx::Slam(fx, at, radius * 0.8f);
                bossvfx::StunDust(fx, at, radius * 0.6f);
                Mark(fx, VfxSprite::EarthCracks, at, radius * 0.7f, Color{90, 70, 50, 255}, 3.0f, fx.RandomUnit() * 6.28f);
            }
            break;
        case 5:  // Lightning: bolts from the sky, crackling sparks
            vfx::ElectricStrike(fx, {at.x + (fx.RandomUnit() - 0.5f) * 80.0f, at.y - 420.0f}, at, charged, !charged);
            if (charged) {
                for (int i = 0; i < 6; ++i) {
                    const Vector2 q = Add(at, Scale(FromAngle(fx.RandomUnit() * 6.28f), radius * (0.3f + 0.6f * fx.RandomUnit())));
                    fx.SetEmitDelay(0.06f * static_cast<float>(i));
                    vfx::ElectricStrike(fx, {q.x + (fx.RandomUnit() - 0.5f) * 120.0f, q.y - 460.0f}, q, false, false);
                }
                fx.SetEmitDelay(0.0f);
                Mark(fx, VfxSprite::Scorch, at, radius * 0.6f, Color{120, 100, 40, 255}, 2.5f, fx.RandomUnit() * 6.28f);
            }
            break;
        default:  // Poison: venom splash, toxic mist
            bossvfx::Venom(fx, at, radius * (charged ? 0.7f : 0.45f), 8 * k);
            if (charged) bossvfx::Spores(fx, at, radius * 0.8f, 14, p.glow);
            break;
    }
}

void ElemenField(EffectsSystem& fx, int element, Vector2 at, float radius, float dt, float& acc) {
    const Palette p = Of(WeaponKind::ElemenStaff, element);
    VfxSpec m = Twinkle(p, 8.0f, 0.8f);
    m.spawnRadius = radius;
    m.gravity = -70.0f;
    m.speedMax = 30.0f;
    fx.EmitRate(m, at, 26.0f, dt, acc);
    const float roll = fx.RandomUnit();
    const auto inside = [&] { return Add(at, Scale(FromAngle(fx.RandomUnit() * 6.28f), radius * std::sqrt(fx.RandomUnit()) * 0.9f)); };
    switch (element) {
        case 0: if (roll < dt * 5.0f) bossvfx::VineBind(fx, inside(), 34.0f); if (roll < dt * 8.0f) bossvfx::Leaves(fx, inside(), 20.0f, 1); break;
        case 1: if (roll < dt * 14.0f) bossvfx::Flames(fx, inside(), 16.0f, 2); if (roll < dt * 6.0f) bossvfx::Cinders(fx, inside(), 20.0f, 2); break;
        case 2: if (roll < dt * 10.0f) bossvfx::Snow(fx, inside(), 30.0f, 2); if (roll < dt * 3.0f) bossvfx::FrostMotes(fx, inside(), 30.0f, 3); break;
        case 3: {  // whirlpool: foam and spray swirling round the centre
            if (roll < dt * 16.0f) {
                const float a = fx.RandomUnit() * 6.28f;
                const Vector2 q = Add(at, Scale(FromAngle(a), radius * (0.3f + 0.6f * fx.RandomUnit())));
                bossvfx::Splash(fx, q, 10.0f, 2, a + kPi * 0.6f, 0.5f);
            }
            if (roll < dt * 2.0f) bossvfx::WaterRing(fx, at, radius, radius * 0.2f, 0.7f);
            break;
        }
        case 4: if (roll < dt * 6.0f) bossvfx::RockChips(fx, inside(), 2, 120.0f); if (roll < dt * 4.0f) bossvfx::Dust(fx, inside(), 30.0f, 2); break;
        case 5: if (roll < dt * 3.0f) { const Vector2 q = inside(); vfx::ElectricStrike(fx, Add(q, {30.0f, -60.0f}), q, false, true); } break;
        default: if (roll < dt * 10.0f) bossvfx::Venom(fx, inside(), 24.0f, 2); if (roll < dt * 3.0f) bossvfx::Spores(fx, inside(), 30.0f, 3, p.glow); break;
    }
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

void ElemenSwitch(EffectsSystem& fx, int element, Vector2 at) {
    const Palette p = Of(WeaponKind::ElemenStaff, element);
    Wave(fx, at, 70.0f, 14.0f, p.glow, 12.0f, 0.3f, VfxLayer::Top);
    Wave(fx, at, 14.0f, 90.0f, p.light, 6.0f, 0.35f, VfxLayer::Top);
    fx.Emit(Glow(p.glow, 48.0f, 0.3f), at, 1);
    VfxSpec t = Twinkle(p, 11.0f, 0.6f);
    t.speedMax = 160.0f;
    fx.Emit(t, at, 14);
    float acc = 0.0f;
    ElemenAura(fx, element, at, 0.4f, acc);
}

}  // namespace weaponvfx
}  // namespace elymon
