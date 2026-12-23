#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BeastArt.h"

// Mythical Magma. The phoenix is light: golden wings of fire that open, feathers that rain down. The chimera is weight:
// black crust, burning rock, a mountain blowing up. Cerberus is hunger: three heads, crimson fire, jaws that shut.
namespace elymon::vfx::art {
using namespace math;
using namespace kit;
using S = VfxSprite;
using R = VfxRamp;

namespace {
constexpr float kUp = -kPi * 0.5f;

// Ground that goes on burning: small flames standing here and there, more of them along the edge so the danger reads.
void Burning(EffectsSystem& fx, const Cue& c, R ramp, float perSecond, float tall) {
    if (Chance(fx, c, c.last ? 9.0f : perSecond)) {
        const bool rim = !c.last && fx.RandomUnit() < 0.45f;
        const Vector2 p = At(c.at, Rnd(fx, 0.0f, kTau), c.size * (rim ? Rnd(fx, 0.86f, 0.98f) : 0.85f * std::sqrt(fx.RandomUnit())));
        const float h = tall * Rnd(fx, 0.6f, 1.15f) * (c.last ? 0.75f : 1.0f);
        Jet(fx, p, kUp + Rnd(fx, -0.25f, 0.25f), h, h * Rnd(fx, 0.2f, 0.27f), ramp, {Rnd(fx, 0.5f, 0.75f), 0.62f, 1.0f, 0.3f, 0.65f, 1}, 0.45f);
    }
    if (!c.last && Chance(fx, c, 5.0f)) Throw(fx, Around(fx, c.at, c.size * 0.8f), 1, Matter::Ember, ramp, {4.6f, 34.0f, 190.0f, 0.0f, kTau, 2.0f, 0.8f});  // the lava spits
    if (Chance(fx, c, c.last ? 3.0f : 10.0f)) Motes(fx, Around(fx, c.at, c.size * 0.9f), 8.0f, 2, ramp, 3.2f, 110.0f);
}
// Flames left standing round a blow.
void Blaze(EffectsSystem& fx, Vector2 at, float r, R ramp, int count) {
    for (int i = 0; i < count; ++i) {
        Beat beat(fx, Rnd(fx, 0.0f, 0.22f));
        const float h = Clamp(r * 0.55f, 26.0f, 92.0f) * Rnd(fx, 0.65f, 1.2f);
        Jet(fx, Around(fx, at, r, 0.3f), kUp + Rnd(fx, -0.3f, 0.3f), h, h * Rnd(fx, 0.2f, 0.28f), ramp, {Rnd(fx, 0.55f, 0.95f), 0.6f, 1.0f, 0.3f, 0.65f, 2}, 0.45f);
    }
}
// Lava heard boiling, for as long as it lies there.
void Boiling(EffectsSystem& fx, Vector2 at, float r, float seconds) {
    fx.SoundLoop("mythic/lava_boil", at, seconds, 3, Clamp(r / 260.0f, 0.3f, 0.7f));
    for (int i = 0; i < static_cast<int>(seconds * 1.6f); ++i) SoundAt(fx, 0.3f + 0.6f * static_cast<float>(i) + Rnd(fx, 0.0f, 0.25f), "mythic/lava_glug", at, 2, Clamp(r / 220.0f, 0.3f, 0.6f));
}
}  // namespace
// Owner, 2026-12-23: a blow of these three leaves a pool of lava behind, and it burns whoever stands on it: the gameplay
// says where, how wide and how long (CombatSystem::LeaveLava). Lava that keeps welling up is a zone (MythicRenderer.cpp).
void Lava(EffectsSystem& fx, Vector2 at, float r, R ramp, float life) {
    fx.Field(LavaPool(ramp, at, r, life));
    const int flames = std::clamp(static_cast<int>(r / 7.0f), 3, 16);
    for (int i = 0; i < flames; ++i) {
        Beat beat(fx, 0.12f + life * 0.72f * static_cast<float>(i) / static_cast<float>(flames));
        const Vector2 p = Around(fx, at, r * 0.82f);
        const float h = Clamp(r * 0.6f, 22.0f, 58.0f) * Rnd(fx, 0.65f, 1.15f);
        Jet(fx, p, kUp + Rnd(fx, -0.25f, 0.25f), h, h * Rnd(fx, 0.21f, 0.28f), ramp, {Rnd(fx, 0.5f, 0.8f), 0.62f, 1.0f, 0.3f, 0.65f, 1}, 0.45f);
        if (i % 2 == 0) Throw(fx, p, 1, Matter::Ember, ramp, {4.4f, 30.0f, 170.0f, 0.0f, kTau, 2.0f, 0.8f});
    }
    if (r > 44.0f) Boiling(fx, at, r, life * 0.85f);
    else fx.Sound("mythic/lava_glug", at, 2, 0.4f, 0.12f);
}
namespace {
void Smoke(EffectsSystem& fx, Vector2 at, float r, int count, float size, float alpha = 0.5f) {
    for (int i = 0; i < count; ++i) {
        Beat beat(fx, 0.05f * static_cast<float>(i));
        Cloud(fx, Around(fx, at, r), size * Rnd(fx, 0.8f, 1.25f), R::Smoke, {1.6f, 0.0f, alpha, 0.0f, 0.65f, 2}, {Rnd(fx, -18.0f, 18.0f), -64.0f});
    }
}
}  // namespace

// ---- Phoenix: rebirth. Wings of golden fire open out of every blow, and feathers come down after it. -------------------
void Phoenix(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::PhoenixGold;
    const float s = c.size;
    // Two wings: long primaries fanned back from `angle` on both sides, the longest first.
    const auto wings = [&](Vector2 at, float angle, float span, int feathers, float life, int layer) {
        for (int i = 0; i < feathers; ++i) {
            const float rel = static_cast<float>(i) / static_cast<float>(feathers);
            Beat beat(fx, 0.014f * static_cast<float>(i));
            for (float side : {-1.0f, 1.0f}) {
                const float a = angle + side * (0.85f + 1.45f * rel);
                Jet(fx, At(at, a, span * 0.08f), a, span * (1.05f - 0.5f * rel), span * 0.13f, ramp, {life * Rnd(fx, 0.9f, 1.1f), 0.6f, 1.0f, 0.4f, 0.3f, layer}, 0.3f);
            }
        }
    };
    const auto feathers = [&](Vector2 at, int count, float from, float speed, float size = 13.0f) {
        Drift(fx, S::MagmaFeather, at, count, {size * 0.62f, speed, kUp, 5.2f, 70.0f, 1.8f, 1.2f, from, 2.4f, WHITE, false, 2});
    };
    switch (c.act) {
        case Act::Shot:
            Streak(fx, At(c.at, c.angle, -10.0f), At(c.at, c.angle, 54.0f), 11.0f, ramp, {0.2f, 0.65f, 1.0f, 0.4f, 0.4f, 2});
            wings(c.at, c.angle, 30.0f, 3, 0.22f, 2);
            fx.Sound("mythic/feather_shot", c.at, 1, 0.55f, 0.05f);
            break;
        case Act::Hit:
            if (c.power >= 1.5f) {  // Magma Orb: it opens like a pair of wings
                const float r = s * 4.8f;
                Flash(fx, c.at, r * 1.1f, ramp, 0.18f);
                Blast(fx, c.at, r * 0.85f, ramp, {0.5f, 0.55f, 1.0f, 1.0f, 0.4f, 2}, 0.5f);
                wings(c.at, kUp, r * 1.2f, 5, 0.42f, 2);
                Front(fx, c.at, r * 1.1f, ramp, {0.4f, 0.55f, 0.85f, 0.6f, 0.5f, 1}, 0.0f, 0.0f, 0.36f);
                Throw(fx, c.at, 22, Matter::Ember, ramp, {4.4f, r * 2.2f, 290.0f, 0.0f, kTau, 8.0f, 0.95f, true});
                feathers(c.at, 7, r * 0.3f, 130.0f);
                Blaze(fx, c.at, r * 0.9f, ramp, 9);
                Boiling(fx, c.at, r, 2.6f);  // the pool it leaves is the skill's own zone
                fx.Sound("mythic/orb_burst", c.at, 4, 0.9f, 0.04f);
                fx.Shake(0.28f);
                break;
            }
            Blast(fx, c.at, s * 1.05f * c.power, ramp, {0.3f, 0.55f, 1.0f, 0.6f, 0.5f, 2}, 0.7f);
            wings(c.at, c.angle + kPi, s * 1.5f, 3, 0.26f, 2);
            Throw(fx, c.at, 6, Matter::Ember, ramp, {3.4f, 140.0f, 170.0f, 0.0f, kTau, 4.0f, 0.6f});
            feathers(c.at, 2, 8.0f, 70.0f, 10.0f);
            fx.Sound("mythic/feather_hit", c.at, 2, 0.6f, 0.05f);
            break;
        case Act::Fly:
            if (Chance(fx, c, s > 16.0f ? 30.0f : 18.0f)) Motes(fx, c.at, s * 0.6f, 1, ramp, s > 16.0f ? 3.8f : 2.6f, 40.0f);
            if (s > 16.0f && Chance(fx, c, 14.0f)) Jet(fx, At(c.at, c.angle + kPi, s * 0.4f), c.angle + kPi + Rnd(fx, -0.8f, 0.8f), s * Rnd(fx, 1.8f, 2.6f), s * 0.34f, ramp, {0.3f, 0.6f, 0.9f, 0.3f, 0.5f, 1});
            if (s > 16.0f && Chance(fx, c, 5.0f)) feathers(c.at, 1, 4.0f, 40.0f, 10.0f);
            break;
        case Act::Cast:
            wings(c.at, c.angle, 108.0f, 5, 0.38f, 1);
            Flash(fx, At(c.at, c.angle, 16.0f), 62.0f, ramp, 0.18f);
            Motes(fx, c.at, 26.0f, 8, ramp, 3.4f);
            fx.Sound("mythic/orb_cast", c.at, 3, 0.8f, 0.05f);
            fx.Sound("mythic/wing_flap", c.at, 3, 0.7f, 0.1f);
            break;
        case Act::Zone: {  // Eruption: the ground draws a breath, then gold fire bursts out of it
            Gather(fx, c.at, s * 0.8f, ramp, Matter::Ember);
            Motes(fx, c.at, s * 0.6f, 10, ramp, 3.4f, 60.0f);
            fx.SoundLoop("mythic/boil", c.at, c.time, 3, 0.5f);
            Boiling(fx, c.at, s, c.time);
            fx.Sound("mythic/rock_crack", c.at, 3, 0.8f, 0.05f);
            Beat burst(fx, 0.17f);
            Blaze(fx, c.at, s * 0.9f, ramp, 12);
            Flash(fx, c.at, s * 1.1f, ramp, 0.18f);
            Blast(fx, c.at, s * 0.82f, ramp, {0.6f, 0.55f, 1.0f, 1.0f, 0.5f, 2}, 0.5f);
            Geyser(fx, c.at, s * 1.35f, ramp, 7, 1.9f, {0.62f, 0.6f, 1.0f, 0.6f, 0.5f, 2});
            Front(fx, c.at, s * 1.06f, ramp, {0.42f, 0.55f, 0.85f, 0.7f, 0.6f, 1}, 0.0f, 0.0f, 0.4f);
            Throw(fx, c.at, 34, Matter::Ember, ramp, {4.8f, s * 1.6f, 390.0f, 0.0f, kTau, 12.0f, 1.2f, true});
            Throw(fx, c.at, 7, Matter::Stone, ramp, {9.0f, s * 1.1f, 340.0f, 0.0f, kTau, 10.0f, 1.3f, false, S::VolcanicRock});
            feathers(c.at, 8, s * 0.3f, 150.0f);
            fx.Sound("mythic/eruption_big", c.at, 4, 0.9f);
            fx.Shake(0.4f);
            for (int i = 0; i < 5; ++i) {
                Beat later(fx, 0.1f + 0.06f * static_cast<float>(i));
                const Vector2 p = At(c.at, 2.4f * static_cast<float>(i) + 0.7f, s * 0.6f);
                Geyser(fx, p, s * 0.62f, ramp, 3, 0.8f, {0.5f, 0.6f, 1.0f, 0.3f, 0.6f, 2});
            }
            break;
        }
        case Act::Launch:  // Flame Wings: one beat of the great wings
            wings(c.at, c.angle, 190.0f, 7, 0.44f, 1);
            Blast(fx, At(c.at, c.angle + kPi, 14.0f), 58.0f, ramp, {0.34f, 0.55f, 1.0f, 0.7f, 0.5f, 1}, 0.6f);
            Spirit(fx, S::PhoenixSpirit, At(c.at, c.angle, 40.0f), 96.0f, c.angle, 420.0f, 0.46f, false, ramp);
            feathers(c.at, 6, 20.0f, 110.0f);
            fx.Sound("mythic/dive", c.at, 4, 0.8f, 0.1f);
            fx.Sound("mythic/phoenix_cry", c.at, 4, 0.7f, 0.4f);
            fx.Sound("mythic/wing_flap", c.at, 3, 0.85f, 0.05f);
            break;
        case Act::Dash:
            if (Chance(fx, c, 34.0f)) {  // both wing tips draw a line of fire
                const float side = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
                const Vector2 p = At(c.at, c.angle + kPi * 0.5f, side * Rnd(fx, 20.0f, 46.0f));
                Streak(fx, At(p, c.angle, 20.0f), At(p, c.angle + kPi, Rnd(fx, 80.0f, 130.0f)), Rnd(fx, 9.0f, 15.0f), ramp, {0.32f, 0.6f, 1.0f, 0.5f, 0.4f, 1});
            }
            Motes(fx, c.at, 26.0f, 2, ramp, 3.4f);
            if (Chance(fx, c, 16.0f)) feathers(c.at, 1, 26.0f, 50.0f);
            break;
        case Act::RunDown:
            Blast(fx, c.at, 44.0f, ramp, {0.3f, 0.55f, 1.0f, 0.6f, 0.5f, 2}, 0.7f);
            Throw(fx, c.at, 8, Matter::Ember, ramp, {3.8f, 190.0f, 200.0f, c.angle, 2.0f, 5.0f, 0.7f});
            fx.Sound("mythic/charge_hit", c.at, 3, 0.8f, 0.05f);
            break;
        case Act::Land:
            Flash(fx, c.at, s * 1.1f, ramp, 0.18f);
            Blaze(fx, c.at, s * 0.9f, ramp, 12);
            Blast(fx, c.at, s * 0.78f, ramp, {0.52f, 0.55f, 1.0f, 1.0f, 0.5f, 2}, 0.5f);
            wings(c.at, kUp, s * 1.35f, 7, 0.5f, 2);
            Front(fx, c.at, s * 1.08f, ramp, {0.42f, 0.55f, 0.85f, 0.7f, 0.6f, 1}, 0.0f, 0.0f, 0.4f);
            Throw(fx, c.at, 26, Matter::Ember, ramp, {4.6f, s * 1.9f, 300.0f, 0.0f, kTau, 10.0f, 1.0f, true});
            feathers(c.at, 8, s * 0.4f, 130.0f);
            Smoke(fx, c.at, s * 0.4f, 3, s * 0.26f, 0.4f);
            fx.Sound("mythic/eruption_big", c.at, 4, 0.9f, 0.04f);
            fx.Shake(0.45f);
            break;
        case Act::Gather:
            Gather(fx, c.at, 130.0f, ramp, Matter::Ember);
            wings(c.at, kUp, 120.0f, 6, 0.55f, 1);
            Motes(fx, c.at, 50.0f, 14, ramp, 3.8f, 130.0f);
            fx.Sound("mythic/pressure", c.at, 5, 0.9f, 0.3f);
            fx.Sound("mythic/wing_flap", c.at, 4, 0.8f, 0.1f);
            break;
        case Act::Windup:  // it burns up: the fire climbs higher and higher over it
            if (Chance(fx, c, 26.0f)) {
                const float a = kUp + Rnd(fx, -1.5f, 1.5f), h = 60.0f + 110.0f * c.spread;
                Jet(fx, At(c.at, a, 14.0f), a, h * Rnd(fx, 0.7f, 1.0f), h * 0.17f, ramp, {0.34f, 0.6f, 1.0f, 0.4f, 0.4f, 1}, 0.35f);
            }
            if (Chance(fx, c, 30.0f)) Streak(fx, At(c.at, Rnd(fx, 0.0f, kTau), 150.0f), c.at, 7.0f, ramp, {0.26f, 0.7f, 0.8f, 0.3f, 0.4f, 1});
            Motes(fx, c.at, 40.0f, 1, ramp, 3.6f, 150.0f);
            break;
        case Act::Nova: {  // Phoenix Rebirth: it goes up in one great fire, and the firebird rises out of it
            Flash(fx, c.at, s * 1.15f, ramp, 0.24f);
            Blast(fx, c.at, s * 0.9f, ramp, {0.85f, 0.5f, 1.0f, 1.0f, 0.45f, 1}, 0.45f);
            wings(c.at, kUp, s * 1.25f, 10, 0.95f, 2);
            {
                Beat bird(fx, 0.1f);
                Spirit(fx, S::PhoenixSpirit, Add(c.at, {0.0f, -s * 0.12f}), s * 0.52f, kUp, s * 0.55f, 1.25f, false, ramp);
            }
            Throw(fx, c.at, 60, Matter::Ember, ramp, {5.4f, s * 1.7f, 460.0f, 0.0f, kTau, 16.0f, 1.4f, true});
            Motes(fx, c.at, s * 0.7f, 34, ramp, 5.0f, 190.0f);
            Boiling(fx, c.at, s, 5.0f);
            Blaze(fx, c.at, s * 0.95f, ramp, 18);
            fx.Sound("mythic/phoenix_cry", c.at, 5, 1.0f, 0.3f);
            fx.Sound("mythic/rebirth", c.at, 5, 1.0f, 0.3f);
            fx.Shake(0.55f);
            for (int w = 0; w < 3; ++w) {  // three waves of fire
                Beat wave(fx, 0.18f + 0.16f * static_cast<float>(w));
                Front(fx, c.at, s * (0.74f + 0.17f * static_cast<float>(w)), ramp, {0.6f, 0.55f, 1.0f - 0.12f * static_cast<float>(w), 0.8f, 0.6f, 1}, 0.0f, 0.0f, 0.5f - 0.06f * static_cast<float>(w));
                Throw(fx, c.at, 14, Matter::Ember, ramp, {4.6f, s * 2.0f, 200.0f, 0.0f, kTau, s * 0.3f, 0.9f});
                fx.Sound("mythic/fire_wave", c.at, 3, 0.7f);
            }
            {
                Beat rain(fx, 0.45f);
                Drift(fx, S::MagmaFeather, Add(c.at, {0.0f, -s * 0.35f}), 20, {11.0f, 150.0f, 0.0f, kTau, 110.0f, 1.5f, 2.0f, s * 0.55f, 2.2f, WHITE, false, 2});
            }
            for (int i = 0; i < 12; ++i) {  // and where they come down the ground catches fire
                Beat later(fx, 0.42f + 0.055f * static_cast<float>(i));
                const Vector2 p = At(c.at, 2.4f * static_cast<float>(i), s * Rnd(fx, 0.4f, 0.95f));
                Blast(fx, p, s * 0.13f, ramp, {0.4f, 0.6f, 1.0f, 0.4f, 0.5f, 2}, 0.6f);
                Geyser(fx, p, s * Rnd(fx, 0.24f, 0.36f), ramp, 2, 0.6f, {0.6f, 0.62f, 1.0f, 0.3f, 0.6f, 2});
            }
            for (float t : {0.45f, 0.63f, 0.81f, 1.0f}) SoundAt(fx, t, "mythic/lava_splash", c.at, 2, 0.5f);
            Beat smoke(fx, 0.5f);
            Smoke(fx, c.at, s * 0.7f, 5, s * 0.2f, 0.38f);
            break;
        }
        case Act::Tick:
            Burning(fx, c, ramp, s > 200.0f ? 50.0f : 26.0f, s > 200.0f ? 92.0f : 60.0f);
            if (!c.last && Chance(fx, c, s > 200.0f ? 2.4f : 0.8f)) feathers(Around(fx, c.at, s * 0.8f), 1, 6.0f, 60.0f, 12.0f);
            break;
        case Act::Aura:  // flames licking off the wing tips and the tail
            if (Chance(fx, c, 5.0f)) {
                const float side = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
                const Vector2 tip = At(At(c.at, c.angle + kPi * 0.5f, side * s * Rnd(fx, 0.7f, 1.25f)), c.angle + kPi, s * 0.3f);
                Jet(fx, tip, c.angle + kPi + side * -0.35f, s * Rnd(fx, 0.55f, 0.9f), s * 0.15f, ramp, {0.42f, 0.6f, 0.9f, 0.25f, 0.4f, 1}, 0.35f);
            }
            if (Chance(fx, c, 7.0f)) Motes(fx, c.at, s * 1.1f, 1, ramp, 2.8f, 70.0f);
            if (Chance(fx, c, 0.5f)) feathers(c.at, 1, s * 0.8f, 30.0f, 9.0f);
            break;
        default: break;
    }
}

// ---- Magma Chimera: weight. Black crust over fire, rock thrown up and coming down again, smoke that hangs. --------------
void MagmaChimera(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::ChimeraMagma;
    const float s = c.size;
    const auto rocks = [&](Vector2 at, int count, float size, float speed, float lift, float angle = 0.0f, float spread = kTau) {
        Throw(fx, at, count, Matter::Stone, ramp, {size, speed, lift, angle, spread, size, 1.6f, true, S::VolcanicRock});
    };
    const auto burst = [&](Vector2 at, float r, float lift) {  // lava torn open: a thick body, fat jets, burning stones
        Blast(fx, at, r * 0.8f, ramp, {0.58f, 0.42f, 1.0f, 1.0f, 0.35f, 2}, 0.6f);
        Geyser(fx, at, r * 1.15f, ramp, 5, 2.0f, {0.55f, 0.5f, 1.0f, 0.5f, 0.35f, 2});
        Throw(fx, at, 14, Matter::Ember, ramp, {5.4f, r * 1.9f, lift, 0.0f, kTau, r * 0.15f, 1.0f, true});
        rocks(at, 6, r * 0.085f, r * 1.5f, lift * 0.95f);
        Blaze(fx, at, r * 0.8f, ramp, r > 60.0f ? 6 : 3);
    };
    switch (c.act) {
        case Act::Strike:
            Claws(fx, At(c.at, c.angle + kPi, s * 0.6f), c.angle, 1.7f, s * 1.75f * c.power, ramp, 3, fx.RandomUnit() < 0.5f, {0.36f, 0.55f, 1.0f, 0.6f, 0.4f, 2}, 0.8f);
            Throw(fx, c.at, 6, Matter::Ember, ramp, {3.8f, 170.0f, 150.0f, c.angle, 1.8f, 5.0f, 0.7f});
            Blaze(fx, c.at, s * 0.9f, ramp, 4);
            fx.Sound("mythic/maul", c.at, 2, 0.8f, 0.06f);
            if (c.last) {
                burst(c.at, s * 1.4f, 260.0f);
                fx.Shake(0.12f);
            }
            break;
        case Act::Hit:
            if (c.power >= 1.5f) {  // Goat's Hellfire
                const float r = s * 2.9f;
                Flash(fx, c.at, r, ramp, 0.15f);
                burst(c.at, r, 250.0f);
                Smoke(fx, c.at, r * 0.3f, 2, r * 0.36f, 0.45f);
                fx.Sound("mythic/bolt_burst", c.at, 4, 0.9f, 0.04f);
                fx.Shake(0.16f);
                break;
            }
            Blast(fx, c.at, s * 1.05f * c.power, ramp, {0.34f, 0.45f, 1.0f, 0.6f, 0.4f, 2}, 0.8f);
            rocks(c.at, 3, 4.6f, 150.0f, 210.0f, c.angle, 2.2f);
            Throw(fx, c.at, 5, Matter::Ember, ramp, {4.0f, 160.0f, 190.0f, c.angle, 2.4f, 4.0f, 0.7f});
            fx.Sound("mythic/claw_hit", c.at, 2, 0.6f, 0.05f);
            break;
        case Act::Fly:
            if (Chance(fx, c, 22.0f)) Motes(fx, c.at, s * 0.6f, 1, ramp, 3.4f, 40.0f);
            if (Chance(fx, c, 9.0f)) Cloud(fx, At(c.at, c.angle + kPi, s), s * 0.75f, R::Smoke, {0.8f, 0.0f, 0.45f, 0.0f, 0.6f, 1}, {0.0f, -26.0f});
            if (Chance(fx, c, 7.0f)) Throw(fx, c.at, 1, Matter::Ember, ramp, {4.2f, 40.0f, 60.0f, 0.0f, kTau, 4.0f, 0.6f});
            break;
        case Act::Cast:  // the goat's head coughs up hellfire
            Breath(fx, c.at, c.angle, 1.1f, 118.0f, ramp, {0.36f, 0.5f, 1.0f, 0.7f, 0.4f, 2});
            Flash(fx, At(c.at, c.angle, 20.0f), 66.0f, ramp, 0.15f);
            Throw(fx, c.at, 10, Matter::Ember, ramp, {4.4f, 230.0f, 130.0f, c.angle, 1.1f, 6.0f, 0.7f});
            Smoke(fx, At(c.at, c.angle, 26.0f), 12.0f, 2, 24.0f, 0.45f);
            fx.Sound("mythic/bolt_cast", c.at, 3, 0.75f, 0.05f);
            fx.Sound("mythic/goat_bleat", c.at, 3, 0.75f, 0.2f);
            break;
        case Act::Cone: {  // Serpent Lash: the tail sweeps the whole fan with its mouth open, and bites at the end of it
            const float side = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
            fx.Sound("mythic/hiss", c.at, 3, 0.85f, 0.1f);
            for (int i = 0; i <= 9; ++i) {
                const float rel = static_cast<float>(i) / 9.0f;
                Beat beat(fx, 0.05f + 0.027f * static_cast<float>(i));
                const float a = c.angle + side * (rel - 0.5f) * c.spread;
                const Vector2 p = At(c.at, a, s * 0.72f);
                Mark(fx, S::MagmaSerpent, p, s * 0.26f, a + side * kPi * 0.42f, WHITE, 0.075f, VfxLayer::Top, 1.02f);
                Jet(fx, At(c.at, a, s * 0.24f), a, s * Rnd(fx, 0.72f, 0.84f), s * 0.12f, ramp, {0.5f, 0.5f, 1.0f, 0.5f, 0.35f, 2}, 0.5f);
                Throw(fx, p, 4, Matter::Ember, ramp, {4.6f, s * 1.1f, 210.0f, a, 1.3f, 8.0f, 0.9f});
                if (i % 2 == 1) rocks(p, 1, 9.0f, s * 0.9f, 240.0f, a, 1.0f);
            }
            {
                Beat beat(fx, 0.08f);
                Claws(fx, c.at, c.angle, c.spread, s * 0.98f, ramp, 1, side < 0.0f, {0.42f, 0.5f, 1.0f, 0.8f, 0.35f, 1}, 0.95f);
                fx.Sound("mythic/tail_lash", c.at, 4, 1.0f);
            }
            for (float rel : {-0.36f, -0.12f, 0.12f, 0.36f}) Trace(fx, At(c.at, c.angle + rel * c.spread, s * 0.68f), s * 0.2f, ramp, 2.6f);
            for (float t : {0.1f, 0.15f, 0.2f, 0.27f, 0.32f}) SoundAt(fx, t, "mythic/lava_splash", c.at, 2, 0.55f);
            Beat bite(fx, 0.33f);
            const Vector2 end = At(c.at, c.angle + side * 0.42f * c.spread, s * 0.74f);
            Jaws(fx, end, c.angle + side * 0.42f * c.spread, s * 0.3f, ramp, {0.34f, 0.5f, 1.0f, 0.6f, 0.4f, 3});
            Flash(fx, end, s * 0.5f, ramp, 0.16f);
            burst(end, s * 0.44f, 330.0f);
            fx.Sound("mythic/bite", end, 4, 0.9f);
            fx.Sound("mythic/explosion", end, 3, 0.75f);
            fx.Shake(0.5f);
            break;
        }
        case Act::Launch:  // Molten Pounce
            Blast(fx, At(c.at, c.angle + kPi, 16.0f), 74.0f, ramp, {0.42f, 0.42f, 1.0f, 0.7f, 0.4f, 1}, 0.7f);
            Geyser(fx, c.at, 96.0f, ramp, 4, 1.7f, {0.4f, 0.5f, 1.0f, 0.4f, 0.4f, 1});
            rocks(c.at, 7, 8.0f, 190.0f, 260.0f, c.angle + kPi, 2.2f);
            fx.Sound("mythic/pounce", c.at, 4, 0.85f, 0.1f);
            break;
        case Act::Dash:
            if (Chance(fx, c, 24.0f)) Streak(fx, At(c.at, c.angle, 30.0f), At(c.at, c.angle + kPi, 110.0f), Rnd(fx, 26.0f, 40.0f), ramp, {0.34f, 0.5f, 0.95f, 0.5f, 0.4f, 1});
            if (Chance(fx, c, 24.0f)) Throw(fx, c.at, 1, Matter::Ember, ramp, {4.6f, 60.0f, 40.0f, 0.0f, kTau, 16.0f, 0.8f});
            if (Chance(fx, c, 9.0f)) Cloud(fx, c.at, 24.0f, R::Smoke, {0.9f, 0.0f, 0.4f, 0.0f, 0.6f, 1}, {0.0f, -24.0f});
            break;
        case Act::RunDown:
            Blast(fx, c.at, 48.0f, ramp, {0.34f, 0.45f, 1.0f, 0.6f, 0.4f, 2}, 0.7f);
            rocks(c.at, 3, 6.0f, 190.0f, 210.0f, c.angle, 1.8f);
            fx.Sound("mythic/charge_hit", c.at, 3, 0.8f, 0.05f);
            break;
        case Act::Land:
            Flash(fx, c.at, s * 1.05f, ramp, 0.16f);
            burst(c.at, s * 0.95f, 360.0f);
            for (float side : {-1.0f, 1.0f}) Claws(fx, At(c.at, c.angle + kPi, s * 0.5f), c.angle + side * 0.25f, 1.6f, s * 1.25f, ramp, 3, side < 0.0f, {0.42f, 0.5f, 1.0f, 0.5f, 0.4f, 2}, 0.7f);
            Front(fx, c.at, s * 1.1f, ramp, {0.48f, 0.4f, 0.9f, 0.6f, 0.5f, 1}, 0.0f, 0.0f, 0.5f);
            rocks(c.at, 10, 11.0f, s * 1.5f, 330.0f);
            Smoke(fx, c.at, s * 0.5f, 4, s * 0.28f);
            fx.Sound("mythic/slam", c.at, 4, 0.9f, 0.04f);
            fx.Shake(0.5f);
            break;
        case Act::Gather:
            Gather(fx, c.at, 140.0f, ramp, Matter::Ember);
            Smoke(fx, c.at, 40.0f, 3, 34.0f, 0.45f);
            rocks(c.at, 6, 6.0f, 110.0f, 200.0f);
            fx.Sound("mythic/pressure", c.at, 5, 0.9f, 0.3f);
            fx.Sound("mythic/rumble", c.at, 4, 1.0f, 0.1f);
            break;
        case Act::Windup:  // the ground shakes stones loose; smoke leaks out ahead of the fire
            if (Chance(fx, c, 14.0f)) Geyser(fx, Around(fx, c.at, 90.0f, 0.3f), 40.0f + 60.0f * c.spread, ramp, 2, 0.7f, {0.36f, 0.5f, 1.0f, 0.3f, 0.4f, 1});
            if (Chance(fx, c, 12.0f)) rocks(Around(fx, c.at, 110.0f, 0.3f), 1, 5.0f, 40.0f, 180.0f + 140.0f * c.spread);
            if (Chance(fx, c, 5.0f)) Smoke(fx, c.at, 80.0f, 1, 26.0f, 0.4f);
            if (Chance(fx, c, 6.0f)) fx.Shake(0.05f + 0.1f * c.spread);
            break;
        case Act::Zone: {  // Volcanic Eruption: there is no volcano to see, only the mountain going off, four times
            Gather(fx, c.at, s * 0.7f, ramp, Matter::Ember);
            Smoke(fx, c.at, s * 0.4f, 3, s * 0.14f, 0.5f);
            fx.Sound("mythic/rumble", c.at, 4, 1.0f, 0.2f);
            fx.SoundLoop("mythic/boil", c.at, c.time, 3, 0.55f);
            fx.SoundLoop("mythic/lava_boil", c.at, c.time, 3, 0.7f);
            {
                Beat boom(fx, 0.22f);
                Flash(fx, c.at, s * 1.15f, ramp, 0.24f);
                Blast(fx, c.at, s * 0.78f, ramp, {0.95f, 0.4f, 1.0f, 1.0f, 0.35f, 2}, 0.45f);
                Geyser(fx, c.at, s * 1.25f, ramp, 9, 2.1f, {0.85f, 0.48f, 1.0f, 0.7f, 0.35f, 2});
                Front(fx, c.at, s * 1.1f, ramp, {0.6f, 0.42f, 0.95f, 0.8f, 0.5f, 1}, 0.0f, 0.0f, 0.48f);
                Throw(fx, c.at, 46, Matter::Ember, ramp, {6.0f, s * 1.5f, 480.0f, 0.0f, kTau, 18.0f, 1.4f, true});
                rocks(c.at, 16, 15.0f, s * 1.15f, 500.0f);
                fx.Sound("mythic/volcano_roar", c.at, 5, 1.0f);
                fx.Sound("mythic/volcano", c.at, 4, 0.9f);
                fx.Sound("mythic/explosion_big", c.at, 4, 0.85f);
                fx.Shake(0.75f);
            }
            {
                Beat smoke(fx, 0.4f);
                for (int i = 0; i < 9; ++i) {
                    Beat beat(fx, 0.06f * static_cast<float>(i));
                    Cloud(fx, Add(Around(fx, c.at, s * 0.5f), {0.0f, -s * 0.2f}), s * Rnd(fx, 0.2f, 0.34f), R::Smoke, {2.4f, 0.0f, 0.6f, 0.0f, 0.55f, 2}, {Rnd(fx, -30.0f, 30.0f), -72.0f});
                }
            }
            for (int k = 0; k < 3; ++k) {
                Beat again(fx, 0.92f + 0.9f * static_cast<float>(k));
                const Vector2 p = At(c.at, 2.1f * static_cast<float>(k) + 0.5f, s * 0.26f);
                Flash(fx, p, s * 0.6f, ramp, 0.18f);
                burst(p, s * 0.62f, 440.0f);
                for (int i = 0; i < 4; ++i) {
                    Beat beat(fx, 0.08f * static_cast<float>(i + 1));
                    burst(At(c.at, 2.4f * static_cast<float>(i) + static_cast<float>(k), s * Rnd(fx, 0.45f, 0.85f)), s * 0.24f, 300.0f);
                }
                Smoke(fx, p, s * 0.2f, 3, s * 0.2f, 0.5f);
                fx.Sound("mythic/blast_chain", c.at, 4, 0.85f);
                fx.Sound("mythic/eruption", c.at, 3, 0.6f);
                fx.Shake(0.15f);
            }
            for (int i = 0; i < 10; ++i) SoundAt(fx, 0.57f + 0.335f * static_cast<float>(i) + Rnd(fx, 0.0f, 0.2f), "mythic/lava_glug", Around(fx, c.at, s * 0.7f), 2, 0.55f);
            break;
        }
        case Act::Fall: {  // one of the rocks comes down
            Drop(fx, S::VolcanicRock, c.at, 30.0f * s, {Rnd(fx, -120.0f, 120.0f), -400.0f}, 0.28f, false, ramp);
            Beat land(fx, 0.28f);
            Flash(fx, c.at, 80.0f * s, ramp, 0.14f);
            burst(c.at, 84.0f * s, 280.0f);
            fx.Sound("mythic/bomb", c.at, 3, 0.8f);
            if (s >= 1.0f || fx.RandomUnit() < 0.35f) fx.Sound("mythic/explosion", c.at, 2, 0.45f);
            fx.Shake(0.075f * s);
            break;
        }
        case Act::Tick:
            Burning(fx, c, ramp, 30.0f, 72.0f);
            if (!c.last && Chance(fx, c, 5.0f)) {  // it spits
                const Vector2 p = Around(fx, c.at, s * 0.85f);
                Geyser(fx, p, 74.0f, ramp, 3, 1.1f, {0.45f, 0.5f, 1.0f, 0.3f, 0.35f, 1});
                Throw(fx, p, 4, Matter::Ember, ramp, {4.6f, 90.0f, 240.0f, 0.0f, kTau, 4.0f, 0.9f});
            }
            if (!c.last && Chance(fx, c, 1.6f)) Smoke(fx, Around(fx, c.at, s * 0.7f), 4.0f, 1, s * 0.12f, 0.42f);
            break;
        case Act::Aura:  // it drips, and smokes from the shoulders
            if (Chance(fx, c, 4.5f)) Throw(fx, Around(fx, c.at, s * 0.8f, 0.4f), 1, Matter::Ember, ramp, {4.0f, 24.0f, 70.0f, 0.0f, kTau, 3.0f, 0.8f});
            if (Chance(fx, c, 2.4f)) Jet(fx, At(c.at, c.angle + kPi + Rnd(fx, -0.9f, 0.9f), s * 0.6f), kUp + Rnd(fx, -0.4f, 0.4f), s * Rnd(fx, 0.5f, 0.8f), s * 0.17f, ramp, {0.45f, 0.5f, 0.95f, 0.25f, 0.45f, 1}, 0.4f);
            if (Chance(fx, c, 1.1f)) Cloud(fx, Around(fx, c.at, s * 0.6f), s * 0.36f, R::Smoke, {1.1f, 0.0f, 0.34f, 0.0f, 0.6f, 1}, {0.0f, -34.0f});
            if (Chance(fx, c, 4.0f)) Motes(fx, c.at, s * 0.9f, 1, ramp, 3.0f, 60.0f);
            break;
        default: break;
    }
}

// ---- Cerberus: hunger. Everything comes in threes: heads, bites, howls. Crimson fire low over the ground. ---------------
void Cerberus(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::CerberusBlood;
    const float s = c.size;
    const auto tongues = [&](Vector2 at, int count, float reach, float angle, float spread, float life) {
        for (int i = 0; i < count; ++i) {
            const float a = angle + ((static_cast<float>(i) + 0.5f) / static_cast<float>(count) - 0.5f) * spread + Rnd(fx, -0.1f, 0.1f);
            Beat beat(fx, Rnd(fx, 0.0f, 0.04f));
            Jet(fx, At(at, a, reach * 0.14f), a, reach * Rnd(fx, 0.75f, 1.1f), reach * Rnd(fx, 0.11f, 0.16f), ramp, {life * Rnd(fx, 0.85f, 1.15f), 0.58f, 1.0f, 0.4f, 0.6f, 2}, 0.35f);
        }
    };
    const auto hellfire = [&](Vector2 at, float r) {
        Flash(fx, at, r * 1.1f, ramp, 0.16f);
        Blast(fx, at, r * 0.8f, ramp, {0.5f, 0.5f, 1.0f, 0.9f, 0.6f, 2}, 0.75f);
        tongues(at, 9, r * 1.1f, 0.0f, kTau, 0.44f);
        Blaze(fx, at, r * 0.9f, ramp, r > 70.0f ? 8 : 4);
        Throw(fx, at, 16, Matter::Ember, ramp, {4.4f, r * 2.1f, 270.0f, 0.0f, kTau, 6.0f, 0.95f, true});
    };
    switch (c.act) {
        case Act::Strike: {
            const int heads = c.last ? 3 : 1;
            for (int h = 0; h < heads; ++h) {
                Beat beat(fx, 0.05f * static_cast<float>(h));
                const float a = c.angle + (heads == 1 ? Rnd(fx, -0.4f, 0.4f) : 0.55f * static_cast<float>(h - 1));
                Jaws(fx, At(c.at, a, -s * 0.1f), a, s * 1.15f, ramp, {0.28f, 0.55f, 1.0f, 0.6f, 0.5f, 2});
            }
            tongues(c.at, c.last ? 7 : 3, s * (c.last ? 1.7f : 1.2f), c.angle, 1.8f, 0.34f);
            fx.Sound("mythic/bite", c.at, 2, 0.75f, 0.05f);
            if (c.last) {
                fx.Sound("mythic/growl", c.at, 3, 0.7f, 0.3f);
                fx.Shake(0.1f);
            }
            break;
        }
        case Act::Hit:
            Blast(fx, c.at, s * 0.95f * c.power, ramp, {0.3f, 0.5f, 1.0f, 0.6f, 0.6f, 2}, 0.9f);
            tongues(c.at, 3, s * 1.6f, c.angle, 1.6f, 0.3f);
            Throw(fx, c.at, 6, Matter::Ember, ramp, {3.6f, 150.0f, 170.0f, c.angle, 2.2f, 4.0f, 0.6f});
            fx.Sound("mythic/fang_hit", c.at, 2, 0.6f, 0.05f);
            break;
        case Act::Bite:  // Triple Bite: the first head
            Streak(fx, At(c.from, c.angle, 20.0f), c.at, 26.0f, ramp, {0.24f, 0.55f, 0.95f, 0.5f, 0.6f, 1});
            Jaws(fx, c.at, c.angle, s * 1.8f, ramp, {0.3f, 0.55f, 1.0f, 0.6f, 0.5f, 2});
            tongues(c.at, 4, s * 2.0f, c.angle, 1.5f, 0.3f);
            fx.Sound("mythic/bite", c.at, 3, 0.85f, 0.02f);
            fx.Sound("mythic/lunge", c.from, 3, 0.7f, 0.1f);
            fx.Shake(0.08f);
            break;
        case Act::Follow: {  // the second from the side, the third tears it open
            const bool last = c.index >= 2;
            const float a = c.angle + (last ? 0.0f : 0.9f);
            Jaws(fx, c.at, a, s * (last ? 2.6f : 1.9f), ramp, {last ? 0.4f : 0.3f, 0.55f, 1.0f, 0.7f, 0.5f, 2});
            fx.Sound("mythic/bite", c.at, 3, last ? 1.0f : 0.85f, 0.02f);
            if (last) {
                hellfire(c.at, s * 3.4f);
                Spirit(fx, S::HellMaw, Add(c.at, {0.0f, -s * 1.6f}), s * 1.9f, kUp, 60.0f, 0.5f, true, ramp);
                fx.Sound("mythic/growl", c.at, 3, 0.8f, 0.1f);
                fx.Sound("mythic/explosion", c.at, 4, 0.9f, 0.04f);
                fx.Shake(0.25f);
            } else {
                tongues(c.at, 4, s * 2.0f, a, 1.5f, 0.3f);
                fx.Shake(0.07f);
            }
            break;
        }
        case Act::Launch:
            Blast(fx, At(c.at, c.angle + kPi, 14.0f), 62.0f, ramp, {0.34f, 0.5f, 1.0f, 0.7f, 0.6f, 1}, 0.8f);
            tongues(c.at, 6, 120.0f, c.angle + kPi, 1.7f, 0.36f);
            if (c.style != "m_charge") break;  // the short lunge of Triple Bite has no voice of its own
            Spirit(fx, S::HellMaw, At(c.at, c.angle, 56.0f), 70.0f, c.angle, 420.0f, 0.42f, true, ramp);
            fx.Sound("mythic/charge", c.at, 4, 0.85f, 0.1f);
            fx.Sound("mythic/growl", c.at, 3, 0.7f, 0.3f);
            break;
        case Act::Dash:
            if (Chance(fx, c, 30.0f)) {  // three lines of fire, one for each head
                const Vector2 p = At(c.at, c.angle + kPi * 0.5f, 26.0f * static_cast<float>(static_cast<int>(fx.RandomUnit() * 2.99f) - 1));
                Streak(fx, At(p, c.angle, 40.0f), At(p, c.angle + kPi, Rnd(fx, 90.0f, 130.0f)), Rnd(fx, 13.0f, 20.0f), ramp, {0.32f, 0.55f, 1.0f, 0.5f, 0.6f, 1});
            }
            if (Chance(fx, c, 26.0f)) Throw(fx, c.at, 1, Matter::Ember, ramp, {4.0f, 110.0f, 120.0f, c.angle + kPi, 1.6f, 16.0f, 0.7f});
            if (c.style == "m_charge") fx.Sound("mythic/claw_scrape", c.at, 2, 0.5f, 0.12f);
            break;
        case Act::RunDown:
            Blast(fx, c.at, 48.0f, ramp, {0.32f, 0.5f, 1.0f, 0.6f, 0.6f, 2}, 0.8f);
            tongues(c.at, 4, 74.0f, c.angle, 1.6f, 0.3f);
            fx.Sound("mythic/charge_hit", c.at, 3, 0.8f, 0.05f);
            break;
        case Act::Land:
            if (c.style != "m_charge") {
                hellfire(c.at, std::max(s, 70.0f) * 0.9f);
                fx.Sound("mythic/explosion", c.at, 4, 0.9f, 0.04f);
                fx.Shake(0.2f);
                break;
            }
            hellfire(c.at, s);
            Front(fx, c.at, s * 1.1f, ramp, {0.45f, 0.5f, 0.9f, 0.7f, 0.65f, 1}, 0.0f, 0.0f, 0.42f);
            for (int i = 0; i < 3; ++i) {
                Beat beat(fx, 0.07f + 0.06f * static_cast<float>(i));
                hellfire(At(c.at, c.angle + 2.1f * static_cast<float>(i - 1), s * 0.6f), s * 0.42f);
            }
            Smoke(fx, c.at, s * 0.5f, 3, s * 0.24f, 0.42f);
            fx.Sound("mythic/explosion_big", c.at, 4, 0.9f, 0.04f);
            fx.Shake(0.5f);
            break;
        case Act::Pulse:  // Hellfire Roar: three throats, three storms of fire
            Spirit(fx, S::HellMaw, Add(c.at, {0.0f, -s * 0.42f}), s * 0.3f, kUp, 40.0f, 0.65f, true, ramp);
            for (int h = 0; h < 3; ++h) {
                Beat beat(fx, 0.05f * static_cast<float>(h));
                Breath(fx, c.at, kUp + kTau * static_cast<float>(h) / 3.0f, 1.9f, s, ramp, {0.6f, 0.5f, 0.9f, 0.8f, 0.6f, 1});
            }
            tongues(c.at, 15, s * 0.98f, 0.0f, kTau, 0.55f);
            {
                Beat beat(fx, 0.13f);
                Front(fx, c.at, s * 1.05f, ramp, {0.5f, 0.5f, 1.0f, 0.8f, 0.65f, 1}, 0.0f, 0.0f, 0.46f);
                Throw(fx, c.at, 26, Matter::Ember, ramp, {4.4f, s * 1.7f, 220.0f, 0.0f, kTau, s * 0.2f, 0.95f, true});
                Throw(fx, c.at, 9, Matter::Clod, R::Smoke, {5.0f, s * 1.1f, 230.0f, 0.0f, kTau, s * 0.3f, 1.1f});
                fx.Sound("mythic/rock_crack", c.at, 3, 0.8f);
            }
            Trace(fx, c.at, s * 0.7f, ramp, 2.6f);
            Blaze(fx, c.at, s * 0.9f, ramp, 14);
            fx.Sound("mythic/roar3", c.at, 4, 1.0f, 0.2f);
            fx.Shake(0.35f);
            break;
        case Act::Gather:
            Gather(fx, c.at, 140.0f, ramp, Matter::Ember);
            tongues(c.at, 9, 96.0f, 0.0f, kTau, 0.5f);
            fx.Sound("mythic/growl", c.at, 4, 0.9f, 0.1f);
            fx.Sound("mythic/pressure", c.at, 5, 0.9f, 0.3f);
            fx.Sound("mythic/rumble", c.at, 4, 0.9f, 0.1f);
            break;
        case Act::Windup:
            if (Chance(fx, c, 24.0f)) {
                const Vector2 p = Around(fx, c.at, 60.0f + 120.0f * c.spread, 0.3f);
                Jet(fx, p, kUp + Rnd(fx, -0.3f, 0.3f), 50.0f + 60.0f * c.spread, 16.0f, ramp, {0.36f, 0.6f, 1.0f, 0.3f, 0.6f, 1}, 0.4f);
            }
            if (Chance(fx, c, 26.0f)) Streak(fx, At(c.at, Rnd(fx, 0.0f, kTau), 170.0f), c.at, 9.0f, ramp, {0.26f, 0.6f, 0.85f, 0.3f, 0.6f, 1});
            if (Chance(fx, c, 6.0f)) fx.Shake(0.05f + 0.1f * c.spread);
            break;
        case Act::Nova: {  // Gates of Hell: the great jaws shut on the field, six fires break out of it, then hell itself
            for (float side : {-1.0f, 1.0f}) Claws(fx, At(c.at, side * kPi * 0.5f, s * 0.5f), side * kPi * 0.5f, 2.3f, s * 0.62f, ramp, 1, side < 0.0f, {0.5f, 0.52f, 1.0f, 0.8f, 0.5f, 2}, 0.95f);
            Blast(fx, c.at, s * 0.6f, ramp, {0.6f, 0.5f, 1.0f, 1.0f, 0.55f, 1}, 0.7f);
            Front(fx, c.at, s * 1.0f, ramp, {0.6f, 0.48f, 0.9f, 0.8f, 0.65f, 1}, 0.0f, 0.0f, 0.42f);
            Spirit(fx, S::HellMaw, Add(c.at, {0.0f, -s * 0.34f}), s * 0.3f, kUp, 44.0f, 0.85f, true, ramp);
            Throw(fx, c.at, 36, Matter::Ember, ramp, {5.0f, s * 1.5f, 380.0f, 0.0f, kTau, 16.0f, 1.2f, true});
            Boiling(fx, c.at, s, 5.0f);
            Blaze(fx, c.at, s * 0.9f, ramp, 14);
            fx.Sound("mythic/hellgate", c.at, 5, 1.0f, 0.3f);
            fx.Sound("mythic/roar3", c.at, 5, 1.0f, 0.2f);
            fx.Shake(0.5f);
            for (int i = 0; i < 6; ++i) {
                Beat beat(fx, 0.13f + 0.164f * static_cast<float>(i));
                const float a = kUp + 2.4f * static_cast<float>(i);
                const Vector2 p = At(c.at, a, s * (0.42f + 0.075f * static_cast<float>(i)));
                hellfire(p, s * 0.32f);
                Geyser(fx, p, s * 0.58f, ramp, 4, 1.1f, {0.6f, 0.55f, 1.0f, 0.5f, 0.6f, 2});
                Throw(fx, p, 4, Matter::Stone, ramp, {9.0f, 170.0f, 330.0f, 0.0f, kTau, 8.0f, 1.3f, false, S::VolcanicRock});
                fx.Sound("mythic/eruption", p, 4, 0.55f);
                fx.Shake(0.11f);
            }
            Beat last(fx, 1.07f);
            Flash(fx, c.at, s * 1.1f, ramp, 0.22f);
            Blast(fx, c.at, s * 0.85f, ramp, {0.8f, 0.5f, 1.0f, 1.0f, 0.55f, 2}, 0.6f);
            tongues(c.at, 18, s * 1.15f, 0.0f, kTau, 0.7f);
            Front(fx, c.at, s * 1.12f, ramp, {0.6f, 0.5f, 0.9f, 0.8f, 0.65f, 1}, 0.0f, 0.0f, 0.4f);
            Throw(fx, c.at, 40, Matter::Ember, ramp, {5.2f, s * 1.8f, 430.0f, 0.0f, kTau, 18.0f, 1.3f, true});
            fx.Sound("mythic/explosion_big", c.at, 4, 0.9f);
            fx.Shake(0.61f);
            Beat smoke(fx, 0.2f);
            Smoke(fx, c.at, s * 0.7f, 7, s * 0.2f, 0.45f);
            break;
        }
        case Act::Tick: Burning(fx, c, ramp, s > 200.0f ? 54.0f : 26.0f, s > 200.0f ? 90.0f : 58.0f); break;
        case Act::Aura:  // low crimson fire along the back, breath smoking out of three mouths
            if (Chance(fx, c, 4.5f)) Jet(fx, At(c.at, c.angle + kPi + Rnd(fx, -1.1f, 1.1f), s * Rnd(fx, 0.4f, 0.9f)), c.angle + kPi + Rnd(fx, -0.4f, 0.4f), s * Rnd(fx, 0.5f, 0.85f), s * 0.15f, ramp, {0.42f, 0.55f, 0.95f, 0.25f, 0.6f, 1}, 0.4f);
            if (Chance(fx, c, 3.0f)) {
                const float a = c.angle + 0.6f * static_cast<float>(static_cast<int>(fx.RandomUnit() * 2.99f) - 1);
                Motes(fx, At(c.at, a, s * 1.15f), 4.0f, 1, ramp, 2.8f, 50.0f);
            }
            if (Chance(fx, c, 4.0f)) Motes(fx, c.at, s, 1, ramp, 2.8f, 70.0f);
            break;
        default: break;
    }
}

}  // namespace elymon::vfx::art
