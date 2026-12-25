#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossArt.h"

// Azure Coast. Reefbreaker is surf: bright, quick, all spray and foam. The Abyssal Kraken is deep water: navy, slow and
// heavy, with cold light in it, and ink.
namespace elymon::bossvfx::art {
namespace {
void Drops(EffectsSystem& fx, Vector2 at, int count, R ramp, float speed, float lift, float a = 0.0f, float spread = kTau, float from = 14.0f) {
    Throw(fx, at, count, Matter::Water, ramp, {4.6f, speed, lift, a, spread, from, 1.0f});
}
void Spray(EffectsSystem& fx, Vector2 at, float r, int puffs, float alpha = 0.6f, float a = 0.0f, float spread = kTau) {
    for (int i = 0; i < puffs; ++i) {
        Beat beat(fx, 0.018f * static_cast<float>(i));
        const float d = a + Rnd(fx, -0.5f, 0.5f) * spread;
        Cloud(fx, At(at, d, r * Rnd(fx, 0.1f, 0.8f)), r * Rnd(fx, 0.22f, 0.36f), R::Foam, {Rnd(fx, 0.6f, 1.0f), 0.1f, alpha, 0.0f, 0.65f, i % 2 + 1}, {std::cos(d) * 70.0f, std::sin(d) * 70.0f - 18.0f});
    }
}
// Fans of water thrown outwards from a point or an arc: long and short, never a clean crown.
void Fans(EffectsSystem& fx, Vector2 at, float r, int count, R ramp, float a = 0.0f, float spread = kTau, float foot = 0.4f, R light = R::Foam) {
    for (int i = 0; i < count; ++i) {
        const float d = a + spread * ((static_cast<float>(i) + 0.5f + Rnd(fx, -0.32f, 0.32f)) / static_cast<float>(count) - 0.5f);
        Beat beat(fx, Rnd(fx, 0.0f, 0.09f));
        const float len = r * Rnd(fx, 0.6f, 1.1f);
        Jet(fx, At(at, d, r * foot), d, len, len * 0.28f, i % 3 == 1 ? light : ramp, {Rnd(fx, 0.38f, 0.56f), 0.15f, 0.95f, 0.2f, 0.6f, i % 3 == 1 ? 2 : 1}, 0.35f);
    }
}
}  // namespace

void Coast(EffectsSystem& fx, const BossStrike& s, R ramp) {
    const Vector2 at = s.position;
    const float r = s.radius;
    const Vector2 f = FromAngle(s.angle), n{-f.y, f.x};
    const float life = s.look == StrikeLook::Tsunami ? 1.2f : 1.8f;
    switch (s.look) {
        case StrikeLook::TideWing: {  // both wings clap down and the water between them is shot forward
            for (float side : {-1.0f, 1.0f}) Claws(fx, at, s.angle + side * s.spread * 0.14f, s.spread * 0.8f, r * 0.96f, ramp, 1, side > 0.0f, {0.4f, 0.25f, 1.0f, 0.4f, 0.5f, 2}, 0.8f);
            Beat beat(fx, 0.05f);
            Front(fx, at, r * 1.08f, ramp, {0.5f, 0.15f, 0.95f, 0.3f, 0.65f, 1}, s.angle, s.spread, 0.5f);
            Fans(fx, at, r * 0.72f, 9, ramp, s.angle, s.spread * 0.94f, 0.45f);
            const Vector2 tip = At(at, s.angle, r * 0.62f);
            Drops(fx, tip, 30, ramp, 330.0f, 260.0f, s.angle, s.spread, 40.0f);
            Spray(fx, tip, r * 0.42f, 6, 0.6f, s.angle, s.spread);
            Trace(fx, tip, r * 0.36f, ramp, life);
            break;
        }
        case StrikeLook::TideWave: {  // one band of the wave stands up and falls over forward
            const float mid = (s.radius + s.inner) * 0.5f, wide = s.radius - s.inner;
            const int count = std::max(4, static_cast<int>(mid * s.spread / 105.0f));
            Crest(fx, s, ramp, {0.55f, 0.1f, 1.0f, 0.4f, 0.65f, 1});
            for (int i = 0; i < count; ++i) {
                const float a = s.angle + s.spread * 0.94f * ((static_cast<float>(i) + 0.5f + Rnd(fx, -0.2f, 0.2f)) / static_cast<float>(count) - 0.5f);
                Beat beat(fx, Rnd(fx, 0.0f, 0.06f));
                const Vector2 p = At(at, a, s.inner + wide * 0.2f);
                const float len = wide * Rnd(fx, 0.8f, 1.15f);
                Jet(fx, p, a, len, len * 0.42f, i % 4 == 2 ? R::Foam : ramp, {Rnd(fx, 0.42f, 0.58f), 0.12f, 1.0f, 0.2f, 0.6f, 1}, 0.45f);
                Drops(fx, At(at, a, mid), 4, ramp, 210.0f, 220.0f, a, 1.0f);
                if (i % 2 == 0) Spray(fx, At(at, a, s.radius - wide * 0.2f), 44.0f, 1, 0.65f, a, 0.8f);
                if (i % 3 == 0) Trace(fx, At(at, a, mid), wide * 0.36f, ramp, life);
            }
            break;
        }
        case StrikeLook::Undertow:
        case StrikeLook::Whirlpool: {  // everything it drew in meets in the middle and is thrown back out
            const bool big = s.look == StrikeLook::Whirlpool;
            Swirl(fx, at, r * 1.15f, ramp, {0.6f, 0.3f, 0.95f, 0.4f, 0.6f, 1}, 0.9f, big ? 5 : 4, 0.08f);
            Beat beat(fx, 0.08f);
            Flash(fx, at, r * 0.5f, ramp, 0.14f);
            Blast(fx, at, r * 0.72f, ramp, {0.46f, 0.2f, 1.0f, 0.5f, 0.6f, 1}, 0.8f);
            Front(fx, at, r * 1.25f, R::Foam, {0.55f, 0.1f, 0.8f, 0.2f, 0.7f, 1}, 0.0f, 0.0f, 0.4f);
            Fans(fx, at, r * 0.85f, big ? 13 : 10, ramp);
            Drops(fx, at, big ? 46 : 32, ramp, r * 1.7f, 380.0f);
            Spray(fx, at, r * 0.85f, big ? 9 : 6);
            Trace(fx, at, r * 0.85f, ramp, life);
            break;
        }
        case StrikeLook::Breach:  // the whole animal falls flat on the sea
            Flash(fx, at, r * 0.8f, ramp, 0.16f);
            Blast(fx, at, r * 0.95f, ramp, {0.55f, 0.15f, 1.0f, 0.6f, 0.6f, 1}, 0.8f);
            for (int w = 0; w < 2; ++w) {
                Beat beat(fx, 0.1f * static_cast<float>(w));
                Front(fx, at, r * (1.45f + 0.5f * static_cast<float>(w)), w == 0 ? ramp : R::Foam, {0.65f, 0.12f, 0.95f - 0.25f * static_cast<float>(w), 0.3f, 0.7f, 1}, 0.0f, 0.0f, 0.42f);
            }
            Fans(fx, at, r * 1.2f, 15, ramp);
            Drops(fx, at, 60, ramp, r * 2.4f, 440.0f, 0.0f, kTau, r * 0.5f);
            Spray(fx, at, r * 1.2f, 11, 0.7f);
            Drift(fx, S::Bubble1, at, 12, {8.0f, 80.0f, kUp, kTau, -50.0f, 1.4f, 1.0f, r * 0.7f, 0.0f, WHITE, false, 2});
            Trace(fx, at, r, ramp, 2.4f);
            break;
        case StrikeLook::Ripple:
            Crest(fx, s, ramp, {0.55f, 0.1f, 0.95f, 0.3f, 0.7f, 1});
            Band(fx, s, 125.0f, [&](Vector2 p, float a, int i) {
                const float len = Rnd(fx, 70.0f, 110.0f);
                Jet(fx, At(p, a + kPi, 34.0f), a, len, len * 0.4f, i % 3 == 1 ? R::Foam : ramp, {Rnd(fx, 0.38f, 0.52f), 0.12f, 0.95f, 0.2f, 0.65f, 1}, 0.4f);
                Drops(fx, p, 3, ramp, 170.0f, 200.0f, a, 1.2f);
                if (i % 3 == 0) Spray(fx, p, 46.0f, 1, 0.6f, a, 1.0f);
            });
            break;
        case StrikeLook::TentacleSlam: {  // the water under the arm goes out to both sides
            TraceLine(fx, at, At(at, s.angle, s.length), s.half * 0.85f, ramp, life);
            for (int i = 0; i < 7; ++i) {
                const Vector2 p = At(at, s.angle, s.length * (static_cast<float>(i) + 0.5f) / 7.0f);
                Beat beat(fx, 0.012f * static_cast<float>(i));
                for (float side : {-1.0f, 1.0f}) {
                    const float a = s.angle + side * Rnd(fx, 1.1f, 1.5f), len = s.half * Rnd(fx, 1.0f, 1.6f);
                    Jet(fx, Add(p, Scale(n, side * s.half * 0.45f)), a, len, len * 0.36f, i % 3 == 1 ? R::Foam : ramp, {Rnd(fx, 0.38f, 0.54f), 0.15f, 1.0f, 0.2f, 0.6f, 1}, 0.35f);
                    Drops(fx, Add(p, Scale(n, side * s.half * 0.7f)), 3, ramp, 250.0f, 240.0f, a, 0.9f);
                }
                if (i % 2 == 0) Spray(fx, p, s.half, 1, 0.55f);
            }
            const Vector2 tip = At(at, s.angle, s.length * 0.86f);
            Blast(fx, tip, s.half * 1.35f, ramp, {0.44f, 0.25f, 1.0f, 0.6f, 0.55f, 1}, 0.8f);
            Front(fx, tip, s.half * 2.0f, R::Foam, {0.46f, 0.1f, 0.75f, 0.1f, 0.7f, 1}, 0.0f, 0.0f, 0.35f);
            break;
        }
        case StrikeLook::TentacleSweep:  // one arm all the way round, a sheet of sea hanging behind it
            Claws(fx, at, s.angle, s.spread, r, ramp, 1, false, {0.5f, 0.2f, 1.0f, 0.5f, 0.55f, 1}, 0.75f);
            {
                Beat beat(fx, 0.06f);
                Front(fx, at, r * 1.05f, R::Foam, {0.55f, 0.1f, 0.8f, 0.2f, 0.7f, 1}, s.angle, s.spread, 0.4f);
            }
            for (int i = 0; i < 10; ++i) {
                const float a = s.angle + s.spread * (static_cast<float>(i) / 9.0f - 0.5f);
                Beat beat(fx, 0.025f * static_cast<float>(i));
                const Vector2 p = At(at, a, r * Rnd(fx, 0.66f, 0.86f));
                const float len = r * Rnd(fx, 0.2f, 0.32f);
                Jet(fx, p, a + Rnd(fx, 0.2f, 0.8f), len, len * 0.36f, i % 3 == 1 ? R::Foam : ramp, {0.46f, 0.15f, 0.95f, 0.2f, 0.6f, 1}, 0.3f);
                Drops(fx, p, 5, ramp, 300.0f, 280.0f, a + 0.5f, 1.2f);
                if (i % 3 == 0) Trace(fx, p, r * 0.13f, ramp, life);
            }
            break;
        case StrikeLook::InkSplash:
            Blast(fx, at, r * 0.8f, R::OctoInk, {0.42f, 0.0f, 1.0f, 0.2f, 0.6f, 1}, 0.8f);
            Fans(fx, at, r * 0.8f, 7, R::OctoInk, 0.0f, kTau, 0.4f, R::OctoInk);
            Throw(fx, at, 20, Matter::Slime, R::OctoInk, {5.4f, r * 2.4f, 270.0f, 0.0f, kTau, r * 0.2f, 0.9f, true});
            for (int i = 0; i < 3; ++i) Cloud(fx, Around(fx, at, r * 0.6f), r * 0.36f, R::OctoInk, {1.1f, 0.0f, 0.6f, 0.0f, 0.7f, 1}, {0.0f, -22.0f});
            Trace(fx, at, r * 0.85f, R::OctoInk, 1.6f);
            break;
        case StrikeLook::Geyser: {  // the ground spits: fans of water all round one bright throat
            const bool spout = s.part >= 100;
            Flash(fx, at, r * 0.6f, ramp, 0.12f);
            Geyser(fx, {at.x, at.y + r * 0.2f}, r * (spout ? 1.9f : 1.6f), ramp, spout ? 7 : 5, 1.7f, {0.55f, 0.2f, 1.0f, 0.4f, 0.55f, 2});
            Front(fx, at, r * 1.15f, R::Foam, {0.46f, 0.1f, 0.8f, 0.1f, 0.7f, 1}, 0.0f, 0.0f, 0.4f);
            Drops(fx, at, spout ? 24 : 16, ramp, r * 1.9f, 420.0f);
            Spray(fx, at, r * 0.8f, spout ? 4 : 2);
            Trace(fx, at, r * 0.75f, ramp, life);
            break;
        }
        case StrikeLook::Tsunami:  // the wall reaches this slice and comes down over it
            for (int i = 0, count = std::clamp(static_cast<int>(s.half / 30.0f), 3, 13); i < count; ++i) {
                const float across = 2.0f * (static_cast<float>(i) + 0.5f + Rnd(fx, -0.25f, 0.25f)) / static_cast<float>(count) - 1.0f;
                const Vector2 foot = Add(at, Scale(n, across * s.half));
                Beat beat(fx, Rnd(fx, 0.0f, 0.08f));
                const float len = s.length * Rnd(fx, 0.9f, 1.4f);
                Jet(fx, foot, s.angle + Rnd(fx, -0.24f, 0.24f), len, len * Rnd(fx, 0.17f, 0.25f), i % 5 == 1 ? R::Foam : ramp, {Rnd(fx, 0.44f, 0.62f), 0.0f, 1.0f, 0.3f, 0.7f, 1}, 0.3f);
                const Vector2 crest = At(foot, s.angle, s.length * 0.9f);
                Drops(fx, crest, 4, ramp, 300.0f, 300.0f, s.angle, 1.4f);
                if (i % 2 == 0) Spray(fx, crest, 60.0f, 1, 0.65f, s.angle, 1.2f);
            }
            Trace(fx, At(at, s.angle, s.length * 0.5f), std::min(s.half, s.length * 0.6f), ramp, life);
            break;
        default: break;
    }
}
}  // namespace elymon::bossvfx::art
