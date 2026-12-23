#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BeastArt.h"
#include "systems/BeastVfx.h"
#include "systems/CombatSystem.h"
#include "systems/MythicVfx.h"

// Mythical Venom. The hydra is many mouths: necks shoot out, acid pours. The basilisk is a look: beams of sick light, and
// flesh turning to chips of stone. The manticore is a sting: red-violet cuts, spikes out of the sky, plague behind it.
namespace elymon::vfx {
namespace art {
using namespace math;
using namespace kit;
using S = VfxSprite;
using R = VfxRamp;

namespace {
constexpr float kUp = -kPi * 0.5f;

void Bubble(EffectsSystem& fx, Vector2 at, float r, R ramp) {
    Drift(fx, S::Bubble1, Around(fx, at, r), 1, {Rnd(fx, 5.0f, 10.0f), 8.0f, kUp, 1.0f, -24.0f, 0.6f, 0.7f, 3.0f, 0.0f, RampTone(ramp, 2), false, 1});
}
// Living ground of the three: it bubbles, it fumes, now and then a drop jumps. Its soft stain is drawn with the zone.
void Seethe(EffectsSystem& fx, const Cue& c, R ramp) {
    const float s = c.size;
    const float wide = Clamp(s / 90.0f, 0.6f, 4.0f);
    if (Chance(fx, c, 6.0f * wide)) Bubble(fx, c.at, s * 0.8f, ramp);
    if (Chance(fx, c, 1.6f * wide)) Throw(fx, Around(fx, c.at, s * 0.75f), 2, Matter::Slime, ramp, {3.4f, 36.0f, 170.0f, 0.0f, kTau, 3.0f, 0.7f});
    if (Chance(fx, c, 1.3f * wide)) Haze(fx, Around(fx, c.at, s * 0.7f), std::min(80.0f, s * 0.5f), 1, ramp, 0.35f);
    switch (c.index) {
        case venom_zone::kPool: if (Chance(fx, c, c.last ? 0.12f : 0.3f)) fx.Sound("venom/sizzle", c.at, 1, 0.3f, 0.5f); break;
        case venom_zone::kCorrode:
        case venom_zone::kPlague: if (Chance(fx, c, 0.5f)) fx.Sound("venom/bubble", c.at, 1, 0.35f, 0.4f); break;
        default: break;
    }
}
// A splash big enough to be a skill's own blow.
void Burst(EffectsSystem& fx, Vector2 at, float r, R ramp, int drops) {
    Flash(fx, at, r * 0.7f, ramp, 0.16f);
    Venom(fx, at, r * 0.72f, ramp, drops, 1.2f);
    Front(fx, at, r * 1.05f, ramp, {0.44f, 0.35f, 0.95f, 0.4f, 0.4f, 1}, 0.0f, 0.0f, 0.44f);
    Fumes(fx, at, r, 4, ramp);
}
}  // namespace

// ---- Hydra: many mouths. -------------------------------------------------------------------------------------------------
void Hydra(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::HydraAcid;
    const float s = c.size;
    // One head goes for it: the neck a streak behind, the jaws shut where it arrives.
    const auto lunge = [&](Vector2 from, Vector2 to, float size) {
        const float a = std::atan2(to.y - from.y, to.x - from.x), d = Distance(from, to);
        Streak(fx, from, to, size * 0.42f, ramp, {0.34f, 0.25f, 1.0f, 0.2f, 0.45f, 2});
        Travel(fx, S::SerpentHead, Lerp(from, to, 0.3f), size, a, d * 5.6f, 7.0f, 0.34f, true, WHITE, VfxLayer::Over, VfxBlend::Alpha, 1.0f, 1.08f);
    };
    switch (c.act) {
        case Act::Strike:
            Jaws(fx, c.at, c.angle + Rnd(fx, -0.4f, 0.4f), s * 0.72f, ramp, {0.34f, 0.35f, 1.0f, 0.2f, 0.3f, 2});
            Venom(fx, c.at, 24.0f, ramp, 7);
            if (c.last) {
                lunge(c.from, c.at, 34.0f);
                Venom(fx, c.at, 40.0f, ramp, 14);
                Fumes(fx, c.at, 60.0f, 3, ramp);
            }
            fx.Sound("venom/bite", c.at, 2, 0.7f, 0.04f);
            if (fx.RandomUnit() < 0.35f) fx.Sound("venom/hiss", c.at, 1, 0.4f, 0.4f);
            break;
        case Act::Cast:  // Toxic Spit: every throat empties at once
            for (int i = -1; i <= 1; ++i) {
                const float a = c.angle + 0.34f * static_cast<float>(i);
                Breath(fx, At(c.at, c.angle + kPi * 0.5f, 13.0f * static_cast<float>(i)), a, 0.6f, 84.0f, ramp, {0.3f, 0.4f, 1.0f, 0.3f, 0.35f, 2});
                Throw(fx, c.at, 6, Matter::Slime, ramp, {4.4f, 260.0f, 130.0f, a, 0.6f, 6.0f, 0.6f});
            }
            fx.Sound("venom/hiss_many", c.at, 2, 0.5f, 0.3f);
            fx.Sound("venom/spit", c.at, 3, 0.85f, 0.08f);
            break;
        case Act::Fly:
            if (Chance(fx, c, 26.0f)) Throw(fx, At(c.at, c.angle + kPi, s * 0.5f), 1, Matter::Slime, ramp, {4.0f, 40.0f, 40.0f, c.angle + kPi, 1.4f, s * 0.4f, 0.5f});
            if (Chance(fx, c, 9.0f)) Haze(fx, At(c.at, c.angle + kPi, s), 34.0f, 1, ramp, 0.35f);
            break;
        case Act::Hit:
            if (c.power > 1.5f) Burst(fx, c.at, 82.0f, ramp, 22);
            else Venom(fx, c.at, s * 0.7f * c.power, ramp, 6);
            break;
        case Act::Bite:  // Venom Bite: one head holds, the others come in turn
            lunge(c.from, c.at, 46.0f);
            Jaws(fx, c.at, c.angle, 54.0f, ramp, {0.4f, 0.4f, 1.0f, 0.3f, 0.3f, 2});
            fx.Sound("venom/bite", c.at, 4, 0.9f, 0.05f);
            fx.Sound("venom/hiss", c.at, 2, 0.6f, 0.2f);
            {
                Beat beat(fx, 0.18f);
                Venom(fx, c.at, 44.0f, ramp, 14);
                fx.Sound("venom/inject", c.at, 3, 0.8f);
            }
            break;
        case Act::Follow: {
            const float side = c.index % 2 == 0 ? 1.0f : -1.0f;
            lunge(At(c.at, c.angle + kPi - side * 0.9f, 92.0f), c.at, 42.0f);
            Beat beat(fx, 0.1f);
            Jaws(fx, c.at, c.angle + side * 0.9f, 50.0f, ramp, {0.38f, 0.4f, 1.0f, 0.3f, 0.3f, 2});
            Venom(fx, c.at, 28.0f + 6.0f * static_cast<float>(std::min(c.index, 4)), ramp, 10);
            SoundAt(fx, 0.07f, "venom/bite", c.at, 3, 0.8f);
            if (c.index >= 2) SoundAt(fx, 0.07f, "venom/inject", c.at, 3, 0.75f);
            break;
        }
        case Act::Chain:  // Serpent Barrage: from one victim straight on to the next
            lunge(c.from, c.at, c.last ? 50.0f : 40.0f);
            Jaws(fx, c.at, c.angle, c.last ? 62.0f : 46.0f, ramp, {0.36f, 0.4f, 1.0f, 0.3f, 0.3f, 2});
            Venom(fx, c.at, 30.0f, ramp, 9);
            fx.Sound("venom/bite", c.at, 3, 0.7f, 0.03f);
            if (fx.RandomUnit() < 0.4f) fx.Sound("venom/hiss", c.at, 2, 0.45f, 0.12f);
            if (c.last) {
                Beat beat(fx, 0.18f);
                Burst(fx, c.at, 70.0f, ramp, 18);
                fx.Sound("venom/barrage", c.at, 3, 0.6f);
            }
            break;
        case Act::Gather:  // the heads rise
            Gather(fx, c.at, 160.0f, ramp, Matter::Slime);
            for (int i = 0; i < 4; ++i) {
                Beat beat(fx, 0.09f * static_cast<float>(i));
                const float a = kUp + (static_cast<float>(i) - 1.5f) * 0.62f;
                Streak(fx, c.at, At(c.at, a, 96.0f), 15.0f, ramp, {0.6f, 0.2f, 0.9f, 0.1f, 0.45f, 1});
                Travel(fx, S::SerpentHead, At(c.at, a, 34.0f), 38.0f, a, 330.0f, 5.0f, 0.75f, true, WHITE, VfxLayer::Over, VfxBlend::Alpha, 0.95f, 1.1f);
            }
            Fumes(fx, c.at, 130.0f, 5, ramp);
            fx.Sound("venom/heads_rise", c.at, 4, 1.0f, 0.4f);
            break;
        case Act::Windup:
            if (Chance(fx, c, 16.0f)) Throw(fx, Around(fx, c.at, 90.0f), 1, Matter::Slime, ramp, {4.0f, 40.0f, 180.0f + 120.0f * c.spread, 0.0f, kTau, 4.0f, 0.8f});
            if (Chance(fx, c, 5.0f)) Haze(fx, c.at, 120.0f, 1, ramp, 0.4f);
            if (Chance(fx, c, 4.2f)) fx.Shake(0.03f + 0.06f * c.spread);
            break;
        case Act::Zone:  // Eternal Venom: it rains acid
            Burst(fx, c.at, s * 0.62f, ramp, 34);
            for (int i = 0; i < 5; ++i) {  // five heads stand up out of it, the middle one tallest
                Beat beat(fx, 0.05f * static_cast<float>(std::abs(i - 2)));
                const float a = kUp + (static_cast<float>(i) - 2.0f) * 0.5f, reach = s * (0.62f - 0.07f * static_cast<float>(std::abs(i - 2)));
                Streak(fx, c.at, At(c.at, a, reach), s * 0.085f, ramp, {0.95f, 0.15f, 0.95f, 0.1f, 0.4f, 2});
                Travel(fx, S::SerpentHead, At(c.at, a, reach * 0.3f), s * 0.2f, a, reach * 5.0f, 7.0f, 1.0f, true, WHITE, VfxLayer::Over, VfxBlend::Alpha, 1.0f, 1.1f);
            }
            Fumes(fx, c.at, s, 8, ramp, 2.0f);
            fx.Sound("venom/burst_big", c.at, 5, 1.0f, 0.3f);
            fx.Sound("venom/hiss_many", c.at, 4, 0.9f, 0.3f);
            fx.SoundLoop("venom/storm_loop", c.at, c.time, 4, 0.75f);
            fx.Shake(0.4f);
            for (int i = 0; i < 4; ++i) {
                Beat beat(fx, 0.118f * static_cast<float>(i));
                const Vector2 p = At(c.at, 0.7f + kPi * 0.5f * static_cast<float>(i), s * 0.55f);
                Drop(fx, S::VenomGlob, p, 34.0f, {-60.0f, -330.0f}, 0.15f, true, ramp);
                Beat land(fx, 0.15f);
                Venom(fx, p, 66.0f, ramp, 16, 1.2f);
                fx.Sound("venom/torrent", p, 2, 0.6f);
            }
            break;
        case Act::Fall: {
            Drop(fx, S::VenomGlob, c.at, 30.0f * s, {-50.0f, -330.0f}, 0.15f, true, ramp);
            Beat beat(fx, 0.15f);
            Venom(fx, c.at, 58.0f * s, ramp, 15, 1.2f);
            if (s > 0.9f) Jaws(fx, c.at, Rnd(fx, 0.0f, kTau), 46.0f, ramp, {0.36f, 0.4f, 1.0f, 0.3f, 0.3f, 2});
            fx.Sound("venom/torrent", c.at, 2, 0.6f);
            break;
        }
        case Act::Burst: {
            const bool big = c.index != venom_zone::kPool;
            Burst(fx, c.at, big ? s * 0.9f : s, ramp, big ? 46 : 16);
            if (big) {  // the heads go out over the whole field, all at once
                for (int i = 0; i < 6; ++i) {
                    const float a = kTau * (static_cast<float>(i) + 0.5f) / 6.0f;
                    lunge(At(c.at, a, s * 0.12f), At(c.at, a, s * 0.86f), 60.0f);
                }
                Blast(fx, c.at, s * 0.5f, ramp, {0.6f, 0.4f, 1.0f, 0.4f, 0.4f, 2}, 0.8f);
                Fumes(fx, c.at, s, 8, ramp, 1.9f);
            }
            fx.Sound(big ? "venom/burst_big" : "venom/burst", c.at, 5, 1.0f, big ? 0.3f : 0.05f);
            fx.Shake(big ? 0.45f : 0.15f);
            break;
        }
        case Act::Tick:
            Seethe(fx, c, ramp);
            if (c.index == venom_zone::kStorm && Chance(fx, c, 15.0f)) {
                const Vector2 p = Around(fx, c.at, s * 0.92f);
                Drop(fx, S::VenomDrop, p, Rnd(fx, 9.0f, 14.0f), {-36.0f, -230.0f}, 0.2f, true, ramp);
                Beat beat(fx, 0.2f);
                Throw(fx, p, 3, Matter::Slime, ramp, {2.8f, 60.0f, 110.0f, 0.0f, kTau, 2.0f, 0.5f});
            }
            break;
        case Act::Aura:  // four mouths, all of them dripping
            if (Chance(fx, c, 3.4f)) Throw(fx, At(c.at, c.angle + Rnd(fx, -0.7f, 0.7f), s * 1.1f), 1, Matter::Slime, ramp, {3.0f, 14.0f, 20.0f, 0.0f, kTau, 2.0f, 0.6f});
            if (Chance(fx, c, 1.3f)) Haze(fx, Around(fx, c.at, s * 0.7f), s * 0.5f, 1, ramp, 0.26f);
            break;
        default: break;
    }
}

// ---- Basilisk: a look. ---------------------------------------------------------------------------------------------------
void Basilisk(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::BasiliskGaze;
    const float s = c.size;
    const auto eye = [&](Vector2 at, float size, float life) {
        Mark(fx, S::SoftGlow, at, size * 1.3f, 0.0f, RampTone(ramp, 1), life * 0.8f, VfxLayer::Over, 1.1f, VfxBlend::Additive, 0.4f);
        Travel(fx, S::GazeEye, at, size, kUp, 14.0f, 1.0f, life, false, WHITE, VfxLayer::Top, VfxBlend::Alpha, 0.95f, 1.12f);
    };
    // Skin gone to stone, and what flakes off it.
    const auto stone = [&](Vector2 at, int count, float speed) {
        Throw(fx, at, count, Matter::Stone, R::RhinoStone, {5.0f, speed, 190.0f, 0.0f, kTau, 8.0f, 1.4f});
        Cloud(fx, at, 26.0f, R::RhinoStone, {0.7f, 0.0f, 0.5f, 0.0f, 0.6f, 1}, {0.0f, -16.0f});
    };
    const auto beams = [&](Vector2 from, Vector2 to, float width) {
        const Vector2 n = Scale(FromAngle(std::atan2(to.y - from.y, to.x - from.x) + kPi * 0.5f), width * 0.9f);
        for (float side : {-1.0f, 1.0f}) Streak(fx, Add(from, Scale(n, side)), to, width, ramp, {0.4f, 0.55f, 1.0f, 0.6f, 0.15f, 2});
    };
    switch (c.act) {
        case Act::Strike:  // the beak: one short stab
            Streak(fx, At(c.at, c.angle, -s * 1.3f), At(c.at, c.angle, s * 0.3f), s * 0.3f, ramp, {0.26f, 0.3f, 1.0f, 0.2f, 0.25f, 2});
            Venom(fx, c.at, 23.0f, ramp, 6);
            fx.Sound("venom/bite", c.at, 2, 0.7f, 0.04f);
            if (c.last) {
                Beat beat(fx, 0.12f);
                beams(c.from, c.at, 6.0f);
                eye({c.at.x, c.at.y - s * 0.7f}, s * 0.5f, 0.6f);
                stone(c.at, 7, 120.0f);
                fx.Sound("venom/gaze", c.at, 3, 0.55f);
            }
            break;
        case Act::Hit:
            Venom(fx, c.at, s * 0.7f * c.power, ramp, 5);
            break;
        case Act::Bite:  // Petrifying Gaze
            beams(c.from, c.at, 11.0f);
            Breath(fx, c.from, c.angle, 0.42f, Distance(c.from, c.at) + s, ramp, {0.5f, 0.4f, 0.6f, 0.4f, 0.25f, 1});
            Blast(fx, c.at, s * 1.3f, ramp, {0.42f, 0.5f, 1.0f, 0.5f, 0.2f, 2}, 0.5f);
            eye({c.at.x, c.at.y - s * 1.5f}, s * 0.95f, 1.0f);
            {
                Beat beat(fx, 0.1f);
                stone(c.at, 12, 150.0f);
            }
            fx.Sound("venom/gaze", c.at, 4, 0.95f, 0.1f);
            fx.Shake(0.1f);
            break;
        case Act::Launch:
            Breath(fx, c.at, c.angle + kPi, 1.5f, 110.0f, ramp, {0.36f, 0.25f, 0.9f, 0.1f, 0.4f, 1});
            Fumes(fx, c.at, 70.0f, 3, ramp);
            fx.Sound("venom/hiss_low", c.at, 3, 0.7f, 0.3f);
            fx.Sound("venom/lunge", c.at, 4, 0.9f, 0.15f);
            break;
        case Act::Dash:
            if (Chance(fx, c, 24.0f)) Streak(fx, At(c.at, c.angle, 30.0f), At(At(c.at, c.angle + kPi, 110.0f), c.angle + kPi * 0.5f, Rnd(fx, -26.0f, 26.0f)), Rnd(fx, 9.0f, 16.0f), ramp, {0.34f, 0.3f, 0.9f, 0.2f, 0.4f, 1});
            if (Chance(fx, c, 14.0f)) Throw(fx, c.at, 2, Matter::Slime, ramp, {3.6f, 90.0f, 140.0f, c.angle + kPi, 2.0f, 10.0f, 0.7f});
            break;
        case Act::RunDown:
            Jaws(fx, c.at, c.angle, 40.0f, ramp, {0.32f, 0.35f, 1.0f, 0.3f, 0.3f, 2});
            Venom(fx, c.at, 26.0f, ramp, 8);
            fx.Sound("venom/bite", c.at, 2, 0.6f, 0.05f);
            break;
        case Act::Land: {  // Venom Strike: it closes on the throat and lets go of everything
            Jaws(fx, c.at, c.angle, 72.0f, ramp, {0.4f, 0.4f, 1.0f, 0.3f, 0.3f, 2});
            Beat beat(fx, 0.13f);
            Burst(fx, c.at, std::max(84.0f, s * 0.8f), ramp, 24);
            fx.Sound("venom/inject", c.at, 4, 0.9f);
            fx.Sound("venom/splat", c.at, 3, 0.7f);
            fx.Shake(0.08f);
            break;
        }
        case Act::Nova: {  // Corrosive Tail: once round, and the ground it wiped smokes
            const float turn = Rnd(fx, 0.0f, kTau);
            for (int i = 0; i < 4; ++i) {
                Beat beat(fx, 0.05f * static_cast<float>(i));
                const float a = turn + kPi * 0.5f * static_cast<float>(i);
                Claws(fx, c.at, a, 1.5f, s * (0.58f + 0.14f * static_cast<float>(i)), ramp, 1, false, {0.36f, 0.15f, 0.85f, 0.05f, 0.5f, 1}, 0.7f);  // each wider: a lash that opens, never a ring
                Throw(fx, At(c.at, a, s * 0.6f), 8, Matter::Slime, ramp, {4.8f, s * 0.9f, 210.0f, a + 0.8f, 1.6f, 10.0f, 0.9f});
                Venom(fx, At(c.at, a + 0.5f, s * 0.66f), s * 0.17f, ramp, 6);
                Fumes(fx, At(c.at, a, s * 0.5f), s * 0.4f, 2, ramp);
            }
            fx.Sound("venom/hiss_low", c.at, 3, 0.6f, 0.3f);
            fx.Sound("venom/tail_slam", c.at, 5, 1.0f, 0.1f);
            SoundAt(fx, 0.5f, "venom/sizzle", c.at, 3, 0.7f);
            fx.Shake(0.22f);
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 150.0f, ramp, Matter::Slime);
            eye({c.at.x, c.at.y - 82.0f}, 44.0f, 0.9f);
            Fumes(fx, c.at, 120.0f, 4, ramp);
            fx.Sound("venom/gaze_charge", c.at, 4, 1.0f, 0.3f);
            fx.Sound("venom/hiss_low", c.at, 4, 0.8f, 0.3f);
            break;
        case Act::Windup:
            if (Chance(fx, c, 14.0f)) {
                const Vector2 p = Around(fx, c.at, 170.0f, 0.6f);
                Streak(fx, p, Lerp(p, c.at, 0.55f), 5.0f, ramp, {0.24f, 0.5f, 0.9f, 0.3f, 0.2f, 2});
            }
            if (Chance(fx, c, 8.0f)) stone(Around(fx, c.at, 130.0f), 1, 30.0f);
            if (Chance(fx, c, 5.0f)) fx.Shake(0.03f + 0.08f * c.spread);
            break;
        case Act::Zone: {  // Death Stare: the face opens its eyes over the field, the look goes round
            const Vector2 face = Add(c.at, {0.0f, -s * 0.22f});
            Spirit(fx, S::BasiliskSpirit, face, s * 0.34f, kUp, 16.0f, 1.5f, true, ramp);
            Blast(fx, c.at, s * 0.5f, ramp, {0.5f, 0.45f, 1.0f, 0.4f, 0.3f, 1}, 0.6f);
            Front(fx, c.at, s * 1.02f, ramp, {0.6f, 0.4f, 0.8f, 0.3f, 0.35f, 1}, 0.0f, 0.0f, 0.35f);
            for (int i = 0; i < 6; ++i) {
                Beat beat(fx, 0.1f * static_cast<float>(i));
                Breath(fx, c.at, kUp + kTau * static_cast<float>(i) / 6.0f, 0.55f, s, ramp, {0.55f, 0.5f, 0.75f, 0.5f, 0.15f, 1});
            }
            Fumes(fx, c.at, s, 6, ramp, 1.8f);
            fx.SoundLoop("venom/sizzle_loop", c.at, c.time, 3, 0.55f);
            fx.Sound("venom/stare", c.at, 5, 1.0f, 0.3f);
            fx.Shake(0.35f);
            break;
        }
        case Act::Fall:
            if (s > 0.9f && fx.RandomUnit() < 0.5f) eye({c.at.x, c.at.y - 44.0f}, 26.0f, 0.6f);
            Blast(fx, c.at, 46.0f * s, ramp, {0.36f, 0.5f, 1.0f, 0.4f, 0.25f, 2}, 0.6f);
            stone(c.at, 6, 130.0f);
            fx.Sound("venom/gaze", c.at, 2, 0.5f, 0.12f);
            break;
        case Act::Burst: {
            const bool big = c.index != venom_zone::kPool && c.index != venom_zone::kCorrode;
            if (!big) {
                Burst(fx, c.at, s, ramp, 16);
                fx.Sound("venom/burst", c.at, 5, 1.0f, 0.05f);
                fx.Shake(0.15f);
                break;
            }
            // everything that turned to stone breaks
            Burst(fx, c.at, s * 0.9f, ramp, 30);
            Throw(fx, c.at, 34, Matter::Stone, R::RhinoStone, {8.0f, s * 1.1f, 400.0f, 0.0f, kTau, s * 0.4f, 2.4f, true});
            for (int i = 0; i < 9; ++i) {
                const float a = kTau * static_cast<float>(i) / 9.0f + Rnd(fx, -0.12f, 0.12f);
                Streak(fx, At(c.at, a, s * 0.14f), At(c.at, a, s * Rnd(fx, 0.8f, 1.0f)), Rnd(fx, 14.0f, 22.0f), ramp, {0.44f, 0.55f, 1.0f, 0.5f, 0.2f, 2});
            }
            Fumes(fx, c.at, s, 7, ramp, 1.8f);
            fx.Sound("venom/burst_big", c.at, 5, 1.0f, 0.3f);
            fx.Sound("venom/stare", c.at, 4, 0.7f, 0.3f);
            fx.Shake(0.5f);
            break;
        }
        case Act::Tick:
            Seethe(fx, c, ramp);
            if (c.index == venom_zone::kStare) {
                if (Chance(fx, c, 2.6f)) Breath(fx, c.at, Rnd(fx, 0.0f, kTau), 0.36f, s * 0.95f, ramp, {0.5f, 0.45f, 0.55f, 0.3f, 0.15f, 1});
                if (Chance(fx, c, 5.0f)) stone(Around(fx, c.at, s * 0.85f), 1, 26.0f);
                if (Chance(fx, c, 7.0f)) Motes(fx, c.at, s * 0.9f, 1, ramp, 3.4f, 80.0f);
            }
            break;
        case Act::Aura:
            if (Chance(fx, c, 2.4f)) Motes(fx, At(c.at, c.angle, s * 0.6f), s * 0.6f, 1, ramp, 2.8f, 44.0f);
            if (Chance(fx, c, 1.4f)) Haze(fx, At(c.at, c.angle + kPi, s * 0.8f), s * 0.5f, 1, ramp, 0.26f);
            if (Chance(fx, c, 1.0f)) Throw(fx, Around(fx, c.at, s * 0.6f), 1, Matter::Stone, R::RhinoStone, {2.8f, 12.0f, 26.0f, 0.0f, kTau, 2.0f, 0.9f});
            break;
        default: break;
    }
}

// ---- Manticore: the sting. -----------------------------------------------------------------------------------------------
void Manticore(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::ManticorePlague;
    const float s = c.size;
    const auto rake = [&](Vector2 at, float angle, float r, bool mirror) {
        Claws(fx, At(at, angle, -r * 0.6f), angle, 1.7f, r, ramp, 3, mirror, {0.32f, 0.35f, 1.0f, 0.3f, 0.2f, 2}, 0.7f);
        Throw(fx, at, 6, Matter::Slime, ramp, {3.8f, 190.0f, 170.0f, angle, 2.0f, 6.0f, 0.7f});
    };
    // The tail comes over its own back and down: 0.09 s.
    const auto sting = [&](Vector2 at, float size) {
        Drop(fx, S::MantiStinger, at, size, {-size * 1.3f, -size * 3.4f}, 0.09f, false, ramp);
        Beat land(fx, 0.09f);
        Venom(fx, at, size * 1.1f, ramp, 14);
    };
    const auto needles = [&](Vector2 at, int count, float size, float speed) {
        for (int i = 0; i < count; ++i) {
            const float a = kTau * (static_cast<float>(i) + Rnd(fx, 0.0f, 0.8f)) / static_cast<float>(count);
            Travel(fx, S::VenomSpike, At(at, a, 12.0f), size * Rnd(fx, 0.8f, 1.2f), a, speed * Rnd(fx, 0.7f, 1.2f), 3.4f, 0.5f, true, WHITE, VfxLayer::Over, VfxBlend::Alpha, 1.0f, 0.85f);
        }
    };
    // Plague Execution: a needle comes down and stays stuck in the ground, leaking (owner, 2026-12-23).
    const auto stake = [&](Vector2 at, float size, float life) {
        const float lean = Rnd(fx, -0.24f, 0.24f);
        Drop(fx, S::VenomSpike, Planted(at, size, lean), size, {std::sin(lean) * 380.0f, -380.0f}, 0.17f, true, ramp);
        Beat land(fx, 0.17f);
        Plant(fx, S::VenomSpike, at, size, lean, life);
        Trace(fx, at, size * 1.2f, ramp, life);
        Throw(fx, at, 3, Matter::Clod, R::Dust, {4.6f, 90.0f, 190.0f, 0.0f, kTau, 5.0f, 0.9f});
        for (int i = 1; i <= 3; ++i) {
            Beat leak(fx, life * 0.22f * static_cast<float>(i));
            Throw(fx, At(at, Rnd(fx, 0.0f, kTau), 5.0f), 2, Matter::Slime, ramp, {3.6f, 34.0f, 90.0f, 0.0f, kTau, 3.0f, 0.6f});
        }
    };
    const auto plague = [&](Vector2 at, float r, int puffs, float life) {  // its breath: violet, slow
        for (int i = 0; i < puffs; ++i) Cloud(fx, Around(fx, at, r * 0.75f), r * Rnd(fx, 0.24f, 0.36f), ramp, {life * Rnd(fx, 0.8f, 1.2f), 0.1f, 0.5f, 0.0f, 0.6f, 2}, {Rnd(fx, -26.0f, 26.0f), Rnd(fx, -30.0f, -10.0f)});
    };
    switch (c.act) {
        case Act::Strike:
            rake(c.at, c.angle, s * 1.15f, fx.RandomUnit() < 0.5f);
            fx.Sound("venom/claw", c.at, 2, 0.65f, 0.04f);
            if (c.last) {
                {
                    Beat beat(fx, 0.13f);
                    sting(c.at, 40.0f);
                }
                SoundAt(fx, 0.22f, "venom/sting", c.at, 3, 0.85f);
                fx.Shake(0.06f);
            }
            break;
        case Act::Hit:
            if (c.power > 1.5f) {
                Burst(fx, c.at, 64.0f, ramp, 16);
                needles(c.at, 6, 13.0f, 260.0f);
            } else {
                Venom(fx, c.at, s * 0.7f * c.power, ramp, 6);
            }
            break;
        case Act::Cast:  // Toxic Spikes: the tail cracks like a whip
            Claws(fx, c.at, c.angle, 1.7f, 88.0f, ramp, 1, false, {0.3f, 0.3f, 1.0f, 0.2f, 0.35f, 2}, 0.8f);
            Breath(fx, c.at, c.angle, 0.9f, 90.0f, ramp, {0.3f, 0.35f, 0.9f, 0.2f, 0.4f, 1});
            Throw(fx, c.at, 8, Matter::Slime, ramp, {3.8f, 240.0f, 130.0f, c.angle, 1.0f, 6.0f, 0.6f});
            fx.Sound("venom/spike", c.at, 3, 0.8f, 0.06f);
            fx.Sound("venom/tail_whoosh", c.at, 3, 0.8f, 0.1f);
            break;
        case Act::Fly:
            if (Chance(fx, c, 22.0f)) Throw(fx, At(c.at, c.angle + kPi, s), 1, Matter::Slime, ramp, {3.0f, 30.0f, 40.0f, c.angle + kPi, 1.0f, 3.0f, 0.5f});
            break;
        case Act::Bite:  // Venom Claw: three rakes
        case Act::Follow: {
            const bool first = c.act == Act::Bite;
            const float turn = first ? 0.0f : c.index % 2 == 0 ? 0.6f : -0.6f;
            rake(c.at, c.angle + turn, 78.0f + (first ? 0.0f : 8.0f * static_cast<float>(std::min(c.index, 4))), !first && c.index % 2 == 0);
            Venom(fx, c.at, 30.0f, ramp, 8);
            if (first) {
                fx.Sound("venom/roar", c.at, 3, 0.55f, 0.4f);
                fx.Sound("venom/triple_rake", c.at, 4, 0.9f, 0.1f);
                break;
            }
            fx.Sound("venom/claw", c.at, 3, 0.8f, 0.03f);
            if (c.index >= 2) {
                Burst(fx, c.at, 58.0f, ramp, 12);
                fx.Shake(0.08f);
            }
            break;
        }
        case Act::Launch:
            Breath(fx, c.at, c.angle + kPi, 1.6f, c.ult ? 170.0f : 110.0f, ramp, {0.4f, 0.3f, 0.9f, 0.15f, 0.45f, 1});
            Claws(fx, c.at, c.angle, 2.2f, c.ult ? 130.0f : 86.0f, ramp, 1, true, {0.32f, 0.3f, 0.9f, 0.1f, 0.4f, 1}, 0.6f);
            plague(c.at, c.ult ? 110.0f : 60.0f, c.ult ? 6 : 3, 1.0f);
            if (c.style == "v_rake") {
                fx.Sound("venom/tail_whoosh", c.at, 2, 0.5f, 0.1f);
                break;
            }
            fx.Sound("venom/roar", c.at, c.ult ? 5 : 3, c.ult ? 1.0f : 0.7f, c.ult ? 0.3f : 0.4f);
            if (c.ult) {
                fx.Sound("venom/tail_whoosh", c.at, 4, 0.9f, 0.1f);
                fx.Shake(0.15f);
            } else {
                fx.Sound("venom/rush", c.at, 4, 0.95f, 0.2f);
            }
            break;
        case Act::Dash:
            if (Chance(fx, c, 24.0f)) Streak(fx, At(c.at, c.angle, 26.0f), At(At(c.at, c.angle + kPi, 110.0f), c.angle + kPi * 0.5f, Rnd(fx, -30.0f, 30.0f)), Rnd(fx, 9.0f, 16.0f), ramp, {0.34f, 0.3f, 0.9f, 0.2f, 0.4f, 1});
            if (Chance(fx, c, 10.0f)) plague(c.at, 44.0f, 1, 0.9f);
            if (c.ult && Chance(fx, c, 8.0f)) {  // Plague Execution: spikes rain along its flight
                const Vector2 p = Around(fx, c.at, 90.0f, 0.2f);
                stake(p, 19.0f, 2.4f);
                Beat land(fx, 0.17f);
                Venom(fx, p, 26.0f, ramp, 6);
                fx.Sound("venom/spike", p, 1, 0.45f);
            }
            break;
        case Act::RunDown:
            rake(c.at, c.angle, 62.0f, false);
            Venom(fx, c.at, 24.0f, ramp, 6);
            fx.Sound("venom/bite", c.at, 2, 0.6f, 0.05f);
            break;
        case Act::Land:
            if (c.ult) {  // it drops on the kill sting first; the plague breaks open
                fx.Sound("venom/plague", c.at, 5, 1.0f, 0.3f);
                rake(c.at, c.angle - 0.6f, s * 0.6f, false);
                rake(c.at, c.angle + 0.6f, s * 0.6f, true);
                {
                    Beat beat(fx, 0.04f);
                    sting(c.at, 86.0f);
                }
                Beat beat(fx, 0.13f);
                Spirit(fx, S::ManticoreSpirit, Add(c.at, {0.0f, -s * 0.4f}), s * 0.38f, kUp, 34.0f, 1.1f, true, ramp);
                Burst(fx, c.at, s * 0.92f, ramp, 42);
                Blast(fx, c.at, s * 0.5f, ramp, {0.56f, 0.4f, 1.0f, 0.4f, 0.4f, 2}, 0.85f);
                needles(c.at, 14, 24.0f, s * 2.6f);
                for (int i = 0; i < 8; ++i) {  // and a fence of needles round the kill
                    Beat next(fx, 0.03f * static_cast<float>((i * 3) % 8));
                    stake(At(c.at, kTau * (static_cast<float>(i) + Rnd(fx, 0.0f, 0.5f)) / 8.0f, s * Rnd(fx, 0.62f, 0.98f)), Rnd(fx, 21.0f, 28.0f), 3.2f);
                }
                plague(c.at, s, 9, 2.0f);
                fx.Sound("venom/burst_big", c.at, 5, 1.0f);
                fx.Shake(0.55f);
                break;
            }
            {
                const bool rush = c.style == "v_rush";
                {
                    Beat beat(fx, 0.04f);
                    sting(c.at, rush ? 58.0f : 38.0f);
                }
                Beat beat(fx, 0.13f);
                if (rush) {
                    Burst(fx, c.at, std::max(96.0f, s * 0.8f), ramp, 24);
                    needles(c.at, 7, 15.0f, 300.0f);
                    fx.Sound("venom/burst", c.at, 3, 0.7f);
                    fx.Sound("venom/sting", c.at, 4, 1.0f);
                    fx.Shake(0.25f);
                } else {
                    fx.Sound("venom/inject", c.at, 4, 0.9f);
                    fx.Sound("venom/splat", c.at, 3, 0.7f);
                    fx.Shake(0.08f);
                }
            }
            break;
        case Act::Gather:
            Gather(fx, c.at, 150.0f, ramp, Matter::Slime);
            plague(c.at, 130.0f, 6, 1.1f);
            for (int i = 0; i < 5; ++i) {
                Beat beat(fx, 0.06f * static_cast<float>(i));
                Travel(fx, S::VenomSpike, Around(fx, c.at, 70.0f, 0.3f), 22.0f, kUp, 420.0f, 1.2f, 0.45f, true, WHITE, VfxLayer::Over, VfxBlend::Alpha, 1.0f, 0.7f);  // up they go; they come down later
            }
            fx.Sound("venom/roar", c.at, 4, 0.9f, 0.4f);
            fx.Sound("venom/tail_whoosh", c.at, 3, 0.6f, 0.2f);
            break;
        case Act::Windup:
            if (Chance(fx, c, 12.0f)) Travel(fx, S::VenomSpike, Around(fx, c.at, 80.0f, 0.3f), 18.0f, kUp, 460.0f, 1.0f, 0.4f, true, WHITE, VfxLayer::Over, VfxBlend::Alpha, 1.0f, 0.7f);
            if (Chance(fx, c, 7.0f)) plague(c.at, 90.0f, 1, 0.9f);
            break;
        case Act::Fall: {
            stake(At(c.at, Rnd(fx, 0.0f, kTau), Rnd(fx, 0.0f, 40.0f)), Rnd(fx, 24.0f, 31.0f) * s, 3.0f);
            Beat beat(fx, 0.17f);
            Venom(fx, c.at, 50.0f * s, ramp, 13, 1.2f);
            needles(c.at, 4, 12.0f, 230.0f);
            plague(c.at, 60.0f, 2, 1.1f);
            fx.Sound("venom/spike_land", c.at, 3, 0.75f);
            fx.Shake(0.06f);
            break;
        }
        case Act::Burst: {
            const bool big = c.index == venom_zone::kStorm || c.index == venom_zone::kStare;
            Burst(fx, c.at, s, ramp, 18);
            fx.Sound(big ? "venom/burst_big" : "venom/burst", c.at, 5, 1.0f, big ? 0.3f : 0.05f);
            fx.Shake(big ? 0.45f : 0.15f);
            break;
        }
        case Act::Tick:
            Seethe(fx, c, ramp);
            if (c.index != venom_zone::kPool && Chance(fx, c, 5.0f)) plague(c.at, s * 0.8f, 1, 1.6f);
            break;
        case Act::Aura:  // the tail never stops leaking
            if (Chance(fx, c, 2.6f)) Throw(fx, At(c.at, c.angle + Rnd(fx, -0.5f, 0.5f), s * 1.3f), 1, Matter::Slime, ramp, {3.0f, 12.0f, 30.0f, 0.0f, kTau, 2.0f, 0.6f});
            if (Chance(fx, c, 1.6f + 2.0f * c.spread)) Cloud(fx, At(c.at, c.angle + kPi, s * Rnd(fx, 0.2f, 0.9f)), s * 0.28f, ramp, {0.9f, 0.0f, 0.34f, 0.0f, 0.6f, 1}, {0.0f, -16.0f});
            break;
        default: break;
    }
}

}  // namespace art

// Venom at work inside its victim: the more of it, the harder it bites, and heavy doses bite twice.
void VenomPoisonTick(EffectsSystem& fx, Vector2 at, float radius, int stacks) {
    using namespace kit;
    const VfxRamp ramp = PetRamp(CurrentBeastSignature(), VfxRamp::HydraAcid);
    const float r = std::max(14.0f, radius);
    const int level = stacks >= 8 ? 2 : stacks >= 4 ? 1 : 0;
    const auto eat = [&](float size, int drops) {
        Blast(fx, at, size, ramp, {0.34f, 0.35f, 0.95f, 0.2f, 0.3f, 2}, 0.8f);
        Throw(fx, at, drops, Matter::Slime, ramp, {3.0f, 80.0f + 30.0f * static_cast<float>(level), 170.0f, 0.0f, math::kTau, 4.0f, 0.7f});
    };
    eat(r * (0.5f + 0.16f * static_cast<float>(level)), 3 + 3 * level);
    Haze(fx, at, r, 1 + level, ramp, 0.34f);
    if (level == 0) {
        fx.Sound("venom/corrode_hit", at, 2, 0.55f, 0.06f);
        return;
    }
    fx.Sound(level == 2 ? "venom/corrode_surge" : "venom/corrode_heavy", at, level == 2 ? 3 : 2, level == 2 ? 0.8f : 0.7f, level == 2 ? 0.12f : 0.08f);
    Beat beat(fx, level == 2 ? 0.14f : 0.12f);
    eat(r * 0.6f, 4);
    if (level == 2) fx.Sound("venom/corrode_heavy", at, 2, 0.55f);
    else fx.Sound("venom/corrode_hit", at, 1, 0.45f);
}

}  // namespace elymon::vfx
