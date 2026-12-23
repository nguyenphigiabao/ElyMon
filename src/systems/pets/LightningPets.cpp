#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BeastArt.h"
#include "systems/BeastVfx.h"

// Lightning Base Pets. The cheetah leaves its speed behind, the jaguar calls the storm down on its prey, the eagle
// carries golden thunder under its wings, the eel holds one current that never lets go, the falcon is a single
// thunderclap. Every arc branches and its joints keep jumping while it lives.
namespace elymon::vfx::art {
using namespace math;
using namespace kit;
using S = VfxSprite;
using R = VfxRamp;

namespace {
const Color kBurnt{52, 60, 104, 255};

void Feathers(EffectsSystem& fx, Vector2 at, int count, float size, float speed, float angle, float spread, float life = 0.9f, Color tint = WHITE) {
    Drift(fx, S::StormFeather, at, count, {size, speed, angle, spread, 20.0f, 2.2f, life, 8.0f, 4.0f, tint});
}
// Feathers that fly like darts: along their motion.
void Volley(EffectsSystem& fx, Vector2 at, int count, float size, float speed, float angle, float spread, float life = 0.6f, Color tint = WHITE) {
    Drift(fx, S::StormFeather, at, count, {size, speed, angle, spread, 0.0f, 2.4f, life, 10.0f, 0.0f, tint});
}
void Sparks(EffectsSystem& fx, Vector2 at, int count, R ramp, float speed, float lift = 170.0f, float angle = 0.0f, float spread = kTau) {
    Throw(fx, at, count, Matter::Ember, ramp, {3.2f, speed, lift, angle, spread, 4.0f, 0.55f});
}
}  // namespace

// ---- Cheetah: speed. Long flat bolts, trails that are still there after it has gone. ------------------------------------
void Cheetah(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::CheetahVolt;
    const float s = c.size;
    switch (c.act) {
        case Act::Hit: {  // Electric Claw
            const float a = std::atan2(c.at.y - c.from.y, c.at.x - c.from.x);
            Claws(fx, At(c.at, a, -26.0f), a, 1.4f, 50.0f, ramp, 3, fx.RandomUnit() < 0.5f, {0.2f, 0.75f, 1.0f, 0.5f, 0.15f, 2}, 0.36f);
            Forks(fx, c.at, 2, 38.0f, 2.2f, ramp, 0.18f, a, 1.6f);
            Sparks(fx, c.at, 4, ramp, 160.0f, 130.0f, a, 1.8f);
            break;
        }
        case Act::Chain:  // Chain Lightning, and the bolts of the storm (from above)
            if (c.ult) {
                SkyBolt(fx, c.at, 46.0f, ramp, 1.4f);
                Front(fx, c.at, 62.0f, ramp, {0.28f, 0.7f, 0.85f, 0.6f, 0.6f, 1}, 0.0f, 0.0f, 0.3f);
                Sparks(fx, c.at, 8, ramp, 170.0f, 230.0f);
                break;
            }
            Current(fx, c.from, c.at, 6.0f, ramp, 0.26f, 0.1f);
            Streak(fx, c.from, c.at, 12.0f, ramp, {0.22f, 0.8f, 0.6f, 0.4f, 0.3f, 1});
            Flash(fx, c.at, 40.0f, ramp, 0.16f);
            Forks(fx, c.at, 4, 48.0f, 2.6f, ramp, 0.22f);
            Sparks(fx, c.at, 7, ramp, 180.0f);
            break;
        case Act::Launch:
            Blast(fx, At(c.at, c.angle + kPi, 12.0f), 48.0f, ramp, {0.26f, 0.75f, 0.95f, 0.7f, 0.6f, 1}, 0.8f);
            Forks(fx, c.at, 4, 72.0f, 2.8f, ramp, 0.22f, c.angle + kPi, 1.6f);
            Sparks(fx, c.at, 10, ramp, 230.0f, 130.0f, c.angle + kPi, 1.2f);
            break;
        case Act::Dash:  // Thunder Dash
            if (Chance(fx, c, 42.0f)) {
                const Vector2 p = At(c.at, c.angle + kPi * 0.5f, Rnd(fx, -14.0f, 14.0f));
                Streak(fx, At(p, c.angle, 30.0f), At(p, c.angle + kPi, Rnd(fx, 90.0f, 150.0f)), Rnd(fx, 5.0f, 10.0f), ramp, {0.34f, 0.8f, 0.95f, 0.6f, 0.2f, 1});
            }
            if (Chance(fx, c, 26.0f)) Arc(fx, At(c.at, c.angle + kPi, 6.0f), At(c.at, c.angle + kPi + Rnd(fx, -0.5f, 0.5f), Rnd(fx, 60.0f, 110.0f)), 3.0f, ramp, 0.26f, Rnd(fx, -0.1f, 0.1f));
            break;
        case Act::Land:
            Flash(fx, c.at, 62.0f, ramp, 0.18f);
            Front(fx, c.at, 78.0f, ramp, {0.28f, 0.7f, 0.95f, 0.7f, 0.5f, 1}, 0.0f, 0.0f, 0.32f);
            Forks(fx, c.at, 6, 74.0f, 3.0f, ramp, 0.26f);
            Sparks(fx, c.at, 12, ramp, 210.0f);
            Trace(fx, c.at, 34.0f, ramp, 2.0f);
            break;
        case Act::Buff:
            if (c.last) { Forks(fx, c.at, 6, s * 2.4f, 2.8f, ramp, 0.24f); Sparks(fx, c.at, 10, ramp, 170.0f); break; }
            Swirl(fx, c.at, s * 1.9f, ramp, {0.6f, 0.8f, 0.8f, 0.6f, 0.35f, 1}, 0.8f, 3, 0.35f);
            for (int i = 0; i < 3; ++i) {
                Beat beat(fx, 0.1f * static_cast<float>(i));
                Forks(fx, c.at, 5, s * 2.3f, 2.8f, ramp, 0.2f);
            }
            Sparks(fx, c.at, 9, ramp, 120.0f, 210.0f);
            break;
        case Act::Gather:
            Gather(fx, c.at, 92.0f, ramp, Matter::Ember);
            Forks(fx, c.at, 5, 70.0f, 2.6f, ramp, 0.34f);
            break;
        default: break;
    }
}

// ---- Jaguar: the ambush. Rosettes light up on the ground, then the sky comes down with it. ------------------------------
void Jaguar(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::JaguarStorm;
    const float s = c.size;
    const auto rosettes = [&](Vector2 at, float r, int count, float size, float life) {
        const float turn = Rnd(fx, 0.0f, kTau);
        for (int i = 0; i < count; ++i) {
            const Vector2 p = At(at, turn + kTau * static_cast<float>(i) / static_cast<float>(count), r * Rnd(fx, 0.65f, 1.0f));
            Mark(fx, S::Rosette, p, size * Rnd(fx, 0.8f, 1.25f), Rnd(fx, 0.0f, kTau), Color{110, 200, 255, 255}, life, VfxLayer::Under, 1.25f, VfxBlend::Additive, 0.9f);
        }
    };
    switch (c.act) {
        case Act::Hit: {
            const float r = s * 1.75f * c.power;
            Claws(fx, At(c.at, c.angle, -r * 0.72f), c.angle, 1.4f, r, ramp, 4, fx.RandomUnit() < 0.5f, {0.24f, 0.7f, 1.0f, 0.6f, 0.2f, 2}, 0.42f);
            rosettes(c.at, s * 0.5f, 3, s * 0.17f, 0.42f);
            Forks(fx, c.at, 2, s * 1.2f, 2.2f, ramp, 0.2f, c.angle, 1.4f);
            Sparks(fx, c.at, 5, ramp, 170.0f, 150.0f, c.angle, 2.0f);
            break;
        }
        case Act::Launch:
            if (c.ult) {
                SkyBolt(fx, c.at, 42.0f, ramp, 1.2f);
                fx.Sound("beast/roar", c.at, 5, 0.85f, 0.1f);
            }
            Blast(fx, At(c.at, c.angle + kPi, 14.0f), c.ult ? 74.0f : 48.0f, ramp, {0.3f, 0.7f, 0.95f, 0.6f, 0.7f, 1}, 0.7f);
            rosettes(c.at, 46.0f, 5, 13.0f, 0.6f);
            break;
        case Act::Dash:
            if (Chance(fx, c, 28.0f)) Streak(fx, At(c.at, c.angle, 26.0f), At(c.at, c.angle + kPi, 92.0f), Rnd(fx, 10.0f, 18.0f), ramp, {0.26f, 0.75f, 0.9f, 0.5f, 0.35f, 1});
            if (Chance(fx, c, 22.0f)) Forks(fx, c.at, 2, 54.0f, 2.4f, ramp, 0.18f, c.angle + kPi, 2.4f);
            if (Chance(fx, c, 14.0f)) rosettes(At(c.at, c.angle + kPi * 0.5f, Rnd(fx, -24.0f, 24.0f)), 4.0f, 1, Rnd(fx, 14.0f, 20.0f), 1.0f);
            break;
        case Act::Cone: {  // Rending Claws: right, then left; the gashes stay charged and discharge into each other
            const bool left = fx.RandomUnit() < 0.5f;
            for (int k = 0; k < 2; ++k) {
                Beat beat(fx, 0.09f * static_cast<float>(k));
                Claws(fx, c.at, c.angle, c.spread * 1.05f, s * (0.97f - 0.12f * static_cast<float>(k)), ramp, 4, (k == 0) == left, {0.36f, 0.7f, 1.0f, 0.8f, 0.2f, 2}, 0.44f);
                Sparks(fx, At(c.at, c.angle, s * 0.6f), 10, ramp, s * 1.4f, 160.0f, c.angle, c.spread);
            }
            Beat beat(fx, 0.12f);
            Vector2 prev = At(c.at, c.angle - c.spread * 0.42f, s * 0.75f);
            for (int i = 1; i <= 4; ++i) {
                const Vector2 p = At(c.at, c.angle + (static_cast<float>(i) / 4.0f - 0.5f) * c.spread * 0.84f, s * Rnd(fx, 0.6f, 0.9f));
                Arc(fx, prev, p, 3.6f, ramp, 0.28f, 0.08f);
                Forks(fx, p, 3, s * 0.26f, 2.4f, ramp, 0.24f);
                prev = p;
            }
            Decal(fx, S::ClawMarks, At(c.at, c.angle, s * 0.66f), s * 0.32f, c.angle + 0.5f, kBurnt, 2.4f, 0.65f);
            rosettes(At(c.at, c.angle, s * 0.62f), s * 0.3f, 5, s * 0.08f, 0.7f);
            break;
        }
        case Act::Bite: {  // Skull Crusher: a bolt drives the jaws home
            if (Distance(c.from, c.at) > 20.0f) {
                Current(fx, c.from, c.at, 7.0f, ramp, 0.24f, 0.08f);
                Streak(fx, c.from, c.at, 22.0f, ramp, {0.24f, 0.75f, 0.8f, 0.5f, 0.3f, 1});
            }
            SkyBolt(fx, c.at, s * 1.5f, ramp, 1.5f);
            Jaws(fx, c.at, c.angle, s * 1.5f, ramp, {0.36f, 0.7f, 1.0f, 0.8f, 0.2f, 2});
            Trace(fx, c.at, s * 1.6f, ramp, 2.6f);
            rosettes(c.at, s * 1.3f, 5, s * 0.36f, 0.6f);
            Sparks(fx, c.at, 16, ramp, 230.0f, 250.0f);
            break;
        }
        case Act::Buff:  // Bloodlust Roar: its own spots catch fire
            Travel(fx, S::JaguarSpirit, Add(c.at, {0.0f, -s * 0.4f}), s * 0.55f, -kPi * 0.5f, 40.0f, 1.0f, 0.75f, false, WHITE, VfxLayer::Top, VfxBlend::Alpha, 0.85f, 1.2f);
            rosettes(c.at, s * 0.95f, 9, s * 0.15f, 0.9f);
            for (int i = 0; i < 3; ++i) {
                Beat beat(fx, 0.12f * static_cast<float>(i));
                Forks(fx, c.at, 5, s * 1.25f, 3.0f, ramp, 0.26f);
                Front(fx, c.at, s * (0.95f + 0.2f * static_cast<float>(i)), ramp, {0.34f, 0.55f, 0.6f, 0.5f, 0.8f, 1}, 0.0f, 0.0f, 0.26f);
            }
            Motes(fx, c.at, s * 0.7f, 12, ramp, 3.2f, 90.0f);
            break;
        case Act::Land: {
            if (!c.ult) {
                SkyBolt(fx, c.at, s * 0.45f, ramp, 1.2f);
                Forks(fx, c.at, 6, s * 1.0f, 3.4f, ramp, 0.28f);
                rosettes(c.at, s * 0.7f, 6, s * 0.16f, 0.6f);
                break;
            }
            // Thunder Ambush: three bolts and a cat in the middle of them; then the ring goes off, one by one.
            SkyBolt(fx, c.at, s * 0.62f, ramp, 2.2f);
            for (int k = 0; k < 2; ++k) Arc(fx, {c.at.x + Rnd(fx, -150.0f, 150.0f), c.at.y - 360.0f}, c.at, 11.0f, ramp, 0.3f, Rnd(fx, -0.08f, 0.08f));
            Travel(fx, S::JaguarSpirit, Add(c.at, {0.0f, -s * 0.35f}), s * 0.42f, -kPi * 0.5f, 90.0f, 1.2f, 0.7f, false, WHITE, VfxLayer::Top, VfxBlend::Alpha, 1.0f, 1.25f);
            Trace(fx, c.at, s * 0.95f, ramp, 4.4f);
            for (float side : {-1.0f, 1.0f}) Claws(fx, At(c.at, c.angle + side * 0.8f, -s * 0.8f), c.angle + side * 0.8f, 1.5f, s * 1.6f, ramp, 4, side < 0.0f, {0.5f, 0.7f, 1.0f, 0.9f, 0.2f, 2}, 0.42f);
            Front(fx, c.at, s * 1.1f, ramp, {0.46f, 0.65f, 0.9f, 0.9f, 0.6f, 1}, 0.0f, 0.0f, 0.36f);
            Forks(fx, c.at, 9, s * 1.35f, 4.2f, ramp, 0.34f);
            Sparks(fx, c.at, 36, ramp, s * 1.8f, 330.0f);
            fx.Shake(0.32f);
            fx.Sound("beast/impact_heavy", c.at, 5, 1.0f, 0.0f);
            { Beat beat(fx, 0.05f); fx.Sound("beast/roar", c.at, 5, 0.9f, 0.0f); }
            const float turn = Rnd(fx, 0.0f, kTau);
            for (int k = 0; k < 8; ++k) {
                Beat beat(fx, 0.12f + 0.04f * static_cast<float>(k));
                const Vector2 p = At(c.at, turn + kTau * static_cast<float>(k) / 8.0f, s * Rnd(fx, 0.74f, 0.95f));
                SkyBolt(fx, p, s * 0.23f, ramp, 1.0f);
                Arc(fx, c.at, p, 3.6f, ramp, 0.22f, 0.06f);
                fx.Shake(0.04f);
                fx.Sound("lightning/thunder_strike", p, 4, 0.65f, 0.0f);
            }
            Beat last(fx, 0.52f);
            rosettes(c.at, s * 1.0f, 9, s * 0.15f, 0.8f);
            Forks(fx, c.at, 7, s * 1.4f, 3.2f, ramp, 0.3f);
            Motes(fx, c.at, s * 0.8f, 20, ramp, 3.4f, 90.0f);
            fx.Shake(0.1f);
            fx.Sound("lightning/discharge", c.at, 4, 0.7f, 0.0f);
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 92.0f, ramp, Matter::Ember);
            Travel(fx, S::JaguarSpirit, Add(c.at, {0.0f, -42.0f}), 50.0f, -kPi * 0.5f, 50.0f, 1.0f, 0.5f, false, WHITE, VfxLayer::Top, VfxBlend::Alpha, 0.85f, 1.22f);
            Forks(fx, c.at, 5, 66.0f, 2.6f, ramp, 0.34f);
            break;
        default: break;
    }
}

// ---- Golden Eagle: thunder that is made of gold. Broad wings, heavy air, feathers that carry the charge down. -----------
void GoldenEagle(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::EagleGold;
    const float s = c.size;
    switch (c.act) {
        case Act::Hit:
            Feathers(fx, c.at, 4, 8.0f, 90.0f, c.angle, 2.2f);
            Blast(fx, c.at, s * 0.6f * c.power, ramp, {0.24f, 0.8f, 0.95f, 0.6f, 0.6f, 2}, 0.8f);
            Forks(fx, c.at, 3, s * 1.2f, 2.4f, ramp, 0.2f, c.angle, 2.2f);
            Sparks(fx, c.at, 5, ramp, 150.0f);
            break;
        case Act::Shot:
            Streak(fx, At(c.at, c.angle, -10.0f), At(c.at, c.angle, 42.0f), 8.0f, ramp, {0.18f, 0.8f, 0.9f, 0.4f, 0.3f, 2});
            break;
        case Act::Cast:  // Feather Volley: one beat of both wings
            for (float side : {-1.0f, 1.0f}) Claws(fx, At(c.at, c.angle + side * 1.2f, 6.0f), c.angle + side * 0.5f, 1.5f, 84.0f, ramp, 5, side < 0.0f, {0.3f, 0.7f, 0.8f, 0.5f, 0.4f, 1}, 0.35f);
            Volley(fx, c.at, 9, 7.0f, 330.0f, c.angle, 1.1f, 0.4f);
            Forks(fx, c.at, 4, 60.0f, 2.4f, ramp, 0.2f, c.angle, 1.6f);
            break;
        case Act::Buff:  // Updraft: a thermal it can stand on
            Swirl(fx, c.at, s * 1.05f, ramp, {1.0f, 0.7f, 0.6f, 0.5f, 0.35f, 1}, 0.55f, 4, 0.35f);
            Swirl(fx, c.at, s * 1.25f, R::White, {0.8f, 0.4f, 0.35f, 0.0f, 0.5f, 1}, 0.4f, 3, 0.4f);
            for (int i = 0; i < 3; ++i) {
                Beat beat(fx, 0.12f * static_cast<float>(i));
                Drift(fx, S::StormFeather, c.at, 5, {8.0f, 50.0f, -kPi * 0.5f, 2.0f, -90.0f, 1.4f, 1.1f, s * 0.6f, 3.0f});
                Drift(fx, S::IceWind, c.at, 4, {13.0f, 210.0f, -kPi * 0.5f, 1.2f, 0.0f, 2.4f, 0.45f, s * 0.7f, 0.0f, Color{255, 244, 206, 170}});
                Forks(fx, c.at, 3, s * 0.9f, 2.4f, ramp, 0.22f);
            }
            break;
        case Act::Launch:
            Blast(fx, c.at, 66.0f, ramp, {0.3f, 0.6f, 0.9f, 0.6f, 0.6f, 1}, 0.5f);
            Drift(fx, S::IceWind, c.at, 9, {15.0f, 300.0f, c.angle + kPi, 1.5f, 0.0f, 3.0f, 0.4f, 10.0f, 0.0f, Color{255, 240, 200, 190}});
            Feathers(fx, c.at, 4, 8.0f, 90.0f, c.angle + kPi, 1.8f);
            break;
        case Act::Dash:  // Storm Dive: the lightning rides the dive, it does not follow it
            if (Chance(fx, c, 30.0f)) Streak(fx, At(c.at, c.angle, 40.0f), At(c.at, c.angle + kPi, 120.0f), Rnd(fx, 18.0f, 30.0f), ramp, {0.28f, 0.8f, 0.85f, 0.7f, 0.35f, 1});
            for (float side : {-1.0f, 1.0f}) {
                if (Chance(fx, c, 20.0f)) Arc(fx, At(c.at, c.angle + side * 0.4f, 34.0f), At(c.at, c.angle + kPi - side * 0.45f, 110.0f), 3.6f, ramp, 0.2f, side * 0.1f);
            }
            if (Chance(fx, c, 16.0f)) Feathers(fx, c.at, 1, 8.0f, 60.0f, c.angle + kPi, 1.6f);
            break;
        case Act::RunDown: Forks(fx, c.at, 4, 60.0f, 3.0f, ramp, 0.22f); break;
        case Act::Land:
            SkyBolt(fx, c.at, s * 0.52f, ramp, 1.5f);
            Trace(fx, c.at, s * 0.6f, ramp, 2.4f);
            Front(fx, c.at, s * 1.0f, ramp, {0.36f, 0.6f, 0.85f, 0.7f, 0.5f, 1}, 0.0f, 0.0f, 0.36f);
            Forks(fx, c.at, 7, s * 1.1f, 3.4f, ramp, 0.3f);
            Feathers(fx, c.at, 9, 9.0f, s * 1.4f, 0.0f, kTau);
            Sparks(fx, c.at, 16, ramp, s * 1.6f, 230.0f);
            break;
        case Act::Cone: {  // Tempest Wings
            const auto at = [&](float rel, float far) { return At(c.at, c.angle + rel * c.spread, s * far); };
            Decal(fx, S::SoftGlow, at(0.0f, 0.55f), s * 1.0f, 0.0f, Color{18, 26, 64, 255}, 1.4f, 0.45f);  // the storm's own shadow
            Travel(fx, S::StormEagle, At(c.at, c.angle, s * 0.08f), s * 0.5f, c.angle, s * 3.0f, 3.0f, 0.6f, true, WHITE, VfxLayer::Top, VfxBlend::Alpha, 0.95f);
            Breath(fx, c.at, c.angle, c.spread, s, ramp, {0.55f, 0.6f, 0.55f, 0.8f, 0.6f, 1});
            for (int w = 0; w < 2; ++w) {
                Beat beat(fx, 0.1f * static_cast<float>(w));
                Front(fx, c.at, s * (0.8f + 0.2f * static_cast<float>(w)), ramp, {0.42f, 0.6f, 0.75f, 0.7f, 0.6f, 1}, c.angle, c.spread * 0.95f, 0.32f);
                Drift(fx, S::IceWind, at(0.0f, 0.15f), 14, {s * 0.09f, s * 2.5f, c.angle, c.spread * 0.9f, 0.0f, 2.8f, 0.42f, 12.0f, 0.0f, Color{255, 238, 186, 190}});
                Volley(fx, at(0.0f, 0.15f), 15, 9.0f, s * 2.4f, c.angle, c.spread * 0.9f, 0.7f);
            }
            fx.Sound("beast/screech", c.at, 5, 0.9f, 0.1f);
            fx.Sound("lightning/storm_charge", c.at, 4, 0.6f, 0.1f);
            Vector2 prev = at(0.0f, 0.1f);
            for (int i = 0; i < 7; ++i) {
                Beat beat(fx, 0.06f + 0.07f * static_cast<float>(i));
                const Vector2 p = at((std::fmod(static_cast<float>(i) * 0.618f + 0.3f, 1.0f) - 0.5f) * 0.8f, 0.3f + 0.55f * static_cast<float>(i) / 6.0f);
                SkyBolt(fx, p, s * 0.17f, ramp, 1.1f);
                Arc(fx, prev, p, 3.8f, ramp, 0.24f, 0.08f);
                Feathers(fx, p, 3, 8.0f, 90.0f, 0.0f, kTau);
                fx.Shake(0.04f);
                fx.Sound("lightning/thunder_strike", p, 4, 0.65f, 0.0f);
                prev = p;
            }
            Beat crash(fx, 0.62f);
            const Vector2 end = at(0.0f, 0.82f);
            SkyBolt(fx, end, s * 0.32f, ramp, 2.2f);
            Trace(fx, end, s * 0.4f, ramp, 3.8f);
            Forks(fx, end, 8, s * 0.46f, 4.0f, ramp, 0.32f);
            Front(fx, end, s * 0.5f, ramp, {0.42f, 0.65f, 0.9f, 0.9f, 0.5f, 1}, 0.0f, 0.0f, 0.36f);
            Feathers(fx, end, 14, 10.0f, s * 0.7f, 0.0f, kTau, 1.2f);
            Sparks(fx, end, 26, ramp, s * 0.9f, 310.0f);
            fx.Shake(0.16f);
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 98.0f, ramp, Matter::Ember);
            Forks(fx, c.at, 5, 74.0f, 2.6f, ramp, 0.34f);
            Feathers(fx, c.at, 6, 8.0f, 60.0f, -kPi * 0.5f, 2.4f);
            break;
        default: break;
    }
}

// ---- Electric Eel: a current. It charges, coils, and once it touches something it does not let go. ----------------------
void ElectricEel(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::EelPlasma;
    const float s = c.size;
    const auto knot = [&](Vector2 at, float size, float life) {  // a ball of plasma, boiling
        Mark(fx, S::Plasma, at, size, Rnd(fx, 0.0f, kTau), WHITE, life, VfxLayer::Over, 1.4f, VfxBlend::Additive, 0.95f);
        Blast(fx, at, size * 1.05f, ramp, {life * 1.1f, 0.85f, 0.85f, 0.8f, 0.35f, 2}, 0.35f);
    };
    // The same path struck again and again: a current, not a flash.
    const auto hold = [&](Vector2 from, Vector2 to, float width, int pulses) {
        for (int i = 0; i < pulses; ++i) {
            Beat beat(fx, 0.1f * static_cast<float>(i));
            Current(fx, from, to, width * (1.0f - 0.12f * static_cast<float>(i)), ramp, 0.16f, 0.14f);
        }
    };
    switch (c.act) {
        case Act::Hit:
            knot(c.at, s * 0.5f * c.power, 0.24f);
            Forks(fx, c.at, 4, s * 1.3f, 2.6f, ramp, 0.26f);
            Sparks(fx, c.at, 4, ramp, 130.0f);
            break;
        case Act::Shot: knot(c.at, 14.0f, 0.18f); break;
        case Act::Bite: {  // Arc Whip: a live line between them for as long as the shock lasts
            hold(c.from, c.at, 7.0f, 4);
            Streak(fx, c.from, c.at, 18.0f, ramp, {0.4f, 0.85f, 0.65f, 0.6f, 0.4f, 1});
            for (int i = 0; i < 3; ++i) {
                Beat beat(fx, 0.1f * static_cast<float>(i));
                knot(c.at, s * (0.7f - 0.12f * static_cast<float>(i)), 0.24f);
                Forks(fx, c.at, 4, s * 2.0f, 3.0f, ramp, 0.2f);
            }
            Sparks(fx, c.at, 12, ramp, 190.0f, 210.0f);
            Trace(fx, c.at, s * 1.3f, ramp, 2.2f);
            break;
        }
        case Act::Pulse: {  // Discharge: the charge swells under the skin, then all of it leaves at once
            Dome(fx, c.at, s * 0.5f, ramp, {0.26f, 0.85f, 0.95f, 0.7f, 0.5f, 2});
            knot(c.at, s * 0.32f, 0.34f);
            Beat beat(fx, 0.08f);
            Blast(fx, c.at, s * 0.6f, ramp, {0.36f, 0.75f, 0.95f, 1.0f, 0.7f, 1}, 0.8f);
            Front(fx, c.at, s * 1.02f, ramp, {0.4f, 0.7f, 0.85f, 0.8f, 0.8f, 1}, 0.0f, 0.0f, 0.28f);
            const float turn = Rnd(fx, 0.0f, kTau);
            Vector2 prev = At(c.at, turn, s * 0.86f);
            for (int i = 0; i < 7; ++i) {
                const Vector2 p = At(c.at, turn + kTau * static_cast<float>(i + 1) / 7.0f, s * Rnd(fx, 0.72f, 0.95f));
                hold(c.at, p, 4.0f, 2);
                Arc(fx, prev, p, 2.4f, ramp, 0.26f, 0.1f);
                knot(p, s * 0.09f, 0.3f);
                prev = p;
            }
            Sparks(fx, c.at, 16, ramp, s * 1.4f, 190.0f);
            Trace(fx, c.at, s * 0.7f, ramp, 2.2f);
            break;
        }
        case Act::Buff:  // Static Coil: the current runs round and round the body
            Dome(fx, c.at, s * 0.85f, ramp, {1.0f, 0.85f, 0.6f, 0.7f, 0.6f, 2});
            Swirl(fx, c.at, s * 1.0f, ramp, {1.0f, 0.8f, 0.7f, 0.6f, 0.4f, 1}, 0.8f, 2, 0.45f);
            for (int k = 0; k < 4; ++k) {
                Beat beat(fx, 0.16f * static_cast<float>(k));
                const float turn = 0.8f * static_cast<float>(k);
                for (int i = 0; i < 5; ++i) Arc(fx, At(c.at, turn + kTau * static_cast<float>(i) / 5.0f, s * 0.8f), At(c.at, turn + kTau * static_cast<float>(i + 1) / 5.0f, s * 0.8f), 3.2f, ramp, 0.2f, -0.16f);
            }
            Sparks(fx, c.at, 10, ramp, 90.0f, 170.0f);
            break;
        case Act::Chain:  // Megavolt: one circuit through every body, closed on the last
            hold(c.from, c.at, 9.0f, 4);
            Streak(fx, c.from, c.at, 24.0f, ramp, {0.42f, 0.85f, 0.7f, 0.7f, 0.4f, 1});
            knot(c.at, 34.0f, 0.36f);
            Forks(fx, c.at, 5, 78.0f, 3.2f, ramp, 0.28f);
            Sparks(fx, c.at, 9, ramp, 190.0f, 210.0f);
            Trace(fx, c.at, 38.0f, ramp, 2.4f);
            if (c.last) {
                Beat beat(fx, 0.16f);
                SkyBolt(fx, c.at, 64.0f, ramp, 2.0f);
                Trace(fx, c.at, 105.0f, ramp, 3.6f);
                knot(c.at, 66.0f, 0.5f);
                Front(fx, c.at, 150.0f, ramp, {0.45f, 0.75f, 0.9f, 1.0f, 0.7f, 1}, 0.0f, 0.0f, 0.36f);
                Forks(fx, c.at, 9, 170.0f, 4.4f, ramp, 0.36f);
                Sparks(fx, c.at, 30, ramp, 270.0f, 310.0f);
                fx.Shake(0.2f);
                for (int i = 0; i < 3; ++i) {
                    Beat late(fx, 0.14f + 0.12f * static_cast<float>(i));
                    Forks(fx, c.at, 5, 130.0f, 2.8f, ramp, 0.22f);
                }
            }
            break;
        case Act::Gather:
            Gather(fx, c.at, 92.0f, ramp, Matter::Ember);
            Dome(fx, c.at, 54.0f, ramp, {0.42f, 0.85f, 0.7f, 0.6f, 0.6f, 2});
            for (int i = 0; i < 3; ++i) { Beat beat(fx, 0.1f * static_cast<float>(i)); Forks(fx, c.at, 4, 66.0f, 2.6f, ramp, 0.18f); }
            break;
        default: break;
    }
}

// ---- Peregrine Falcon: a line and a point. The fastest thing in the sky, then one clean crack. --------------------------
void Falcon(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::FalconCyan;
    const float s = c.size;
    const Color slate{150, 196, 236, 255};
    const auto line = [&](Vector2 from, Vector2 to, float width, float life) { Streak(fx, from, to, width, ramp, {life, 0.85f, 1.0f, 0.6f, 0.08f, 2}); };
    switch (c.act) {
        case Act::Hit:
            for (float side : {-1.0f, 1.0f}) {
                const float a = c.angle + side * 0.24f;
                line(At(c.at, a, -s * 1.4f), At(c.at, a, s * 0.9f), s * 0.13f * c.power, 0.18f);
            }
            Flash(fx, c.at, s * 0.8f * c.power, ramp, 0.14f);
            Forks(fx, c.at, 2, s * 1.1f, 2.0f, ramp, 0.16f, c.angle, 0.8f);
            Feathers(fx, c.at, 2, 6.5f, 70.0f, c.angle, 1.6f, 0.6f, slate);
            Sparks(fx, c.at, 5, ramp, 170.0f, 140.0f, c.angle, 1.2f);
            break;
        case Act::Shot:
        case Act::Cast:
            for (float rel : {-0.22f, 0.0f, 0.22f}) line(At(c.at, c.angle + rel, -14.0f), At(c.at, c.angle + rel, 78.0f), 5.0f, 0.18f);
            Drift(fx, S::IceWind, c.at, 5, {12.0f, 300.0f, c.angle, 0.7f, 0.0f, 3.0f, 0.3f, 8.0f, 0.0f, Color{206, 246, 255, 190}});
            break;
        case Act::Buff:  // Tailwind: thin fast lines past the wings, all one way up
            for (int i = 0; i < 12; ++i) {
                Beat beat(fx, 0.04f * static_cast<float>(i));
                const Vector2 p = Add(c.at, {Rnd(fx, -s, s) * 0.85f, s * Rnd(fx, 0.2f, 0.8f)});
                line(p, Add(p, {0.0f, -s * Rnd(fx, 0.9f, 1.5f)}), Rnd(fx, 2.5f, 4.5f), 0.26f);
            }
            Swirl(fx, c.at, s * 1.0f, ramp, {0.8f, 0.75f, 0.5f, 0.4f, 0.1f, 1}, 0.3f, 2, 0.55f);
            Drift(fx, S::StormFeather, c.at, 3, {7.0f, 40.0f, -kPi * 0.5f, 1.8f, -90.0f, 1.2f, 0.9f, s * 0.5f, 3.0f, slate});
            break;
        case Act::Launch:
            Drift(fx, S::IceWind, c.at, c.ult ? 16 : 9, {15.0f, 330.0f, c.angle + kPi, 1.3f, 0.0f, 3.0f, 0.4f, 10.0f, 0.0f, Color{206, 246, 255, 200}});
            Front(fx, c.at, c.ult ? 110.0f : 66.0f, ramp, {0.26f, 0.7f, 0.8f, 0.5f, 0.3f, 1}, c.angle + kPi, 1.8f, 0.26f);
            if (!c.ult) break;
            SkyBolt(fx, c.at, 52.0f, ramp, 1.4f);
            fx.Sound("lightning/dash", c.at, 5, 0.9f, 0.1f);
            fx.Sound("lightning/thunder_strike", c.at, 4, 0.65f, 0.0f);
            break;
        case Act::Dash:
            if (Chance(fx, c, 40.0f)) {
                const Vector2 p = At(c.at, c.angle + kPi * 0.5f, Rnd(fx, -1.0f, 1.0f) * (c.ult ? 26.0f : 16.0f));
                line(At(p, c.angle, 40.0f), At(p, c.angle + kPi, Rnd(fx, 110.0f, c.ult ? 230.0f : 160.0f)), Rnd(fx, 3.0f, 8.0f), 0.24f);
            }
            if (!c.ult) break;
            if (Chance(fx, c, 30.0f)) Travel(fx, S::FalconStoop, c.at, 54.0f, c.angle, 6.0f, 1.0f, 0.3f, true, WHITE, VfxLayer::Over, VfxBlend::Additive, 0.6f, 0.85f);
            if (Chance(fx, c, 24.0f)) Forks(fx, c.at, 2, 60.0f, 2.6f, ramp, 0.18f, c.angle + kPi, 2.2f);
            if (Chance(fx, c, 12.0f)) {  // the air it left behind goes off
                Beat beat(fx, Rnd(fx, 0.2f, 0.34f));
                Blast(fx, c.at, Rnd(fx, 32.0f, 46.0f), ramp, {0.28f, 0.8f, 0.95f, 0.7f, 0.6f, 1}, 0.8f);
                Forks(fx, c.at, 3, 58.0f, 2.6f, ramp, 0.2f);
                Trace(fx, c.at, 28.0f, ramp, 2.0f);
                fx.Sound("lightning/zap", c.at, 2, 0.4f, 0.0f);
            }
            break;
        case Act::RunDown:
            line(At(c.at, c.angle, -70.0f), At(c.at, c.angle, 90.0f), 9.0f, 0.24f);
            Forks(fx, c.at, 3, 54.0f, 2.6f, ramp, 0.2f, c.angle, 1.6f);
            break;
        case Act::Land: {
            line(At(c.at, c.angle, -s * 1.9f), At(c.at, c.angle, s * 0.4f), c.ult ? 15.0f : 11.0f, 0.3f);
            Flash(fx, c.at, s * (c.ult ? 1.2f : 1.0f), ramp, 0.2f);
            Front(fx, c.at, s * 1.05f, ramp, {0.3f, 0.75f, 0.95f, 0.8f, 0.25f, 1}, 0.0f, 0.0f, 0.22f);
            Forks(fx, c.at, c.ult ? 10 : 6, s * 1.15f, c.ult ? 4.4f : 3.0f, ramp, 0.3f);
            TraceLine(fx, At(c.at, c.angle, -s * 0.7f), At(c.at, c.angle, s * 0.6f), s * (c.ult ? 0.26f : 0.2f), ramp, c.ult ? 4.0f : 2.2f);
            Sparks(fx, c.at, c.ult ? 34 : 14, ramp, s * 2.2f, 230.0f, c.angle, c.ult ? kTau : 2.4f);
            Volley(fx, c.at, c.ult ? 12 : 4, 8.0f, s * 2.0f, 0.0f, kTau, 0.6f, slate);
            if (!c.ult) break;
            // Thunder Stoop: the clap, a ring of answers, then the sky catches up with it.
            SkyBolt(fx, c.at, s * 0.7f, ramp, 2.4f);
            for (int k = 0; k < 2; ++k) Arc(fx, {c.at.x + Rnd(fx, -130.0f, 130.0f), c.at.y - 370.0f}, c.at, 11.0f, ramp, 0.32f, Rnd(fx, -0.07f, 0.07f));
            Mark(fx, S::FalconStoop, c.at, s * 0.5f, c.angle, WHITE, 0.26f, VfxLayer::Top, 1.3f, VfxBlend::Alpha, 0.85f);
            Trace(fx, c.at, s * 0.9f, ramp, 4.4f);
            Blast(fx, c.at, s * 0.85f, ramp, {0.42f, 0.7f, 1.0f, 1.0f, 0.6f, 1}, 0.85f);
            fx.Shake(0.34f);
            fx.Sound("beast/impact_heavy", c.at, 5, 1.0f, 0.0f);
            fx.Sound("lightning/discharge", c.at, 5, 0.9f, 0.0f);
            const float turn = Rnd(fx, 0.0f, kTau);
            for (int k = 0; k < 6; ++k) {
                Beat beat(fx, 0.08f + 0.035f * static_cast<float>(k));
                const Vector2 p = At(c.at, turn + kTau * static_cast<float>(k) / 6.0f, s * 0.82f);
                Arc(fx, c.at, p, 6.0f, ramp, 0.24f, 0.05f);
                Blast(fx, p, s * 0.26f, ramp, {0.3f, 0.8f, 1.0f, 0.7f, 0.6f, 2}, 0.8f);
                Forks(fx, p, 3, s * 0.4f, 2.6f, ramp, 0.2f);
                if (k % 2 == 0) fx.Sound("lightning/zap", p, 3, 0.45f, 0.0f);
            }
            { Beat beat(fx, 0.12f); Front(fx, c.at, s * 1.35f, R::White, {0.34f, 0.5f, 0.6f, 0.4f, 0.3f, 1}, 0.0f, 0.0f, 0.18f); fx.Shake(0.12f); }
            for (int k = 0; k < 5; ++k) {
                Beat beat(fx, 0.3f + 0.09f * static_cast<float>(k));
                const Vector2 p = At(c.at, Rnd(fx, 0.0f, kTau), s * Rnd(fx, 0.4f, 1.1f));
                SkyBolt(fx, p, s * 0.24f, ramp, 1.1f);
                fx.Shake(0.04f);
                fx.Sound("lightning/thunder_strike", p, 4, 0.65f, 0.0f);
            }
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 88.0f, ramp, Matter::Ember);
            for (int i = 0; i < 6; ++i) {
                const float a = kTau * static_cast<float>(i) / 6.0f;
                line(At(c.at, a, 110.0f), At(c.at, a, 34.0f), 4.5f, 0.32f);
            }
            Forks(fx, c.at, 4, 64.0f, 2.4f, ramp, 0.34f);
            break;
        default: break;
    }
}
}  // namespace elymon::vfx::art

