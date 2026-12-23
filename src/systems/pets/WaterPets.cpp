#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BeastArt.h"

// Water Base Pets: the otter plays with bubbles, the turtle moves the old heavy sea, the crocodile bursts out of
// murky water, the octopus pours ink and arms, the crab claps short hard waves. Water breaks into fans, drops and foam;
// never one blue ring and never one straight column (owner, 2026-12-08 / 12-22).
namespace elymon::vfx::art {
using namespace math;
using namespace kit;
using S = VfxSprite;
using R = VfxRamp;

namespace {
// A real splash: a torn crown, jets leaning outwards, drops that fall and wet the ground.
void Splash(EffectsSystem& fx, Vector2 at, float size, R ramp, float power = 1.0f) {
    Blast(fx, at, size, ramp, {0.42f, 0.35f, 1.0f, 0.3f, 0.3f, 1}, 0.8f);
    Geyser(fx, at, size * 1.5f * power, ramp, 3, 2.0f, {0.4f, 0.4f, 0.95f, 0.2f, 0.35f, 2});
    Throw(fx, at, 7 + static_cast<int>(size * 0.12f), Matter::Water, ramp, {std::min(7.0f, 2.8f + size * 0.035f), size * 2.6f, 250.0f * power, 0.0f, kTau, size * 0.15f, 0.9f});
    Drift(fx, S::Bubble1, at, 3, {3.6f, 24.0f, -kPi * 0.5f, 2.2f, -40.0f, 1.0f, 0.7f, size * 0.5f, 0.0f, RampTone(ramp, 3)});
}

// A wave front with foam riding on its crest.
void Wave(EffectsSystem& fx, Vector2 at, float radius, R ramp, float life, float thick, float angle = 0.0f, float spread = 0.0f) {
    Front(fx, at, radius, ramp, {life, 0.3f, 1.0f, 0.3f, 0.3f, 1}, angle, spread, thick);
    Front(fx, at, radius * 1.03f, R::Foam, {life * 0.95f, 0.3f, 0.9f, 0.2f, 0.7f, 1}, angle, spread, thick * 0.32f);
    const float fan = spread > 0.0f ? spread : kTau;
    const int crests = std::max(3, static_cast<int>(fan * radius / 95.0f));
    for (int i = 0; i < crests; ++i) {
        const float a = angle + ((static_cast<float>(i) + 0.5f) / static_cast<float>(crests) - 0.5f) * fan + Rnd(fx, -0.08f, 0.08f);
        Throw(fx, At(at, a, radius * 0.45f), 3, Matter::Water, ramp, {4.2f, radius * 1.5f / std::max(0.35f, life) * 0.45f, 170.0f, a, 0.6f, 8.0f, 0.8f});
    }
}
}  // namespace

// ---- Otter: play. Clear bubbles, quick small splashes, water that skips. ------------------------------------------------
void Otter(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::OtterBubble;
    const float s = c.size;
    const auto bubbles = [&](Vector2 at, int count, float size, float speed, float angle = -kPi * 0.5f, float spread = 2.4f, float from = 8.0f) {
        Drift(fx, S::WaterOrb, at, count, {size, speed, angle, spread, -46.0f, 1.3f, 0.9f, from, 0.6f});
    };
    switch (c.act) {
        case Act::Shot:
            bubbles(c.at, 3, 4.0f, 70.0f, c.angle, 1.0f, 3.0f);
            Front(fx, At(c.at, c.angle, -10.0f), 32.0f, ramp, {0.2f, 0.4f, 0.9f, 0.2f, 0.3f, 2}, c.angle, 1.0f, 0.4f);
            break;
        case Act::Cast:
            if (c.ult) {  // the wave stands up
                Splash(fx, c.at, 84.0f, ramp, 1.1f);
                Breath(fx, c.at, c.angle, 1.5f, 190.0f, ramp, {0.46f, 0.35f, 0.95f, 0.4f, 0.4f, 1});
                Wave(fx, c.at, 170.0f, ramp, 0.42f, 0.6f, c.angle, 1.8f);
                bubbles(c.at, 16, 6.5f, 190.0f, c.angle, 1.8f, 24.0f);
                break;
            }
            Jet(fx, c.at, c.angle, 86.0f, 15.0f, ramp, {0.28f, 0.45f, 1.0f, 0.4f, 0.3f, 2});
            Throw(fx, c.at, 9, Matter::Water, ramp, {3.6f, 210.0f, 110.0f, c.angle, 0.8f, 3.0f, 0.6f});
            bubbles(c.at, 5, 4.6f, 120.0f, c.angle, 1.1f, 4.0f);
            break;
        case Act::Fly:
            if (c.power < 1.0f) { if (Chance(fx, c, 22.0f)) bubbles(c.at, 1, 2.6f, 14.0f, c.angle + kPi, 1.4f, 3.0f); break; }
            if (c.power < 2.0f) {
                if (Chance(fx, c, 26.0f)) Streak(fx, At(c.at, c.angle, 8.0f), At(c.at, c.angle + kPi, Rnd(fx, 40.0f, 66.0f)), Rnd(fx, 7.0f, 11.0f), ramp, {0.24f, 0.45f, 0.9f, 0.2f, 0.4f, 1});
                if (Chance(fx, c, 40.0f)) Throw(fx, c.at, 1, Matter::Water, ramp, {3.0f, 60.0f, 90.0f, c.angle + kPi, 1.4f, 5.0f, 0.5f});
                break;
            }
            for (float side : {-1.0f, 1.0f}) {  // Tidal Surge: spray off both shoulders of the wave, foam along the crest
                if (Chance(fx, c, 26.0f)) Throw(fx, At(c.at, c.angle + kPi * 0.5f, side * Rnd(fx, 10.0f, 110.0f)), 3, Matter::Water, ramp, {5.0f, 150.0f, 280.0f, c.angle + side * 0.8f, 1.0f, 8.0f, 0.9f});
            }
            if (Chance(fx, c, 20.0f)) bubbles(At(c.at, c.angle + kPi * 0.5f, Rnd(fx, -100.0f, 100.0f)), 1, 6.0f, 40.0f, c.angle + kPi, 1.6f);
            if (Chance(fx, c, 8.0f)) Trace(fx, At(c.at, c.angle + kPi * 0.5f, Rnd(fx, -70.0f, 70.0f)), Rnd(fx, 44.0f, 60.0f), ramp, 2.0f);
            break;
        case Act::Hit:
            if (c.power < 1.0f) {
                Mark(fx, S::BubblePop, c.at, 17.0f, Rnd(fx, 0.0f, kTau), Color{190, 236, 255, 255}, 0.24f);
                Blast(fx, c.at, 18.0f, ramp, {0.24f, 0.4f, 0.95f, 0.2f, 0.2f, 1}, 0.8f);
                Throw(fx, c.at, 6, Matter::Water, ramp, {3.0f, 110.0f, 140.0f, 0.0f, kTau, 3.0f, 0.6f});
                bubbles(c.at, 2, 3.4f, 40.0f);
            } else {
                Splash(fx, c.at, 42.0f, ramp, 0.9f);
                Front(fx, c.at, 66.0f, ramp, {0.3f, 0.4f, 0.9f, 0.3f, 0.3f, 1}, 0.0f, 0.0f, 0.4f);
                bubbles(c.at, 7, 5.0f, 90.0f, 0.0f, kTau);
            }
            break;
        case Act::Buff:
            if (c.style == "spring") { bubbles(c.at, 2, 3.4f, 16.0f, -kPi * 0.5f, 1.2f, s * 0.7f); Motes(fx, c.at, s * 0.6f, 2, ramp, 2.4f, 60.0f); break; }
            if (c.style == "heal") {
                Swirl(fx, c.at, s * 1.8f, ramp, {0.8f, 0.55f, 0.75f, 0.4f, 0.25f, 1}, 0.4f, 3, 0.3f);
                bubbles(c.at, 12, 5.0f, 26.0f, -kPi * 0.5f, 1.4f, s * 0.8f);
                Drift(fx, S::Droplet, c.at, 9, {4.2f, 26.0f, -kPi * 0.5f, 1.0f, -110.0f, 0.8f, 0.8f, s * 0.7f, 0.0f, RampTone(ramp, 2)});
                break;
            }
            if (c.last) {  // the bubble pops
                Blast(fx, c.at, s * 1.4f, ramp, {0.3f, 0.45f, 0.95f, 0.3f, 0.2f, 2}, 0.85f);
                Throw(fx, c.at, 16, Matter::Water, ramp, {3.8f, 170.0f, 190.0f, 0.0f, kTau, s * 0.5f, 0.8f});
                bubbles(c.at, 6, 4.4f, 80.0f, 0.0f, kTau, s * 0.5f);
                break;
            }
            Dome(fx, c.at, s * 1.55f, ramp, {0.8f, 0.6f, 0.9f, 0.5f, 0.25f, 2});
            bubbles(c.at, 12, 5.0f, 60.0f, 0.0f, kTau, s * 0.6f);
            Throw(fx, c.at, 10, Matter::Water, ramp, {3.6f, 90.0f, 210.0f, 0.0f, kTau, s * 0.6f, 0.8f});
            break;
        case Act::Pulse:  // Healing Wave: soft water sliding out over the grass, bubbles left floating in it
            Front(fx, c.at, s * 0.98f, ramp, {0.8f, 0.4f, 0.55f, 0.3f, 0.3f, 1}, 0.0f, 0.0f, 0.36f);
            Front(fx, c.at, s * 0.7f, R::Foam, {0.65f, 0.4f, 0.5f, 0.2f, 0.4f, 1}, 0.0f, 0.0f, 0.22f);
            for (int w = 0; w < 3; ++w) {
                Beat beat(fx, 0.12f * static_cast<float>(w));
                bubbles(c.at, 16, 5.4f, 30.0f, -kPi * 0.5f, 1.6f, s * (0.3f + 0.28f * static_cast<float>(w)));
            }
            break;
        case Act::Gather:
            Gather(fx, c.at, 96.0f, ramp, Matter::Water);
            bubbles(c.at, 12, 5.0f, 40.0f, -kPi * 0.5f, 1.8f, 44.0f);
            break;
        default: break;
    }
}

// ---- Sea Turtle: the old sea. Slow, thick, green-blue waves with weight behind them, and a shell nothing gets through. --
void SeaTurtle(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::TurtleSea;
    const float s = c.size;
    switch (c.act) {
        case Act::Hit:
            Mark(fx, S::HexShell, c.at, s * 0.72f * c.power, c.angle, WHITE, 0.34f, VfxLayer::Under, 1.15f, VfxBlend::Alpha, 0.85f);
            Front(fx, At(c.at, c.angle, -s * 0.6f), s * 1.7f, ramp, {0.34f, 0.3f, 1.0f, 0.3f, 0.3f, 2}, c.angle, 1.8f, 0.7f);
            Throw(fx, c.at, 8, Matter::Water, ramp, {4.0f, 140.0f, 180.0f, c.angle, 2.2f, 4.0f, 0.8f});
            break;
        case Act::Pulse:  // Tide Slam: two swells, the second carrying the first
            Splash(fx, c.at, s * 0.5f, ramp, 0.9f);
            Mark(fx, S::HexShell, c.at, s * 0.4f, 0.0f, WHITE, 0.6f, VfxLayer::Under, 1.18f, VfxBlend::Alpha, 0.9f);
            for (int w = 0; w < 2; ++w) {
                Beat beat(fx, 0.12f * static_cast<float>(w));
                Wave(fx, c.at, s * (0.82f + 0.22f * static_cast<float>(w)), ramp, 0.55f, 0.62f - 0.1f * static_cast<float>(w));
            }
            for (int i = 0; i < 5; ++i) {
                Beat beat(fx, 0.08f + 0.05f * static_cast<float>(i));
                const float a = 2.4f * static_cast<float>(i) + Rnd(fx, -0.3f, 0.3f);
                Travel(fx, S::TidalWave, At(c.at, a, s * Rnd(fx, 0.3f, 0.5f)), s * Rnd(fx, 0.14f, 0.24f), a, s * Rnd(fx, 1.0f, 1.8f), 3.0f, 0.5f, true, WHITE, VfxLayer::Under, VfxBlend::Alpha, 0.92f, 1.3f);
            }
            Trace(fx, c.at, s, ramp, 2.4f);
            break;
        case Act::Buff:
            if (c.style == "shell") {  // Shell Fortress: water stands round it, plates lock inside
                Dome(fx, c.at, s * 1.0f, ramp, {1.0f, 0.5f, 0.85f, 0.4f, 0.35f, 2});
                Mark(fx, S::HexShell, c.at, s * 0.94f, 0.0f, WHITE, 0.95f, VfxLayer::Under, 1.06f, VfxBlend::Alpha, 0.95f);
                Wave(fx, c.at, s * 1.35f, ramp, 0.5f, 0.45f);
                Throw(fx, c.at, 12, Matter::Water, ramp, {4.0f, 90.0f, 260.0f, 0.0f, kTau, s * 0.6f, 0.9f});
            } else {  // Healing Current: warm water turning slowly round it
                Swirl(fx, c.at, s * 1.2f, ramp, {1.2f, 0.5f, 0.85f, 0.5f, 0.25f, 1}, 0.45f, 3, 0.25f);
                Swirl(fx, c.at, s * 0.75f, R::Foam, {1.0f, 0.5f, 0.55f, 0.3f, 0.3f, 1}, 0.65f, 2, 0.3f);
                for (int i = 0; i < 3; ++i) {
                    Beat beat(fx, 0.14f * static_cast<float>(i));
                    Drift(fx, S::Droplet, c.at, 9, {4.0f, 26.0f, -kPi * 0.5f, 1.4f, -110.0f, 0.8f, 0.9f, s * 0.7f, 0.0f, RampTone(ramp, 2)});
                    Motes(fx, c.at, s * 0.8f, 6, ramp, 3.2f, 90.0f);
                }
            }
            break;
        case Act::Nova: {  // Ancient Tide: the shell lights up and the sea answers in three walls of water
            Mark(fx, S::HexShell, c.at, s * 0.44f, 0.0f, WHITE, 1.1f, VfxLayer::Under, 1.2f, VfxBlend::Alpha, 0.95f);
            Dome(fx, c.at, s * 0.44f, ramp, {0.9f, 0.7f, 0.7f, 0.9f, 0.4f, 2});
            Splash(fx, c.at, s * 0.42f, ramp, 1.1f);
            fx.Sound("water/splash", c.at, 4, 0.8f, 0.0f);
            for (int w = 0; w < 3; ++w) {
                Beat beat(fx, 0.02f + 0.24f * static_cast<float>(w));
                const float far = s * (0.78f + 0.16f * static_cast<float>(w));
                Wave(fx, c.at, far, ramp, 0.72f, 0.78f - 0.1f * static_cast<float>(w));
                const float turn = Rnd(fx, 0.0f, kTau);
                for (int i = 0; i < 5; ++i) {  // crests of different size and speed: a sea, not a ring
                    const float a = turn + 2.4f * static_cast<float>(i);
                    Beat late(fx, Rnd(fx, 0.0f, 0.16f));
                    Travel(fx, S::TidalWave, At(c.at, a, s * Rnd(fx, 0.2f, 0.4f)), s * Rnd(fx, 0.13f, 0.27f), a, far * Rnd(fx, 1.2f, 2.3f), 2.7f, 0.68f, true, WHITE, VfxLayer::Under, VfxBlend::Alpha, 0.95f, 1.4f);
                }
                fx.Shake(0.09f);
            }
            for (int i = 0; i < 9; ++i) {  // where the walls meet the edge the water has nowhere to go but up
                Beat beat(fx, 0.34f + 0.05f * static_cast<float>(i));
                const Vector2 p = At(c.at, 2.4f * static_cast<float>(i), s * Rnd(fx, 0.62f, 0.95f));
                Splash(fx, p, s * Rnd(fx, 0.15f, 0.22f), ramp, 1.0f);
                if (i % 3 == 0) fx.Sound("water/splash", p, 3, 0.55f, 0.0f);
            }
            Throw(fx, c.at, 34, Matter::Water, ramp, {6.0f, s * 1.4f, 380.0f, 0.0f, kTau, 20.0f, 1.2f, true});
            Beat calm(fx, 0.8f);
            Haze(fx, c.at, s, 8, R::Steam, 0.35f);
            Drift(fx, S::Bubble1, c.at, 18, {4.6f, 20.0f, -kPi * 0.5f, 2.0f, -36.0f, 0.8f, 1.0f, s * 0.8f, 0.0f, RampTone(ramp, 3)});
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 104.0f, ramp, Matter::Water);
            Mark(fx, S::HexShell, c.at, 48.0f, 0.0f, WHITE, 0.4f, VfxLayer::Over, 1.1f, VfxBlend::Alpha, 0.7f);
            break;
        default: break;
    }
}

// ---- Crocodile: brown water and one bite. Everything is still, then the whole river jumps. ------------------------------
void Crocodile(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::CrocMurk;
    const float s = c.size;
    // The long jaws themselves, out of the water and shut.
    const auto snap = [&](Vector2 at, float a, float size) {
        for (float side : {0.0f, kPi}) {
            const Vector2 p = At(at, a + side, size * 0.85f);
            Mark(fx, S::KomodoJaw, p, size, a + side + kPi, Color{170, 214, 180, 255}, 0.4f, VfxLayer::Over, 0.74f);
        }
        Mark(fx, S::BiteMarks, at, size * 1.0f, a + kPi * 0.5f, RampTone(ramp, 3), 0.5f, VfxLayer::Over, 1.12f);
    };
    switch (c.act) {
        case Act::Hit:
            Jaws(fx, c.at, c.angle, s * 1.35f * c.power, ramp, {0.28f, 0.25f, 1.0f, 0.2f, 0.4f, 2});
            Throw(fx, c.at, 9, Matter::Water, ramp, {4.4f, 160.0f, 190.0f, c.angle, 2.4f, 5.0f, 0.8f});
            Trace(fx, c.at, s * 0.7f, ramp, 1.8f);
            break;
        case Act::Launch:  // Ambush Lunge: it was under the surface all along
            Splash(fx, c.at, 62.0f, ramp, 0.8f);
            for (float side : {-0.5f, 0.0f, 0.5f}) Jet(fx, c.at, c.angle + kPi + side, 96.0f, 18.0f, ramp, {0.36f, 0.25f, 1.0f, 0.2f, 0.45f, 1});
            break;
        case Act::Dash:
            if (Chance(fx, c, 26.0f)) Streak(fx, At(c.at, c.angle, 30.0f), At(c.at, c.angle + kPi, 80.0f), Rnd(fx, 18.0f, 26.0f), ramp, {0.32f, 0.25f, 0.95f, 0.2f, 0.5f, 1});
            for (float side : {-1.0f, 1.0f}) {
                if (Chance(fx, c, 26.0f)) Throw(fx, At(c.at, c.angle + side * kPi * 0.5f, 18.0f), 3, Matter::Water, ramp, {4.0f, 130.0f, 180.0f, c.angle + side * 2.0f, 0.8f, 4.0f, 0.7f});
            }
            break;
        case Act::RunDown: Splash(fx, c.at, 38.0f, ramp, 0.8f); break;
        case Act::Land:
            snap(At(c.at, c.angle, 12.0f), c.angle + kPi * 0.5f, std::min(46.0f, s * 0.48f));
            Splash(fx, c.at, s * 0.68f, ramp, 1.0f);
            Wave(fx, c.at, s * 1.0f, ramp, 0.45f, 0.45f);
            Trace(fx, c.at, s, ramp, 2.2f);
            break;
        case Act::Cone: {  // Tail Whip: the tail comes round and takes a sheet of the river with it
            const bool left = fx.RandomUnit() < 0.5f;
            Claws(fx, c.at, c.angle, c.spread * 1.02f, s * 0.98f, ramp, 1, left, {0.45f, 0.25f, 1.0f, 0.2f, 0.35f, 2}, 1.0f);
            Claws(fx, c.at, c.angle, c.spread * 0.96f, s * 1.06f, R::Foam, 2, left, {0.38f, 0.3f, 0.8f, 0.2f, 0.6f, 2}, 0.3f);
            for (int i = 0; i < 6; ++i) {
                const float rel = (static_cast<float>(left ? i : 5 - i) / 5.0f - 0.5f) * 0.92f;
                Beat beat(fx, 0.035f * static_cast<float>(i));
                const Vector2 p = At(c.at, c.angle + rel * c.spread, s * 0.72f);
                Jet(fx, p, c.angle + rel * c.spread, s * Rnd(fx, 0.4f, 0.6f), s * 0.11f, ramp, {0.4f, 0.3f, 0.95f, 0.2f, 0.45f, 2});
                Throw(fx, p, 5, Matter::Water, ramp, {4.8f, s * 1.6f, 200.0f, c.angle + rel * c.spread, 1.2f, 6.0f, 0.9f});
            }
            Throw(fx, At(c.at, c.angle, s * 0.4f), 8, Matter::Water, R::Foam, {4.0f, s * 1.1f, 170.0f, c.angle, c.spread, s * 0.3f, 1.0f});
            Trace(fx, At(c.at, c.angle, s * 0.6f), s * 0.6f, ramp, 2.2f);
            break;
        }
        case Act::Bite: {  // Death Roll: it bites, holds, and turns; three snaps round the prey in a whirl of mud
            Swirl(fx, c.at, s * 2.1f, ramp, {0.9f, 0.2f, 1.0f, 0.2f, 0.5f, 1}, 0.9f, 3, 0.2f);
            Swirl(fx, c.at, s * 1.6f, R::Foam, {0.7f, 0.25f, 0.8f, 0.2f, 0.6f, 1}, 0.7f, 2, 0.35f);
            for (int k = 0; k < 3; ++k) {
                Beat beat(fx, 0.13f * static_cast<float>(k));
                const float a = c.angle + 1.1f * static_cast<float>(k);
                snap(c.at, a + kPi * 0.5f, s * (0.95f + 0.1f * static_cast<float>(k)));
                Throw(fx, c.at, 9, Matter::Water, ramp, {4.8f, 200.0f, 220.0f, a, 2.0f, s * 0.6f, 0.9f});
                fx.Shake(0.05f);
            }
            Trace(fx, c.at, s * 1.8f, ramp, 2.6f);
            break;
        }
        case Act::Zone: {  // River Ambush: the water turns, sinks... and the jaws come up through it
            fx.Sound("water/splash", c.at, 4, 0.7f, 0.0f);
            Beat up(fx, 0.15f);
            const float a = Rnd(fx, 0.0f, kTau);
            snap(c.at, a, s * 0.4f);
            Blast(fx, c.at, s * 0.72f, ramp, {0.55f, 0.3f, 1.0f, 0.4f, 0.35f, 1}, 0.8f);
            Geyser(fx, c.at, s * 0.95f, ramp, 5, 2.3f, {0.5f, 0.35f, 1.0f, 0.3f, 0.4f, 2});
            Wave(fx, c.at, s * 1.02f, ramp, 0.6f, 0.6f);
            Throw(fx, c.at, 34, Matter::Water, ramp, {6.0f, s * 1.7f, 390.0f, 0.0f, kTau, 12.0f, 1.2f, true});
            Throw(fx, c.at, 14, Matter::Water, R::Foam, {5.0f, s * 1.2f, 320.0f, 0.0f, kTau, 12.0f, 1.2f});
            fx.Shake(0.26f);
            fx.Sound("beast/bite", c.at, 5, 0.9f, 0.0f);
            fx.Sound("beast/impact_heavy", c.at, 5, 0.8f, 0.0f);
            const float turn = Rnd(fx, 0.0f, kTau);
            for (int i = 0; i < 7; ++i) {
                Beat beat(fx, 0.12f + 0.05f * static_cast<float>(i));
                Splash(fx, At(c.at, turn + 2.4f * static_cast<float>(i), s * Rnd(fx, 0.55f, 0.9f)), s * Rnd(fx, 0.17f, 0.24f), ramp, 0.95f);
            }
            break;
        }
        case Act::Tick:  // it is still down there
            if (Chance(fx, c, 12.0f)) Drift(fx, S::Bubble1, Around(fx, c.at, s * 0.9f), 1, {5.6f, 8.0f, -kPi * 0.5f, 1.0f, -34.0f, 0.5f, 0.7f, 4.0f, 0.0f, RampTone(ramp, 3), false, 1});
            if (Chance(fx, c, 3.4f)) Splash(fx, Around(fx, c.at, s * 0.85f), Rnd(fx, 18.0f, 30.0f), ramp, 0.8f);
            if (Chance(fx, c, 1.5f)) {
                const Vector2 p = Around(fx, c.at, s * 0.75f, 0.2f);
                snap(p, Rnd(fx, 0.0f, kTau), Rnd(fx, 28.0f, 38.0f));
                Splash(fx, p, 40.0f, ramp, 1.0f);
                fx.Sound("beast/bite", p, 1, 0.18f, 0.1f);
            }
            if (Chance(fx, c, 4.0f)) Haze(fx, Around(fx, c.at, s * 0.7f), 60.0f, 1, ramp, 0.3f);
            break;
        case Act::Gather:
            Gather(fx, c.at, 92.0f, ramp, Matter::Water);
            break;
        default: break;
    }
}

// ---- Octopus: soft and everywhere. Ink that hangs, arms that reach, water that curls instead of breaking. ---------------
void Octopus(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::OctoInk;
    constexpr R skin = R::OtterBubble;
    const float s = c.size;
    const Color pink{255, 190, 220, 255};
    const auto ink = [&](Vector2 at, float r, int puffs) {
        for (int i = 0; i < puffs; ++i) {
            const Vector2 out = FromAngle(Rnd(fx, 0.0f, kTau));
            Cloud(fx, Add(at, Scale(out, r * 0.25f)), r * Rnd(fx, 0.45f, 0.7f), ramp, {Rnd(fx, 0.8f, 1.3f), 0.0f, 0.7f, 0.0f, 0.5f, 1}, Scale(out, r * Rnd(fx, 0.5f, 1.1f)));
        }
        Throw(fx, at, puffs * 4, Matter::Slime, ramp, {4.4f, r * 2.2f, 190.0f, 0.0f, kTau, 4.0f, 0.9f});
    };
    // An arm lying along the ground from `from`, tip toward `to`.
    const auto arm = [&](Vector2 from, Vector2 to, float life) {
        const float a = std::atan2(to.y - from.y, to.x - from.x), len = Distance(from, to);
        Mark(fx, S::Tentacle, Lerp(from, to, 0.5f), len * 0.55f, a + kPi * 0.5f, WHITE, life, VfxLayer::Over, 0.97f);
        for (int i = 1; i <= 3; ++i) {
            Beat beat(fx, 0.03f * static_cast<float>(i));
            Mark(fx, S::Sucker, At(from, a, len * (0.25f + 0.22f * static_cast<float>(i))), 9.0f - 1.6f * static_cast<float>(i), a, pink, life * 0.9f);
        }
    };
    switch (c.act) {
        case Act::Hit:
            Blast(fx, c.at, s * 0.85f * c.power, ramp, {0.4f, 0.1f, 1.0f, 0.0f, 0.25f, 1}, 0.75f);
            Throw(fx, c.at, 8, Matter::Slime, ramp, {4.0f, 120.0f, 160.0f, c.angle, 2.6f, 4.0f, 0.8f});
            Trace(fx, c.at, s * 0.6f, ramp, 2.2f);
            for (int i = 0; i < 3; ++i) Mark(fx, S::Sucker, At(c.at, c.angle + 2.1f * static_cast<float>(i), s * 0.45f), s * 0.17f, 0.0f, pink, 0.42f);
            break;
        case Act::Shot:
            Jet(fx, c.at, c.angle, 40.0f, 9.0f, ramp, {0.24f, 0.1f, 1.0f, 0.0f, 0.3f, 2});
            break;
        case Act::Fly:
            if (Chance(fx, c, 26.0f)) Throw(fx, c.at, 1, Matter::Slime, ramp, {3.0f, 26.0f, 40.0f, c.angle + kPi, 1.6f, 4.0f, 0.5f});
            if (Chance(fx, c, 8.0f)) Cloud(fx, c.at, 11.0f, ramp, {0.6f, 0.0f, 0.6f, 0.0f, 0.5f, 1});
            break;
        case Act::Cast: ink(c.at, 34.0f, 3); break;
        case Act::Bite: {  // Tentacle Grab: one long arm goes out, closes, and the water it moved follows
            Mark(fx, S::WaterSplash, c.from, 30.0f, Rnd(fx, 0.0f, kTau), WHITE, 0.4f, VfxLayer::Under, 1.3f);
            arm(c.from, c.at, 0.42f);
            Streak(fx, c.from, c.at, 15.0f, skin, {0.4f, 0.4f, 0.75f, 0.3f, 0.3f, 1});
            Beat beat(fx, 0.08f);
            Swirl(fx, c.at, s * 1.6f, ramp, {0.6f, 0.15f, 0.95f, 0.1f, 0.35f, 1}, 0.85f, 3, 0.25f);
            Splash(fx, c.at, s * 1.05f, skin, 0.7f);
            for (int i = 0; i < 6; ++i) Mark(fx, S::Sucker, At(c.at, kTau * static_cast<float>(i) / 6.0f, s * 0.75f), s * 0.2f, 0.0f, pink, 0.6f);
            break;
        }
        case Act::Zone:  // Ink Cloud (the lasting surface is drawn from the zone)
            ink(c.at, s * 0.8f, 8);
            Drift(fx, S::Bubble1, c.at, 9, {5.0f, 36.0f, -kPi * 0.5f, 2.4f, -40.0f, 1.0f, 0.9f, s * 0.6f, 0.0f, Color{170, 170, 235, 255}});
            break;
        case Act::Launch:  // Jet Escape: it goes one way, the ink the other
            Jet(fx, c.at, c.angle + kPi, 150.0f, 26.0f, skin, {0.42f, 0.4f, 0.95f, 0.3f, 0.35f, 1});
            Jet(fx, c.at, c.angle + kPi, 110.0f, 34.0f, ramp, {0.55f, 0.05f, 1.0f, 0.0f, 0.4f, 1});
            ink(At(c.at, c.angle + kPi, 26.0f), 62.0f, 5);
            break;
        case Act::Dash:
            if (Chance(fx, c, 24.0f)) Streak(fx, At(c.at, c.angle, 18.0f), At(c.at, c.angle + kPi, 78.0f), Rnd(fx, 12.0f, 18.0f), skin, {0.36f, 0.4f, 0.8f, 0.2f, 0.3f, 1});
            if (Chance(fx, c, 18.0f)) Cloud(fx, c.at, Rnd(fx, 18.0f, 28.0f), ramp, {0.9f, 0.0f, 0.8f, 0.0f, 0.5f, 1});
            if (Chance(fx, c, 14.0f)) Drift(fx, S::Bubble1, c.at, 1, {5.0f, 20.0f, c.angle + kPi, 1.2f, -26.0f, 1.0f, 0.8f, 10.0f, 0.0f, RampTone(skin, 3)});
            break;
        case Act::RunDown: Splash(fx, c.at, 34.0f, skin, 0.7f); break;
        case Act::Land:
            Splash(fx, c.at, s * 0.6f, skin, 0.8f);
            break;
        case Act::Nova: {  // Kraken Embrace: ink, eight arms out of the water one by one, all of them down at once
            ink(c.at, s * 0.5f, 6);
            Trace(fx, c.at, s * 0.42f, ramp, 3.2f);
            fx.Sound("beast/ink", c.at, 4, 0.7f, 0.0f);
            const float turn = Rnd(fx, 0.0f, kTau);
            for (int i = 0; i < 8; ++i) {
                const float a = turn + kTau * static_cast<float>(i) / 8.0f;
                const Vector2 p = At(c.at, a, s * 0.8f);
                Beat beat(fx, 0.06f + 0.05f * static_cast<float>(i));
                Mark(fx, S::Tentacle, p, s * 0.3f, -std::cos(a) * 0.45f, WHITE, 0.66f - 0.03f * static_cast<float>(i), VfxLayer::Over, 1.0f);
                Splash(fx, p, s * 0.17f, skin, 0.8f);
                if (i % 2 == 0) fx.Sound("beast/tentacle", p, 3, 0.6f, 0.0f);
            }
            Beat slam(fx, 0.62f);
            for (int i = 0; i < 8; ++i) {
                const float a = turn + kTau * static_cast<float>(i) / 8.0f;
                arm(At(c.at, a, s * 0.98f), At(c.at, a + 0.12f, s * 0.2f), 0.5f);
            }
            Blast(fx, c.at, s * 0.62f, skin, {0.5f, 0.45f, 1.0f, 0.7f, 0.35f, 1}, 0.75f);
            Geyser(fx, c.at, s * 0.62f, skin, 5, 2.4f, {0.48f, 0.4f, 1.0f, 0.3f, 0.4f, 2});
            Wave(fx, c.at, s * 1.05f, skin, 0.6f, 0.5f);
            Throw(fx, c.at, 36, Matter::Water, skin, {6.0f, s * 1.5f, 360.0f, 0.0f, kTau, 14.0f, 1.2f, true});
            ink(c.at, s * 0.5f, 4);
            Trace(fx, c.at, s, ramp, 3.4f);
            fx.Shake(0.28f);
            fx.Sound("water/splash", c.at, 5, 0.9f, 0.0f);
            fx.Sound("beast/impact_heavy", c.at, 5, 0.85f, 0.0f);
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 92.0f, ramp, Matter::Water);
            ink(c.at, 40.0f, 3);
            break;
        default: break;
    }
}

// ---- Blue Crab: short, hard, close. Water struck so fast it hits like a stone. ------------------------------------------
void BlueCrab(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::CrabDeep;
    const float s = c.size;
    const Color shell{92, 160, 246, 255};
    // Two claws close on a spot; the water between them has nowhere to go.
    const auto clap = [&](Vector2 at, float a, float size, float life) {
        for (float side : {-1.0f, 1.0f}) Mark(fx, side < 0.0f ? S::Pincer : S::PincerLeft, At(at, a + side * kPi * 0.5f, size * 0.5f), size * 0.62f, a - side * 0.45f, shell, life, VfxLayer::Over, 0.94f);
        Beat beat(fx, 0.05f);
        Flash(fx, at, size * 0.95f, ramp, 0.16f);
        Front(fx, at, size * 1.3f, ramp, {0.24f, 0.45f, 1.0f, 0.5f, 0.2f, 2}, a, 1.5f, 0.6f);
        Throw(fx, at, 8, Matter::Water, ramp, {3.8f, size * 4.6f, 130.0f, a, 1.1f, 3.0f, 0.6f});
    };
    switch (c.act) {
        case Act::Hit: clap(c.at, c.angle, s * 1.05f * c.power, 0.26f); break;
        case Act::Fly:
            if (Chance(fx, c, 20.0f)) Drift(fx, S::Bubble1, c.at, 1, {3.4f, 18.0f, c.angle + kPi, 1.4f, -20.0f, 1.0f, 0.5f, 4.0f, 0.0f, RampTone(ramp, 3)});
            if (Chance(fx, c, 14.0f)) Streak(fx, c.at, At(c.at, c.angle + kPi, 34.0f), 7.0f, ramp, {0.2f, 0.45f, 0.8f, 0.2f, 0.3f, 1});
            break;
        case Act::Shot:
        case Act::Cast:  // Bubble Barrage: three claps, three bubbles
            for (int i = 0; i < 3; ++i) {
                Beat beat(fx, 0.035f * static_cast<float>(i));
                Front(fx, At(c.at, c.angle, -12.0f), 46.0f + 12.0f * static_cast<float>(i), ramp, {0.24f, 0.4f, 0.95f, 0.4f, 0.25f, 2}, c.angle + (static_cast<float>(i) - 1.0f) * 0.3f, 0.9f, 0.5f);
                Drift(fx, S::Bubble1, c.at, 5, {5.0f, 170.0f, c.angle, 0.9f, -10.0f, 3.0f, 0.6f, 5.0f, 0.0f, RampTone(ramp, 3)});
            }
            break;
        case Act::Buff:  // Shell Guard: claws crossed, a hard skin of water over the carapace
            Dome(fx, c.at, s * 0.92f, ramp, {0.95f, 0.6f, 0.85f, 0.5f, 0.2f, 2});
            for (float side : {-1.0f, 1.0f}) Mark(fx, side < 0.0f ? S::Pincer : S::PincerLeft, Add(c.at, {side * s * 0.62f, -s * 0.5f}), s * 0.36f, -kPi * 0.5f - side * 0.45f, shell, 0.8f, VfxLayer::Over, 1.0f);
            for (int i = 0; i < 3; ++i) {
                Beat beat(fx, 0.1f * static_cast<float>(i));
                Front(fx, c.at, s * 1.05f, ramp, {0.28f, 0.4f, 0.7f, 0.3f, 0.3f, 1}, kTau * static_cast<float>(i) / 3.0f, 1.6f, 0.4f);
            }
            Drift(fx, S::Bubble1, c.at, 10, {4.6f, 26.0f, -kPi * 0.5f, 2.0f, -60.0f, 1.0f, 0.8f, s * 0.7f, 0.0f, RampTone(ramp, 3)});
            break;
        case Act::Launch:
            Front(fx, c.at, 74.0f, ramp, {0.28f, 0.4f, 1.0f, 0.4f, 0.25f, 1}, c.angle + kPi, 1.4f, 0.6f);
            Splash(fx, c.at, 40.0f, ramp, 0.6f);
            break;
        case Act::Dash:
            if (Chance(fx, c, 30.0f)) Streak(fx, At(c.at, c.angle, 20.0f), At(c.at, c.angle + kPi, 56.0f), Rnd(fx, 10.0f, 16.0f), ramp, {0.24f, 0.45f, 0.95f, 0.3f, 0.2f, 1});
            if (Chance(fx, c, 24.0f)) Throw(fx, c.at, 3, Matter::Water, ramp, {3.6f, 110.0f, 160.0f, c.angle + kPi, 1.8f, 8.0f, 0.6f});
            break;
        case Act::RunDown: clap(c.at, c.angle, 34.0f, 0.24f); break;
        case Act::Land:
            clap(c.at, c.angle, std::min(56.0f, s * 0.6f), 0.36f);
            Splash(fx, c.at, s * 0.55f, ramp, 0.8f);
            Front(fx, c.at, s * 0.95f, ramp, {0.34f, 0.4f, 1.0f, 0.5f, 0.2f, 1}, 0.0f, 0.0f, 0.55f);
            break;
        case Act::Cone: {  // Tidal Pincers: three hard waves down the fan, then both giant claws meet in the middle
            for (int w = 0; w < 3; ++w) {
                Beat beat(fx, 0.07f * static_cast<float>(w));
                Wave(fx, c.at, s * (0.66f + 0.17f * static_cast<float>(w)), ramp, 0.4f, 0.55f, c.angle, c.spread * (0.7f + 0.13f * static_cast<float>(w)));
            }
            const Vector2 clash = At(c.at, c.angle, s * 0.62f);
            for (float side : {-1.0f, 1.0f}) {
                const Vector2 start = At(clash, c.angle + side * kPi * 0.5f, s * 0.46f);
                Travel(fx, side < 0.0f ? S::Pincer : S::PincerLeft, start, s * 0.25f, c.angle - side * kPi * 0.5f, s * 1.7f, 2.4f, 0.36f, true, shell, VfxLayer::Over, VfxBlend::Alpha, 1.0f, 1.05f);
                Streak(fx, start, At(clash, c.angle + side * kPi * 0.5f, s * 0.12f), s * 0.09f, ramp, {0.3f, 0.45f, 0.9f, 0.3f, 0.25f, 1});
            }
            fx.Sound("beast/pincer", clash, 5, 0.8f, 0.0f);
            Beat beat(fx, 0.21f);
            for (float side : {-1.0f, 1.0f}) Mark(fx, side < 0.0f ? S::Pincer : S::PincerLeft, At(clash, c.angle + side * kPi * 0.5f, s * 0.24f), s * 0.25f, c.angle - side * 0.95f, shell, 0.55f, VfxLayer::Over, 1.0f);
            Flash(fx, clash, s * 0.55f, ramp, 0.2f);
            Wave(fx, clash, s * 0.62f, ramp, 0.5f, 0.5f);
            Blast(fx, clash, s * 0.4f, ramp, {0.42f, 0.45f, 1.0f, 0.9f, 0.3f, 1}, 0.85f);
            Geyser(fx, clash, s * 0.55f, ramp, 5, 2.2f, {0.42f, 0.45f, 1.0f, 0.4f, 0.35f, 2});
            Throw(fx, clash, 34, Matter::Water, ramp, {5.8f, s * 1.5f, 350.0f, 0.0f, kTau, 10.0f, 1.1f, true});
            Throw(fx, clash, 16, Matter::Water, R::Foam, {5.0f, s * 1.0f, 290.0f, 0.0f, kTau, 10.0f, 1.0f});
            fx.Shake(0.26f);
            fx.Sound("water/splash", clash, 5, 0.9f, 0.0f);
            fx.Sound("beast/impact_heavy", clash, 5, 0.8f, 0.0f);
            for (int i = 0; i < 5; ++i) {
                Beat late(fx, 0.08f + 0.05f * static_cast<float>(i));
                Splash(fx, At(c.at, c.angle + (static_cast<float>(i) / 4.0f - 0.5f) * c.spread * 0.85f, s * 0.92f), s * Rnd(fx, 0.13f, 0.18f), ramp, 1.0f);
            }
            Trace(fx, At(c.at, c.angle, s * 0.6f), s * 0.6f, ramp, 3.2f);
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 84.0f, ramp, Matter::Water);
            break;
        default: break;
    }
}

}  // namespace elymon::vfx::art
