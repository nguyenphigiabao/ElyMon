#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossArt.h"

// Shadow Woods. Duskweaver is what the dark does when it moves: near-black tongues with a violet edge, quiet and quick. The
// Mycelium King is rot that breathes: purple caps bursting into spores, a sickly yellow light inside.
namespace elymon::bossvfx::art {
namespace {
void Gloom(EffectsSystem& fx, Vector2 at, float r, int puffs, float alpha = 0.7f) {
    for (int i = 0; i < puffs; ++i) {
        Beat beat(fx, 0.02f * static_cast<float>(i));
        const Vector2 p = Around(fx, at, r);
        Cloud(fx, p, r * Rnd(fx, 0.26f, 0.42f), R::BossDusk, {Rnd(fx, 0.8f, 1.4f), 0.0f, alpha, 0.1f, 0.7f, 1}, {(p.x - at.x) * 0.5f, (p.y - at.y) * 0.4f - 26.0f});
    }
}
void SporeCloud(EffectsSystem& fx, Vector2 at, float r, int puffs, float alpha = 0.6f) {
    for (int i = 0; i < puffs; ++i) {
        Beat beat(fx, 0.025f * static_cast<float>(i));
        const Vector2 p = Around(fx, at, r);
        Cloud(fx, p, r * Rnd(fx, 0.3f, 0.5f), i % 5 == 4 ? R::TarantulaLime : R::BossSpore, {Rnd(fx, 1.0f, 1.6f), 0.12f, alpha * 0.85f, 0.1f, 0.65f, 1}, {(p.x - at.x) * 0.5f, (p.y - at.y) * 0.4f - 16.0f});
    }
    Motes(fx, at, r, puffs * 3, R::BossSpore, 4.0f, 60.0f);
}
// Tongues of the ramp licking outwards all round, none like the next.
void Tongues(EffectsSystem& fx, Vector2 at, float r, int count, R ramp, const Look& look, float a = 0.0f, float spread = kTau) {
    for (int i = 0; i < count; ++i) {
        const float d = a + spread * ((static_cast<float>(i) + 0.5f + Rnd(fx, -0.3f, 0.3f)) / static_cast<float>(count) - 0.5f);
        Beat beat(fx, Rnd(fx, 0.0f, 0.09f));
        const float len = r * Rnd(fx, 0.6f, 1.1f);
        Jet(fx, At(at, d, r * 0.38f), d, len, len * 0.26f, ramp, look, 0.35f);
    }
}
}  // namespace

void Shadows(EffectsSystem& fx, const BossStrike& s, R ramp) {
    const Vector2 at = s.position;
    const float r = s.radius;
    switch (s.look) {
        case StrikeLook::Rend: {  // claws out of the dark: the cut is darker than the night, only its edge shines
            Claws(fx, at, s.angle, s.spread, r, ramp, 3, s.part % 2 == 1, {0.42f, 0.25f, 1.0f, 0.4f, 0.5f, 2}, 0.85f);
            {
                Beat beat(fx, 0.04f);
                Claws(fx, at, s.angle, s.spread * 0.86f, r * 0.9f, ramp, 3, s.part % 2 == 1, {0.26f, 0.8f, 0.8f, 0.4f, 0.3f, 3}, 0.22f);
            }
            const Vector2 tip = At(at, s.angle, r * 0.68f);
            Tongues(fx, tip, r * 0.36f, 6, ramp, {0.4f, 0.1f, 0.9f, 0.2f, 0.7f, 1}, s.angle, s.spread);
            Gloom(fx, tip, r * 0.32f, 4);
            Motes(fx, tip, r * 0.4f, 9, ramp, 3.4f, 70.0f);
            Trace(fx, tip, r * 0.32f, ramp, 1.8f);
            break;
        }
        case StrikeLook::ShadowRise:  // it stands up out of its own shadow
        case StrikeLook::Pounce: {
            const bool rise = s.look == StrikeLook::ShadowRise;
            Blast(fx, at, r * 0.9f, ramp, {rise ? 0.55f : 0.44f, 0.1f, 1.0f, 0.5f, 0.75f, 1}, 0.9f);
            Front(fx, at, r * 1.25f, ramp, {0.5f, 0.15f, 0.9f, 0.3f, 0.75f, 1}, 0.0f, 0.0f, 0.42f);
            Tongues(fx, at, r * 1.05f, rise ? 11 : 7, ramp, {0.5f, 0.1f, 1.0f, 0.25f, 0.7f, 1});
            Gloom(fx, at, r * 0.8f, rise ? 8 : 4);
            if (!rise) Claws(fx, At(at, s.angle, -r * 0.4f), s.angle, 1.9f, r * 1.1f, ramp, 3, false, {0.34f, 0.7f, 0.95f, 0.5f, 0.35f, 2}, 0.5f);
            Motes(fx, at, r * 0.8f, rise ? 20 : 10, ramp, 4.0f, 100.0f);
            Trace(fx, at, r * 0.9f, ramp, 2.4f);
            break;
        }
        case StrikeLook::Lash: {  // a rope of mycelium whips round and sheds spores all along its way
            Claws(fx, at, s.angle, s.spread, r, ramp, 1, false, {0.46f, 0.3f, 1.0f, 0.5f, 0.55f, 2}, 0.85f);
            {
                Beat beat(fx, 0.04f);
                Claws(fx, at, s.angle, s.spread * 0.92f, r * 0.93f, R::TarantulaLime, 1, false, {0.34f, 0.7f, 0.8f, 0.4f, 0.4f, 2}, 0.2f);
            }
            for (int i = 0; i < 8; ++i) {
                const float a = s.angle + s.spread * (static_cast<float>(i) / 7.0f - 0.5f);
                Beat beat(fx, 0.022f * static_cast<float>(i));
                const Vector2 p = At(at, a, r * Rnd(fx, 0.62f, 0.9f));
                Cloud(fx, p, r * Rnd(fx, 0.1f, 0.15f), i % 3 == 1 ? R::TarantulaLime : ramp, {Rnd(fx, 0.9f, 1.4f), 0.12f, 0.6f, 0.1f, 0.65f, 1}, {std::cos(a) * 50.0f, std::sin(a) * 50.0f - 14.0f});
                Motes(fx, p, 16.0f, 3, ramp, 4.0f, 70.0f);
                if (i % 3 == 1) Trace(fx, p, r * 0.13f, ramp, 2.0f);
            }
            break;
        }
        case StrikeLook::SporePop:
            if (s.part >= 300) {  // Duskweaver spits: a glob of venom
                Blast(fx, at, r * 0.6f, R::TarantulaLime, {0.36f, 0.3f, 1.0f, 0.4f, 0.5f, 1}, 0.75f);
                Throw(fx, at, 15, Matter::Slime, R::TarantulaLime, {5.0f, r * 2.2f, 230.0f, 0.0f, kTau, r * 0.2f, 0.9f, true});
                Cloud(fx, at, r * 0.5f, R::TarantulaLime, {0.9f, 0.1f, 0.5f, 0.0f, 0.65f, 1}, {0.0f, -24.0f});
                Trace(fx, at, r * 0.72f, R::TarantulaLime, 2.2f);
            } else if (s.part >= 200) {  // rot blooms along the King's veins
                Blast(fx, at, r * 0.62f, ramp, {0.4f, 0.25f, 1.0f, 0.4f, 0.6f, 1}, 0.8f);
                Throw(fx, at, 5, Matter::Clod, R::BoarMud, {5.5f, r * 2.0f, 260.0f, 0.0f, kTau, r * 0.3f, 1.4f});
                SporeCloud(fx, at, r * 0.55f, 2);
                Trace(fx, at, r * 0.7f, ramp, 2.2f);
            } else {  // a pod (or a sporeling) bursts
                Flash(fx, at, r * 0.7f, ramp, 0.12f);
                Blast(fx, at, r * 0.8f, ramp, {0.44f, 0.35f, 1.0f, 0.6f, 0.55f, 1}, 0.8f);
                Front(fx, at, r * 1.15f, R::TarantulaLime, {0.42f, 0.25f, 0.7f, 0.2f, 0.7f, 1}, 0.0f, 0.0f, 0.35f);
                SporeCloud(fx, at, r * 0.8f, 5);
                Throw(fx, at, 10, Matter::Slime, ramp, {4.4f, r * 2.2f, 240.0f, 0.0f, kTau, r * 0.2f, 0.9f});
                Trace(fx, at, r * 0.78f, ramp, 2.4f);
            }
            break;
        case StrikeLook::FungalRing:  // the ring of caps goes off together and the bank rolls inwards
            Front(fx, at, r * 1.05f, ramp, {0.7f, 0.25f, 0.85f, 0.4f, 0.75f, 1}, 0.0f, 0.0f, 0.55f);
            for (int i = 0; i < 12; ++i) {
                const float a = kTau * (static_cast<float>(i) + Rnd(fx, -0.25f, 0.25f)) / 12.0f;
                const Vector2 p = At(at, a, r * 0.88f);
                Beat beat(fx, Rnd(fx, 0.0f, 0.14f));
                Blast(fx, p, r * Rnd(fx, 0.17f, 0.25f), i % 3 == 0 ? R::TarantulaLime : ramp, {0.44f, 0.4f, 1.0f, 0.5f, 0.55f, 1}, 0.8f);
                Cloud(fx, At(p, a + kPi, r * 0.2f), r * Rnd(fx, 0.18f, 0.28f), ramp, {Rnd(fx, 1.2f, 1.9f), 0.12f, 0.6f, 0.1f, 0.65f, 1}, {-std::cos(a) * 60.0f, -std::sin(a) * 60.0f - 12.0f});
                Motes(fx, p, 26.0f, 5, ramp, 4.4f, 110.0f);
            }
            SporeCloud(fx, at, r * 0.7f, 5, 0.45f);
            Trace(fx, at, r * 0.92f, ramp, 2.6f);
            break;
        case StrikeLook::Sprout:  // the King shoulders its way up through the ground
            Flash(fx, at, r * 0.8f, ramp, 0.16f);
            Blast(fx, at, r * 0.9f, ramp, {0.55f, 0.25f, 1.0f, 0.6f, 0.6f, 1}, 0.85f);
            Front(fx, at, r * 1.3f, R::Dust, {0.6f, 0.0f, 0.8f, 0.0f, 0.7f, 1}, 0.0f, 0.0f, 0.45f);
            Tongues(fx, at, r * 1.05f, 10, ramp, {0.5f, 0.25f, 1.0f, 0.3f, 0.65f, 1});
            Throw(fx, at, 26, Matter::Clod, R::BoarMud, {8.0f, r * 2.2f, 390.0f, 0.0f, kTau, r * 0.5f, 2.0f, true});
            SporeCloud(fx, at, r * 1.1f, 6);
            Trace(fx, at, r * 0.95f, ramp, 3.0f);
            break;
        default: break;
    }
}
}  // namespace elymon::bossvfx::art