namespace elymon::vfx {
using namespace math;

void StormTravel(EffectsSystem& fx, Vector2 at, Vector2 velocity, bool plasma, float dt, float& accumulator) {
    const VfxRamp ramp = plasma ? VfxRamp::EelPlasma : CurrentBeastSignature() == "golden_eagle" ? VfxRamp::EagleGold : VfxRamp::FalconCyan;
    accumulator += (plasma ? 26.0f : 20.0f) * dt;
    const float back = std::atan2(velocity.y, velocity.x) + kPi;
    while (accumulator >= 1.0f) {
        accumulator -= 1.0f;
        kit::Arc(fx, at, kit::At(at, back + kit::Rnd(fx, -0.6f, 0.6f), kit::Rnd(fx, 22.0f, plasma ? 52.0f : 40.0f)), plasma ? 2.6f : 2.0f, ramp, 0.14f);
        kit::Motes(fx, at, plasma ? 8.0f : 4.0f, 1, ramp, 2.4f, 0.0f);
    }
}

void StormHit(EffectsSystem& fx, Vector2 at, bool plasma) {
    const VfxRamp ramp = plasma ? VfxRamp::EelPlasma : CurrentBeastSignature() == "golden_eagle" ? VfxRamp::EagleGold : VfxRamp::FalconCyan;
    kit::Forks(fx, at, plasma ? 5 : 4, plasma ? 52.0f : 40.0f, 2.8f, ramp, 0.2f);
    if (plasma) kit::Flash(fx, at, 46.0f, ramp, 0.16f);
    fx.Sound("lightning/zap", at, 1, plasma ? 0.5f : 0.4f, 0.06f);
}
}  // namespace elymon::vfx
