#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossArt.h"

// Frozen Tundra. Rimefang is loose snow with teeth in it: white powder, violet shadow, everything soft but the bite. The
// Frostwing Dragon is hard cold: glacier cyan, straight gusts, glass that breaks.
namespace elymon::bossvfx::art {
namespace {
void Powder(EffectsSystem& fx, Vector2 at, float r, int puffs, float alpha = 0.75f, float a = 0.0f, float spread = kTau) {
    for (int i = 0; i < puffs; ++i) {
        Beat beat(fx, 0.018f * static_cast<float>(i));
        const float dir = a + Rnd(fx, -0.5f, 0.5f) * spread;
        const Vector2 out = Scale(FromAngle(dir), Rnd(fx, 40.0f, 130.0f));
        Cloud(fx, At(at, dir, r * Rnd(fx, 0.1f, 0.7f)), r * Rnd(fx, 0.26f, 0.44f), i % 3 == 0 ? R::BossRime : R::Snow, {Rnd(fx, 0.7f, 1.2f), 0.08f, alpha, 0.0f, 0.6f, i % 2 + 1}, {out.x, out.y - 26.0f});
    }
    Throw(fx, at, puffs * 5, Matter::Snow, R::Snow, {4.4f, r * 1.9f, 240.0f, a, spread, r * 0.2f, 1.3f});
}
void Shards(EffectsSystem& fx, Vector2 at, int count, float size, float speed, float lift, float a = 0.0f, float spread = kTau) {
    Throw(fx, at, count, Matter::Ice, R::BossFrostwing, {size, speed, lift, a, spread, size, 1.5f, true});
}
void Glints(EffectsSystem& fx, Vector2 at, int count, float from, float size = 11.0f) {
    Drift(fx, S::Star4, at, count, {size, 16.0f, 0.0f, kTau, -12.0f, 1.0f, 0.7f, from, 0.6f, RampTone(R::BossFrostwing, 3), true, 2});
}
}  // namespace

void Tundra(EffectsSystem& fx, const BossStrike& s, R ramp) {
    const Vector2 at = s.position;
    const float r = s.radius;
    switch (s.look) {
        case StrikeLook::Bite: {
            const Vector2 tip = At(at, s.angle, r * 0.68f);
            Jaws(fx, tip, s.angle, r * 0.34f, ramp, {0.36f, 0.4f, 1.0f, 0.4f, 0.35f, 2});
            Front(fx, at, r, ramp, {0.4f, 0.15f, 0.8f, 0.2f, 0.6f, 1}, s.angle, s.spread, 0.4f);
            Beat shut(fx, 0.07f);
            Powder(fx, tip, r * 0.42f, 6, 0.7f, s.angle, 3.4f);
            Shards(fx, tip, 9, 6.0f, 260.0f, 260.0f, s.angle, 2.6f);
            Trace(fx, tip, r * 0.32f, ramp, 2.0f);
            break;
        }
        case StrikeLook::Erupt:  // the drift it was in comes up with it
            Blast(fx, at, r * 0.95f, R::Snow, {0.5f, 0.1f, 1.0f, 0.2f, 0.6f, 1}, 0.8f);
            Front(fx, at, r * 1.35f, ramp, {0.55f, 0.12f, 0.9f, 0.2f, 0.65f, 1}, 0.0f, 0.0f, 0.45f);
            for (int i = 0; i < 11; ++i) {  // tongues of snow thrown up and out
                const float a = kTau * (static_cast<float>(i) + Rnd(fx, -0.3f, 0.3f)) / 11.0f;
                Beat beat(fx, Rnd(fx, 0.0f, 0.08f));
                const float len = r * Rnd(fx, 0.7f, 1.15f);
                Jet(fx, At(at, a, r * 0.42f), a, len, len * 0.26f, i % 3 == 0 ? ramp : R::Snow, {Rnd(fx, 0.4f, 0.6f), 0.1f, 0.95f, 0.0f, 0.6f, 1}, 0.4f);
            }
            Powder(fx, at, r * 1.15f, 12);
            Shards(fx, at, 14, 8.0f, r * 2.3f, 380.0f);
            Trace(fx, at, r * 0.95f, ramp, 3.0f);
            break;
        case StrikeLook::Snowball:
            Blast(fx, at, r * 0.72f, R::Snow, {0.42f, 0.08f, 1.0f, 0.1f, 0.55f, 2}, 0.7f);
            Front(fx, at, r * 1.1f, ramp, {0.42f, 0.1f, 0.8f, 0.1f, 0.65f, 1}, 0.0f, 0.0f, 0.42f);
            Powder(fx, at, r * 0.9f, 7);
            Shards(fx, at, 5, 6.0f, r * 1.8f, 260.0f);
            Trace(fx, at, r * 0.75f, ramp, 2.2f);
            break;
        case StrikeLook::Claw:
        case StrikeLook::Tail: {
            const bool claw = s.look == StrikeLook::Claw;
            if (claw) {
                Claws(fx, at, s.angle, s.spread, r, ramp, 3, false, {0.4f, 0.5f, 1.0f, 0.5f, 0.35f, 2}, 0.7f);
                Beat beat(fx, 0.05f);
                Claws(fx, at, s.angle, s.spread * 0.9f, r * 0.9f, R::Snow, 3, false, {0.34f, 0.7f, 0.7f, 0.2f, 0.5f, 2}, 0.3f);
            } else {  // the tail drags a wall of blown snow behind it
                Claws(fx, at, s.angle, s.spread, r, ramp, 1, true, {0.46f, 0.35f, 1.0f, 0.4f, 0.45f, 2}, 0.95f);
                Beat beat(fx, 0.07f);
                Front(fx, at, r * 1.08f, R::Snow, {0.55f, 0.08f, 0.85f, 0.1f, 0.7f, 1}, s.angle, s.spread, 0.5f);
            }
            for (int i = 0; i < 7; ++i) {
                const float a = s.angle + (claw ? 1.0f : -1.0f) * s.spread * (static_cast<float>(i) / 6.0f - 0.5f);
                Beat beat(fx, 0.024f * static_cast<float>(i));
                const Vector2 p = At(at, a, r * Rnd(fx, 0.62f, 0.9f));
                Shards(fx, p, 3, claw ? 7.0f : 6.0f, 250.0f, 290.0f, a, 2.0f);
                if (i % 2 == 0) Powder(fx, p, r * 0.17f, 2, 0.65f, a, 2.0f);
                if (i % 3 == 0) Trace(fx, p, r * 0.16f, ramp, 2.2f);
            }
            Glints(fx, At(at, s.angle, r * 0.7f), 8, r * 0.3f);
            break;
        }
        case StrikeLook::FrostCone: {  // one gust of the breath, out of the jaws (s.length, set by the dragon)
            const float jaws = std::max(s.length, s.inner), reach = r - jaws;
            const Vector2 mouth = At(at, s.angle, jaws);
            Breath(fx, mouth, s.angle, s.spread, reach, ramp, {0.5f, 0.4f, 1.0f, 0.5f, 0.55f, 2});
            {
                Beat beat(fx, 0.06f);
                Breath(fx, mouth, s.angle, s.spread * 0.7f, reach * 0.94f, R::Snow, {0.46f, 0.25f, 0.75f, 0.2f, 0.65f, 1});
            }
            for (int i = 0; i < 6; ++i) {
                const float a = s.angle + Rnd(fx, -0.46f, 0.46f) * s.spread;
                Beat beat(fx, Rnd(fx, 0.0f, 0.14f));
                Streak(fx, At(mouth, a, reach * Rnd(fx, 0.12f, 0.3f)), At(mouth, a, reach * Rnd(fx, 0.75f, 1.02f)), Rnd(fx, 7.0f, 13.0f), ramp, {0.3f, 0.55f, 0.85f, 0.2f, 0.4f, 2});
            }
            Shards(fx, At(mouth, s.angle, reach * 0.1f), 9, 6.0f, reach * 1.4f, 120.0f, s.angle, s.spread * 0.85f);
            {
                const Vector2 p = At(at, s.angle + Rnd(fx, -0.32f, 0.32f) * s.spread, r * Rnd(fx, 0.5f, 0.85f));
                Trace(fx, p, r * 0.13f, ramp, 2.4f);
                Cloud(fx, p, r * 0.14f, R::Snow, {1.0f, 0.1f, 0.6f, 0.0f, 0.6f, 2}, {std::cos(s.angle) * 60.0f, std::sin(s.angle) * 60.0f - 16.0f});
            }
            break;
        }
        case StrikeLook::IcePillar: {  // glacier breaks out of the ground, one after the other
            const float tall = r * 1.7f;
            Stand(fx, S::GlacialPillar, {at.x, at.y + r * 0.3f}, tall * 0.62f, Rnd(fx, -0.1f, 0.1f), std::max(0.7f, s.linger), 0.12f);
            Blast(fx, at, r * 0.7f, ramp, {0.34f, 0.4f, 1.0f, 0.5f, 0.4f, 1}, 0.9f);
            Shards(fx, at, 10, 7.5f, r * 2.6f, 340.0f);
            Powder(fx, at, r * 0.7f, 3, 0.6f);
            Trace(fx, at, r * 0.75f, ramp, 2.2f);
            Beat gone(fx, std::max(0.7f, s.linger) - 0.12f);  // it does not sink back, it goes to pieces
            Shards(fx, {at.x, at.y - r * 0.4f}, 9, 8.0f, r * 1.6f, 200.0f);
            Powder(fx, {at.x, at.y - r * 0.3f}, r * 0.6f, 2, 0.5f);
            break;
        }
        case StrikeLook::Hail:
            Flash(fx, at, r * 0.75f, ramp, 0.12f);
            Blast(fx, at, r * 0.62f, ramp, {0.36f, 0.45f, 1.0f, 0.5f, 0.35f, 2}, 0.95f);
            Front(fx, at, r * 1.05f, R::Snow, {0.42f, 0.1f, 0.8f, 0.1f, 0.6f, 1}, 0.0f, 0.0f, 0.4f);
            Shards(fx, at, 15, 8.0f, r * 2.6f, 330.0f);
            Powder(fx, at, r * 0.7f, 3, 0.6f);
            Glints(fx, at, 5, r * 0.6f);
            Trace(fx, at, r * 0.72f, ramp, 2.2f);
            break;
        case StrikeLook::Crash: IceSlam(fx, at, r); break;
        case StrikeLook::FrostRing:
            Crest(fx, s, ramp, {0.6f, 0.25f, 1.0f, 0.5f, 0.65f, 1}, 0.45f);
            Band(fx, s, 92.0f, [&](Vector2 p, float a, int i) {
                if (i % 3 == 0) Blast(fx, p, Rnd(fx, 40.0f, 60.0f), ramp, {0.44f, 0.4f, 1.0f, 0.4f, 0.5f, 1}, 0.9f);
                Shards(fx, p, 4, 7.0f, 150.0f, 330.0f, a, 2.4f);
                if (i % 2 == 0) Cloud(fx, p, 44.0f, R::Snow, {0.9f, 0.1f, 0.65f, 0.0f, 0.6f, 2}, {std::cos(a) * 60.0f, std::sin(a) * 60.0f - 16.0f});
                if (i % 3 == 0) Trace(fx, p, 48.0f, ramp, 2.0f);
            });
            Glints(fx, at, 18, s.radius * 0.9f);
            break;
        case StrikeLook::IceField: {  // Glacial Dominion: the sheet (a patch) runs out under this wave, crystals burst through it
            Crest(fx, s, ramp, {0.55f, 0.3f, 0.95f, 0.5f, 0.65f, 1}, 0.55f);
            if (s.inner <= 0.0f) {  // the middle, where the dragon stands: it comes down, no crystals
                IceSlam(fx, at, std::min(r * 1.25f, 280.0f));
                break;
            }
            Band(fx, s, 185.0f, [&](Vector2 p, float a, int i) {
                // A clump of crystals, wide at the foot, no two as tall; they lean away from the dragon, then go to pieces.
                const float tall = Rnd(fx, 54.0f, 76.0f) * (i % 3 == 0 ? 1.35f : 1.0f), life = Rnd(fx, 0.9f, 1.3f), lean = 0.22f * std::cos(a) + Rnd(fx, -0.12f, 0.12f);
                Stand(fx, S::GlacialCrystals, p, tall, lean, life, 0.12f, WHITE, VfxLayer::Under);  // never hides the player or the dragon
                if (i % 2 == 0) Blast(fx, p, tall * 0.85f, ramp, {0.36f, 0.35f, 0.95f, 0.4f, 0.45f, 1}, 0.9f);
                Shards(fx, p, 4, 7.0f, 190.0f, 360.0f, a, 2.6f);
                if (i % 2 == 1) Cloud(fx, p, 52.0f, R::Snow, {0.9f, 0.1f, 0.6f, 0.0f, 0.6f, 2}, {std::cos(a) * 70.0f, std::sin(a) * 70.0f - 16.0f});
                Beat gone(fx, life - 0.14f);
                Shards(fx, {p.x, p.y - tall * 0.3f}, 5, 8.0f, 130.0f, 190.0f);
                if (i % 2 == 0) Cloud(fx, {p.x, p.y - tall * 0.2f}, 40.0f, R::Snow, {0.8f, 0.05f, 0.5f, 0.0f, 0.6f, 1}, {0.0f, -14.0f});
            });
            Glints(fx, at, 14, r);
            break;
        }
        default: break;
    }
}
}  // namespace elymon::bossvfx::art
