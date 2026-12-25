#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossArt.h"

// Inferno Highlands. Cindermaw is a furnace: coal, black smoke, orange fire that comes in lumps. The Infernal Dragon is the
// fire itself: crimson and gold, long tongues, everything it touches keeps burning. Their lava: WorldRenderer::DrawLava.
namespace elymon::bossvfx::art {
namespace {
void Embers(EffectsSystem& fx, Vector2 at, int count, R ramp, float speed, float lift, float a = 0.0f, float spread = kTau, float from = 14.0f) {
    Throw(fx, at, count, Matter::Ember, ramp, {3.8f, speed, lift, a, spread, from, 1.1f});
}
void Rocks(EffectsSystem& fx, Vector2 at, int count, float size, float speed, float lift, float a = 0.0f, float spread = kTau) {
    Throw(fx, at, count, Matter::Stone, R::ChimeraMagma, {size, speed, lift, a, spread, size, 1.7f, true, S::VolcanicRock});
}
void Smoke(EffectsSystem& fx, Vector2 at, float r, int puffs, float alpha = 0.6f, float a = 0.0f, float spread = kTau) {
    for (int i = 0; i < puffs; ++i) {
        Beat beat(fx, 0.04f + 0.02f * static_cast<float>(i));
        const float d = a + Rnd(fx, -0.5f, 0.5f) * spread;
        Cloud(fx, At(at, d, r * Rnd(fx, 0.2f, 0.9f)), r * Rnd(fx, 0.26f, 0.4f), R::Smoke, {Rnd(fx, 1.0f, 1.6f), 0.0f, alpha, 0.0f, 0.65f, 1}, {std::cos(d) * 50.0f, std::sin(d) * 40.0f - 40.0f});
    }
}
void Tongues(EffectsSystem& fx, Vector2 at, float r, int count, R ramp, float a = 0.0f, float spread = kTau, float foot = 0.38f) {
    for (int i = 0; i < count; ++i) {
        const float d = a + spread * ((static_cast<float>(i) + 0.5f + Rnd(fx, -0.32f, 0.32f)) / static_cast<float>(count) - 0.5f);
        Beat beat(fx, Rnd(fx, 0.0f, 0.1f));
        const float len = r * Rnd(fx, 0.6f, 1.15f);
        Jet(fx, At(at, d, r * foot), d, len, len * 0.27f, ramp, {Rnd(fx, 0.4f, 0.6f), 0.5f, 1.0f, 0.3f, 0.6f, i % 3 == 0 ? 2 : 1}, 0.35f);
    }
}
// Small fires left standing where a blow went by.
void Burning(EffectsSystem& fx, Vector2 at, float r, int count, R ramp, float seconds) {
    for (int i = 0; i < count; ++i) {
        Beat beat(fx, Rnd(fx, 0.1f, seconds));
        const float tall = Rnd(fx, 24.0f, 44.0f);
        Jet(fx, Around(fx, at, r), kUp + Rnd(fx, -0.25f, 0.25f), tall, tall * 0.26f, ramp, {Rnd(fx, 0.45f, 0.75f), 0.55f, 1.0f, 0.2f, 0.65f, 1}, 0.45f);
    }
}
void FlameBand(EffectsSystem& fx, const BossStrike& s, R ramp) {
    Crest(fx, s, ramp, {0.6f, 0.35f, 1.0f, 0.7f, 0.65f, 1}, 0.45f);
    Band(fx, s, 120.0f, [&](Vector2 p, float a, int i) {
        const float len = Rnd(fx, 80.0f, 130.0f);
        Jet(fx, At(p, a + kPi, 40.0f), a, len, len * 0.36f, ramp, {Rnd(fx, 0.4f, 0.56f), 0.5f, 1.0f, 0.4f, 0.6f, 1}, 0.4f);
        Embers(fx, p, 3, ramp, 190.0f, 220.0f, a, 1.4f);
        if (i % 3 == 0) Smoke(fx, p, 56.0f, 1, 0.5f, a, 1.0f);
        if (i % 3 == 1) Trace(fx, p, 44.0f, ramp, 1.6f);
    });
}
}  // namespace

void Inferno(EffectsSystem& fx, const BossStrike& s, R ramp) {
    const Vector2 at = s.position;
    const float r = s.radius;
    switch (s.look) {
        case StrikeLook::MoltenBite: {  // the furnace door slams
            const Vector2 tip = At(at, s.angle, r * 0.66f);
            Jaws(fx, tip, s.angle, r * 0.34f, ramp, {0.36f, 0.55f, 1.0f, 0.6f, 0.4f, 2});
            Beat shut(fx, 0.06f);
            Blast(fx, tip, r * 0.32f, ramp, {0.36f, 0.5f, 1.0f, 0.7f, 0.5f, 1}, 0.8f);
            Tongues(fx, tip, r * 0.42f, 7, ramp, s.angle, 3.6f);
            Embers(fx, tip, 18, ramp, 300.0f, 260.0f, s.angle, 3.0f);
            Rocks(fx, tip, 5, 7.0f, 260.0f, 260.0f, s.angle, 2.4f);
            Smoke(fx, tip, r * 0.3f, 3);
            Trace(fx, tip, r * 0.32f, ramp, 2.0f);
            break;
        }
        case StrikeLook::CoalImpact:
            Flash(fx, at, r * 0.7f, ramp, 0.12f);
            Blast(fx, at, r * 0.72f, ramp, {0.4f, 0.5f, 1.0f, 0.7f, 0.55f, 1}, 0.8f);
            Tongues(fx, at, r * 0.8f, 6, ramp);
            Rocks(fx, at, 7, 8.0f, r * 2.6f, 330.0f);
            Embers(fx, at, 12, ramp, r * 2.8f, 280.0f);
            Smoke(fx, at, r * 0.7f, 2, 0.55f);
            Trace(fx, at, r * 0.72f, ramp, 2.2f);
            break;
        case StrikeLook::LavaErupt:  // it spits: arcs of fire thrown wide, not one column
            Flash(fx, at, r * 0.75f, ramp, 0.14f);
            Blast(fx, at, r * 0.72f, ramp, {0.45f, 0.5f, 1.0f, 0.8f, 0.55f, 1}, 0.75f);
            for (int i = 0; i < 7; ++i) {
                const float a = kUp + Rnd(fx, -1.15f, 1.15f), len = r * Rnd(fx, 0.9f, 1.5f);
                Beat beat(fx, 0.03f * static_cast<float>(i));
                Jet(fx, {at.x + Rnd(fx, -0.2f, 0.2f) * r, at.y + r * 0.1f}, a, len, len * 0.24f, i % 3 == 0 ? R::BossDragon : ramp, {Rnd(fx, 0.42f, 0.6f), 0.5f, 1.0f, 0.4f, 0.6f, 2}, 0.2f);
            }
            Rocks(fx, at, 9, 9.0f, r * 2.1f, 420.0f);
            Embers(fx, at, 20, ramp, r * 2.0f, 420.0f);
            Smoke(fx, at, r * 0.8f, 3);
            Trace(fx, at, r * 0.95f, ramp, 2.2f);
            break;
        case StrikeLook::HeatWave:
            if (s.shape != StrikeShape::Circle) {
                FlameBand(fx, s, ramp);
                break;
            }
            Flash(fx, at, r * 0.8f, ramp, 0.16f);
            Blast(fx, at, r * 0.9f, ramp, {0.5f, 0.4f, 1.0f, 0.8f, 0.6f, 1}, 0.8f);
            Front(fx, at, r * 1.2f, ramp, {0.6f, 0.4f, 0.95f, 0.6f, 0.7f, 1}, 0.0f, 0.0f, 0.45f);
            Tongues(fx, at, r, 12, ramp);
            Embers(fx, at, 34, ramp, r * 1.9f, 300.0f, 0.0f, kTau, r * 0.4f);
            Smoke(fx, at, r, 6);
            Trace(fx, at, r * 0.9f, ramp, 2.4f);
            break;
        case StrikeLook::DragonClaw:  // three burning cuts, and the ground goes on burning in them
            Claws(fx, at, s.angle, s.spread, r, ramp, 3, false, {0.42f, 0.55f, 1.0f, 0.7f, 0.5f, 2}, 0.8f);
            for (int i = 0; i < 7; ++i) {
                const float a = s.angle + s.spread * (static_cast<float>(i) / 6.0f - 0.5f);
                Beat beat(fx, 0.02f * static_cast<float>(i));
                const Vector2 p = At(at, a, r * Rnd(fx, 0.6f, 0.9f));
                Embers(fx, p, 5, ramp, 290.0f, 260.0f, a, 1.8f);
                if (i % 2 == 0) Tongues(fx, p, r * 0.2f, 2, ramp, a, 1.2f);
                if (i % 3 == 0) {
                    Trace(fx, p, r * 0.15f, ramp, 2.2f);
                    Burning(fx, p, r * 0.12f, 2, ramp, 1.2f);
                }
            }
            Rocks(fx, At(at, s.angle, r * 0.7f), 7, 8.0f, 330.0f, 320.0f, s.angle, s.spread);
            Smoke(fx, At(at, s.angle, r * 0.65f), r * 0.35f, 4);
            break;
        case StrikeLook::TailSweep:  // a wall of fire goes round with the tail
            Claws(fx, at, s.angle, s.spread, r, ramp, 1, true, {0.5f, 0.5f, 1.0f, 0.8f, 0.55f, 2}, 1.0f);
            {
                Beat beat(fx, 0.06f);
                Front(fx, at, r * 1.06f, ramp, {0.6f, 0.4f, 0.9f, 0.5f, 0.7f, 1}, s.angle, s.spread, 0.45f);
            }
            for (int i = 0; i < 11; ++i) {
                const float a = s.angle - s.spread * (static_cast<float>(i) / 10.0f - 0.5f);
                Beat beat(fx, 0.024f * static_cast<float>(i));
                const Vector2 p = At(at, a, r * Rnd(fx, 0.62f, 0.9f));
                Tongues(fx, p, r * 0.2f, 1, ramp, a, 0.6f);
                Embers(fx, p, 5, ramp, 320.0f, 280.0f, a, 1.6f);
                if (i % 2 == 0) Smoke(fx, p, r * 0.14f, 1, 0.55f, a, 1.0f);
                if (i % 3 == 0) {
                    Trace(fx, p, r * 0.13f, ramp, 2.4f);
                    Burning(fx, p, r * 0.1f, 1, ramp, 1.0f);
                }
                if (i % 3 == 1) Rocks(fx, p, 3, 8.0f, 320.0f, 320.0f, a, 1.6f);
            }
            break;
        case StrikeLook::WingGust:  // hot wind: streaks of ash with fire in them
            for (int w = 0; w < 2; ++w) {
                Beat beat(fx, 0.09f * static_cast<float>(w));
                Front(fx, at, r * (1.0f + 0.12f * static_cast<float>(w)), w == 0 ? R::Smoke : ramp, {0.6f, w == 0 ? 0.0f : 0.45f, 0.8f, w == 0 ? 0.0f : 0.5f, 0.75f, 1}, s.angle, s.spread, 0.45f);
            }
            for (int i = 0; i < 12; ++i) {
                const float a = s.angle + Rnd(fx, -0.48f, 0.48f) * s.spread;
                Beat beat(fx, Rnd(fx, 0.0f, 0.16f));
                Streak(fx, At(at, a, r * Rnd(fx, 0.3f, 0.5f)), At(at, a, r * Rnd(fx, 0.8f, 1.05f)), Rnd(fx, 8.0f, 15.0f), i % 3 == 0 ? R::Smoke : ramp, {0.34f, i % 3 == 0 ? 0.0f : 0.5f, 0.9f, 0.2f, 0.45f, 2});
            }
            Embers(fx, At(at, s.angle, r * 0.45f), 24, ramp, r * 1.4f, 120.0f, s.angle, s.spread, r * 0.2f);
            Smoke(fx, At(at, s.angle, r * 0.6f), r * 0.4f, 5, 0.5f, s.angle, s.spread);
            break;
        case StrikeLook::FireBreath: {  // one pulse out of the jaws (s.length, set by the dragon)
            const float jaws = std::max(s.length, s.inner), reach = r - jaws;
            const Vector2 mouth = At(at, s.angle, jaws);
            Breath(fx, mouth, s.angle, s.spread * 0.8f, reach, ramp, {0.55f, 0.5f, 1.0f, 0.9f, 0.6f, 2});
            {
                Beat beat(fx, 0.05f);
                Breath(fx, mouth, s.angle + Rnd(fx, -0.06f, 0.06f), s.spread * 0.42f, reach * 0.9f, R::PhoenixGold, {0.4f, 0.7f, 0.85f, 0.7f, 0.55f, 2});
            }
            Embers(fx, At(mouth, s.angle, reach * 0.3f), 14, ramp, reach * 1.5f, 130.0f, s.angle, s.spread * 0.8f, 30.0f);
            const Vector2 p = At(at, s.angle + Rnd(fx, -0.34f, 0.34f) * s.spread, r * Rnd(fx, 0.6f, 0.92f));
            Smoke(fx, At(at, s.angle, r * 0.9f), r * 0.16f, 2, 0.55f, s.angle, 1.4f);
            Trace(fx, p, r * 0.13f, ramp, 2.4f);
            Burning(fx, p, r * 0.1f, 2, ramp, 0.9f);
            break;
        }
        case StrikeLook::Meteor: MeteorBlast(fx, at, r); break;
        case StrikeLook::LavaFlood:  // the lava itself is the patch it leaves; here it breaks through
            if (s.shape == StrikeShape::Cone) break;  // the quarter's warning
            Blast(fx, at, r * 0.75f, ramp, {0.46f, 0.5f, 1.0f, 0.6f, 0.6f, 1}, 0.75f);
            Tongues(fx, at, r * 0.9f, 7, ramp);
            Rocks(fx, at, 7, 9.0f, r * 1.7f, 380.0f);
            Embers(fx, at, 16, ramp, r * 1.7f, 380.0f);
            Smoke(fx, at, r * 0.8f, 3);
            break;
        case StrikeLook::SkyCrash:
            if (s.shape != StrikeShape::Circle) {
                FlameBand(fx, s, ramp);
                break;
            }
            Flash(fx, at, r, ramp, 0.22f);
            Blast(fx, at, r, ramp, {0.65f, 0.5f, 1.0f, 1.0f, 0.6f, 1}, 0.85f);
            for (int w = 0; w < 2; ++w) {
                Beat beat(fx, 0.1f * static_cast<float>(w));
                Front(fx, at, r * (1.4f + 0.45f * static_cast<float>(w)), w == 0 ? ramp : R::Smoke, {0.7f, w == 0 ? 0.45f : 0.0f, 0.95f - 0.2f * static_cast<float>(w), w == 0 ? 0.7f : 0.0f, 0.7f, 1}, 0.0f, 0.0f, 0.45f);
            }
            Tongues(fx, at, r * 1.25f, 16, ramp);
            Rocks(fx, at, 24, 13.0f, r * 2.4f, 470.0f);
            Embers(fx, at, 60, ramp, r * 2.6f, 420.0f, 0.0f, kTau, r * 0.5f);
            Smoke(fx, at, r * 1.3f, 12, 0.7f);
            Trace(fx, at, r * 1.1f, ramp, 4.0f);
            Burning(fx, at, r * 0.95f, 12, ramp, 2.6f);
            break;
        default: break;
    }
}
}  // namespace elymon::bossvfx::art
