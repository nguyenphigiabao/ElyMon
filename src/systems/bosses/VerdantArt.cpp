#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossArt.h"

// Verdant Forest. Brambleback is a thicket at a gallop: turf ripped up, leaves, thorny runners whipping round. The Ancient
// Treant is the forest itself: wood, moss, green light with resin gold in its core, and roots that come alive (the roots
// and runners themselves: WorldRenderer::DrawRootWhip).
namespace elymon::bossvfx::art {
namespace {
void Turf(EffectsSystem& fx, Vector2 at, int count, float size, float speed, float lift, float a = 0.0f, float spread = kTau) {
    Throw(fx, at, count, Matter::Clod, R::BoarMud, {size, speed, lift, a, spread, size, 1.9f, true});
}
void Dirt(EffectsSystem& fx, Vector2 at, float r, int puffs, float alpha = 0.6f) {
    for (int i = 0; i < puffs; ++i) {
        Beat beat(fx, 0.02f * static_cast<float>(i));
        const Vector2 p = Around(fx, at, r * 0.8f);
        const Vector2 out = Scale(Normalize(Sub(p, at)), Rnd(fx, 20.0f, 60.0f));
        Cloud(fx, p, r * Rnd(fx, 0.26f, 0.42f), R::Dust, {Rnd(fx, 0.8f, 1.3f), 0.0f, alpha, 0.0f, 0.6f, 1}, {out.x, out.y - 14.0f});
    }
}
void Chips(EffectsSystem& fx, Vector2 at, int count, float size, float speed, float lift, float a = 0.0f, float spread = kTau) {
    Throw(fx, at, count, Matter::Stone, R::BoarMud, {size, speed, lift, a, spread, size, 1.8f, true, S::WoodChip});
}
}  // namespace

void Verdant(EffectsSystem& fx, const BossStrike& s, R ramp) {
    const bool boar = ramp == R::BossBriar;
    const Vector2 at = s.position;
    const float r = s.radius;
    switch (s.look) {
        case StrikeLook::Gore: {
            const Vector2 tip = At(at, s.angle, r * 0.7f);
            if (boar) {  // two tusks cross, the turf goes up with the thorns of its back
                for (float side : {-1.0f, 1.0f}) {
                    Beat beat(fx, side < 0.0f ? 0.0f : 0.05f);
                    Claws(fx, at, s.angle + side * 0.12f, s.spread * 0.9f, r, ramp, 1, side < 0.0f, {0.36f, 0.35f, 1.0f, 0.4f, 0.45f, 2}, 0.75f);
                    Claws(fx, at, s.angle + side * 0.12f, s.spread * 0.8f, r * 0.84f, R::BoarMud, 2, side < 0.0f, {0.42f, 0.0f, 0.8f, 0.0f, 0.6f, 1}, 0.5f);
                }
                Turf(fx, tip, 18, 6.5f, 260.0f, 300.0f, s.angle, s.spread * 0.8f);
                Chips(fx, tip, 7, 7.0f, 300.0f, 260.0f, s.angle, s.spread);
                Leaves(fx, tip, 50.0f, 22, s.angle, s.spread);
                Dirt(fx, tip, r * 0.42f, 5);
                Trace(fx, tip, r * 0.36f, ramp, 2.0f);
                break;
            }
            // Treant: a whole branch goes round; what it tears off the ground follows half a beat behind
            Claws(fx, at, s.angle, s.spread, r * 1.02f, ramp, 1, false, {0.46f, 0.25f, 1.0f, 0.5f, 0.5f, 1}, 0.8f);
            {
                Beat beat(fx, 0.05f);
                Claws(fx, at, s.angle, s.spread * 0.94f, r * 0.86f, R::BossTreant, 3, false, {0.42f, 0.55f, 0.85f, 0.3f, 0.6f, 2}, 0.4f);
                Front(fx, at, r * 1.05f, R::Dust, {0.55f, 0.0f, 0.75f, 0.0f, 0.65f, 1}, s.angle, s.spread, 0.5f);
            }
            for (int i = 0; i < 9; ++i) {
                const float a = s.angle + s.spread * (static_cast<float>(i) / 8.0f - 0.5f);
                Beat beat(fx, 0.022f * static_cast<float>(i));
                const Vector2 p = At(at, a, r * Rnd(fx, 0.62f, 0.9f));
                Turf(fx, p, 4, 7.0f, 220.0f, 300.0f, a + 0.7f, 1.6f);
                Leaves(fx, p, 30.0f, 7, a + 0.9f, 1.6f);
                if (i % 3 == 1) {
                    Trace(fx, p, r * 0.15f, ramp, 2.2f);
                    Dirt(fx, p, r * 0.16f, 2);
                    Chips(fx, p, 3, 8.0f, 260.0f, 280.0f, a, 2.0f);
                }
            }
            break;
        }
        case StrikeLook::Slam: Slam(fx, at, r); break;
        case StrikeLook::Log:  // the trunk bursts where it lands
            Flash(fx, at, r * 0.8f, ramp, 0.14f);
            Blast(fx, at, r * 0.8f, R::Dust, {0.46f, 0.0f, 1.0f, 0.0f, 0.6f, 1}, 0.75f);
            Front(fx, at, r * 1.2f, R::BoarMud, {0.46f, 0.0f, 0.8f, 0.0f, 0.65f, 1}, 0.0f, 0.0f, 0.4f);
            Chips(fx, at, 26, 11.0f, r * 3.2f, 380.0f);
            Turf(fx, at, 14, 6.5f, r * 2.2f, 330.0f);
            Leaves(fx, at, r * 0.5f, 18);
            Dirt(fx, at, r * 0.9f, 6);
            Trace(fx, at, r * 0.7f, ramp, 2.4f);
            break;
        case StrikeLook::RootSpike:
            Blast(fx, at, r * 0.75f, R::BoarMud, {0.36f, 0.0f, 1.0f, 0.0f, 0.6f, 1}, 0.8f);
            Turf(fx, at, 9, 6.0f, r * 2.6f, 340.0f);
            Leaves(fx, at, r * 0.4f, boar ? 6 : 2);
            Dirt(fx, at, r * 0.8f, 2);
            Trace(fx, at, r * 0.72f, ramp, 1.9f);
            if (!boar) Flash(fx, at, r * 0.7f, ramp, 0.16f);
            break;
        case StrikeLook::Grasp:  // the roots close: light is pulled in between them
            Swirl(fx, at, r * 1.15f, ramp, {0.6f, 0.5f, 0.7f, 0.5f, 0.6f, 1}, 0.8f, 5, 0.25f);
            Turf(fx, at, 14, 6.5f, r * 2.0f, 360.0f);
            Leaves(fx, at, r * 0.7f, 18);
            Dirt(fx, at, r, 4);
            Trace(fx, at, r * 0.9f, ramp, 2.4f);
            {
                Beat shut(fx, 0.14f);
                Flash(fx, at, r * 0.8f, ramp, 0.18f);
                Motes(fx, at, r * 0.7f, 16, ramp, 4.0f, 110.0f);
            }
            break;
        case StrikeLook::RootRing:
            Crest(fx, s, R::BoarMud, {0.6f, 0.0f, 0.9f, 0.0f, 0.7f, 1}, 0.4f);
            Band(fx, s, 96.0f, [&](Vector2 p, float a, int i) {
                if (i % 2 == 0) Blast(fx, p, Rnd(fx, 34.0f, 54.0f), i % 4 == 0 ? ramp : R::BoarMud, {0.42f, i % 4 == 0 ? 0.35f : 0.0f, 0.95f, i % 4 == 0 ? 0.4f : 0.0f, 0.65f, 1}, 0.8f);
                Turf(fx, p, 3, 6.0f, 130.0f, 330.0f, a, 2.6f);
                if (i % 2 == 0) Leaves(fx, p, 26.0f, 5, a, 2.0f);
                if (i % 2 == 1) Dirt(fx, p, 48.0f, 1);
                if (i % 3 == 0) Trace(fx, p, 46.0f, ramp, 1.8f);
            });
            break;
        default: break;
    }
}
}  // namespace elymon::bossvfx::art
