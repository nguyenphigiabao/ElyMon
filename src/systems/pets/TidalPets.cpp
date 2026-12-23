#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BeastArt.h"
#include "systems/MythicVfx.h"

// Mythical Tidal. The leviathan is pressure: navy water, jaws, walls of sea that take their time. The kraken is the dark
// under it: violet ink and arms, each on its own. The hippocampus is surf: bright, quick, all spray and foam.
namespace elymon::vfx {
namespace art {
using namespace math;
using namespace kit;
using S = VfxSprite;
using R = VfxRamp;

namespace {
constexpr float kUp = -kPi * 0.5f;
constexpr Color kArm{196, 160, 240, 255};  // the kraken's arms, as dark a violet as its own

void Bubbles(EffectsSystem& fx, Vector2 at, int count, float from, R ramp, float size = 5.0f) {
    Drift(fx, S::Bubble1, at, count, {size, 26.0f, kUp, 2.0f, -46.0f, 1.0f, 0.9f, from, 0.0f, RampTone(ramp, 3)});
}
void Drops(EffectsSystem& fx, Vector2 at, int count, R ramp, float speed, float lift, float a = 0.0f, float spread = kTau, float size = 5.0f) {
    Throw(fx, at, count, Matter::Water, ramp, {size, speed, lift, a, spread, 10.0f, 1.0f, true});
}
// Breakers rolling away from `at`, each a crest of its own (never a closed ring).
void Breakers(EffectsSystem& fx, Vector2 at, float reach, int count, float size, float angle, float spread, float life) {
    for (int i = 0; i < count; ++i) {
        const float a = angle + ((static_cast<float>(i) + 0.5f) / static_cast<float>(count) - 0.5f) * spread + Rnd(fx, -0.08f, 0.08f);
        const float far = reach * Rnd(fx, 0.85f, 1.05f);
        Travel(fx, S::TidalWave, At(at, a, far * 0.32f), size * Rnd(fx, 0.8f, 1.15f), a, far * 0.68f / life * 1.5f, 1.2f, life, true, WHITE, VfxLayer::Over, VfxBlend::Alpha, 0.95f, 1.25f);
    }
}
// The sea breaking out of the middle: a few swells, each its own way, its own distance, a moment after the last. The gaps
// between them stay open, so they never read as a ring (owner, 2026-12-22).
void Swells(EffectsSystem& fx, Vector2 at, float reach, float size, float first, int ways, R ramp, float life) {
    for (int i = 0; i < ways; ++i) {
        Beat beat(fx, 0.07f * static_cast<float>(i));
        const float a = first + kTau * static_cast<float>(i) / static_cast<float>(ways) + Rnd(fx, -0.25f, 0.25f), far = reach * (i % 2 == 0 ? 1.06f : 0.74f) * Rnd(fx, 0.86f, 1.04f);
        const float fan = kTau / static_cast<float>(ways) * 0.46f;
        Breakers(fx, At(at, a, reach * 0.06f), far, 3, size * (i % 2 == 0 ? 1.0f : 0.78f), a, fan, life * Rnd(fx, 0.86f, 1.1f));
        Wave(fx, at, far * 0.95f, ramp, life * 0.8f, 0.6f, a, fan * 1.3f);  // soft water behind the crests, never banded pools on the grass
        Drops(fx, At(at, a, far * 0.35f), 7, ramp, far * 1.2f, 300.0f, a, fan, 6.0f);
    }
}
// One arm of the kraken: up out of the water beside its target, then down on it.
void ArmSlam(EffectsSystem& fx, Vector2 foot, Vector2 at, float size, float rise) {
    constexpr R ramp = R::KrakenAbyss;
    const float a = std::atan2(at.y - foot.y, at.x - foot.x);
    Splash(fx, foot, size * 0.5f, ramp, 0.8f);
    Mark(fx, S::KrakenArm, Add(foot, {0.0f, -size * 0.45f}), size, -0.25f * std::cos(a), kArm, rise + 0.05f, VfxLayer::Over, 1.12f);
    fx.Sound("tidal/tentacle_rise", foot, 3, 0.6f, 0.08f);
    Beat down(fx, rise);
    Mark(fx, S::KrakenArm, Lerp(foot, at, 0.5f), size * 1.05f, a + kPi * 0.5f, kArm, 0.42f, VfxLayer::Over, 0.98f);
    Blast(fx, at, size * 0.8f, ramp, {0.4f, 0.35f, 1.0f, 0.4f, 0.35f, 2}, 0.7f);
    Splash(fx, at, size * 0.7f, ramp, 1.1f);
    Drops(fx, at, 8, ramp, size * 2.4f, 300.0f);
    fx.Sound("tidal/tentacle_slam", at, 4, 0.85f);
}
}  // namespace

// ---- Leviathan: the deep sea itself, slow to come and impossible to stop. ----------------------------------------------
void Leviathan(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::LeviathanDeep;
    const float s = c.size;
    const auto pressure = [&](Vector2 at, float r, std::uint8_t layer = 2) {  // squeezed water letting go: a hard burst, a wall, spray thrown high
        Flash(fx, at, r * 0.9f, ramp, 0.16f);
        Blast(fx, at, r * 0.72f, ramp, {0.46f, 0.36f, 1.0f, 0.7f, 0.35f, layer}, 0.6f);
        Front(fx, at, r * 1.05f, ramp, {0.46f, 0.3f, 0.95f, 0.5f, 0.35f, 1}, 0.0f, 0.0f, 0.5f);
        Drops(fx, at, 8 + static_cast<int>(r * 0.06f), ramp, r * 2.0f, 320.0f, 0.0f, kTau, 6.0f);
        Bubbles(fx, at, 5, r * 0.6f, ramp);
    };
    switch (c.act) {
        case Act::Strike:  // Abyssal Fang
            Jaws(fx, c.at, c.angle, s * 0.8f, ramp, {0.36f, 0.32f, 1.0f, 0.4f, 0.35f, 2});
            Streak(fx, At(c.at, c.angle + kPi, s * 1.1f), At(c.at, c.angle, s * 0.3f), s * 0.34f, ramp, {0.24f, 0.35f, 0.8f, 0.3f, 0.35f, 1});
            Drops(fx, c.at, 7, ramp, 170.0f, 210.0f, c.angle, 2.2f);
            fx.Sound("tidal/fang", c.at, 2, 0.8f, 0.06f);
            if (c.last) {
                Beat beat(fx, 0.05f);
                pressure(c.at, s * 1.9f);
                fx.Sound("tidal/pressure", c.at, 4, 0.85f);
                fx.Shake(0.16f);
            }
            break;
        case Act::Hit:
            Blast(fx, c.at, s * c.power, ramp, {0.32f, 0.35f, 1.0f, 0.4f, 0.35f, 2}, 0.7f);
            Drops(fx, c.at, 6, ramp, 150.0f, 200.0f, c.angle, 2.4f);
            fx.Sound("tidal/fang_hit", c.at, 2, 0.6f, 0.05f);
            break;
        case Act::Launch:  // Abyssal Bite: it leaves as a torpedo
            Jet(fx, c.at, c.angle + kPi, 170.0f, 44.0f, ramp, {0.4f, 0.35f, 1.0f, 0.4f, 0.35f, 1});
            Splash(fx, c.at, 74.0f, ramp, 0.8f);
            fx.Sound("tidal/rush", c.at, 3, 0.9f, 0.05f);
            break;
        case Act::Land:
            Streak(fx, c.from, c.at, 46.0f, ramp, {0.42f, 0.35f, 0.95f, 0.4f, 0.35f, 1});
            Splash(fx, c.at, std::max(80.0f, s * 0.8f), ramp, 1.0f);
            fx.Sound("tidal/splash", c.at, 4, 0.85f, 0.05f);
            fx.Shake(0.15f);
            break;
        case Act::Bite: {
            const float r = std::max(140.0f, s * 3.4f);
            Swirl(fx, c.at, r * 0.8f, ramp, {0.34f, 0.35f, 0.85f, 0.3f, 0.35f, 1}, 0.9f, 3, 0.2f);
            fx.Sound("tidal/roar", c.at, 3, 0.55f, 0.2f);
            Beat beat(fx, 0.04f);
            Jaws(fx, c.at, c.angle, r * 0.62f, ramp, {0.46f, 0.35f, 1.0f, 0.6f, 0.35f, 2});
            Beat shut(fx, 0.08f);
            pressure(c.at, r);
            fx.Sound("tidal/jaw_snap", c.at, 4, 0.9f);
            fx.Sound("tidal/pressure", c.at, 4, 0.85f);
            fx.Shake(0.22f);
            break;
        }
        case Act::Cone:  // Tidal Surge: one swell, a second behind it
            Spirit(fx, S::LeviathanSpirit, Add(At(c.at, c.angle, s * 0.2f), {0.0f, -s * 0.12f}), s * 0.24f, c.angle, s * 1.5f, 0.5f, true, ramp);
            Breakers(fx, c.at, s * 1.05f, 6, s * 0.23f, c.angle, c.spread * 0.92f, 0.52f);
            Wave(fx, c.at, s * 0.98f, ramp, 0.55f, 0.8f, c.angle, c.spread);
            Drops(fx, At(c.at, c.angle, s * 0.4f), 22, ramp, s * 1.0f, 300.0f, c.angle, c.spread, 6.0f);
            fx.Sound("tidal/wave_big", c.at, 4, 0.95f, 0.05f);
            fx.Sound("tidal/roar", c.at, 3, 0.6f, 0.15f);
            fx.Shake(0.2f);
            {
                Beat beat(fx, 0.3f);
                Wave(fx, c.at, s * 1.05f, ramp, 0.5f, 0.32f, c.angle, c.spread * 0.9f);
                Drops(fx, At(c.at, c.angle, s * 0.6f), 10, ramp, s * 0.8f, 240.0f, c.angle, c.spread);
                fx.Sound("tidal/wave", c.at, 3, 0.7f);
            }
            for (float rel : {-0.3f, 0.0f, 0.3f}) Trace(fx, At(c.at, c.angle + rel * c.spread, s * 0.66f), s * 0.24f, ramp, 3.0f);
            break;
        case Act::Zone:  // Maelstrom: the sea turns, faster toward the middle (it keeps turning in Act::Tick)
            Swirl(fx, c.at, s * 1.05f, ramp, {1.1f, 0.35f, 0.95f, 0.4f, 0.4f, 1}, 0.9f, 4, 0.12f);
            Swirl(fx, c.at, s * 0.6f, ramp, {0.9f, 0.4f, 0.95f, 0.5f, 0.35f, 2}, 1.0f, 3, 0.15f);
            Splash(fx, c.at, s * 0.45f, ramp, 1.0f);
            Drops(fx, c.at, 14, ramp, s * 1.3f, 270.0f);
            fx.SoundLoop("tidal/whirl_loop", c.at, c.time, 3, 0.6f);
            fx.Sound("tidal/whirl", c.at, 4, 0.85f, 0.05f);
            fx.Sound("tidal/roar", c.at, 3, 0.5f, 0.2f);
            fx.Shake(0.15f);
            break;
        case Act::Burst:  // and closes over itself
            pressure(c.at, s * 0.95f);
            Geyser(fx, c.at, s * 0.8f, ramp, 6, 2.6f, {0.5f, 0.35f, 1.0f, 0.4f, 0.35f, 2});
            fx.Sound("tidal/collapse", c.at, 4, 0.85f, 0.05f);
            fx.Shake(0.3f);
            break;
        case Act::Gather:  // the water of the whole field comes to it
            Gather(fx, c.at, 170.0f, ramp, Matter::Water);
            Swirl(fx, c.at, 180.0f, ramp, {0.9f, 0.35f, 0.9f, 0.4f, 0.4f, 1}, 0.9f, 4, 0.2f);
            Splash(fx, c.at, 90.0f, ramp, 1.2f);
            fx.Sound("tidal/gather", c.at, 5, 0.9f, 0.15f);
            fx.Sound("tidal/roar", c.at, 4, 0.8f, 0.1f);
            fx.Sound("tidal/column", c.at, 5, 1.0f, 0.05f);
            break;
        case Act::Windup:
            if (Chance(fx, c, 8.0f)) Swirl(fx, c.at, 190.0f - 80.0f * c.spread, ramp, {0.45f, 0.35f, 0.8f, 0.3f, 0.4f, 1}, 0.95f, 3, 0.25f);
            if (Chance(fx, c, 26.0f)) {
                const float a = Rnd(fx, 0.0f, kTau);
                Travel(fx, S::Droplet, At(c.at, a, 220.0f), Rnd(fx, 6.0f, 10.0f), a + kPi, 520.0f, 0.0f, 0.38f, true, RampTone(ramp, 2), VfxLayer::Over, VfxBlend::Alpha, 0.95f, 0.5f);
            }
            if (Chance(fx, c, 7.0f)) fx.Shake(0.05f + 0.12f * c.spread);
            break;
        case Act::Nova: {  // Wrath of the Deep: the sea stands up behind its king, falls, and goes over everything, three times
            Spirit(fx, S::LeviathanSpirit, Add(c.at, {0.0f, -s * 0.38f}), s * 0.34f, kUp, 40.0f, 1.15f, true, ramp);
            pressure(c.at, s * 0.72f, 1);  // under the king: it must stay seen
            Geyser(fx, c.at, s * 0.7f, ramp, 9, 3.0f, {0.6f, 0.36f, 1.0f, 0.6f, 0.35f, 1});
            Drops(fx, c.at, 34, ramp, s * 1.0f, 480.0f, 0.0f, kTau, 7.0f);
            fx.SoundLoop("tidal/surf_loop", c.at, c.time > 0.0f ? c.time : 4.0f, 3, 0.5f);
            fx.Sound("tidal/pressure", c.at, 4, 0.85f, 0.05f);
            fx.Sound("tidal/roar", c.at, 5, 1.0f, 0.1f);
            fx.Shake(0.5f);
            constexpr float kStart[3] = {0.08f, 0.38f, 0.6f};
            for (int w = 0; w < 3; ++w) {
                Beat beat(fx, kStart[w]);
                const float fw = static_cast<float>(w);
                Swells(fx, c.at, s * (1.0f + 0.04f * fw), s * (0.3f - 0.04f * fw), 0.5f + 1.05f * fw, 3, ramp, 0.95f - 0.08f * fw);
                fx.Sound(w == 0 ? "tidal/tsunami" : "tidal/wave_big", c.at, w == 0 ? 5 : 4, w == 0 ? 1.0f : w == 1 ? 0.8f : 0.7f);
                fx.Shake(w == 0 ? 0.25f : 0.1f);
            }
            for (int i = 0; i < 7; ++i) {  // what was thrown up comes down again
                Beat beat(fx, 0.55f + 0.06f * static_cast<float>(i));
                Splash(fx, At(c.at, 2.4f * static_cast<float>(i), s * (0.35f + 0.08f * static_cast<float>(i))), s * 0.13f, ramp, 1.0f);
            }
            SoundAt(fx, 0.82f, "tidal/wave", c.at, 3, 0.7f);
            Bubbles(fx, c.at, 16, s * 0.9f, ramp, 7.0f);
            break;
        }
        case Act::Tick:
            if (c.index == 1) {  // the maelstrom
                if (Chance(fx, c, 4.5f)) Swirl(fx, c.at, s * Rnd(fx, 0.75f, 1.02f), ramp, {0.75f, 0.35f, 0.8f, 0.3f, 0.4f, 1}, 0.95f, 4, 0.12f);
                if (Chance(fx, c, 22.0f)) {
                    const float a = Rnd(fx, 0.0f, kTau);
                    Travel(fx, S::Droplet, At(c.at, a, s * 0.95f), Rnd(fx, 5.0f, 9.0f), a + kPi * 0.72f, s * 1.3f, 0.4f, 0.55f, true, RampTone(ramp, 2), VfxLayer::Over, VfxBlend::Alpha, 0.9f, 0.6f);
                }
                if (Chance(fx, c, 8.0f)) Bubbles(fx, Around(fx, c.at, s * 0.5f), 1, 6.0f, ramp);
                break;
            }
            if (Chance(fx, c, c.last ? 2.0f : 7.0f)) Bubbles(fx, Around(fx, c.at, s * 0.95f), 1, 6.0f, ramp, 6.0f);
            if (!c.last && Chance(fx, c, 2.4f)) {  // the flood still breaks here and there
                const float a = Rnd(fx, 0.0f, kTau);
                const Vector2 p = At(c.at, a, s * Rnd(fx, 0.3f, 0.75f));
                Travel(fx, S::TidalWave, p, s * 0.12f, a, 90.0f, 0.8f, 0.8f, true, WHITE, VfxLayer::Over, VfxBlend::Alpha, 0.85f, 1.2f);
                Drops(fx, p, 4, ramp, 80.0f, 180.0f, a, 1.6f, 4.4f);
            }
            break;
        case Act::Aura:  // water that never leaves it: slow ribbons, drops falling off, bubbles
            if (Chance(fx, c, 1.8f)) Swirl(fx, c.at, s * Rnd(fx, 1.15f, 1.35f), ramp, {0.9f, 0.35f, 0.55f, 0.2f, 0.4f, 1}, 0.7f, 2, 0.6f);
            if (Chance(fx, c, 4.0f)) Bubbles(fx, c.at, 1, s * 1.1f, ramp, 4.4f);
            if (Chance(fx, c, 3.0f + 5.0f * c.spread)) Drops(fx, Around(fx, c.at, s * 0.8f), 1, ramp, 20.0f, 60.0f, 0.0f, kTau, 3.4f);
            break;
        default: break;
    }
}

// ---- Kraken: ink and arms out of the dark. -----------------------------------------------------------------------------
void Kraken(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::KrakenAbyss;
    const float s = c.size;
    const auto ink = [&](Vector2 at, float r, int puffs) {
        for (int i = 0; i < puffs; ++i) {
            const Vector2 out = FromAngle(Rnd(fx, 0.0f, kTau));
            Cloud(fx, Add(at, Scale(out, r * 0.3f)), r * Rnd(fx, 0.4f, 0.62f), ramp, {Rnd(fx, 0.8f, 1.3f), 0.15f, 0.62f, 0.0f, 0.5f, 1}, Scale(out, r * Rnd(fx, 0.4f, 0.9f)));
        }
        Throw(fx, at, puffs * 3, Matter::Slime, ramp, {4.6f, r * 2.0f, 200.0f, 0.0f, kTau, 5.0f, 0.9f});
    };
    switch (c.act) {
        case Act::Shot:
            Jet(fx, c.at, c.angle, 52.0f, 12.0f, ramp, {0.24f, 0.4f, 1.0f, 0.3f, 0.35f, 2});
            fx.Sound("tidal/orb_shot", c.at, 1, 0.6f, 0.05f);
            break;
        case Act::Hit:
            Blast(fx, c.at, s * c.power, ramp, {0.36f, 0.35f, 1.0f, 0.4f, 0.35f, 2}, 0.8f);
            ink(c.at, s * 0.9f, 2);
            fx.Sound("tidal/orb_hit", c.at, 2, 0.6f, 0.05f);
            break;
        case Act::Fly:
            if (Chance(fx, c, 14.0f)) Cloud(fx, At(c.at, c.angle + kPi, s * 0.8f), s * 0.8f, ramp, {0.5f, 0.2f, 0.55f, 0.0f, 0.5f, 1});
            if (Chance(fx, c, 18.0f)) Throw(fx, c.at, 1, Matter::Slime, ramp, {3.2f, 24.0f, 50.0f, c.angle + kPi, 1.6f, 4.0f, 0.5f});
            break;
        case Act::Zone:
            if (c.style == "t_tentacles") {  // Crushing Tentacles: they come up one after another and take turns
                ink(c.at, s * 0.6f, 5);
                fx.SoundLoop("tidal/surf_loop", c.at, c.time, 2, 0.35f);
                fx.Sound("tidal/growl", c.at, 3, 0.6f, 0.2f);
                for (int i = 0; i < 6; ++i) {
                    Beat beat(fx, i == 0 ? 0.0f : 0.02f + 0.065f * static_cast<float>(i));
                    const float a = 2.4f * static_cast<float>(i);
                    const Vector2 foot = At(c.at, a, s * 0.82f);
                    if (i % 2 == 0) {
                        ArmSlam(fx, foot, At(c.at, a + 0.3f, s * 0.2f), s * 0.44f, 0.17f);
                    } else {
                        Splash(fx, foot, s * 0.2f, ramp, 0.8f);
                        Mark(fx, S::KrakenArm, Add(foot, {0.0f, -s * 0.18f}), s * 0.4f, -0.25f * std::cos(a), kArm, 0.5f, VfxLayer::Over, 1.05f);
                    }
                    fx.Shake(0.05f);
                }
                Beat crush(fx, 0.5f);
                Blast(fx, c.at, s * 0.75f, ramp, {0.5f, 0.35f, 1.0f, 0.7f, 0.35f, 2}, 0.7f);
                Front(fx, c.at, s * 1.02f, ramp, {0.45f, 0.3f, 0.9f, 0.5f, 0.35f, 1}, 0.0f, 0.0f, 0.42f);
                Drops(fx, c.at, 22, ramp, s * 1.7f, 340.0f, 0.0f, kTau, 6.0f);
                fx.Sound("tidal/pressure", c.at, 4, 0.85f);
                fx.Shake(0.4f);
                break;
            }
            if (c.style == "t_prison") {  // Tidal Prison: arms all round, the water turning inside them
                Swirl(fx, c.at, s * 1.05f, ramp, {1.0f, 0.35f, 0.95f, 0.4f, 0.4f, 1}, 0.9f, 5, 0.15f);
                ink(c.at, s * 0.5f, 4);
                fx.SoundLoop("tidal/whirl_loop", c.at, c.time, 3, 0.5f);
                fx.Sound("tidal/whirl", c.at, 3, 0.8f, 0.05f);
                fx.Sound("tidal/growl", c.at, 4, 0.8f, 0.15f);
                const float held = std::max(0.9f, std::min(c.time, 4.0f) * 0.95f);
                for (int i = 0; i < 9; ++i) {  // they come up at the rim and fold down over the middle, tips crossing (owner, 2026-12-23)
                    Beat beat(fx, 0.042f * static_cast<float>(i));
                    const float a = kTau * static_cast<float>((i * 4) % 9) / 9.0f, side = i % 2 == 0 ? 1.0f : -1.0f;
                    const Vector2 foot = At(c.at, a, s * 0.96f);
                    Splash(fx, foot, s * 0.17f, ramp, 0.9f);
                    Stand(fx, S::KrakenArm, foot, s * (i % 3 == 0 ? 0.5f : 0.42f), a - kPi * 0.5f + side * Rnd(fx, 0.16f, 0.34f), held, 0.2f, kArm);
                    if (i % 3 == 0) fx.Sound("tidal/tentacle_rise", foot, 3, 0.55f, i == 0 ? 0.1f : 0.0f);
                }
                for (int i = 0; i < 4; ++i) {  // and pull tight
                    Beat beat(fx, 0.5f + 0.75f * static_cast<float>(i));
                    if (0.5f + 0.75f * static_cast<float>(i) > held - 0.3f) break;
                    Swirl(fx, c.at, s * 0.55f, ramp, {0.45f, 0.4f, 0.9f, 0.4f, 0.4f, 1}, 0.95f, 4, 0.2f);
                    Drops(fx, c.at, 9, ramp, s * 1.3f, 240.0f);
                }
                break;
            }
            // Kraken's Wrath: the maelstrom itself is drawn with the zone; the arms are Act::Fall
            Spirit(fx, S::KrakenSpirit, Add(c.at, {0.0f, -s * 0.3f}), s * 0.34f, kUp, 34.0f, 1.1f, true, ramp);
            Flash(fx, c.at, s * 0.85f, ramp, 0.2f);
            Blast(fx, c.at, s * 0.55f, ramp, {0.55f, 0.35f, 1.0f, 0.8f, 0.35f, 2}, 0.65f);
            Swells(fx, c.at, s * 1.05f, s * 0.25f, 0.4f, 4, ramp, 0.8f);
            ink(c.at, s * 0.7f, 9);
            Drops(fx, c.at, 28, ramp, s * 1.2f, 400.0f, 0.0f, kTau, 7.0f);
            fx.SoundLoop("tidal/sea_loop", c.at, c.time, 3, 0.55f);
            fx.Sound("tidal/growl", c.at, 5, 1.0f, 0.1f);
            fx.Sound("tidal/wave_big", c.at, 4, 0.85f, 0.1f);
            fx.Shake(0.3f);
            break;
        case Act::Bite: {  // Abyssal Grasp: one long arm out of its shadow, round the prey, and back
            const float reach = Distance(c.from, c.at), a = c.angle;
            ink(c.from, 46.0f, 2);
            Mark(fx, S::KrakenArm, Lerp(c.from, c.at, 0.5f), std::max(60.0f, reach * 0.6f), a + kPi * 0.5f, kArm, 0.55f, VfxLayer::Over, 0.75f);
            Streak(fx, c.from, c.at, 30.0f, ramp, {0.34f, 0.35f, 0.9f, 0.3f, 0.35f, 1});
            fx.Sound("tidal/tentacle_rise", c.at, 3, 0.7f, 0.06f);
            Beat beat(fx, 0.13f);
            Swirl(fx, c.at, s * 2.0f, ramp, {0.6f, 0.35f, 1.0f, 0.4f, 0.35f, 2}, 0.95f, 3, 0.2f);
            Blast(fx, c.at, s * 1.4f, ramp, {0.36f, 0.35f, 1.0f, 0.5f, 0.35f, 2}, 0.8f);
            Drops(fx, c.at, 12, ramp, 190.0f, 260.0f);
            fx.Sound("tidal/grasp", c.at, 4, 0.9f);
            fx.Shake(0.1f);
            break;
        }
        case Act::Burst:
            Blast(fx, c.at, s * 0.7f, ramp, {0.5f, 0.35f, 1.0f, 0.7f, 0.35f, 2}, 0.7f);
            Drops(fx, c.at, 22, ramp, s * 1.6f, 340.0f, 0.0f, kTau, 6.0f);
            fx.Sound("tidal/collapse", c.at, 4, 0.85f, 0.05f);
            fx.Shake(0.3f);
            break;
        case Act::Gather:
            Gather(fx, c.at, 160.0f, ramp, Matter::Slime);
            ink(c.at, 120.0f, 6);
            Swirl(fx, c.at, 170.0f, ramp, {0.9f, 0.35f, 0.9f, 0.4f, 0.4f, 1}, 0.95f, 5, 0.15f);
            fx.Sound("tidal/gather", c.at, 5, 0.9f, 0.15f);
            fx.Sound("tidal/growl", c.at, 4, 0.8f, 0.15f);
            break;
        case Act::Windup:
            if (Chance(fx, c, 8.0f)) Swirl(fx, c.at, 90.0f + 110.0f * c.spread, ramp, {0.45f, 0.35f, 0.8f, 0.3f, 0.4f, 1}, 0.95f, 4, 0.15f);
            if (Chance(fx, c, 16.0f)) Cloud(fx, Around(fx, c.at, 90.0f + 90.0f * c.spread, 0.3f), Rnd(fx, 26.0f, 44.0f), ramp, {0.8f, 0.15f, 0.55f, 0.0f, 0.5f, 1}, {0.0f, -20.0f});
            break;
        case Act::Fall: {
            const float a = Rnd(fx, 0.0f, kTau);
            const Vector2 foot = At(c.at, a, 108.0f * s);
            if (s < 1.0f && fx.RandomUnit() > 0.31f) {  // most arms that find nobody only stir the water
                Splash(fx, foot, 40.0f, ramp, 0.9f);
                Mark(fx, S::KrakenArm, Add(foot, {0.0f, -44.0f}), 92.0f, -0.25f * std::cos(a), kArm, 0.6f, VfxLayer::Over, 1.06f);
                break;
            }
            ArmSlam(fx, foot, c.at, 104.0f * s, 0.23f);
            Beat beat(fx, 0.23f);
            Front(fx, c.at, 96.0f * s, ramp, {0.36f, 0.3f, 0.9f, 0.4f, 0.35f, 1}, 0.0f, 0.0f, 0.45f);
            fx.Shake(s < 1.0f ? 0.06f : 0.12f);
            break;
        }
        case Act::Tick:
            if (c.index == 2 && Chance(fx, c, 3.5f)) Swirl(fx, c.at, s * Rnd(fx, 0.7f, 0.98f), ramp, {0.8f, 0.35f, 0.75f, 0.3f, 0.4f, 1}, 0.9f, 4, 0.15f);
            if (Chance(fx, c, c.last ? 2.0f : 7.0f)) Bubbles(fx, Around(fx, c.at, s * 0.9f), 1, 6.0f, ramp, 6.0f);
            if (!c.last && Chance(fx, c, s > 250.0f ? 9.0f : 3.0f)) {
                const float a = Rnd(fx, 0.0f, kTau);
                Travel(fx, S::Droplet, At(c.at, a, s * 0.98f), Rnd(fx, 5.0f, 9.0f), a - kPi * 0.62f, s * 1.1f, 0.4f, 0.6f, true, RampTone(ramp, 2), VfxLayer::Over, VfxBlend::Alpha, 0.85f, 0.6f);
            }
            if (!c.last && Chance(fx, c, 2.0f)) Cloud(fx, Around(fx, c.at, s * 0.85f), Rnd(fx, 26.0f, 44.0f), ramp, {1.1f, 0.1f, 0.42f, 0.0f, 0.5f, 1}, {0.0f, -18.0f});
            break;
        case Act::Aura:  // ink seeps from under it
            if (Chance(fx, c, 2.6f)) Cloud(fx, At(c.at, Rnd(fx, 0.0f, kTau), s * Rnd(fx, 0.5f, 1.1f)), s * Rnd(fx, 0.24f, 0.36f), ramp, {1.1f, 0.1f, 0.42f, 0.0f, 0.5f, 1}, {Rnd(fx, -12.0f, 12.0f), -8.0f});
            if (Chance(fx, c, 3.0f)) Bubbles(fx, c.at, 1, s * 1.1f, ramp, 4.4f);
            if (Chance(fx, c, 2.0f)) Motes(fx, c.at, s, 1, ramp, 3.0f, 40.0f);
            break;
        default: break;
    }
}

// ---- Hippocampus: surf. Bright, quick, gone before the foam has settled. ------------------------------------------------
void Hippocampus(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::HippoSurf;
    const float s = c.size;
    const auto spray = [&](Vector2 at, int count, float speed, float lift, float a = 0.0f, float spread = kTau) {
        Drops(fx, at, count, ramp, speed, lift, a, spread, 4.6f);
        Drift(fx, S::Bubble1, at, 1 + count / 5, {4.4f, speed * 0.4f, a, spread, 0.0f, 2.4f, 0.7f, 8.0f, 0.0f, RampTone(R::Foam, 3)});
    };
    const auto fan = [&](Vector2 at, float r) {  // a jet of the surf breaking upwards, fanned out
        Geyser(fx, at, r * 1.7f, ramp, 5, 2.0f, {0.46f, 0.4f, 1.0f, 0.4f, 0.35f, 2});
        Blast(fx, at, r * 0.7f, ramp, {0.36f, 0.35f, 1.0f, 0.4f, 0.35f, 1}, 0.75f);
        spray(at, 7, r * 2.0f, 320.0f);
        fx.Sound("tidal/geyser", at, 3, 0.75f);
    };
    switch (c.act) {
        case Act::Strike:  // Tide Hoof
            Front(fx, At(c.at, c.angle + kPi, s * 0.5f), s * 1.3f, ramp, {0.3f, 0.4f, 1.0f, 0.4f, 0.4f, 2}, c.angle, 1.5f, 0.5f);
            spray(c.at, 6, 170.0f, 200.0f, c.angle, 2.0f);
            fx.Sound("tidal/hoof", c.at, 2, 0.75f, 0.06f);
            if (c.last) {  // Riptide
                Breakers(fx, c.at, s * 3.0f, 3, s * 0.75f, c.angle, 0.9f, 0.4f);
                Splash(fx, c.at, s * 1.2f, ramp, 1.0f);
                fx.Sound("tidal/wave", c.at, 4, 0.85f, 0.05f);
                fx.Shake(0.12f);
            }
            break;
        case Act::Hit:
            Splash(fx, c.at, s * 0.8f * c.power, ramp, 0.8f);
            fx.Sound("tidal/hoof_hit", c.at, 2, 0.55f, 0.05f);
            break;
        case Act::Cast:  // Tidal Spear
            Swirl(fx, At(c.at, c.angle, 22.0f), 62.0f, ramp, {0.3f, 0.45f, 0.95f, 0.4f, 0.35f, 2}, 0.95f, 3, 0.15f);
            Jet(fx, c.at, c.angle, 190.0f, 28.0f, ramp, {0.32f, 0.45f, 1.0f, 0.5f, 0.35f, 2});
            spray(At(c.at, c.angle, 24.0f), 10, 230.0f, 150.0f, c.angle, 1.4f);
            fx.Sound("tidal/spear_form", c.at, 3, 0.7f, 0.05f);
            fx.Sound("tidal/spear_throw", c.at, 3, 0.85f, 0.05f);
            break;
        case Act::Fly:  // it goes through the air like a boat through water
            for (float side : {-1.0f, 1.0f}) {
                if (Chance(fx, c, 26.0f)) Streak(fx, At(c.at, c.angle, s), At(At(c.at, c.angle + kPi, Rnd(fx, 70.0f, 110.0f)), c.angle + side * kPi * 0.5f, Rnd(fx, 14.0f, 30.0f)), 8.0f, ramp, {0.3f, 0.4f, 0.9f, 0.2f, 0.35f, 1});
            }
            if (Chance(fx, c, 26.0f)) spray(c.at, 1, 50.0f, 90.0f, c.angle + kPi, 1.8f);
            break;
        case Act::Pulse:  // Whirlpool Kick
            Spirit(fx, S::HippocampusSpirit, Add(c.at, {0.0f, -s * 0.34f}), s * 0.32f, c.angle, 60.0f, 0.55f, true, ramp);
            Swirl(fx, c.at, s * 1.02f, ramp, {0.6f, 0.4f, 1.0f, 0.5f, 0.35f, 1}, 0.95f, 4, 0.15f);
            Blast(fx, c.at, s * 0.55f, ramp, {0.42f, 0.36f, 1.0f, 0.6f, 0.35f, 2}, 0.7f);
            for (int i = 0; i < 7; ++i) {  // the kick goes all the way round
                Beat beat(fx, 0.028f * static_cast<float>(i));
                const float a = c.angle + kTau * static_cast<float>(i) / 7.0f;
                Breakers(fx, c.at, s * (i % 2 == 0 ? 1.1f : 0.82f), 1, s * (i % 2 == 0 ? 0.3f : 0.22f), a, 0.1f, 0.4f);
                spray(At(c.at, a, s * 0.55f), 4, s * 1.3f, 250.0f, a, 0.9f);
            }
            Trace(fx, c.at, s * 0.9f, ramp, 2.6f);
            fx.Sound("tidal/kick", c.at, 4, 0.9f, 0.05f);
            fx.Sound("tidal/whirl", c.at, 3, 0.8f, 0.05f);
            fx.Shake(0.18f);
            break;
        case Act::Launch:
            if (c.ult) {  // Tsunami Breaker: it goes, and the wall it raised goes with it
                Spirit(fx, S::HippocampusSpirit, At(c.at, c.angle, 30.0f), 104.0f, c.angle, 760.0f, 0.62f, true, ramp);
                Splash(fx, c.at, 130.0f, ramp, 1.3f);
                const float side = c.angle + kPi * 0.5f;
                for (int i = 0; i < 7; ++i) {
                    const float t = (static_cast<float>(i) - 3.0f) / 3.0f;
                    const Vector2 p = At(At(c.at, c.angle + kPi, 74.0f + 26.0f * std::fabs(t)), side, 200.0f * t);
                    Travel(fx, S::TidalWave, p, 112.0f * (1.0f - 0.4f * std::fabs(t)), c.angle, 640.0f, 0.7f, 0.72f, true, WHITE, VfxLayer::Over, VfxBlend::Alpha, 0.97f, 1.15f);
                }
                Front(fx, At(c.at, c.angle + kPi, 120.0f), 330.0f, ramp, {0.6f, 0.35f, 0.95f, 0.5f, 0.4f, 1}, c.angle, 1.7f, 0.45f);
                fx.Sound("tidal/breaker_wall", c.at, 5, 1.0f, 0.1f);
                fx.Sound("tidal/breaker_leap", c.at, 4, 0.85f, 0.05f);
                fx.Sound("tidal/neigh", c.at, 4, 0.95f, 0.1f);
                fx.Shake(0.6f);
                Beat beat(fx, 0.05f);
                for (float t : {-1.0f, 0.0f, 1.0f}) {
                    const Vector2 p = At(At(c.at, c.angle + kPi, 120.0f), side, 130.0f * t);
                    Splash(fx, p, 62.0f, ramp, 1.1f);
                    Geyser(fx, p, 84.0f, ramp, 4, 2.4f, {0.42f, 0.4f, 1.0f, 0.4f, 0.35f, 2});
                    spray(p, 7, 180.0f, 330.0f);
                }
                fx.Sound("tidal/geyser", c.at, 3, 0.75f);
                break;
            }
            Jet(fx, c.at, c.angle + kPi, 150.0f, 34.0f, ramp, {0.36f, 0.4f, 1.0f, 0.4f, 0.35f, 1});
            Splash(fx, c.at, 66.0f, ramp, 0.9f);
            Spirit(fx, S::HippocampusSpirit, At(c.at, c.angle, 30.0f), 54.0f, c.angle, 560.0f, 0.4f, true, ramp);
            fx.Sound("tidal/rush", c.at, 3, 0.9f, 0.05f);
            break;
        case Act::Dash:
            for (float side : {-1.0f, 1.0f}) {  // a bow wave to each side
                if (!Chance(fx, c, c.ult ? 26.0f : 20.0f)) continue;
                const float a = c.angle + side * 0.75f;
                Travel(fx, S::TidalWave, At(c.at, c.angle + side * kPi * 0.5f, 24.0f), c.ult ? 56.0f : 34.0f, a, 210.0f, 1.6f, 0.45f, true, WHITE, VfxLayer::Under, VfxBlend::Alpha, 0.95f, 1.3f);
                spray(c.at, 2, 190.0f, 210.0f, a, 0.8f);
            }
            if (Chance(fx, c, 24.0f)) Streak(fx, At(c.at, c.angle, 26.0f), At(c.at, c.angle + kPi, c.ult ? 170.0f : 120.0f), c.ult ? 44.0f : 30.0f, ramp, {0.36f, 0.4f, 0.85f, 0.4f, 0.35f, 1});
            if (Chance(fx, c, c.ult ? 10.0f : 6.0f)) fx.Sound(c.ult ? "tidal/splash" : "tidal/hoof", c.at, c.ult ? 2 : 1, c.ult ? 0.45f : 0.4f, c.ult ? 0.08f : 0.15f);
            break;
        case Act::RunDown:
            Splash(fx, c.at, 58.0f, ramp, 1.0f);
            spray(c.at, 8, 220.0f, 260.0f, c.angle, 1.8f);
            fx.Sound("tidal/hoof_hit", c.at, 3, 0.8f, 0.05f);
            break;
        case Act::Land: {
            if (!c.ult) {
                Splash(fx, c.at, std::max(84.0f, s), ramp, 1.1f);
                Breakers(fx, c.at, 170.0f, 5, 44.0f, c.angle, 2.2f, 0.4f);
                fx.Sound("tidal/splash", c.at, 4, 0.85f, 0.05f);
                fx.Shake(0.15f);
                break;
            }
            Flash(fx, c.at, s * 1.0f, ramp, 0.2f);
            Blast(fx, c.at, s * 0.8f, ramp, {0.55f, 0.38f, 1.0f, 0.9f, 0.35f, 2}, 0.65f);
            Spirit(fx, S::HippocampusSpirit, Add(c.at, {0.0f, -s * 0.42f}), s * 0.4f, c.angle, 50.0f, 0.8f, true, ramp);
            spray(c.at, 34, s * 1.7f, 430.0f);
            fx.Sound("tidal/breaker_impact", c.at, 4, 0.85f, 0.05f);
            fx.Sound("tidal/tsunami", c.at, 5, 0.9f, 0.1f);
            fx.Shake(0.7f);
            {
                Beat wall(fx, 0.12f);  // the wall catches up and goes over
                Breakers(fx, At(c.at, c.angle + kPi, s * 0.7f), s * 1.9f, 6, s * 0.38f, c.angle, 1.1f, 0.7f);
                Swells(fx, c.at, s * 1.2f, s * 0.3f, c.angle + kPi, 3, ramp, 0.8f);
                fx.Sound("tidal/wave_big", c.at, 4, 0.9f);
                fx.Shake(0.3f);
            }
            for (int i = 0; i < 9; ++i) {
                const float a = 2.4f * static_cast<float>(i), far = s * (0.35f + 0.085f * static_cast<float>(i));
                if (i % 2 == 0 && i < 8) {
                    Beat beat(fx, 0.08f + 0.075f * static_cast<float>(i));
                    fan(At(c.at, a, far), s * 0.24f);
                } else {
                    Beat beat(fx, 0.08f + 0.075f * static_cast<float>(i));
                    Splash(fx, At(c.at, a, far), s * 0.2f, ramp, 1.1f);
                }
            }
            {
                Beat second(fx, 0.5f);
                Swells(fx, c.at, s * 1.25f, s * 0.3f, c.angle + 1.0f, 4, ramp, 0.8f);
                fx.Sound("tidal/wave", c.at, 3, 0.7f);
                Beat rain(fx, 0.05f);
                for (int i = 0; i < 16; ++i) {  // and what went up comes down as rain
                    Beat beat(fx, 0.03f * static_cast<float>(i));
                    const Vector2 p = Around(fx, c.at, s * 1.05f);
                    Travel(fx, S::Droplet, Add(p, {-40.0f, -230.0f}), Rnd(fx, 7.0f, 11.0f), 1.4f, 780.0f, 0.0f, 0.3f, true, RampTone(ramp, 3), VfxLayer::Top, VfxBlend::Alpha, 0.9f, 1.0f);
                }
                fx.Sound("tidal/spray_rain", c.at, 3, 0.7f);
            }
            {
                Beat back(fx, 0.77f);  // the sea falls back into the hole it made, and out again
                Swirl(fx, c.at, s * 0.95f, ramp, {0.5f, 0.4f, 0.95f, 0.5f, 0.35f, 1}, 0.95f, 4, 0.15f);
                fx.Sound("tidal/collapse", c.at, 4, 0.85f);
                fx.Shake(0.4f);
                Beat out(fx, 0.2f);
                Blast(fx, c.at, s * 0.7f, ramp, {0.45f, 0.38f, 1.0f, 0.6f, 0.35f, 2}, 0.7f);
                Swells(fx, c.at, s * 1.05f, s * 0.22f, c.angle + 0.5f, 3, ramp, 0.6f);
                spray(c.at, 18, s * 1.4f, 330.0f);
                fx.Sound("tidal/wave", c.at, 3, 0.6f);
            }
            Trace(fx, c.at, s * 1.05f, ramp, 4.6f);
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 150.0f, ramp, Matter::Water);
            Swirl(fx, c.at, 150.0f, ramp, {0.8f, 0.4f, 0.95f, 0.4f, 0.35f, 1}, 0.95f, 4, 0.2f);
            Splash(fx, c.at, 60.0f, ramp, 1.0f);
            fx.Sound("tidal/gather", c.at, 5, 0.9f, 0.15f);
            fx.Sound("tidal/neigh", c.at, 4, 0.9f, 0.15f);
            break;
        case Act::Windup:
            if (Chance(fx, c, 24.0f)) {
                const float a = Rnd(fx, 0.0f, kTau);
                Travel(fx, S::Droplet, At(c.at, a, 200.0f), Rnd(fx, 6.0f, 9.0f), a + kPi * 0.88f, 520.0f, 0.0f, 0.36f, true, RampTone(ramp, 2), VfxLayer::Over, VfxBlend::Alpha, 0.95f, 0.5f);
            }
            if (Chance(fx, c, 7.0f)) {  // it paws the ground
                spray(At(c.at, c.angle, 30.0f), 6, 170.0f, 220.0f);
                fx.Sound("tidal/hoof", c.at, 2, 0.6f, 0.1f);
            }
            if (Chance(fx, c, 7.0f)) fx.Shake(0.04f + 0.1f * c.spread);
            break;
        case Act::Tick:
            if (Chance(fx, c, c.last ? 3.0f : 7.0f)) Bubbles(fx, Around(fx, c.at, s * 0.9f), 1, 5.0f, ramp, c.last ? 4.0f : 6.0f);
            if (!c.last && Chance(fx, c, 3.0f)) spray(Around(fx, c.at, s * 0.8f), 3, 60.0f, 170.0f);
            break;
        case Act::Aura:  // foam in its mane, spray off its hooves
            if (Chance(fx, c, 2.0f + 14.0f * c.spread)) Drops(fx, At(c.at, c.angle + kPi, s * Rnd(fx, 0.2f, 0.9f)), 1, ramp, 40.0f, 80.0f, c.angle + kPi, 2.0f, 3.4f);
            if (Chance(fx, c, 3.0f)) Bubbles(fx, c.at, 1, s, ramp, 4.0f);
            if (Chance(fx, c, 1.4f + 3.0f * c.spread)) {
                const float side = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
                const Vector2 p = At(c.at, c.angle + side * kPi * 0.5f, s * 0.9f);
                Streak(fx, At(p, c.angle, s * 0.4f), At(p, c.angle + kPi, s * 0.8f), s * 0.1f, ramp, {0.5f, 0.4f, 0.7f, 0.2f, 0.35f, 1});
            }
            break;
        default: break;
    }
}
}  // namespace art

void TidalTentacleSlam(EffectsSystem& fx, Vector2 at, float delay) {
    kit::Beat rise(fx, std::max(0.0f, delay - 0.18f));
    art::ArmSlam(fx, kit::At(at, kit::Rnd(fx, 0.0f, math::kTau), 74.0f), at, 74.0f, 0.18f);
    kit::Beat down(fx, 0.18f);
    fx.Shake(0.08f);
}

}  // namespace elymon::vfx
