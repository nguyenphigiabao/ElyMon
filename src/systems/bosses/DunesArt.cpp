#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossArt.h"

// Golden Dunes. The Sandscar Scorpion moves sand: it is ploughed, flung, blown, and amber light glints in it. The Thorn
// Colossus is a sun shut in stone: gold light first, then the weight behind it.
namespace elymon::bossvfx::art {
namespace {
void Sand(EffectsSystem& fx, Vector2 at, float r, int puffs, float alpha = 0.7f, float a = 0.0f, float spread = kTau, float push = 90.0f) {
    for (int i = 0; i < puffs; ++i) {
        Beat beat(fx, 0.015f * static_cast<float>(i));
        const float d = a + Rnd(fx, -0.5f, 0.5f) * spread, v = push * Rnd(fx, 0.5f, 1.2f);
        Cloud(fx, At(at, d, r * Rnd(fx, 0.1f, 0.8f)), r * Rnd(fx, 0.26f, 0.42f), i % 3 == 2 ? R::Dust : R::BossSandscar, {Rnd(fx, 0.8f, 1.3f), 0.0f, alpha, 0.0f, 0.65f, i % 3 == 0 ? 2 : 1}, {std::cos(d) * v, std::sin(d) * v - 14.0f});
    }
}
void Grit(EffectsSystem& fx, Vector2 at, int count, float speed, float lift, float a = 0.0f, float spread = kTau) {
    Drift(fx, S::Spark, at, count, {3.2f, speed, a, spread, 260.0f, 1.6f, 0.55f, 10.0f, 0.0f, RampTone(R::BossSandscar, 2), false, 2});
    Throw(fx, at, count / 3, Matter::Stone, R::BossSandscar, {6.0f, speed * 0.7f, lift, a, spread, 12.0f, 1.5f, true});
}
void Shards(EffectsSystem& fx, Vector2 at, int count, float size, float speed, float lift, float a = 0.0f, float spread = kTau) {
    Throw(fx, at, count, Matter::Stone, R::BossColossus, {size, speed, lift, a, spread, size, 1.3f, true});
}
}  // namespace

void Dunes(EffectsSystem& fx, const BossStrike& s, R ramp) {
    const Vector2 at = s.position;
    const float r = s.radius;
    const Vector2 f = FromAngle(s.angle), n{-f.y, f.x};
    switch (s.look) {
        case StrikeLook::SandBreak:
            if (s.shape == StrikeShape::Cone) {  // two claws meet, the sand between them has nowhere to go
                for (float side : {-1.0f, 1.0f}) {
                    Claws(fx, Add(at, Scale(n, side * r * 0.16f)), s.angle + side * 0.2f, s.spread * 0.8f, r, ramp, 1, side < 0.0f, {0.38f, 0.3f, 1.0f, 0.4f, 0.45f, 2}, 0.8f);
                }
                Beat shut(fx, 0.06f);
                const Vector2 bite = At(at, s.angle, r * 0.68f);
                Flash(fx, bite, r * 0.3f, R::BossColossus, 0.12f);
                Blast(fx, bite, r * 0.36f, ramp, {0.4f, 0.1f, 1.0f, 0.2f, 0.6f, 1}, 0.8f);
                Front(fx, at, r * 1.05f, R::BossSandscar, {0.5f, 0.0f, 0.8f, 0.0f, 0.7f, 1}, s.angle, s.spread, 0.42f);
                for (float side : {-1.0f, 1.0f}) Sand(fx, bite, r * 0.36f, 3, 0.65f, s.angle + side * 1.3f, 0.8f, 150.0f);
                Grit(fx, bite, 18, 340.0f, 240.0f, s.angle, 3.4f);
                Trace(fx, bite, r * 0.3f, ramp, 1.8f);
            } else if (s.part == 60) {  // the Colossus at a run: sand ploughed up to both sides
                for (float side : {-1.0f, 1.0f}) Sand(fx, Add(at, Scale(n, side * r * 0.4f)), r * 0.5f, 2, 0.7f, s.angle + side * 1.7f, 0.7f, 170.0f);
                Front(fx, at, r * 1.0f, ramp, {0.36f, 0.2f, 0.8f, 0.2f, 0.65f, 1}, s.angle, 1.5f, 0.4f);
                Grit(fx, at, 10, 320.0f, 240.0f, s.angle, 3.0f);
                Trace(fx, at, r * 0.55f, R::BossSandscar, 1.8f);
            } else if (s.part >= 50 && s.part < 60) {  // the sting stabs: a needle of amber light goes into the sand
                Streak(fx, Add(at, {Rnd(fx, -30.0f, 30.0f), -r * 1.9f}), at, r * 0.16f, R::BossColossus, {0.18f, 0.8f, 1.0f, 0.4f, 0.25f, 3});
                Beat beat(fx, 0.03f);
                Flash(fx, at, r * 0.75f, R::BossColossus, 0.14f);
                Blast(fx, at, r * 0.7f, ramp, {0.4f, 0.15f, 1.0f, 0.3f, 0.6f, 1}, 0.85f);
                Front(fx, at, r * 1.15f, R::Dust, {0.42f, 0.0f, 0.75f, 0.0f, 0.65f, 1}, 0.0f, 0.0f, 0.4f);
                Sand(fx, at, r * 0.7f, 3, 0.6f);
                Grit(fx, at, 15, 300.0f, 280.0f);
                Trace(fx, at, r * 0.72f, ramp, 2.0f);
            } else {  // the dune opens and it is already there
                Blast(fx, at, r * 0.95f, ramp, {0.5f, 0.05f, 1.0f, 0.1f, 0.65f, 1}, 0.8f);
                Front(fx, at, r * 1.35f, R::Dust, {0.55f, 0.0f, 0.85f, 0.0f, 0.7f, 1}, 0.0f, 0.0f, 0.45f);
                for (int i = 0; i < 12; ++i) {
                    const float a = kTau * (static_cast<float>(i) + Rnd(fx, -0.3f, 0.3f)) / 12.0f;
                    Beat beat(fx, Rnd(fx, 0.0f, 0.08f));
                    const float len = r * Rnd(fx, 0.7f, 1.2f);
                    Jet(fx, At(at, a, r * 0.42f), a, len, len * 0.27f, i % 3 == 0 ? R::Dust : ramp, {Rnd(fx, 0.4f, 0.6f), 0.0f, 0.95f, 0.0f, 0.65f, 1}, 0.4f);
                }
                Sand(fx, at, r * 1.1f, 10);
                Grit(fx, at, 36, r * 2.8f, 380.0f);
                Trace(fx, at, r * 0.95f, ramp, 2.6f);
            }
            break;
        case StrikeLook::SandLane:  // the wave runs down the lane and breaks open behind itself
            TraceLine(fx, at, At(at, s.angle, s.length), s.half * 0.8f, ramp, 2.0f);
            for (int i = 0; i < 9; ++i) {
                const float t = (static_cast<float>(i) + 0.5f) / 9.0f;
                Beat beat(fx, 0.018f * static_cast<float>(i));
                const Vector2 p = At(at, s.angle, s.length * t);
                for (float side : {-1.0f, 1.0f}) {
                    const float a = s.angle + side * Rnd(fx, 0.9f, 1.3f), len = s.half * Rnd(fx, 1.1f, 1.6f);
                    Jet(fx, p, a, len, len * 0.34f, i % 3 == 1 ? R::Dust : ramp, {Rnd(fx, 0.4f, 0.6f), 0.0f, 0.95f, 0.0f, 0.65f, 1}, 0.3f);
                }
                Sand(fx, p, s.half * 0.9f, 2, 0.6f, s.angle, 1.6f, 160.0f);
                Grit(fx, p, 6, 360.0f, 240.0f, s.angle, 1.8f);
            }
            Blast(fx, At(at, s.angle, s.length), s.half * 1.1f, ramp, {0.46f, 0.1f, 1.0f, 0.2f, 0.65f, 1}, 0.8f);
            break;
        case StrikeLook::Sandstorm:  // the wind has the whole lane
            for (int i = 0; i < 14; ++i) {
                const float t = Rnd(fx, 0.0f, 0.75f), across = Rnd(fx, -0.8f, 0.8f) * s.half;
                Beat beat(fx, Rnd(fx, 0.0f, 0.2f));
                const Vector2 p = Add(At(at, s.angle, s.length * t), Scale(n, across));
                Streak(fx, p, At(p, s.angle, s.length * Rnd(fx, 0.16f, 0.3f)), Rnd(fx, 7.0f, 15.0f), i % 3 == 0 ? R::BossColossus : ramp, {0.36f, i % 3 == 0 ? 0.4f : 0.05f, 0.85f, 0.1f, 0.5f, 2});
                if (i % 4 == 0) Cloud(fx, p, s.half * Rnd(fx, 0.5f, 0.8f), ramp, {Rnd(fx, 0.6f, 1.0f), 0.0f, 0.65f, 0.0f, 0.7f, 1}, Scale(f, Rnd(fx, 260.0f, 420.0f)));
            }
            for (int i = 0; i < 6; ++i) Drift(fx, S::Spark, At(at, s.angle, s.length * static_cast<float>(i) / 6.0f), 5, {3.4f, 900.0f, s.angle, 0.08f, 0.0f, 0.6f, 0.4f, s.half * 0.7f, 0.0f, RampTone(ramp, 3), false, 2});
            break;
        case StrikeLook::AmberRing:
        case StrikeLook::Awakening: {  // amber light runs through the band and bursts out of the sand
            const bool big = s.look == StrikeLook::Awakening;
            Crest(fx, s, R::BossColossus, {0.6f, 0.3f, 1.0f, 0.8f, 0.6f, 1}, big ? 0.4f : 0.45f);
            Band(fx, s, big ? 118.0f : 96.0f, [&](Vector2 p, float a, int i) {
                if (i % 3 == 0) Blast(fx, p, Rnd(fx, 40.0f, 58.0f) * (big ? 1.25f : 1.0f), R::BossColossus, {0.42f, 0.45f, 1.0f, 0.6f, 0.5f, 1}, 0.9f);
                if (i % 2 == 0) Shards(fx, p, big ? 3 : 2, 8.0f, 170.0f, 330.0f, a, 2.2f);
                if (i % 2 == 1) Sand(fx, p, 54.0f, 1, 0.65f, a, 1.2f, 110.0f);
                if (big && i % 3 == 0) Streak(fx, At(p, a + kPi, 70.0f), At(p, a, 90.0f), 14.0f, R::BossColossus, {0.3f, 0.7f, 0.9f, 0.4f, 0.4f, 2});
                if (i % 4 == 0) Trace(fx, p, 46.0f, R::BossColossus, 1.6f);
            });
            Drift(fx, S::Star4, at, 16, {12.0f, 20.0f, 0.0f, kTau, -14.0f, 1.0f, 0.7f, r * 0.9f, 0.6f, RampTone(R::BossColossus, 3), true, 2});
            break;
        }
        case StrikeLook::ThornBloom:  // a thicket bursts: needles go everywhere, one cactus is left standing (renderer)
            Blast(fx, at, r * 0.8f, R::BossTreant, {0.4f, 0.1f, 1.0f, 0.3f, 0.6f, 1}, 0.95f);
            Front(fx, at, r * 1.1f, R::BossSandscar, {0.45f, 0.0f, 0.8f, 0.0f, 0.7f, 1}, 0.0f, 0.0f, 0.4f);
            for (int i = 0; i < 9; ++i) {
                const float a = kTau * (static_cast<float>(i) + Rnd(fx, -0.3f, 0.3f)) / 9.0f;
                Beat beat(fx, Rnd(fx, 0.0f, 0.06f));
                Streak(fx, At(at, a, r * 0.3f), At(at, a, r * Rnd(fx, 0.85f, 1.2f)), r * 0.06f, i % 2 == 0 ? R::BossTreant : R::BossColossus, {0.26f, 0.35f, 1.0f, 0.3f, 0.2f, 2});
            }
            Drift(fx, S::Spark, at, 16, {4.2f, r * 4.4f, 0.0f, kTau, 60.0f, 3.4f, 0.45f, r * 0.3f, 0.0f, {255, 244, 190, 255}, false, 2});
            Sand(fx, at, r * 0.8f, 3, 0.6f);
            Grit(fx, at, 12, r * 2.4f, 260.0f);
            Trace(fx, at, r * 0.75f, ramp, 1.8f);
            break;
        case StrikeLook::SolarHammer:
            if (s.shape == StrikeShape::Cone) {  // the sun comes down in its fist: this one does break the ground
                const Vector2 p = At(at, s.angle, r * 0.6f);
                Shatter(fx, p, r * 0.46f, {0.8f, 3.2f, {255, 190, 70, 190}});
                Flash(fx, p, r * 0.55f, ramp, 0.2f);
                Blast(fx, p, r * 0.52f, ramp, {0.5f, 0.45f, 1.0f, 0.9f, 0.45f, 2}, 0.9f);
                Front(fx, at, r * 1.05f, R::BossSandscar, {0.6f, 0.05f, 0.9f, 0.1f, 0.7f, 1}, s.angle, s.spread, 0.5f);
                for (int i = 0; i < 9; ++i) {
                    const float a = s.angle + s.spread * ((static_cast<float>(i) + 0.5f) / 9.0f - 0.5f);
                    Beat beat(fx, 0.03f + Rnd(fx, 0.0f, 0.08f));
                    Streak(fx, At(p, a, r * 0.16f), At(p, a, r * Rnd(fx, 0.42f, 0.62f)), r * 0.05f, ramp, {0.34f, 0.7f, 0.95f, 0.5f, 0.35f, 2});
                }
                Sand(fx, p, r * 0.5f, 9, 0.7f, s.angle, 4.4f, 150.0f);
                Shards(fx, p, 9, 9.0f, 420.0f, 380.0f, s.angle, 4.0f);
                Grit(fx, p, 30, 460.0f, 360.0f, s.angle, 4.4f);
                Trace(fx, p, r * 0.5f, ramp, 2.8f);
            } else {  // light from below, then the ground jumps
                Flash(fx, at, r * 0.75f, ramp, 0.14f);
                Blast(fx, at, r * 0.8f, ramp, {0.42f, 0.35f, 1.0f, 0.6f, 0.5f, 1}, 0.85f);
                Front(fx, at, r * 1.2f, R::BossSandscar, {0.5f, 0.0f, 0.85f, 0.0f, 0.7f, 1}, 0.0f, 0.0f, 0.45f);
                Throw(fx, at, 11, Matter::Stone, R::BossSandscar, {12.0f, r * 1.7f, 420.0f, 0.0f, kTau, r * 0.4f, 2.0f, true});
                Sand(fx, at, r * 0.9f, 5);
                Shards(fx, at, 5, 8.0f, r * 2.0f, 330.0f);
                if (r > 150.0f) {  // the leap: its own body covers the middle, so the blow shows round it
                    for (int i = 0; i < 16; ++i) {
                        const float a = kTau * (static_cast<float>(i) + Rnd(fx, -0.3f, 0.3f)) / 16.0f, len = r * Rnd(fx, 0.6f, 1.05f);
                        Beat beat(fx, Rnd(fx, 0.0f, 0.09f));
                        Jet(fx, At(at, a, r * 0.62f), a, len, len * 0.27f, i % 4 == 0 ? ramp : i % 4 == 2 ? R::Dust : R::BossSandscar, {Rnd(fx, 0.45f, 0.66f), i % 4 == 0 ? 0.4f : 0.0f, 0.95f, i % 4 == 0 ? 0.5f : 0.0f, 0.65f, 1}, 0.35f);
                    }
                    Throw(fx, at, 18, Matter::Stone, R::BossSandscar, {13.0f, r * 2.6f, 480.0f, 0.0f, kTau, r * 0.7f, 2.0f, true});
                    Sand(fx, at, r * 1.3f, 9, 0.6f, 0.0f, kTau, 180.0f);
                }
                Trace(fx, at, r * 0.85f, ramp, 2.2f);
            }
            break;
        default: break;
    }
}
}  // namespace elymon::bossvfx::art
