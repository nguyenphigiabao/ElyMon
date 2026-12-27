#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossArt.h"

// The Celestials (VFX Overhaul phase 6, 2026-12-25). Six elements, six ways of fighting, each told by its own shapes:
//   Verdant - a dancer: thin cuts of green wind, vines that crack like whips, leaves turned by its own movement.
//   Glacial - a wall: blunt, broad, slow and white; fists and falls that burst into powder; its mark is a snow crystal.
//   Shadow  - an assassin: long black cuts with one bright hair of light, crossing; the dark shuts again behind them.
//   Solar   - a priest: light itself, shafts out of the sky, petals of sun laid out evenly.
//   Tidal   - a mage: curling waves, bubbles, water that rolls instead of bursting.
//   Magma   - a brute: lumps of fire, black smoke, burning rock.
// Owner's rules (2026-12-14, 12-22, 12-23): no crystal spires or crystal pieces in a blow, no broken ground, nothing liquid
// on the ground, no clean rings. Sounds and shakes: CelestialVfx.cpp.
namespace elymon::bossvfx::art {
namespace {
// What all Celestials share: a breath of starlight in every heavy blow.
void Stars(EffectsSystem& fx, Vector2 at, float from, int count, R ramp, float size = 13.0f) {
    Drift(fx, S::Star4, at, count, {size, 130.0f, 0.0f, kTau, -20.0f, 2.4f, 0.55f, from, 0.7f, RampTone(ramp, 3), true, 2});
}
// Tongues of the element licking outwards, none like the next.
void Rays(EffectsSystem& fx, Vector2 at, float r, int count, R ramp, const Look& look, float a = 0.0f, float spread = kTau, float foot = 0.38f, float wide = 0.26f) {
    for (int i = 0; i < count; ++i) {
        const float d = a + spread * ((static_cast<float>(i) + 0.5f + Rnd(fx, -0.32f, 0.32f)) / static_cast<float>(count) - 0.5f);
        const float len = r * Rnd(fx, 0.6f, 1.1f);
        Beat beat(fx, Rnd(fx, 0.0f, 0.08f));
        Jet(fx, At(at, d, r * foot), d, len, len * wide, ramp, look, 0.35f);
    }
}
// A beam as broad where it starts as where it ends (one stroke alone is a comet: thin behind).
void Beam(EffectsSystem& fx, Vector2 from, Vector2 to, float width, R ramp, const Look& look) {
    Streak(fx, from, to, width, ramp, look);
    Streak(fx, Lerp(from, to, 0.85f), from, width * 0.85f, ramp, look);
}
void Puffs(EffectsSystem& fx, Vector2 at, float r, int count, R ramp, float alpha, float a = 0.0f, float spread = kTau, float push = 60.0f, float rise = 16.0f) {
    for (int i = 0; i < count; ++i) {
        const float d = a + Rnd(fx, -0.5f, 0.5f) * spread;
        Beat beat(fx, 0.018f * static_cast<float>(i));
        Cloud(fx, At(at, d, r * Rnd(fx, 0.1f, 0.85f)), r * Rnd(fx, 0.26f, 0.42f), ramp, {Rnd(fx, 0.7f, 1.25f), 0.0f, alpha, 0.0f, 0.65f, i % 3 == 0 ? 2 : 1},
              {std::cos(d) * push, std::sin(d) * push * 0.8f - rise});
    }
}

// ---- Verdant ----
void Clods(EffectsSystem& fx, Vector2 at, int count, float size, float speed, float a = 0.0f, float spread = kTau) {
    Throw(fx, at, count, Matter::Clod, R::BoarMud, {size, speed, 290.0f, a, spread, size, 1.6f, true});
}
// A vine cracks: a chain of tapering strokes along a wave, each a hair later than the one before.
void Vine(EffectsSystem& fx, Vector2 from, Vector2 to, float half, R ramp, float phase) {
    constexpr int kLinks = 7;
    const Vector2 d = Normalize(Sub(to, from)), side{-d.y, d.x};
    Vector2 before = from;
    for (int i = 1; i <= kLinks; ++i) {
        const float t = static_cast<float>(i) / kLinks;
        const Vector2 p = Add(Lerp(from, to, t), Scale(side, std::sin(t * kPi * 2.4f + phase) * half * 0.62f * (1.0f - 0.5f * t)));
        Beat beat(fx, 0.012f * static_cast<float>(i));
        Streak(fx, Lerp(p, before, 1.7f), p, half * (0.62f - 0.28f * t), ramp, {0.38f, 0.0f, 1.0f, 0.2f, 0.4f, 2});
        before = p;
    }
}

void Dancer(EffectsSystem& fx, const BossStrike& s, R ramp, bool heavy) {
    const Vector2 at = s.position;
    const float r = s.radius, sway = s.part % 2 == 1 ? -1.0f : 1.0f;
    switch (s.look) {
        case StrikeLook::CrystalSlash: {
            const bool cleave = s.part >= 10, last = cleave || s.part == 2;
            Claws(fx, at, s.angle, s.spread, r * 1.04f, ramp, cleave ? 3 : 1, sway < 0.0f, {cleave ? 0.46f : 0.34f, 0.12f, 1.0f, 0.4f, 0.45f, 2}, cleave ? 0.5f : 0.55f);
            {
                Beat beat(fx, 0.03f);  // the wind it cuts, thin as grass
                Claws(fx, at, s.angle, s.spread * 0.92f, r * 0.9f, ramp, 1, sway < 0.0f, {0.22f, 0.9f, 0.8f, 0.3f, 0.2f, 3}, 0.1f);
                if (last) Front(fx, at, r * 1.25f, ramp, {0.48f, 0.2f, 0.75f, 0.4f, 0.65f, 1}, s.angle, s.spread * 0.9f, 0.36f);
            }
            const int along = cleave ? 9 : 6;
            for (int i = 0; i < along; ++i) {
                const float a = s.angle + sway * s.spread * (static_cast<float>(i) / static_cast<float>(along - 1) - 0.5f);
                const Vector2 p = At(at, a, r * Rnd(fx, 0.62f, 0.95f));
                Beat beat(fx, 0.02f * static_cast<float>(i));
                Leaves(fx, p, 12.0f, cleave ? 5 : 3, a + sway * 0.9f, 1.2f);
                if (cleave && i % 3 == 1) Clods(fx, p, 4, 6.0f, 220.0f, a, 1.6f);
            }
            const Vector2 tip = At(at, s.angle, r * 0.66f);
            Motes(fx, tip, r * 0.3f, cleave ? 12 : 5, ramp, 3.4f, 60.0f);
            if (cleave) {
                Stars(fx, tip, r * 0.25f, 6, ramp);
                Trace(fx, tip, r * 0.34f, ramp, 1.8f);
            }
            break;
        }
        case StrikeLook::CrystalLane: {  // two vines cross and re-cross, then snap at the end
            const Vector2 end = At(at, s.angle, s.length);
            Vine(fx, at, end, s.half, ramp, 0.0f);
            Vine(fx, at, end, s.half, R::BossBriar, kPi);
            Streak(fx, at, end, s.half * 0.22f, ramp, {0.2f, 0.95f, 0.85f, 0.6f, 0.2f, 3});
            for (int i = 0; i < 6; ++i) {
                Beat beat(fx, 0.02f * static_cast<float>(i));
                Leaves(fx, At(at, s.angle, s.length * (static_cast<float>(i) + 0.5f) / 6.0f), s.half * 0.5f, 3, s.angle, 2.0f);
            }
            Beat snap(fx, 0.09f);
            Blast(fx, end, s.half * 1.4f, ramp, {0.34f, 0.5f, 1.0f, 0.7f, 0.4f, 2}, 0.9f);
            Stars(fx, end, 14.0f, 5, ramp);
            Leaves(fx, end, 16.0f, 8);
            break;
        }
        case StrikeLook::CrystalStar:  // it comes down turning, and the air turns with it
            Flash(fx, at, r * 0.8f, ramp, 0.16f);
            Blast(fx, at, r * 0.78f, ramp, {0.46f, 0.35f, 1.0f, 0.7f, 0.5f, 1}, 0.85f);
            Swirl(fx, at, r * 1.25f, ramp, {0.62f, 0.2f, 0.8f, 0.4f, 0.6f, 1}, 0.6f, 5, 0.28f);
            Rays(fx, at, r * 0.95f, heavy ? 11 : 8, ramp, {0.46f, 0.25f, 0.95f, 0.4f, 0.55f, 1}, 0.0f, kTau, 0.45f, 0.18f);
            for (int i = 0; i < 10; ++i) {
                const float a = kTau * static_cast<float>(i) / 10.0f;
                Beat beat(fx, 0.012f * static_cast<float>(i));
                Leaves(fx, At(at, a, r * 0.6f), r * 0.16f, heavy ? 5 : 3, a + 1.0f, 0.8f);  // thrown round, not straight out
            }
            Clods(fx, at, heavy ? 16 : 9, 6.5f, r * 2.2f);
            Stars(fx, at, r * 0.5f, heavy ? 10 : 6, ramp);
            Trace(fx, at, r * 0.8f, ramp, 2.2f);
            break;
        case StrikeLook::CrystalBurst:  // brambles burst open; the thicket they leave is the patch
            Blast(fx, at, r * 0.72f, ramp, {0.4f, 0.25f, 1.0f, 0.5f, 0.55f, 1}, 0.95f);
            Rays(fx, at, r * 0.95f, 9, ramp, {0.46f, 0.1f, 1.0f, 0.3f, 0.5f, 1}, 0.0f, kTau, 0.4f, 0.24f);
            Rays(fx, at, r * 0.7f, 5, R::BossTreant, {0.4f, 0.1f, 1.0f, 0.2f, 0.5f, 2}, 0.0f, kTau, 0.3f, 0.24f);
            Leaves(fx, at, r * 0.45f, 16);
            Clods(fx, at, 7, 5.5f, r * 2.2f);
            Stars(fx, at, r * 0.4f, 4, ramp);
            break;
        case StrikeLook::CrystalRing:  // a gust runs round the ring
            Crest(fx, s, ramp, {0.56f, 0.2f, 0.95f, 0.5f, 0.65f, 1});
            Band(fx, s, 92.0f, [&](Vector2 p, float a, int i) {
                if (i % 2 == 0) Leaves(fx, p, 18.0f, 5, a + 0.9f, 1.0f);
                if (i % 3 == 0) Blast(fx, p, Rnd(fx, 32.0f, 46.0f), ramp, {0.36f, 0.4f, 1.0f, 0.5f, 0.5f, 1}, 0.9f);
                if (i % 3 == 1) Streak(fx, At(p, a + kPi * 0.5f, -46.0f), At(p, a + kPi * 0.5f, 46.0f), 9.0f, ramp, {0.28f, 0.7f, 0.95f, 0.4f, 0.3f, 2});
                if (i % 3 == 2) Clods(fx, p, 2, 5.0f, 130.0f, a, 2.4f);
                if (i % 5 == 0) Stars(fx, p, 12.0f, 2, ramp);
            });
            break;
        case StrikeLook::CrystalSpire:  // one step of the march: a tuft of blades leaps up and falls open
        default:
            Blast(fx, at, r * 0.58f, ramp, {0.34f, 0.3f, 1.0f, 0.5f, 0.5f, 1}, 0.9f);
            Geyser(fx, {at.x, at.y + r * 0.25f}, r * 1.55f, ramp, 5, 2.2f, {0.44f, 0.2f, 1.0f, 0.4f, 0.45f, 2});
            Leaves(fx, at, r * 0.35f, 9, kUp, 2.8f);
            Clods(fx, at, 5, 6.0f, r * 2.0f);
            Stars(fx, at, r * 0.3f, 3, ramp);
            Trace(fx, at, r * 0.62f, ramp, 1.6f);
            break;
    }
}

// ---- Glacial ----
void Lumps(EffectsSystem& fx, Vector2 at, int count, float size, float speed, float lift, float a = 0.0f, float spread = kTau) {
    Throw(fx, at, count, Matter::Snow, R::Snow, {size, speed, lift, a, spread, size * 2.0f, 1.4f, true});
}
void Powder(EffectsSystem& fx, Vector2 at, float r, int puffs, float alpha = 0.75f, float a = 0.0f, float spread = kTau, float push = 90.0f) {
    Puffs(fx, at, r, puffs, R::Snow, alpha, a, spread, push, 12.0f);
    Drift(fx, S::IceSnow, at, puffs * 3, {4.8f, push * 1.6f, a, spread, 30.0f, 1.6f, 1.1f, r * 0.4f, 1.8f});
}
}  // namespace

// Its mark: one snow crystal of light, six arms with their barbs, there for a blink.
void SnowCrystal(EffectsSystem& fx, Vector2 at, float r, float turn, float life) {
    for (int i = 0; i < 6; ++i) {
        const float a = turn + kTau * static_cast<float>(i) / 6.0f;
        Streak(fx, At(at, a, r * 0.06f), At(at, a, r), r * 0.075f, R::Snow, {life, 0.75f, 1.0f, 0.5f, 0.2f, 2});
        const Vector2 knot = At(at, a, r * 0.52f);
        for (float side : {-1.0f, 1.0f}) {
            Beat beat(fx, 0.03f);
            Streak(fx, knot, At(knot, a + side * 1.0f, r * 0.34f), r * 0.05f, R::Snow, {life * 0.85f, 0.75f, 0.95f, 0.3f, 0.2f, 2});
        }
    }
}

namespace {
void Wall(EffectsSystem& fx, const BossStrike& s, R ramp, bool heavy) {
    const Vector2 at = s.position;
    const float r = s.radius;
    switch (s.look) {
        case StrikeLook::CrystalSlash: {  // a fist, not a blade: it stops dead and the cold goes on
            const bool smash = s.part >= 10;
            const Vector2 tip = At(at, s.angle + (smash ? 0.0f : s.part % 2 == 0 ? -0.22f : 0.22f), r * 0.6f);
            Flash(fx, tip, r * (smash ? 0.5f : 0.36f), ramp, 0.13f);
            Blast(fx, tip, r * (smash ? 0.5f : 0.4f), ramp, {smash ? 0.5f : 0.38f, 0.2f, 1.0f, 0.6f, 0.45f, 2}, 0.35f);
            Front(fx, at, r * 1.08f, R::Snow, {smash ? 0.62f : 0.46f, 0.0f, 0.95f, 0.3f, 0.65f, 1}, s.angle, s.spread, 0.62f);
            Powder(fx, tip, r * 0.4f, smash ? 8 : 3, 0.75f, s.angle, s.spread * 1.2f, smash ? 170.0f : 130.0f);
            Lumps(fx, tip, smash ? 14 : 5, smash ? 8.0f : 6.0f, 330.0f, 260.0f, s.angle, s.spread * 1.3f);
            Trace(fx, tip, r * 0.34f, ramp, 1.8f);
            if (smash) {
                Beat beat(fx, 0.08f);
                Front(fx, at, r * 1.3f, ramp, {0.55f, 0.15f, 0.7f, 0.3f, 0.7f, 1}, s.angle, s.spread, 0.4f);
                Stars(fx, tip, r * 0.3f, 7, ramp);
            }
            break;
        }
        case StrikeLook::CrystalLane: {  // a ray so cold that the air along it falls out as snow
            const Vector2 end = At(at, s.angle, s.length);
            Beam(fx, at, end, s.half * 0.95f, ramp, {0.42f, 0.3f, 1.0f, 0.6f, 0.5f, 2});
            Beam(fx, at, end, s.half * 0.32f, R::White, {0.3f, 0.9f, 1.0f, 0.5f, 0.15f, 3});
            for (int i = 0; i < 9; ++i) {
                const Vector2 p = At(at, s.angle, s.length * (static_cast<float>(i) + 0.5f) / 9.0f);
                Beat beat(fx, 0.02f * static_cast<float>(i));
                const float side = i % 2 == 0 ? 1.45f : -1.45f;
                Cloud(fx, p, s.half * Rnd(fx, 0.7f, 1.0f), R::Snow, {Rnd(fx, 0.7f, 1.1f), 0.0f, 0.7f, 0.0f, 0.65f, 1}, Scale(FromAngle(s.angle + side), 60.0f));
                Drift(fx, S::IceSnow, p, 4, {4.6f, 90.0f, s.angle + side, 1.6f, 34.0f, 1.6f, 1.0f, s.half * 0.6f, 1.8f});
            }
            TraceLine(fx, At(at, s.angle, s.length * 0.12f), end, s.half * 0.8f, ramp, 1.7f);
            Beat beat(fx, 0.05f);
            SnowCrystal(fx, end, s.half * 2.3f, s.angle, 0.4f);
            Lumps(fx, end, 6, 6.0f, 240.0f, 240.0f);
            break;
        }
        case StrikeLook::CrystalStar:  // Absolute Zero: the crystal opens on the ground, then everything round it goes white
            SnowCrystal(fx, at, r * 1.15f, s.seed, 0.6f);
            Flash(fx, at, r * 0.8f, ramp, 0.18f);
            Blast(fx, at, r * 0.7f, ramp, {0.5f, 0.3f, 1.0f, 0.8f, 0.5f, 1}, 0.5f);
            Front(fx, at, r * 1.35f, R::Snow, {0.65f, 0.0f, 0.95f, 0.3f, 0.7f, 1}, 0.0f, 0.0f, 0.5f);
            Powder(fx, at, r * 0.9f, 9);
            Lumps(fx, at, heavy ? 22 : 12, 8.0f, r * 2.2f, 340.0f);
            Stars(fx, at, r * 0.6f, 10, ramp);
            Trace(fx, at, r * 0.9f, ramp, 2.4f);
            break;
        case StrikeLook::CrystalBurst:  // it opens its arms and the winter in it gets out
            Flash(fx, at, r * 0.6f, ramp, 0.16f);
            Blast(fx, at, r * 0.68f, ramp, {0.48f, 0.25f, 1.0f, 0.7f, 0.5f, 1}, 0.4f);
            Front(fx, at, r * 1.12f, R::Snow, {0.6f, 0.0f, 0.95f, 0.3f, 0.7f, 1}, 0.0f, 0.0f, 0.55f);
            Rays(fx, at, r * 0.8f, 10, R::Snow, {0.5f, 0.05f, 0.95f, 0.2f, 0.65f, 1}, 0.0f, kTau, 0.35f, 0.3f);
            Powder(fx, at, r * 0.85f, 8);
            Lumps(fx, at, 14, 7.0f, r * 2.0f, 300.0f);
            Stars(fx, at, r * 0.5f, 7, ramp);
            Trace(fx, at, r * 0.82f, ramp, 2.2f);
            break;
        case StrikeLook::CrystalRing:  // a bank of snow is pushed out, waist high
            Crest(fx, s, R::Snow, {0.6f, 0.0f, 1.0f, 0.3f, 0.7f, 1}, 0.55f);
            Band(fx, s, 94.0f, [&](Vector2 p, float a, int i) {
                const float len = Rnd(fx, 62.0f, 92.0f);
                if (i % 2 == 0) Jet(fx, At(p, a + kPi, 30.0f), a, len, len * 0.42f, i % 4 == 0 ? ramp : R::Snow, {Rnd(fx, 0.42f, 0.58f), 0.08f, 0.95f, 0.2f, 0.65f, 1}, 0.45f);
                else Cloud(fx, p, Rnd(fx, 30.0f, 44.0f), R::Snow, {Rnd(fx, 0.7f, 1.1f), 0.0f, 0.75f, 0.0f, 0.65f, 1}, {std::cos(a) * 60.0f, std::sin(a) * 60.0f - 10.0f});
                Drift(fx, S::IceSnow, p, 3, {4.8f, 120.0f, a, 1.8f, 34.0f, 1.6f, 1.0f, 18.0f, 1.8f});
                if (i % 3 == 0) Lumps(fx, p, 2, 6.0f, 170.0f, 240.0f, a, 1.6f);
                if (i % 4 == 0) Trace(fx, p, 40.0f, ramp, 1.6f);
                if (i % 5 == 0) Stars(fx, p, 12.0f, 2, ramp);
            });
            break;
        case StrikeLook::CrystalSpire:
        default: {
            const bool slam = s.part >= 20 && s.part < 40;  // a whole snowfield is dropped; a step of the march is only the frost jumping
            if (slam) {
                for (int i = 0; i < 7; ++i) {  // it comes down as heavy cloud, not as spears
                    const Vector2 p = Around(fx, at, r * 0.55f);
                    Cloud(fx, {p.x, p.y - r * 0.9f}, r * Rnd(fx, 0.26f, 0.4f), R::Snow, {0.34f, 0.0f, 0.9f, 0.0f, 0.6f, 3}, {0.0f, r * 3.2f});
                }
                Flash(fx, at, r * 0.7f, ramp, 0.15f);
                Front(fx, at, r * 1.15f, R::Snow, {0.62f, 0.0f, 0.95f, 0.3f, 0.7f, 1}, 0.0f, 0.0f, 0.55f);
                Stars(fx, at, r * 0.5f, 7, ramp);
            }
            Blast(fx, at, r * (slam ? 0.75f : 0.62f), ramp, {slam ? 0.52f : 0.38f, 0.2f, 1.0f, 0.6f, 0.5f, 1}, 0.4f);
            Rays(fx, at, r * 0.9f, slam ? 9 : 5, R::Snow, {0.46f, 0.05f, 0.95f, 0.2f, 0.65f, 1}, 0.0f, kTau, 0.3f, 0.32f);
            Powder(fx, at, r * 0.8f, slam ? 7 : 2);
            Lumps(fx, at, slam ? 14 : 7, slam ? 8.5f : 6.5f, r * 2.4f, 320.0f);
            Trace(fx, at, r * 0.75f, ramp, slam ? 2.4f : 1.6f);
            break;
        }
    }
}

// ---- Shadow ----
void Gloom(EffectsSystem& fx, Vector2 at, float r, int puffs, R ramp, float alpha = 0.7f) {
    Puffs(fx, at, r, puffs, ramp, alpha, 0.0f, kTau, 34.0f, 20.0f);
    Motes(fx, at, r * 0.7f, puffs * 2, ramp, 3.4f, 60.0f);
}
// One cut: black, long, thin, and the light it let through a hair later.
void Cut(EffectsSystem& fx, Vector2 from, Vector2 to, float width, R ramp, float life = 0.34f) {
    Streak(fx, from, to, width, ramp, {life, 0.0f, 1.0f, 0.3f, 0.3f, 2});
    Beat beat(fx, 0.03f);
    Streak(fx, Lerp(from, to, 0.05f), to, width * 0.26f, ramp, {life * 0.7f, 1.0f, 1.0f, 0.7f, 0.1f, 3});
}
// The hole a blow left in the light shuts again.
void Close(EffectsSystem& fx, Vector2 at, float r, int count, R ramp) {
    for (int i = 0; i < count; ++i) {
        const float a = kTau * (static_cast<float>(i) + Rnd(fx, -0.3f, 0.3f)) / static_cast<float>(count);
        Beat beat(fx, Rnd(fx, 0.0f, 0.07f));
        Jet(fx, At(at, a, r * Rnd(fx, 0.95f, 1.2f)), a + kPi, r * Rnd(fx, 0.6f, 0.9f), r * 0.13f, ramp, {0.26f, 0.15f, 0.95f, 0.2f, 0.6f, 1}, 0.7f);
    }
}

void Assassin(EffectsSystem& fx, const BossStrike& s, R ramp, bool heavy) {
    const Vector2 at = s.position;
    const float r = s.radius;
    const Look tongue{0.44f, 0.08f, 1.0f, 0.25f, 0.7f, 1};
    switch (s.look) {
        case StrikeLook::CrystalSlash: {
            const Vector2 tip = At(at, s.angle, r * 0.66f);
            if (s.part == 11) {  // out of nowhere, two cuts at once: an X on its prey
                for (float side : {-1.0f, 1.0f}) {
                    Beat beat(fx, side < 0.0f ? 0.0f : 0.045f);
                    Cut(fx, At(tip, s.angle + side * 0.85f, -r * 0.85f), At(tip, s.angle + side * 0.85f, r * 0.85f), r * 0.12f, ramp, 0.4f);
                }
                Claws(fx, at, s.angle, s.spread, r, ramp, 1, false, {0.36f, 0.05f, 0.9f, 0.3f, 0.6f, 1}, 0.8f);
                Flash(fx, tip, r * 0.42f, ramp, 0.12f);
                Gloom(fx, at, r * 0.4f, heavy ? 6 : 4, ramp);
                Stars(fx, tip, r * 0.2f, 4, ramp);
                Trace(fx, tip, r * 0.3f, ramp, 1.6f);
            } else if (s.part == 10) {  // it tears the air open and the tear stays a moment
                Claws(fx, at, s.angle, s.spread, r * 1.05f, ramp, 2, false, {0.42f, 0.0f, 1.0f, 0.3f, 0.5f, 2}, 0.9f);
                {
                    Beat beat(fx, 0.03f);
                    Claws(fx, at, s.angle, s.spread * 0.94f, r * 0.95f, ramp, 2, false, {0.28f, 1.0f, 0.95f, 0.6f, 0.2f, 3}, 0.2f);
                }
                Beat beat(fx, 0.06f);
                Cut(fx, At(tip, s.angle + kPi * 0.5f, -r * 0.6f), At(tip, s.angle + kPi * 0.5f, r * 0.6f), r * 0.17f, ramp, 0.55f);
                Rays(fx, tip, r * 0.5f, 7, ramp, tongue, s.angle, s.spread);
                Gloom(fx, tip, r * 0.42f, 5, ramp);
                Stars(fx, tip, r * 0.3f, 5, ramp);
                Trace(fx, tip, r * 0.36f, ramp, 2.0f);
                Beat shut(fx, 0.16f);
                Close(fx, tip, r * 0.5f, 8, ramp);
            } else {
                const bool back = s.part % 2 == 1;
                Claws(fx, at, s.angle, s.spread, r * 1.02f, ramp, 3, back, {0.34f, 0.0f, 1.0f, 0.3f, 0.45f, 2}, 0.7f);
                {
                    Beat beat(fx, 0.025f);
                    Claws(fx, at, s.angle, s.spread * 0.92f, r * 0.94f, ramp, 3, back, {0.22f, 1.0f, 0.95f, 0.5f, 0.15f, 3}, 0.16f);
                }
                if (s.part >= 2) Rays(fx, tip, r * 0.42f, 5, ramp, tongue, s.angle, s.spread);
                Gloom(fx, tip, r * 0.3f, 2, ramp);
            }
            break;
        }
        case StrikeLook::CrystalLane: {  // a line is drawn through the world; it opens a moment after
            const Vector2 end = At(at, s.angle, s.length);
            Cut(fx, At(at, s.angle, -20.0f), end, s.half * 0.62f, ramp, 0.42f);
            for (int i = 0; i < 9; ++i) {
                const float side = i % 2 == 0 ? 1.0f : -1.0f;
                const Vector2 p = At(at, s.angle, s.length * (static_cast<float>(i) + 0.5f) / 9.0f);
                const float a = s.angle + side * Rnd(fx, 1.1f, 1.5f), len = s.half * Rnd(fx, 1.1f, 1.7f);
                Beat beat(fx, 0.04f + 0.01f * static_cast<float>(i));
                Jet(fx, p, a, len, len * 0.24f, ramp, {0.3f, 0.08f, 1.0f, 0.2f, 0.7f, 1}, 0.3f);
                if (i % 3 == 0) Gloom(fx, p, s.half * 0.6f, 1, ramp);
            }
            Motes(fx, At(at, s.angle, s.length * 0.5f), s.length * 0.3f, 8, ramp, 3.4f, 60.0f);
            Stars(fx, end, 16.0f, 4, ramp);
            break;
        }
        case StrikeLook::CrystalStar: {  // the finishing flurry: five cuts through one point, then the void takes a breath
            Blast(fx, at, r * 0.85f, ramp, {0.5f, 0.0f, 1.0f, 0.4f, 0.7f, 1}, 0.9f);
            for (int i = 0; i < 5; ++i) {
                const float a = s.seed + 2.4f * static_cast<float>(i);
                Beat beat(fx, 0.035f * static_cast<float>(i));
                Cut(fx, At(at, a, -r * Rnd(fx, 0.95f, 1.2f)), At(at, a, r * Rnd(fx, 0.95f, 1.25f)), r * 0.1f, ramp, 0.34f);
            }
            Rays(fx, at, r, 9, ramp, tongue);
            Gloom(fx, at, r * 0.8f, 7, ramp);
            Stars(fx, at, r * 0.5f, 8, ramp);
            Trace(fx, at, r * 0.85f, ramp, 2.4f);
            Beat shut(fx, 0.24f);
            Close(fx, at, r, 12, ramp);
            Flash(fx, at, r * 0.5f, ramp, 0.16f);
            break;
        }
        case StrikeLook::CrystalBurst:
            if (s.part >= 20) {  // a veil of gloom falls (the ground it leaves is the patch)
                Blast(fx, at, r * 0.75f, ramp, {0.5f, 0.0f, 1.0f, 0.2f, 0.75f, 1}, 0.6f);
                Rays(fx, at, r * 0.85f, 7, ramp, tongue);
                Gloom(fx, at, r * 0.8f, 6, ramp);
            } else {  // the rush ends in its prey
                Blast(fx, at, r * 0.75f, ramp, {0.4f, 0.0f, 1.0f, 0.3f, 0.65f, 1}, 0.9f);
                for (float side : {-1.0f, 1.0f}) Cut(fx, At(at, s.angle + side * 0.7f, -r), At(at, s.angle + side * 0.7f, r * 1.05f), r * 0.13f, ramp, 0.38f);
                Gloom(fx, at, r * 0.7f, 5, ramp);
                Stars(fx, at, r * 0.4f, 5, ramp);
            }
            Trace(fx, at, r * 0.7f, ramp, 2.0f);
            break;
        case StrikeLook::CrystalRing:
            Crest(fx, s, ramp, {0.56f, 0.05f, 1.0f, 0.3f, 0.75f, 1});
            Band(fx, s, 96.0f, [&](Vector2 p, float a, int i) {
                if (i % 2 == 0) Cut(fx, At(p, a + 1.2f, -48.0f), At(p, a + 1.2f, 48.0f), 11.0f, ramp, 0.32f);
                else Gloom(fx, p, 40.0f, 1, ramp);
            });
            break;
        case StrikeLook::CrystalSpire:
        default:
            if (s.part == 60) {  // where it ran, its shadow is still running
                Streak(fx, At(at, s.angle, -80.0f), At(at, s.angle, 46.0f), r * 0.62f, ramp, {0.4f, 0.0f, 0.95f, 0.2f, 0.55f, 1});
                Beat beat(fx, 0.03f);
                Streak(fx, At(at, s.angle, -60.0f), At(at, s.angle, 60.0f), r * 0.1f, ramp, {0.24f, 1.0f, 0.95f, 0.5f, 0.1f, 2});
                Gloom(fx, at, r * 0.6f, 1, ramp);
                break;
            }
            // a rift opens underfoot, bites, and shuts
            Blast(fx, at, r * 0.72f, ramp, {0.42f, 0.0f, 1.0f, 0.3f, 0.7f, 1}, 0.75f);
            Cut(fx, {at.x - r * 0.8f, at.y + r * 0.1f}, {at.x + r * 0.8f, at.y - r * 0.1f}, r * 0.17f, ramp, 0.4f);
            Rays(fx, at, r * 0.95f, 7, ramp, tongue, kUp, 4.0f);
            Gloom(fx, at, r * 0.6f, 3, ramp);
            Stars(fx, at, r * 0.3f, 3, ramp);
            Trace(fx, at, r * 0.7f, ramp, 1.8f);
            {
                Beat shut(fx, 0.18f);
                Close(fx, at, r * 0.9f, 7, ramp);
            }
            break;
    }
}

// ---- Solar ----
// Petals of light, long and short in turn: a sun opening on the ground.
void Petals(EffectsSystem& fx, Vector2 at, float r, int count, R ramp, float turn, float spread = kTau) {
    for (int i = 0; i < count; ++i) {
        const float a = turn + spread * ((static_cast<float>(i) + 0.5f) / static_cast<float>(count) - 0.5f);
        const bool full = i % 2 == 0;
        const float len = r * (full ? 0.78f : 0.5f);
        Beat beat(fx, full ? 0.0f : 0.04f);
        Jet(fx, At(at, a, r * 0.24f), a, len, len * (full ? 0.22f : 0.3f), ramp, {full ? 0.48f : 0.38f, 0.5f, 1.0f, 0.5f, 0.3f, 1}, 0.55f);
    }
}
}  // namespace

// Light falls on one spot: a broad warm shaft with a white heart, a little aslant.
void SunShaft(EffectsSystem& fx, Vector2 at, float r, float lean, VfxRamp ramp, float life) {
    const Vector2 sky{at.x + lean * r, at.y - r * 3.4f}, foot{at.x, at.y + r * 0.12f};
    Streak(fx, sky, foot, r * 0.62f, R::Sunlight, {life, 0.45f, 0.42f, 0.0f, 0.0f, 2});  // a pale ramp: light has no dark edge
    Streak(fx, sky, foot, r * 0.32f, R::Sunlight, {life * 0.75f, 0.45f, 0.65f, 0.0f, 0.0f, 3});
    Flash(fx, foot, r * 0.9f, ramp, life * 0.7f);
}

namespace {
void Priest(EffectsSystem& fx, const BossStrike& s, R ramp, bool heavy) {
    const Vector2 at = s.position;
    const float r = s.radius;
    switch (s.look) {
        case StrikeLook::CrystalSlash: {  // the hammer is only light: it opens where it lands
            const bool smash = s.part >= 10;
            const Vector2 tip = At(at, s.angle, r * 0.58f);
            Flash(fx, tip, r * 0.5f, ramp, 0.16f);
            Blast(fx, tip, r * (smash ? 0.42f : 0.34f), ramp, {0.44f, 0.5f, 1.0f, 0.9f, 0.4f, 2}, 0.55f);
            Front(fx, at, r * 1.1f, ramp, {0.52f, 0.35f, 0.9f, 0.6f, 0.6f, 1}, s.angle, s.spread, 0.42f);
            Petals(fx, At(at, s.angle, r * 0.2f), r * 1.05f, smash ? 9 : 5, ramp, s.angle, s.spread);
            Motes(fx, tip, r * 0.35f, smash ? 18 : 8, ramp, 3.8f, 120.0f);
            Stars(fx, tip, r * 0.3f, smash ? 9 : 4, ramp, 15.0f);
            Trace(fx, tip, r * 0.34f, ramp, 1.8f);
            break;
        }
        case StrikeLook::CrystalLane: {
            const Vector2 end = At(at, s.angle, s.length);
            Beam(fx, at, end, s.half * 1.0f, ramp, {0.46f, 0.45f, 0.95f, 0.9f, 0.25f, 1});
            Beam(fx, at, end, s.half * 0.5f, ramp, {0.36f, 0.95f, 1.0f, 0.7f, 0.1f, 2});
            for (int i = 0; i < 8; ++i) {  // what it passes over goes on shining and lifts off
                const Vector2 p = At(at, s.angle, s.length * (static_cast<float>(i) + 0.5f) / 8.0f);
                Beat beat(fx, 0.03f * static_cast<float>(i));
                Motes(fx, p, s.half * 0.8f, 5, ramp, 3.6f, 130.0f);
                if (i % 2 == 0) Stars(fx, p, s.half * 0.6f, 1, ramp);
            }
            TraceLine(fx, At(at, s.angle, s.length * 0.1f), end, s.half * 0.7f, ramp, 1.4f);
            Beat beat(fx, 0.04f);
            Flash(fx, end, s.half * 1.8f, ramp, 0.2f);
            Petals(fx, end, s.half * 2.2f, 10, ramp, s.angle);
            break;
        }
        case StrikeLook::CrystalStar:  // noon: the sun itself comes down, and a flower of light opens under it
            SunShaft(fx, at, r * 1.15f, 0.0f, ramp, 0.6f);
            Flash(fx, at, r * 0.9f, ramp, 0.22f);
            Blast(fx, at, r * 0.72f, ramp, {0.55f, 0.5f, 1.0f, 1.0f, 0.45f, 1}, 0.55f);
            Petals(fx, at, r * 1.45f, 16, ramp, s.seed);
            {
                Beat beat(fx, 0.12f);
                Petals(fx, at, r * 0.95f, 12, ramp, s.seed + 0.26f);
                Front(fx, at, r * 1.4f, ramp, {0.6f, 0.3f, 0.7f, 0.5f, 0.7f, 1}, 0.0f, 0.0f, 0.32f);
            }
            Motes(fx, at, r * 0.9f, heavy ? 40 : 24, ramp, 4.2f, 150.0f);
            Stars(fx, at, r * 0.7f, 14, ramp, 16.0f);
            Trace(fx, at, r * 0.9f, ramp, 2.6f);
            break;
        case StrikeLook::CrystalRing:  // the corona flares
            Crest(fx, s, ramp, {0.56f, 0.4f, 1.0f, 0.8f, 0.55f, 1}, 0.4f);
            Band(fx, s, 84.0f, [&](Vector2 p, float a, int i) {
                const float len = i % 2 == 0 ? 104.0f : 62.0f;
                Jet(fx, At(p, a + kPi, 34.0f), a, len, len * 0.24f, ramp, {Rnd(fx, 0.36f, 0.48f), 0.5f, 1.0f, 0.5f, 0.3f, 1}, 0.5f);
                Motes(fx, p, 20.0f, 3, ramp, 3.6f, 120.0f);
                if (i % 4 == 0) Stars(fx, p, 14.0f, 2, ramp, 15.0f);
                if (i % 5 == 0) Trace(fx, p, 40.0f, ramp, 1.4f);
            });
            break;
        case StrikeLook::CrystalSpire:
        case StrikeLook::CrystalBurst:
        default: {
            const bool judge = heavy && s.part >= 20;  // Judgement: the heavens open twice
            SunShaft(fx, at, r * (judge ? 1.05f : 0.9f), std::sin(s.seed * 7.0f) * 0.35f, ramp, judge ? 0.5f : 0.4f);
            Flash(fx, at, r * 0.6f, ramp, 0.15f);
            Blast(fx, at, r * 0.5f, ramp, {0.4f, 0.55f, 1.0f, 0.9f, 0.4f, 1}, 0.5f);
            Petals(fx, at, r * 1.05f, judge ? 12 : 8, ramp, s.seed);
            Motes(fx, at, r * 0.6f, judge ? 18 : 10, ramp, 3.8f, 150.0f);
            Stars(fx, at, r * 0.5f, judge ? 7 : 4, ramp, 15.0f);
            Trace(fx, at, r * 0.7f, ramp, 1.8f);
            if (judge) {
                Beat beat(fx, 0.12f);
                Petals(fx, at, r * 1.4f, 14, ramp, s.seed + 0.22f);
                Front(fx, at, r * 1.15f, ramp, {0.5f, 0.35f, 0.7f, 0.4f, 0.65f, 1}, 0.0f, 0.0f, 0.3f);
            }
            break;
        }
    }
}

// ---- Tidal ----
// Water leaves no mark: a damp stain on pale sand reads as soot.
void Drops(EffectsSystem& fx, Vector2 at, int count, R ramp, float speed, float lift, float a = 0.0f, float spread = kTau, float from = 14.0f) {
    Throw(fx, at, count, Matter::Water, ramp, {4.6f, speed, lift, a, spread, from, 1.0f});
}
void Bubbles(EffectsSystem& fx, Vector2 at, float r, int count, float size = 9.0f) {
    Drift(fx, S::WaterShield, at, count, {size, 70.0f, kUp, kTau, -46.0f, 1.4f, 1.1f, r, 0.0f, WHITE, false, 2});
}
// The lip of a wave rolling over: a crescent of water with foam along its edge.
void Curl(EffectsSystem& fx, Vector2 at, float angle, float size, R ramp, bool mirror) {
    const Vector2 pivot = At(at, angle, -size * 0.45f);
    const float lean = angle + (mirror ? -0.22f : 0.22f);
    Front(fx, pivot, size * 1.3f, ramp, {0.42f, 0.05f, 1.0f, 0.3f, 0.55f, 2}, lean, 2.1f, 0.8f, 0.45f);
    Beat beat(fx, 0.04f);
    Front(fx, pivot, size * 1.4f, R::Foam, {0.36f, 0.0f, 0.95f, 0.1f, 0.75f, 2}, lean, 1.9f, 0.3f, 0.55f);
}

void Mage(EffectsSystem& fx, const BossStrike& s, R ramp, bool heavy) {
    const Vector2 at = s.position;
    const float r = s.radius;
    const Look water{0.48f, 0.12f, 1.0f, 0.35f, 0.55f, 1};
    switch (s.look) {
        case StrikeLook::CrystalSlash: {  // the wave stands up across the whole fan and rolls over
            Front(fx, at, r * 1.06f, ramp, {0.62f, 0.0f, 1.0f, 0.15f, 0.6f, 1}, s.angle, s.spread, 0.85f, 0.4f);
            for (int i = 0; i < 7; ++i) {  // and the water behind it follows through
                const float a = s.angle + s.spread * ((static_cast<float>(i) + 0.5f) / 7.0f - 0.5f) * 0.95f, len = r * Rnd(fx, 0.55f, 0.72f);
                Beat beat(fx, Rnd(fx, 0.0f, 0.06f));
                Jet(fx, At(at, a, r * 0.2f), a, len, len * 0.36f, i % 3 == 1 ? R::Foam : ramp, {Rnd(fx, 0.4f, 0.55f), 0.05f, 1.0f, 0.1f, 0.5f, 1}, 0.45f);
            }
            const int curls = heavy ? 5 : 4;
            for (int i = 0; i < curls; ++i) {
                const float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(curls) - 0.5f, a = s.angle + s.spread * 0.86f * t;
                Beat beat(fx, 0.03f * static_cast<float>(i));
                Curl(fx, At(at, a, r * Rnd(fx, 0.62f, 0.8f)), a, r * Rnd(fx, 0.2f, 0.27f), ramp, i % 2 == 0);
                Drops(fx, At(at, a, r * 0.8f), 6, ramp, 280.0f, 260.0f, a, 1.2f);
                Puffs(fx, At(at, a, r * 0.82f), r * 0.16f, 1, R::Foam, 0.65f, a, 1.0f, 90.0f);
            }
            Beat beat(fx, 0.08f);
            Front(fx, at, r * 1.12f, R::Foam, {0.5f, 0.0f, 0.9f, 0.1f, 0.8f, 1}, s.angle, s.spread, 0.2f, 0.5f);
            Bubbles(fx, At(at, s.angle, r * 0.6f), r * 0.35f, heavy ? 9 : 6);
            Stars(fx, At(at, s.angle, r * 0.7f), r * 0.3f, 5, ramp);
            break;
        }
        case StrikeLook::CrystalLane: {  // a wave runs the length of the lane, rolling over as it goes
            const Vector2 end = At(at, s.angle, s.length);
            Beam(fx, at, end, s.half * 0.9f, ramp, {0.5f, 0.05f, 0.95f, 0.3f, 0.5f, 1});
            for (int i = 0; i < 6; ++i) {
                const Vector2 p = At(at, s.angle, s.length * (static_cast<float>(i) + 0.6f) / 6.0f);
                Beat beat(fx, 0.035f * static_cast<float>(i));
                Curl(fx, p, s.angle, s.half * 1.15f, ramp, i % 2 == 0);
                Drops(fx, p, 5, ramp, 260.0f, 240.0f, s.angle, 2.2f);
                if (i % 2 == 0) Puffs(fx, p, s.half, 1, R::Foam, 0.6f, s.angle, 2.4f, 70.0f);
            }
            Beat beat(fx, 0.18f);
            Blast(fx, end, s.half * 1.4f, ramp, {0.42f, 0.15f, 1.0f, 0.5f, 0.6f, 1}, 0.75f);
            Bubbles(fx, end, s.half, 5);
            Stars(fx, end, 16.0f, 4, ramp);
            break;
        }
        case StrikeLook::CrystalStar:
        case StrikeLook::CrystalBurst: {  // all it drew in meets in the middle and is given back
            const bool sea = s.look == StrikeLook::CrystalStar;
            Swirl(fx, at, r * 1.2f, ramp, {0.62f, 0.25f, 0.95f, 0.5f, 0.55f, 1}, 0.9f, sea ? 5 : 4, 0.08f);
            Beat beat(fx, 0.05f);
            Flash(fx, at, r * 0.5f, ramp, 0.14f);
            Blast(fx, at, r * 0.7f, ramp, {0.48f, 0.2f, 1.0f, 0.6f, 0.6f, 1}, 0.75f);
            Rays(fx, at, r * 0.95f, sea ? 13 : 9, ramp, water, 0.0f, kTau, 0.4f, 0.28f);
            Rays(fx, at, r * 0.8f, sea ? 6 : 4, R::Foam, {0.42f, 0.1f, 0.9f, 0.2f, 0.65f, 2});
            for (int i = 0, n = sea ? 6 : 4; i < n; ++i) {
                const float a = s.seed + kTau * static_cast<float>(i) / static_cast<float>(n);
                Beat roll(fx, 0.05f + 0.025f * static_cast<float>(i));
                Curl(fx, At(at, a, r * 0.8f), a + 0.5f, r * 0.3f, ramp, false);
            }
            Drops(fx, at, sea ? 44 : 28, ramp, r * 1.9f, 390.0f);
            Puffs(fx, at, r * 0.9f, sea ? 8 : 5, R::Foam, 0.6f);
            Bubbles(fx, at, r * 0.7f, sea ? 14 : 9);
            Stars(fx, at, r * 0.5f, 8, ramp);
            if (sea) Front(fx, at, r * 1.45f, R::Foam, {0.6f, 0.1f, 0.85f, 0.2f, 0.7f, 1}, 0.0f, 0.0f, 0.38f);
            break;
        }
        case StrikeLook::CrystalRing:
            Crest(fx, s, ramp, {0.58f, 0.1f, 1.0f, 0.4f, 0.65f, 1});
            Band(fx, s, 104.0f, [&](Vector2 p, float a, int i) {
                if (i % 2 == 0) Curl(fx, p, a, Rnd(fx, 40.0f, 54.0f), ramp, i % 4 == 0);
                else Geyser(fx, {p.x, p.y + 14.0f}, Rnd(fx, 70.0f, 92.0f), i % 3 == 0 ? R::Foam : ramp, 3, 1.8f, water);
                Drops(fx, p, 3, ramp, 170.0f, 230.0f, a, 1.6f);
                if (i % 3 == 0) Bubbles(fx, p, 20.0f, 2);
                if (i % 5 == 0) Stars(fx, p, 12.0f, 2, ramp);
            });
            break;
        case StrikeLook::CrystalSpire:
        default:
            if (s.part >= 20) {  // a cluster of bubbles swells and goes off, one after the other
                for (int i = 0; i < 6; ++i) {
                    const Vector2 p = i == 0 ? at : At(at, kTau * static_cast<float>(i) / 5.0f + s.seed, r * Rnd(fx, 0.45f, 0.75f));
                    Beat beat(fx, 0.03f * static_cast<float>(i));
                    Blast(fx, p, r * Rnd(fx, 0.26f, 0.36f) * (i == 0 ? 1.7f : 1.0f), i % 3 == 1 ? R::Foam : ramp, {0.34f, 0.2f, 1.0f, 0.5f, 0.45f, 1}, 0.6f);
                    Drops(fx, p, 5, ramp, r * 2.0f, 240.0f);
                }
                Bubbles(fx, at, r * 0.75f, 14, 13.0f);
            } else {  // the sea stands up under each of them
                Geyser(fx, {at.x, at.y + r * 0.25f}, r * 1.7f, ramp, 6, 1.9f, {0.52f, 0.15f, 1.0f, 0.5f, 0.55f, 2});
                Blast(fx, at, r * 0.65f, ramp, {0.4f, 0.15f, 1.0f, 0.5f, 0.6f, 1}, 0.75f);
                Rays(fx, at, r * 0.8f, 6, R::Foam, {0.42f, 0.1f, 0.9f, 0.2f, 0.65f, 1});
                Drops(fx, at, 20, ramp, r * 1.9f, 400.0f);
                Bubbles(fx, at, r * 0.5f, 6);
            }
            Puffs(fx, at, r * 0.8f, 3, R::Foam, 0.6f);
            Stars(fx, at, r * 0.4f, 4, ramp);
            break;
    }
}

// ---- Magma ----
void Embers(EffectsSystem& fx, Vector2 at, int count, R ramp, float speed, float lift, float a = 0.0f, float spread = kTau, float from = 14.0f) {
    // Points of light, not the stretched sparks of Matter::Ember: in numbers those read as straw.
    if (count >= 24) Throw(fx, at, count / 6, Matter::Ember, ramp, {3.9f, speed, lift, a, spread, from, 1.1f});
    Drift(fx, S::SoftGlow, at, (count * 2 + 2) / 3, {5.5f, speed * 1.1f, a, spread, -60.0f, 2.2f, 0.9f, from, 0.0f, RampTone(ramp, 2), true, 2});
}
void Rocks(EffectsSystem& fx, Vector2 at, int count, float size, float speed, float lift, float a = 0.0f, float spread = kTau) {
    Throw(fx, at, count, Matter::Stone, R::ChimeraMagma, {size, speed, lift, a, spread, size, 1.7f, true, S::VolcanicRock});
}
void Smoke(EffectsSystem& fx, Vector2 at, float r, int puffs, float alpha = 0.62f, float a = 0.0f, float spread = kTau) {
    Puffs(fx, at, r, puffs, R::Smoke, alpha, a, spread, 50.0f, 40.0f);
}
void Burning(EffectsSystem& fx, Vector2 at, float r, int count, R ramp, float seconds) {
    for (int i = 0; i < count; ++i) {
        const float tall = Rnd(fx, 24.0f, 46.0f);
        Beat beat(fx, Rnd(fx, 0.1f, seconds));
        Jet(fx, Around(fx, at, r), kUp + Rnd(fx, -0.25f, 0.25f), tall, tall * 0.27f, ramp, {Rnd(fx, 0.45f, 0.75f), 0.55f, 1.0f, 0.2f, 0.65f, 1}, 0.45f);
    }
}

void Brute(EffectsSystem& fx, const BossStrike& s, R ramp, bool heavy, bool meteor) {
    const Vector2 at = s.position;
    const float r = s.radius;
    const Look fire{0.5f, 0.45f, 1.0f, 0.4f, 0.6f, 1};
    switch (s.look) {
        case StrikeLook::CrystalSlash: {  // knuckles of lava: every punch leaves a lump of itself burning in the air
            const bool smash = s.part >= 10, last = smash || s.part == 2;
            const float a = s.angle + (smash ? 0.0f : s.part % 2 == 0 ? -0.24f : 0.24f);
            const Vector2 tip = At(at, a, r * 0.6f);
            Flash(fx, tip, r * 0.42f, ramp, 0.12f);
            Blast(fx, tip, r * (smash ? 0.5f : 0.4f), ramp, {smash ? 0.5f : 0.38f, 0.45f, 1.0f, 0.8f, 0.5f, 2}, 0.65f);
            if (last) Front(fx, at, r * 1.12f, ramp, {0.52f, 0.35f, 0.95f, 0.6f, 0.65f, 1}, s.angle, s.spread, 0.5f);
            Rays(fx, tip, r * (smash ? 0.62f : 0.46f), smash ? 8 : 5, ramp, fire, a, s.spread * 1.2f, 0.2f, 0.3f);
            Rocks(fx, tip, smash ? 12 : 4, smash ? 9.0f : 7.0f, 330.0f, 300.0f, a, s.spread * 1.4f);
            Embers(fx, tip, smash ? 24 : 10, ramp, 330.0f, 260.0f, a, s.spread * 1.4f);
            Smoke(fx, tip, r * 0.36f, smash ? 6 : 2, 0.62f, a, s.spread * 1.4f);
            Trace(fx, tip, r * 0.32f, ramp, 2.0f);
            if (smash) {
                Burning(fx, tip, r * 0.36f, 5, ramp, 1.2f);
                Stars(fx, tip, r * 0.3f, 5, ramp);
            }
            break;
        }
        case StrikeLook::CrystalStar:
        case StrikeLook::CrystalSpire: {
            if (s.part == 60) {  // it runs like a cart on fire: flames out to both sides
                for (float side : {-1.0f, 1.0f}) {
                    const float a = s.angle + side * Rnd(fx, 1.5f, 2.1f), len = r * Rnd(fx, 0.9f, 1.3f);
                    Jet(fx, At(at, s.angle + side * kPi * 0.5f, r * 0.25f), a, len, len * 0.36f, ramp, fire, 0.4f);
                    Embers(fx, at, 5, ramp, 260.0f, 220.0f, a, 1.2f);
                }
                Rocks(fx, at, 2, 7.0f, 220.0f, 260.0f);
                Smoke(fx, at, r * 0.7f, 1);
                Trace(fx, at, r * 0.55f, ramp, 1.8f);
                Burning(fx, at, r * 0.4f, 2, ramp, 1.0f);
                break;
            }
            const bool falls = meteor || s.look == StrikeLook::CrystalStar;
            if (falls) {  // a burning lump of sky
                const Vector2 sky{at.x + r * 1.1f, at.y - r * 2.9f};
                Streak(fx, sky, at, r * 0.36f, ramp, {0.22f, 0.5f, 1.0f, 0.8f, 0.5f, 3});
                Streak(fx, Lerp(sky, at, 0.25f), Lerp(sky, at, 0.8f), r * 0.3f, R::Smoke, {0.7f, 0.0f, 0.6f, 0.0f, 0.75f, 2});
                Front(fx, at, r * 1.25f, ramp, {0.58f, 0.4f, 0.95f, 0.7f, 0.65f, 1}, 0.0f, 0.0f, 0.45f);
                Rays(fx, at, r * 1.05f, 10, ramp, fire, 0.0f, kTau, 0.38f, 0.28f);
                Rocks(fx, at, heavy ? 14 : 9, 10.0f, r * 2.3f, 420.0f);
                Stars(fx, at, r * 0.5f, 6, ramp);
                Burning(fx, at, r * 0.8f, 6, ramp, 1.6f);
            } else {  // the ground spits: fat arcs of fire thrown wide
                for (int i = 0; i < 6; ++i) {
                    const float a = kUp + Rnd(fx, -1.25f, 1.25f), len = r * Rnd(fx, 0.95f, 1.5f);
                    Beat beat(fx, 0.03f * static_cast<float>(i));
                    Jet(fx, {at.x + Rnd(fx, -0.2f, 0.2f) * r, at.y + r * 0.1f}, a, len, len * 0.27f, ramp, {Rnd(fx, 0.42f, 0.6f), 0.45f, 1.0f, 0.4f, 0.6f, 2}, 0.2f);
                }
                Rocks(fx, at, 7, 8.5f, r * 2.1f, 400.0f);
            }
            Flash(fx, at, r * (falls ? 0.85f : 0.65f), ramp, 0.14f);
            Blast(fx, at, r * (falls ? 0.85f : 0.68f), ramp, {falls ? 0.55f : 0.44f, 0.45f, 1.0f, 0.9f, 0.55f, 1}, 0.7f);
            Embers(fx, at, falls ? 28 : 16, ramp, r * 2.2f, 400.0f);
            Smoke(fx, at, r * 0.85f, falls ? 6 : 3);
            Trace(fx, at, r * 0.85f, ramp, 2.0f);
            break;
        }
        case StrikeLook::CrystalLane: {
            const Vector2 end = At(at, s.angle, s.length);
            Streak(fx, at, end, s.half, ramp, {0.5f, 0.45f, 1.0f, 0.8f, 0.6f, 1});
            for (int i = 0; i < 6; ++i) {
                const Vector2 p = At(at, s.angle, s.length * (static_cast<float>(i) + 0.5f) / 6.0f);
                Beat beat(fx, 0.02f * static_cast<float>(i));
                Rays(fx, p, s.half * 1.6f, 2, ramp, fire);
                Embers(fx, p, 5, ramp, 260.0f, 240.0f);
                if (i % 2 == 0) Smoke(fx, p, s.half, 1);
            }
            break;
        }
        case StrikeLook::CrystalRing:  // the quake: a wall of fire shoulders its way out
            Crest(fx, s, ramp, {0.58f, 0.4f, 1.0f, 0.7f, 0.65f, 1}, 0.5f);
            Band(fx, s, 104.0f, [&](Vector2 p, float a, int i) {
                const float len = Rnd(fx, 78.0f, 120.0f);
                Jet(fx, At(p, a + kPi, 38.0f), a, len, len * 0.38f, ramp, {Rnd(fx, 0.4f, 0.56f), 0.45f, 1.0f, 0.4f, 0.6f, 1}, 0.42f);
                Embers(fx, p, 3, ramp, 190.0f, 230.0f, a, 1.4f);
                if (i % 2 == 0) Rocks(fx, p, 2, 7.0f, 170.0f, 280.0f, a, 1.8f);
                if (i % 3 == 0) Smoke(fx, p, 54.0f, 1, 0.55f, a, 1.0f);
                if (i % 4 == 1) Trace(fx, p, 42.0f, ramp, 1.6f);
            });
            break;
        case StrikeLook::CrystalBurst:
        default:  // it bursts out of its own skin
            Flash(fx, at, r * 0.7f, ramp, 0.16f);
            Blast(fx, at, r * 0.8f, ramp, {0.5f, 0.45f, 1.0f, 0.9f, 0.55f, 1}, 0.75f);
            Front(fx, at, r * 1.15f, ramp, {0.58f, 0.35f, 0.95f, 0.6f, 0.7f, 1}, 0.0f, 0.0f, 0.45f);
            Rays(fx, at, r, 10, ramp, fire, 0.0f, kTau, 0.36f, 0.28f);
            Rocks(fx, at, heavy ? 14 : 9, 8.5f, r * 2.1f, 360.0f);
            Embers(fx, at, 26, ramp, r * 2.0f, 320.0f, 0.0f, kTau, r * 0.3f);
            Smoke(fx, at, r * 0.95f, 6);
            Stars(fx, at, r * 0.4f, 5, ramp);
            Trace(fx, at, r * 0.8f, ramp, 2.2f);
            Burning(fx, at, r * 0.7f, 6, ramp, 1.4f);
            break;
    }
}
}  // namespace

void Celestial(EffectsSystem& fx, const BossStrike& s, VfxRamp ramp, bool heavy, const std::string& move) {
    if (s.damage <= 0.0f) return;  // the line a dash is about to take, not a blow
    switch (ramp) {
        case R::CelGlacial: Wall(fx, s, ramp, heavy); break;
        case R::CelShadow: Assassin(fx, s, ramp, heavy); break;
        case R::CelSolar: Priest(fx, s, ramp, heavy); break;
        case R::CelTidal: Mage(fx, s, ramp, heavy); break;
        case R::CelMagma: Brute(fx, s, ramp, heavy, move == "meteor_fall"); break;
        default: Dancer(fx, s, ramp, heavy); break;
    }
}

// It is gone (or there): the dark opens like an eye and shuts on nothing.
void VoidStep(EffectsSystem& fx, Vector2 at, float r, VfxRamp ramp) {
    Blast(fx, at, r * 0.9f, ramp, {0.42f, 0.0f, 1.0f, 0.3f, 0.7f, 2}, 0.8f);
    Cut(fx, {at.x + r * 0.12f, at.y - r * 1.5f}, {at.x - r * 0.12f, at.y + r * 0.8f}, r * 0.2f, ramp, 0.4f);
    Gloom(fx, at, r * 0.8f, 6, ramp);
    Stars(fx, at, r * 0.4f, 5, ramp);
    Beat shut(fx, 0.12f);
    Close(fx, at, r * 1.3f, 9, ramp);
}

// Loose bits of the element, `count` of them: what drips off a body, a bolt, a step.
void CelestialBits(EffectsSystem& fx, Vector2 at, float r, VfxRamp ramp, int count) {
    switch (ramp) {
        case R::CelGlacial:
            Drift(fx, S::IceSnow, at, count, {4.8f, 90.0f, 0.0f, kTau, 24.0f, 1.5f, 1.1f, r, 1.8f});
            Puffs(fx, at, r, count / 5, R::Snow, 0.6f);
            break;
        case R::CelShadow:
            Puffs(fx, at, r, std::max(1, count / 5), ramp, 0.65f, 0.0f, kTau, 30.0f, 24.0f);
            Motes(fx, at, r, count / 2, ramp, 3.4f, 70.0f);
            break;
        case R::CelSolar:
            Motes(fx, at, r, count, ramp, 3.8f, 120.0f);
            Stars(fx, at, r, count / 4, ramp);
            break;
        case R::CelTidal:
            Drops(fx, at, count, ramp, 110.0f + r, 190.0f, 0.0f, kTau, r * 0.7f);
            Bubbles(fx, at, r, count / 3);
            break;
        case R::CelMagma:
            Embers(fx, at, count, ramp, 110.0f + r, 210.0f, 0.0f, kTau, r * 0.7f);
            Burning(fx, at, r * 0.8f, count / 6, ramp, 0.3f);
            break;
        default:
            Leaves(fx, at, r * 0.7f, count);
            Motes(fx, at, r, count / 4, ramp, 3.2f, 50.0f);
            break;
    }
}

// The light in the crystal gets out: awakening, breaching the ground, a bolt that lands, the end.
void CelestialFlare(EffectsSystem& fx, Vector2 at, float r, VfxRamp ramp, int bits) {
    const bool dark = ramp == R::CelShadow;
    Flash(fx, at, r * 0.9f, ramp, 0.2f);
    Blast(fx, at, r * 0.85f, ramp, {0.5f, dark ? 0.05f : 0.45f, 1.0f, 0.9f, 0.5f, 1}, ramp == R::CelGlacial ? 0.4f : 0.75f);
    Rays(fx, at, r * 1.15f, std::clamp(bits / 2, 4, 10), ramp, {0.5f, dark ? 0.1f : 0.4f, 1.0f, 0.5f, ramp == R::CelSolar ? 0.3f : 0.6f, 1});
    Stars(fx, at, r * 0.6f, 2 + bits / 3, ramp, 15.0f);
    CelestialBits(fx, at, r * 0.8f, ramp, bits);
    if (ramp == R::CelMagma) Smoke(fx, at, r, bits / 5);
}

// The ground heaves: through one of its seams the element spits out, low and short.
void CelestialSeep(EffectsSystem& fx, Vector2 at, float reach, float r, VfxRamp ramp) {
    const Vector2 p = Around(fx, at, reach);
    const float tall = r * Rnd(fx, 0.5f, 0.95f), lean = kUp + Rnd(fx, -0.5f, 0.5f);
    const bool soft = ramp == R::CelShadow || ramp == R::CelGlacial;
    Jet(fx, p, lean, tall, tall * (soft ? 0.5f : 0.3f), ramp == R::CelGlacial ? R::Snow : ramp, {Rnd(fx, 0.3f, 0.45f), soft ? 0.05f : 0.5f, 0.95f, 0.4f, 0.65f, 2}, 0.35f);
    CelestialBits(fx, p, r * 0.25f, ramp, 5);
}

// Out of the pit, all of its element at once, each in its own way.
void CelestialBirth(EffectsSystem& fx, Vector2 at, float r, VfxRamp ramp) {
    CelestialFlare(fx, {at.x, at.y - r * 0.3f}, r * 1.5f, ramp, 20);
    switch (ramp) {
        case R::CelGlacial:  // an avalanche the wrong way up: powder, lumps, the cold rolling off
            Geyser(fx, at, r * 3.2f, R::Snow, 7, 1.5f, {0.65f, 0.15f, 1.0f, 0.4f, 0.7f, 2});
            Lumps(fx, at, 16, r * 0.17f, r * 4.2f, r * 6.4f);
            Powder(fx, at, r * 1.9f, 12, 0.8f, 0.0f, kTau, 170.0f);
            {
                Beat beat(fx, 0.10f);
                SnowCrystal(fx, {at.x, at.y - r * 1.1f}, r * 1.7f, -kPi * 0.5f, 0.6f);
            }
            break;
        case R::CelShadow:  // the dark stands up, cut open by light, and shuts again behind it
            Geyser(fx, at, r * 3.0f, ramp, 6, 1.2f, {0.7f, 0.0f, 1.0f, 0.2f, 0.7f, 2});
            Gloom(fx, at, r * 1.9f, 12, ramp);
            for (int i = 0; i < 4; ++i) {
                const float a = kUp + 0.42f * (static_cast<float>(i) - 1.5f);
                Beat beat(fx, 0.05f * static_cast<float>(i));
                Cut(fx, At(at, a, r * 0.2f), At(at, a, r * Rnd(fx, 2.6f, 3.4f)), r * 0.24f, ramp, 0.42f);
            }
            {
                Beat beat(fx, 0.32f);
                Close(fx, at, r * 2.4f, 13, ramp);
            }
            break;
        case R::CelSolar:  // the light falls in as it comes up: a sun opening where the ground was
            SunShaft(fx, at, r * 1.9f, 0.0f, ramp, 0.9f);
            Petals(fx, at, r * 2.9f, 14, ramp, 0.2f);
            Geyser(fx, at, r * 2.6f, ramp, 7, 1.4f, {0.6f, 0.5f, 1.0f, 0.7f, 0.5f, 2});
            Motes(fx, at, r * 1.4f, 26, ramp, 4.4f, 190.0f);
            Stars(fx, at, r * 0.9f, 10, ramp, 17.0f);
            break;
        case R::CelTidal:  // a spring bursts: water flung high, two waves rolling away
            Geyser(fx, at, r * 3.6f, ramp, 8, 1.3f, {0.7f, 0.15f, 1.0f, 0.4f, 0.6f, 2});
            Geyser(fx, at, r * 2.4f, R::Foam, 5, 1.6f, {0.55f, 0.0f, 0.9f, 0.1f, 0.75f, 2});
            Drops(fx, at, 34, ramp, r * 4.4f, r * 6.6f, 0.0f, kTau, r * 0.5f);
            Bubbles(fx, at, r * 1.4f, 14, 11.0f);
            for (int i = 0; i < 2; ++i) {
                Beat beat(fx, 0.08f + 0.06f * static_cast<float>(i));
                Curl(fx, At(at, i == 0 ? 0.25f : kPi - 0.25f, r * 1.3f), i == 0 ? 0.25f : kPi - 0.25f, r * 1.5f, ramp, i == 1);
            }
            break;
        case R::CelMagma:  // an eruption: fire, burning rock, black smoke, the rim still alight afterwards
            Geyser(fx, at, r * 3.4f, ramp, 8, 1.3f, {0.7f, 0.5f, 1.0f, 0.8f, 0.6f, 2});
            Rocks(fx, at, 14, r * 0.20f, r * 4.4f, r * 7.0f);
            Embers(fx, at, 44, ramp, r * 4.0f, r * 6.0f, 0.0f, kTau, r * 0.5f);
            Smoke(fx, at, r * 1.9f, 9);
            Burning(fx, at, r * 1.9f, 16, ramp, 1.3f);
            break;
        default:  // the wood wakes: vines crack out of the hole to every side, leaves turn round it
            for (int i = 0; i < 7; ++i) {
                const float a = kTau * (static_cast<float>(i) + Rnd(fx, -0.25f, 0.25f)) / 7.0f;
                Beat beat(fx, 0.03f * static_cast<float>(i));
                Vine(fx, At(at, a, r * 0.3f), At(at, a, r * Rnd(fx, 2.2f, 2.9f)), r * 0.36f, i % 2 == 0 ? ramp : R::BossBriar, static_cast<float>(i) * 1.9f);
            }
            Geyser(fx, at, r * 2.6f, ramp, 6, 1.4f, {0.6f, 0.25f, 1.0f, 0.4f, 0.6f, 2});
            Swirl(fx, at, r * 2.2f, ramp, {0.8f, 0.15f, 0.7f, 0.3f, 0.6f, 2}, 0.6f, 5, 0.35f);
            Leaves(fx, at, r * 1.5f, 46);
            break;
    }
}

// Every frame of a thrown bolt.
void CelestialTrail(EffectsSystem& fx, const BossShot& s, VfxRamp ramp, float dt) {
    const float back = std::atan2(-s.velocity.y, -s.velocity.x);
    if (Chance(fx, 9.0f, dt)) Stars(fx, s.position, 4.0f, 1, ramp, 9.0f);
    switch (ramp) {
        case R::CelGlacial:
            if (Chance(fx, 30.0f, dt)) Drift(fx, S::IceSnow, s.position, 1, {4.2f, 40.0f, back, 1.2f, 20.0f, 1.0f, 0.7f, 6.0f, 1.8f});
            break;
        case R::CelShadow:
            if (Chance(fx, 18.0f, dt)) Cloud(fx, s.position, s.radius * 1.1f, ramp, {0.5f, 0.0f, 0.65f, 0.0f, 0.7f, 1}, {0.0f, -12.0f});
            break;
        case R::CelSolar:
            if (Chance(fx, 30.0f, dt)) Motes(fx, s.position, 6.0f, 1, ramp, 3.6f, 40.0f);
            break;
        case R::CelTidal:
            if (Chance(fx, 30.0f, dt)) Drops(fx, s.position, 1, ramp, 50.0f, 40.0f, back, 1.4f, 4.0f);
            if (Chance(fx, 10.0f, dt)) Bubbles(fx, s.position, 5.0f, 1, 6.0f);
            break;
        case R::CelMagma:
            if (Chance(fx, 34.0f, dt)) Embers(fx, s.position, 1, ramp, 60.0f, 40.0f, back, 1.4f, 5.0f);
            break;
        default:
            if (Chance(fx, 16.0f, dt)) Leaves(fx, s.position, 5.0f, 1, back, 1.0f);
            break;
    }
}
}  // namespace elymon::bossvfx::art
