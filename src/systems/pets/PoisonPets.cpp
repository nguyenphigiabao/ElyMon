#include <algorithm>
#include <cmath>
#include <cstdint>

#include "core/MathUtils.h"
#include "systems/BeastArt.h"
#include "systems/BeastVfx.h"

// Poison Base Pets. The cobra spits and stares, the scorpion injects and the wound bursts, the tarantula spins
// and drips, the dart frog glows blue and gold and fires its skin off, the komodo rots what it bites.
namespace elymon::vfx::art {
using namespace math;
using namespace kit;
using S = VfxSprite;
using R = VfxRamp;

namespace {
// Venom hits something: a round-lobed splat, drops that fall, a stain that eats in, fumes off it.
void Venom(EffectsSystem& fx, Vector2 at, float size, R ramp, int drops, float power = 1.0f) {
    Blast(fx, at, size, ramp, {0.45f, 0.35f, 1.0f, 0.4f, 0.2f, 1}, 0.8f);
    Throw(fx, at, drops, Matter::Slime, ramp, {std::min(6.5f, 2.6f + size * 0.04f), size * 2.8f, 230.0f * power, 0.0f, kTau, size * 0.12f, 0.8f});
    if (size > 24.0f) Trace(fx, at, size * 0.6f, ramp, 2.0f);
    Haze(fx, at, size * 1.2f, 2, ramp, 0.4f);
}

void Fumes(EffectsSystem& fx, Vector2 at, float radius, int puffs, R ramp, float life = 1.4f) {
    for (int i = 0; i < puffs; ++i) {
        const Vector2 out = FromAngle(Rnd(fx, 0.0f, kTau));
        Cloud(fx, Add(at, Scale(out, radius * Rnd(fx, 0.15f, 0.55f))), radius * Rnd(fx, 0.26f, 0.42f), ramp, {life * Rnd(fx, 0.8f, 1.2f), 0.12f, 0.62f, 0.0f, 0.55f, 1}, Scale(out, radius * Rnd(fx, 0.3f, 0.7f)));
    }
}

// A skull of miasma lifting off the ground (the deadly air of the poison Ultimates).
void Skull(EffectsSystem& fx, Vector2 at, float size, Color c, R ramp) {
    Travel(fx, S::SoftGlow, at, size * 1.1f, -kPi * 0.5f, 55.0f, 0.6f, 1.0f, false, RampTone(ramp, 1), VfxLayer::Over, VfxBlend::Additive, 0.3f, 1.3f);
    Travel(fx, S::DeathSkull, at, size, -kPi * 0.5f, 60.0f, 0.6f, 1.3f, false, c, VfxLayer::Over, VfxBlend::Alpha, 0.92f, 1.35f);
}

void Silk(EffectsSystem& fx, Vector2 at, float radius, int count, float angle = 0.0f, float spread = kTau) {
    for (int i = 0; i < count; ++i) {
        const float a = angle + ((static_cast<float>(i) + 0.5f) / static_cast<float>(count) - 0.5f) * spread + Rnd(fx, -0.12f, 0.12f);
        Streak(fx, At(at, a, radius * 0.08f), At(at, a, radius * Rnd(fx, 0.7f, 1.05f)), Rnd(fx, 2.4f, 4.0f), R::White, {Rnd(fx, 0.34f, 0.5f), 0.15f, 0.95f, 0.0f, 0.1f, 2});
    }
}
}  // namespace

// ---- Cobra: the glare and the spit. Violet venom edged in lime; what its last breath touches turns to stone. ------------
void Cobra(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::CobraViolet;
    const float s = c.size;
    switch (c.act) {
        case Act::Shot:
        case Act::Cast: {
            const bool big = c.act == Act::Cast;
            Breath(fx, c.at, c.angle, 0.7f, big ? 70.0f : 36.0f, ramp, {0.24f, 0.45f, 1.0f, 0.3f, 0.3f, 2});
            Throw(fx, c.at, big ? 9 : 4, Matter::Slime, ramp, {3.4f, big ? 190.0f : 130.0f, 110.0f, c.angle, 0.9f, 3.0f, 0.55f});
            break;
        }
        case Act::Fly:
            if (Chance(fx, c, c.power > 1.0f ? 30.0f : 16.0f)) Throw(fx, At(c.at, c.angle + kPi, s * 0.5f), 1, Matter::Slime, ramp, {c.power > 1.0f ? 4.4f : 2.8f, 36.0f, 40.0f, c.angle + kPi, 1.4f, s * 0.4f, 0.5f});
            if (c.power > 1.0f && Chance(fx, c, 10.0f)) Haze(fx, At(c.at, c.angle + kPi, s), 34.0f, 1, ramp, 0.4f);
            break;
        case Act::Hit: Venom(fx, c.at, 22.0f, ramp, 7); break;
        case Act::Land:  // Poison Orb: it bursts, and the droplets burst again where they land
            Flash(fx, c.at, s * 0.9f, ramp, 0.16f);
            Venom(fx, c.at, s * 0.82f, ramp, 26, 1.2f);
            Front(fx, c.at, s * 1.05f, ramp, {0.4f, 0.4f, 0.95f, 0.5f, 0.35f, 1}, 0.0f, 0.0f, 0.42f);
            Trace(fx, c.at, s * 0.72f, ramp, 2.6f);
            for (int i = 0; i < 6; ++i) {
                Beat beat(fx, 0.16f + 0.03f * static_cast<float>(i));
                Venom(fx, At(c.at, kTau * static_cast<float>(i) / 6.0f + Rnd(fx, -0.2f, 0.2f), s * Rnd(fx, 0.6f, 0.95f)), s * Rnd(fx, 0.16f, 0.24f), ramp, 5);
            }
            Fumes(fx, c.at, s, 4, ramp);
            break;
        case Act::Zone:  // Toxic Pool (its surface is drawn from the zone)
            Venom(fx, c.at, s * 0.8f, ramp, 20);
            Fumes(fx, c.at, s, 3, ramp);
            break;
        case Act::Tick:
            if (Chance(fx, c, 12.0f)) Drift(fx, S::Bubble1, Around(fx, c.at, s * 0.82f), 1, {8.0f, 7.0f, -kPi * 0.5f, 1.0f, -20.0f, 0.6f, 0.7f, 3.0f, 0.0f, WHITE, false, 1});
            if (Chance(fx, c, 2.4f)) Venom(fx, Around(fx, c.at, s * 0.8f), Rnd(fx, 12.0f, 20.0f), ramp, 5, 1.1f);
            if (Chance(fx, c, 3.4f)) Haze(fx, Around(fx, c.at, s * 0.6f), s * 0.6f, 1, ramp, 0.35f);
            break;
        case Act::Bite: {  // Venom Curse: the stream, then the eye that keeps looking
            for (float bend : {-0.06f, 0.06f}) {
                const Vector2 mid = Add(Lerp(c.from, c.at, 0.5f), Scale(FromAngle(c.angle + kPi * 0.5f), bend * Distance(c.from, c.at)));
                Streak(fx, c.from, mid, 10.0f, ramp, {0.34f, 0.45f, 1.0f, 0.3f, 0.45f, 2});
                Streak(fx, mid, c.at, 13.0f, ramp, {0.38f, 0.45f, 1.0f, 0.3f, 0.45f, 2});
            }
            Beat beat(fx, 0.07f);
            Venom(fx, c.at, s * 1.15f, ramp, 14);
            Swirl(fx, c.at, s * 1.7f, ramp, {1.1f, 0.4f, 0.85f, 0.4f, 0.4f, 1}, 0.7f, 3, 0.3f);
            Mark(fx, S::SoftGlow, {c.at.x, c.at.y - s * 0.25f}, s * 1.1f, 0.0f, RampTone(ramp, 1), 0.9f, VfxLayer::Over, 1.1f, VfxBlend::Additive, 0.5f);
            Travel(fx, S::CurseEye, {c.at.x, c.at.y - s * 0.25f}, s * 0.62f, 0.0f, 0.0f, 0.0f, 1.1f, false, WHITE, VfxLayer::Top, VfxBlend::Alpha, 1.0f, 1.05f);
            Haze(fx, c.at, s * 2.0f, 5, ramp, 0.4f);
            break;
        }
        case Act::Cone: {  // Petrifying Venom: the hood opens, the glare goes out first, then everything it has
            const Vector2 gaze = At(c.at, c.angle, s * 0.42f);
            Travel(fx, S::CurseEye, gaze, s * 0.12f, 0.0f, 0.0f, 0.0f, 0.7f, false, WHITE, VfxLayer::Top, VfxBlend::Alpha, 0.85f, 1.5f);
            for (int i = 0; i < 4; ++i) {  // the fan is soaked with it
                Beat beat(fx, 0.12f + 0.04f * static_cast<float>(i));
                const float rel = i == 0 ? 0.0f : (static_cast<float>(i) - 2.0f) * 0.62f;
                Trace(fx, At(c.at, c.angle + rel * c.spread * 0.5f, s * (i == 0 ? 0.36f : 0.72f)), s * Rnd(fx, 0.22f, 0.29f), ramp, Rnd(fx, 3.8f, 4.6f));
            }
            Breath(fx, c.at, c.angle, c.spread, s, ramp, {0.75f, 0.45f, 1.0f, 0.8f, 0.45f, 1});
            Breath(fx, c.at, c.angle, c.spread * 0.55f, s * 1.02f, ramp, {0.55f, 0.6f, 0.9f, 0.6f, 0.3f, 2});
            Flash(fx, c.at, 86.0f, ramp, 0.18f);
            for (int w = 0; w < 3; ++w) {
                Beat beat(fx, 0.08f * static_cast<float>(w));
                Front(fx, c.at, s * (0.7f + 0.16f * static_cast<float>(w)), ramp, {0.44f, 0.4f, 1.0f, 0.5f, 0.4f, 1}, c.angle, c.spread, 0.42f);
                Throw(fx, At(c.at, c.angle, s * 0.2f), 14, Matter::Slime, ramp, {5.0f, s * 1.7f, 230.0f, c.angle, c.spread * 0.95f, 12.0f, 1.0f, true});
            }
            for (int i = 0; i < 9; ++i) {  // it crashes along the far edge
                Beat beat(fx, 0.18f + 0.02f * static_cast<float>(i % 5));
                const float a = c.angle + (static_cast<float>(i) / 8.0f - 0.5f) * c.spread * 0.94f;
                const Vector2 p = At(c.at, a, s * Rnd(fx, 0.84f, 0.96f));
                Geyser(fx, p, s * Rnd(fx, 0.18f, 0.26f), ramp, 2, 0.9f, {0.44f, 0.45f, 1.0f, 0.3f, 0.35f, 2});
                Venom(fx, p, s * Rnd(fx, 0.08f, 0.12f), ramp, 4, 1.1f);
            }
            Beat haze(fx, 0.2f);
            Fumes(fx, At(c.at, c.angle, s * 0.55f), s * 0.6f, 7, ramp, 1.8f);
            Throw(fx, At(c.at, c.angle, s * 0.55f), 14, Matter::Slime, ramp, {5.4f, s * 0.5f, 230.0f, c.angle, kTau, s * 0.3f, 1.0f});
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 90.0f, ramp, Matter::Slime);
            Fumes(fx, At(c.at, c.angle, 14.0f), 54.0f, 3, ramp, 0.8f);
            break;
        default: break;
    }
}

// ---- Scorpion: the tail. It arcs over, goes in, and what it left inside bursts a moment later. --------------------------
void Scorpion(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::ScorpionSting;
    const float s = c.size;
    // The stinger comes over in an arc from behind the body and stabs down on `at`.
    const auto sting = [&](Vector2 at, float a, float size, float life) {
        Claws(fx, At(at, a, -size * 1.35f), a, 1.5f, size * 1.6f, ramp, 1, fx.RandomUnit() < 0.5f, {life, 0.5f, 1.0f, 0.5f, 0.15f, 2}, 0.55f);
        Mark(fx, S::Stinger, At(at, a, -size * 0.42f), size * 0.5f, a, WHITE, life, VfxLayer::Over, 1.0f);
    };
    switch (c.act) {
        case Act::Hit:
            sting(c.at, c.angle, s * 0.95f * c.power, 0.28f);
            Throw(fx, c.at, 6, Matter::Slime, ramp, {3.4f, 130.0f, 170.0f, c.angle, 2.0f, 3.0f, 0.7f});
            Trace(fx, c.at, s * 0.45f, ramp, 1.8f);
            break;
        case Act::Bite: {  // Stinger Strike: in, a heartbeat, then it bursts
            sting(c.at, c.angle, s * 1.5f, 0.42f);
            Streak(fx, c.from, c.at, 14.0f, ramp, {0.26f, 0.5f, 0.8f, 0.4f, 0.2f, 1});
            Beat beat(fx, 0.12f);
            Flash(fx, c.at, s * 1.5f, ramp, 0.16f);
            Venom(fx, c.at, s * 1.3f, ramp, 18);
            Swirl(fx, c.at, s * 1.5f, ramp, {0.7f, 0.4f, 0.8f, 0.3f, 0.4f, 1}, 0.8f, 3, 0.3f);
            break;
        }
        case Act::Launch:  // Sand Burrow: under
            Blast(fx, c.at, 48.0f, R::ElephantSand, {0.4f, 0.0f, 1.0f, 0.0f, 0.5f, 1}, 0.4f);
            Throw(fx, c.at, 14, Matter::Slime, ramp, {3.6f, 120.0f, 240.0f, 0.0f, kTau, 10.0f, 0.8f});
            Fumes(fx, c.at, 54.0f, 3, R::Dust, 0.8f);
            break;
        case Act::Dash:
            if (Chance(fx, c, 34.0f)) Blast(fx, c.at, Rnd(fx, 16.0f, 24.0f), R::ElephantSand, {0.42f, 0.0f, 1.0f, 0.0f, 0.5f, 1}, 0.35f);
            if (Chance(fx, c, 26.0f)) Throw(fx, c.at, 1, Matter::Slime, ramp, {3.2f, 70.0f, 150.0f, c.angle + kPi, 2.2f, 6.0f, 0.7f});
            if (Chance(fx, c, 9.0f)) Motes(fx, c.at, 8.0f, 2, ramp, 2.8f);
            break;
        case Act::Land:
            Trace(fx, c.at, s * 0.6f, ramp, 2.6f);
            Throw(fx, c.at, 18, Matter::Slime, ramp, {4.6f, s * 1.6f, 280.0f, 0.0f, kTau, 10.0f, 1.0f});
            Fumes(fx, c.at, s * 0.8f, 4, R::Dust, 0.9f);
            sting(c.at, c.angle, s * 0.62f, 0.42f);
            Venom(fx, c.at, s * 0.55f, ramp, 14);
            break;
        case Act::Cone:  // Pincer Crush: both claws and the tail over the top of them
            for (float side : {-1.0f, 1.0f}) {
                const Vector2 p = At(At(c.at, c.angle, s * 0.6f), c.angle + side * kPi * 0.5f, s * 0.24f);
                Mark(fx, side < 0.0f ? S::Pincer : S::PincerLeft, p, s * 0.3f, c.angle - side * 0.45f, Color{190, 104, 214, 255}, 0.42f, VfxLayer::Over, 0.95f);
                Claws(fx, At(c.at, c.angle + side * 0.6f, s * 0.08f), c.angle + side * 0.25f, 1.1f, s * 0.92f, ramp, 1, side < 0.0f, {0.34f, 0.45f, 1.0f, 0.4f, 0.2f, 2}, 0.7f);
            }
            {
                Beat beat(fx, 0.1f);
                const Vector2 p = At(c.at, c.angle, s * 0.66f);
                sting(p, c.angle, s * 0.42f, 0.36f);
                Venom(fx, p, s * 0.34f, ramp, 12);
                Trace(fx, p, s * 0.3f, ramp, 2.2f);
                Throw(fx, p, 12, Matter::Slime, ramp, {4.2f, s * 1.3f, 210.0f, c.angle, c.spread * 1.6f, 6.0f, 0.9f});
            }
            break;
        case Act::Zone: {  // Venom Eruption: the sand is full of it
            Blast(fx, c.at, s * 0.5f, ramp, {0.5f, 0.5f, 1.0f, 0.9f, 0.25f, 1}, 0.8f);
            Front(fx, c.at, s * 1.0f, ramp, {0.5f, 0.4f, 0.9f, 0.5f, 0.45f, 1}, 0.0f, 0.0f, 0.45f);
            Fumes(fx, c.at, s, 6, ramp);
            fx.Sound("beast/hiss", c.at, 4, 0.7f, 0.0f);
            const float turn = Rnd(fx, 0.0f, kTau);
            for (int i = 0; i < 10; ++i) {
                Beat beat(fx, 0.05f + 0.05f * static_cast<float>(i));
                const Vector2 p = At(c.at, turn + 2.4f * static_cast<float>(i), s * (0.25f + 0.6f * std::sqrt(static_cast<float>(i) / 9.0f)));
                Geyser(fx, p, s * Rnd(fx, 0.34f, 0.46f), ramp, 3, 1.3f, {0.46f, 0.5f, 1.0f, 0.4f, 0.3f, 2});
                Venom(fx, p, s * 0.15f, ramp, 8, 1.3f);
                if (i % 3 == 0) {
                    sting(p, Rnd(fx, 0.0f, kTau), s * 0.24f, 0.4f);
                    fx.Sound("beast/sting", p, 3, 0.55f, 0.0f);
                }
            }
            for (int k = 0; k < 4; ++k) {
                Beat beat(fx, 0.22f + 0.13f * static_cast<float>(k));
                Skull(fx, At(c.at, turn + 1.3f * static_cast<float>(k), s * Rnd(fx, 0.3f, 0.7f)), s * 0.12f, WHITE, ramp);
            }
            Beat last(fx, 0.68f);
            Skull(fx, c.at, s * 0.24f, WHITE, ramp);
            Venom(fx, c.at, s * 0.5f, ramp, 28, 1.4f);
            Front(fx, c.at, s * 1.05f, ramp, {0.5f, 0.4f, 0.85f, 0.5f, 0.5f, 1}, 0.0f, 0.0f, 0.4f);
            fx.Shake(0.15f);
            fx.Sound("poison/poison_orb_burst", c.at, 5, 0.8f, 0.0f);
            break;
        }
        case Act::Tick:
            if (Chance(fx, c, 2.6f)) {
                const Vector2 p = Around(fx, c.at, s * 0.85f, 0.1f);
                Geyser(fx, p, s * Rnd(fx, 0.22f, 0.34f), ramp, 2, 0.9f, {0.44f, 0.5f, 1.0f, 0.35f, 0.3f, 2});
                Venom(fx, p, Rnd(fx, 18.0f, 26.0f), ramp, 6, 1.2f);
            }
            if (Chance(fx, c, 10.0f)) Drift(fx, S::Bubble1, Around(fx, c.at, s * 0.9f), 1, {5.6f, 7.0f, -kPi * 0.5f, 1.0f, -34.0f, 0.5f, 0.6f, 4.0f, 0.0f, Color{246, 190, 240, 255}, false, 1});
            if (Chance(fx, c, 0.9f)) { const Vector2 p = Around(fx, c.at, s * 0.7f, 0.2f); sting(p, Rnd(fx, 0.0f, kTau), s * 0.22f, 0.36f); Venom(fx, p, 24.0f, ramp, 6); }
            if (Chance(fx, c, 0.45f)) Skull(fx, Around(fx, c.at, s * 0.8f, 0.1f), Rnd(fx, 15.0f, 21.0f), WHITE, ramp);
            if (Chance(fx, c, 1.8f)) Fumes(fx, Around(fx, c.at, s * 0.6f), 62.0f, 1, ramp);
            break;
        case Act::Gather:
            Gather(fx, c.at, 90.0f, ramp, Matter::Slime);
            Fumes(fx, c.at, 70.0f, 3, ramp, 0.8f);
            break;
        default: break;
    }
}

// ---- Tarantula: silk first, venom after. Threads, barbed hair, lime beads that drip off everything it touched. ----------
void Tarantula(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::TarantulaLime;
    const float s = c.size;
    const auto beads = [&](Vector2 at, float r, int count) {
        Drift(fx, S::Star4, at, count / 2, {4.0f, 10.0f, 0.0f, kTau, 0.0f, 1.0f, 0.6f, r, 1.0f, RampTone(ramp, 2), true});
        Throw(fx, at, count, Matter::Slime, ramp, {3.0f, r * 1.2f, 150.0f, 0.0f, kTau, r * 0.3f, 0.8f});
    };
    switch (c.act) {
        case Act::Hit:
            Silk(fx, c.at, s * 1.05f * c.power, 6);
            Blast(fx, c.at, s * 0.55f * c.power, ramp, {0.32f, 0.35f, 0.95f, 0.3f, 0.2f, 1}, 0.8f);
            beads(c.at, s * 0.6f, 6);
            break;
        case Act::Fly:
            if (Chance(fx, c, 14.0f)) Drift(fx, S::HairTuft, c.at, 1, {3.6f, 20.0f, c.angle + kPi, 1.2f, 0.0f, 1.5f, 0.5f, 5.0f, 5.0f});
            if (Chance(fx, c, 10.0f)) Throw(fx, c.at, 1, Matter::Slime, ramp, {2.4f, 20.0f, 30.0f, c.angle + kPi, 1.2f, 3.0f, 0.5f});
            break;
        case Act::Shot:
        case Act::Cast:
            Silk(fx, c.at, 58.0f, 5, c.angle, 0.8f);
            Throw(fx, c.at, 5, Matter::Slime, ramp, {3.0f, 150.0f, 110.0f, c.angle, 0.9f, 3.0f, 0.6f});
            break;
        case Act::Zone:  // Web Trap (the web itself is spun by the renderer)
            Silk(fx, c.at, s * 1.02f, 14);
            Front(fx, c.at, s * 0.98f, R::White, {0.34f, 0.1f, 0.55f, 0.0f, 0.4f, 1}, 0.0f, 0.0f, 0.16f);
            beads(c.at, s * 0.8f, 16);
            break;
        case Act::Cone: {  // Hair Flick: a kick, a rust-brown cloud, a thousand barbs that find skin
            const auto tufts = [&](int count, float speed) {
                Drift(fx, S::HairTuft, At(c.at, c.angle, s * 0.12f), count, {12.0f, s * speed, c.angle, c.spread * 0.85f, 0.0f, 2.7f, 0.8f, 10.0f, 7.0f});
            };
            Breath(fx, c.at, c.angle, c.spread * 0.95f, s, R::DilloClay, {0.8f, 0.0f, 0.62f, 0.0f, 0.75f, 1});
            for (int k = 0; k < 3; ++k) {
                Beat beat(fx, 0.08f * static_cast<float>(k));
                tufts(9, 2.4f - 0.3f * static_cast<float>(k));
                Fumes(fx, At(c.at, c.angle, s * (0.3f + 0.2f * static_cast<float>(k))), s * 0.34f, 2, R::DilloClay, 1.0f);
                Drift(fx, S::SoftGlow, At(c.at, c.angle, s * 0.15f), 12, {2.2f, s * 2.4f, c.angle, c.spread * 0.9f, 0.0f, 2.0f, 0.7f, 10.0f, 0.0f, Color{246, 222, 170, 255}, true});
            }
            Throw(fx, At(c.at, c.angle, s * 0.3f), 10, Matter::Slime, ramp, {3.0f, s * 1.3f, 130.0f, c.angle, c.spread * 0.8f, s * 0.15f, 0.8f});
            for (int i = 0; i < 8; ++i) {
                Beat beat(fx, Rnd(fx, 0.24f, 0.45f));
                Mark(fx, S::HairTuft, At(c.at, c.angle + Rnd(fx, -0.42f, 0.42f) * c.spread, s * Rnd(fx, 0.45f, 0.95f)), Rnd(fx, 7.0f, 10.0f), Rnd(fx, 0.0f, kTau), WHITE, 2.2f, VfxLayer::Under, 1.0f);
            }
            fx.Sound("beast/whoosh", c.at, 3, 0.5f, 0.1f);
            break;
        }
        case Act::Nova: {  // Silk Cocoon: three volleys of thread; what hangs in them starts to drip
            for (int v = 0; v < 3; ++v) {
                Beat beat(fx, 0.15f * static_cast<float>(v));
                Silk(fx, c.at, s * (0.8f + 0.12f * static_cast<float>(v)), 16);
                Front(fx, c.at, s * (0.72f + 0.16f * static_cast<float>(v)), R::White, {0.36f, 0.1f, 0.5f, 0.0f, 0.4f, 1}, 0.0f, 0.0f, 0.14f);
                if (v > 0) fx.Sound("beast/web", c.at, 3, 0.5f, 0.0f);
            }
            Blast(fx, c.at, s * 0.42f, ramp, {0.45f, 0.45f, 0.95f, 0.7f, 0.25f, 1}, 0.75f);
            Fumes(fx, c.at, s, 6, ramp, 1.6f);
            for (int i = 0; i < 8; ++i) {
                Beat beat(fx, 0.2f + 0.06f * static_cast<float>(i));
                Venom(fx, At(c.at, 2.4f * static_cast<float>(i), s * Rnd(fx, 0.35f, 0.88f)), s * Rnd(fx, 0.09f, 0.13f), ramp, 6);
            }
            for (int k = 0; k < 4; ++k) {
                Beat beat(fx, 0.25f + 0.1f * static_cast<float>(k));
                Skull(fx, At(c.at, kTau * static_cast<float>(k) / 4.0f + 0.5f, s * 0.55f), s * 0.12f, WHITE, ramp);
            }
            Beat last(fx, 0.62f);
            Skull(fx, c.at, s * 0.22f, WHITE, ramp);
            beads(c.at, s * 0.9f, 26);
            fx.Shake(0.12f);
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 92.0f, ramp, Matter::Slime);
            Silk(fx, c.at, 90.0f, 8);
            break;
        default: break;
    }
}

// ---- Poison Dart Frog: bright and tiny and deadly. Azure bursts with a wink of gold in every one of them. ---------------
void DartFrog(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::FrogAzure;
    const float s = c.size;
    const auto gold = [&](Vector2 at, float r, int count) { Drift(fx, S::Star4, at, count, {6.0f, 26.0f, 0.0f, kTau, 0.0f, 1.6f, 0.45f, r, 2.0f, Color{255, 224, 74, 255}, true}); };
    const auto pop = [&](Vector2 at, float size, int drops) {
        Blast(fx, at, size, ramp, {0.36f, 0.6f, 1.0f, 0.7f, 0.2f, 1}, 0.85f);
        Mark(fx, S::FrogSplat, at, size * 0.55f, Rnd(fx, 0.0f, kTau), WHITE, 0.45f, VfxLayer::Under, 1.08f);
        Throw(fx, at, drops, Matter::Slime, ramp, {3.6f, size * 3.0f, 220.0f, 0.0f, kTau, 4.0f, 0.75f});
        gold(at, size * 0.5f, 2);
    };
    switch (c.act) {
        case Act::Hit: pop(c.at, s * 0.75f * c.power, 7); break;
        case Act::Fly:
            if (Chance(fx, c, 20.0f)) Throw(fx, c.at, 1, Matter::Slime, ramp, {2.8f, 26.0f, 40.0f, c.angle + kPi, 1.2f, 3.0f, 0.5f});
            if (Chance(fx, c, 7.0f)) gold(c.at, 5.0f, 1);
            break;
        case Act::Shot:
        case Act::Cast:
            Flash(fx, c.at, 24.0f, ramp, 0.12f);
            Throw(fx, c.at, 4, Matter::Slime, ramp, {3.0f, 150.0f, 100.0f, c.angle, 0.8f, 3.0f, 0.5f});
            break;
        case Act::Bite: {  // Tongue Lash: there and back before you see it
            const Color flesh{236, 106, 128, 255};
            const Vector2 side = Scale(FromAngle(c.angle + kPi * 0.5f), 12.0f);
            std::vector<Vector2> tongue;
            for (int i = 0; i <= 10; ++i) {
                const float t = static_cast<float>(i) / 10.0f;
                tongue.push_back(Add(Lerp(c.from, c.at, t), Scale(side, std::sin(t * kTau) * (1.0f - t))));
            }
            fx.BoltPath(tongue, Color{122, 34, 66, 255}, 13.0f, 0.3f);
            fx.BoltPath(tongue, flesh, 7.5f, 0.3f);
            Beat beat(fx, 0.06f);
            pop(c.at, s * 1.35f, 14);
            Flash(fx, c.at, s * 1.5f, ramp, 0.16f);
            break;
        }
        case Act::Launch: pop(c.at, 44.0f, 8); Front(fx, c.at, 62.0f, ramp, {0.28f, 0.5f, 0.8f, 0.4f, 0.4f, 1}, 0.0f, 0.0f, 0.3f); break;
        case Act::Dash:
            if (Chance(fx, c, 24.0f)) Streak(fx, At(c.at, c.angle, 14.0f), At(c.at, c.angle + kPi, 62.0f), Rnd(fx, 8.0f, 13.0f), ramp, {0.26f, 0.65f, 0.9f, 0.4f, 0.25f, 1});
            if (Chance(fx, c, 20.0f)) Throw(fx, c.at, 1, Matter::Slime, ramp, {3.4f, 30.0f, 40.0f, 0.0f, kTau, 6.0f, 0.6f});
            break;
        case Act::Land:
            pop(c.at, s * 0.7f, 18);
            Front(fx, c.at, s * 1.0f, ramp, {0.4f, 0.55f, 0.95f, 0.7f, 0.35f, 1}, 0.0f, 0.0f, 0.42f);
            for (int i = 0; i < 6; ++i) {
                Beat beat(fx, 0.06f + 0.025f * static_cast<float>(i));
                pop(At(c.at, kTau * static_cast<float>(i) / 6.0f + 0.3f, s * Rnd(fx, 0.6f, 0.85f)), s * 0.2f, 4);
            }
            break;
        case Act::Pulse: {  // Skin Secretion: three waves of colour thrown off the skin
            Dome(fx, c.at, 46.0f, ramp, {0.9f, 0.7f, 0.75f, 0.6f, 0.3f, 2});
            fx.Sound("beast/croak", c.at, 4, 0.6f, 0.1f);
            for (int w = 0; w < 3; ++w) {
                Beat beat(fx, 0.14f * static_cast<float>(w));
                Front(fx, c.at, s * (0.62f + 0.2f * static_cast<float>(w)), ramp, {0.42f, 0.55f, 0.95f - 0.12f * static_cast<float>(w), 0.6f, 0.4f, 1}, 0.0f, 0.0f, 0.4f);
                Drift(fx, S::FrogDrop, c.at, 12, {6.5f, s * 2.4f, 0.0f, kTau, 0.0f, 2.8f, 0.45f, 8.0f});
                Throw(fx, c.at, 12, Matter::Slime, ramp, {3.8f, s * 1.5f, 230.0f, 0.0f, kTau, 10.0f, 0.8f});
                gold(c.at, 26.0f, 3);
                fx.Sound("beast/spit", c.at, 3, 0.45f, 0.0f);
            }
            const float turn = Rnd(fx, 0.0f, kTau);
            for (int i = 0; i < 12; ++i) {
                Beat beat(fx, 0.24f + Rnd(fx, 0.0f, 0.36f));
                pop(At(c.at, turn + kTau * static_cast<float>(i) / 12.0f, s * Rnd(fx, 0.45f, 0.95f)), s * Rnd(fx, 0.12f, 0.19f), 3);
            }
            Beat mist(fx, 0.2f);
            Fumes(fx, c.at, s, 5, ramp);
            break;
        }
        case Act::Zone:  // Toxic Monsoon: the sky over it turns; the rain is FrogRainTick and the renderer
            Decal(fx, S::SoftGlow, c.at, s * 1.15f, 0.0f, Color{14, 18, 44, 255}, c.time, 0.26f);
            Front(fx, c.at, s * 1.0f, ramp, {0.5f, 0.55f, 0.9f, 0.8f, 0.4f, 1}, 0.0f, 0.0f, 0.4f);
            pop(c.at, s * 0.34f, 22);
            Fumes(fx, c.at, s, 7, ramp, 1.8f);
            for (int k = 0; k < 3; ++k) {
                Beat beat(fx, 0.15f + 0.15f * static_cast<float>(k));
                Skull(fx, Around(fx, c.at, s * 0.5f, 0.1f), s * 0.14f, Color{170, 200, 255, 255}, ramp);
            }
            break;
        case Act::Gather:
            Gather(fx, c.at, 88.0f, ramp, Matter::Slime);
            gold(c.at, 60.0f, 8);
            break;
        default: break;
    }
}

// ---- Komodo Dragon: a dirty mouth. Slow gas, heavy drool, wounds that yellow at the edges. ------------------------------
void Komodo(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::KomodoRot;
    const float s = c.size;
    const auto snap = [&](Vector2 at, float a, float size, float life) {
        Mark(fx, S::KomodoJaw, At(at, a, -size * 0.3f), size, a, WHITE, life, VfxLayer::Over, 0.74f);
        Mark(fx, S::BiteMarks, at, size * 0.68f, a + kPi * 0.5f, RampTone(ramp, 2), life * 3.5f, VfxLayer::Under, 1.0f);
        Throw(fx, at, 7, Matter::Slime, ramp, {3.8f, size * 4.2f, 190.0f, a, 2.6f, 4.0f, 0.8f});
    };
    switch (c.act) {
        case Act::Hit:
            Jaws(fx, c.at, c.angle, s * 1.2f * c.power, ramp, {0.3f, 0.2f, 1.0f, 0.2f, 0.45f, 2});
            Throw(fx, c.at, 8, Matter::Slime, ramp, {3.8f, 80.0f, 120.0f, kPi * 0.5f, 2.4f, 6.0f, 0.9f});  // it drools
            Fumes(fx, c.at, s * 0.9f, 2, ramp, 1.0f);
            break;
        case Act::Launch:
            Fumes(fx, At(c.at, c.angle + kPi, 18.0f), 64.0f, 3, ramp);
            Throw(fx, c.at, 9, Matter::Slime, ramp, {4.0f, 160.0f, 180.0f, c.angle + kPi, 1.4f, 8.0f, 0.8f});
            break;
        case Act::Dash:  // Dragon Lunge: its breath hangs where it was
            if (Chance(fx, c, 22.0f)) Cloud(fx, At(c.at, c.angle + kPi, 16.0f), Rnd(fx, 18.0f, 28.0f), ramp, {1.0f, 0.12f, 0.7f, 0.0f, 0.55f, 1}, Scale(FromAngle(c.angle + kPi), 24.0f));
            if (Chance(fx, c, 22.0f)) Streak(fx, At(c.at, c.angle, 26.0f), At(c.at, c.angle + kPi, 66.0f), Rnd(fx, 12.0f, 19.0f), ramp, {0.3f, 0.3f, 0.85f, 0.2f, 0.5f, 1});
            if (Chance(fx, c, 22.0f)) Throw(fx, c.at, 1, Matter::Slime, ramp, {3.8f, 40.0f, 60.0f, 0.0f, kTau, 8.0f, 0.7f});
            break;
        case Act::RunDown: Venom(fx, c.at, 34.0f, ramp, 8); break;
        case Act::Land:
            snap(c.at, c.angle, std::min(52.0f, s * 0.55f), 0.36f);
            Venom(fx, c.at, s * 0.62f, ramp, 16);
            Trace(fx, c.at, s * 0.55f, ramp, 2.4f);
            Fumes(fx, c.at, s * 0.9f, 4, ramp);
            break;
        case Act::Bite: {  // Venom Tear: it does not bite clean, it pulls
            Streak(fx, c.from, c.at, 18.0f, ramp, {0.28f, 0.3f, 0.85f, 0.2f, 0.5f, 1});
            snap(c.at, c.angle, s * 1.15f, 0.4f);
            Beat beat(fx, 0.12f);
            for (int k = 0; k < 2; ++k) Claws(fx, At(c.at, c.angle + kPi, s * 0.9f), c.angle, 1.2f, s * (1.9f - 0.3f * static_cast<float>(k)), ramp, 3, k == 1, {0.4f, 0.3f, 1.0f, 0.3f, 0.5f, 2}, 0.5f);
            Venom(fx, c.at, s * 1.2f, ramp, 18);
            Fumes(fx, c.at, s * 1.7f, 5, ramp, 1.8f);
            break;
        }
        case Act::Cone: {  // Tail Lash: a heavy sweep, the rot it stirs up rolling after it
            const bool left = fx.RandomUnit() < 0.5f;
            Claws(fx, c.at, c.angle, c.spread * 1.02f, s * 0.98f, ramp, 1, left, {0.46f, 0.2f, 1.0f, 0.2f, 0.55f, 2}, 0.95f);
            for (int i = 0; i < 6; ++i) {
                const float rel = (static_cast<float>(left ? i : 5 - i) / 5.0f - 0.5f) * 0.9f, a = c.angle + rel * c.spread;
                Beat beat(fx, 0.04f * static_cast<float>(i));
                Cloud(fx, At(c.at, a, s * 0.62f), s * Rnd(fx, 0.2f, 0.28f), ramp, {1.3f, 0.12f, 0.72f, 0.0f, 0.6f, 1}, Scale(FromAngle(a), s * 0.5f));
                Throw(fx, At(c.at, a, s * 0.62f), 4, Matter::Slime, ramp, {4.0f, s * 1.3f, 180.0f, a, 1.2f, 5.0f, 0.8f});
            }
            break;
        }
        case Act::Nova: {  // Primal Frenzy: nine snaps outwards, the kill in the middle, the life of it running back
            Decal(fx, S::SoftGlow, c.at, s * 1.05f, 0.0f, Color{30, 34, 12, 255}, 3.0f, 0.42f);
            Trace(fx, c.at, s * 0.62f, ramp, 4.4f);
            Fumes(fx, c.at, s, 8, ramp, 1.8f);
            fx.Sound("beast/hiss", c.at, 5, 0.8f, 0.1f);
            const float turn = Rnd(fx, 0.0f, kTau);
            for (int i = 0; i < 9; ++i) {
                const float a = turn + static_cast<float>(i) * kTau * 0.382f;
                const Vector2 p = At(c.at, a, s * (0.3f + 0.55f * static_cast<float>(i) / 8.0f));
                Beat beat(fx, 0.06f + 0.085f * static_cast<float>(i));
                snap(p, a, s * Rnd(fx, 0.17f, 0.21f), 0.32f);
                Venom(fx, p, s * 0.15f, ramp, 5);
                if (i % 3 == 1) Skull(fx, p, s * 0.11f, Color{210, 230, 150, 255}, ramp);
                fx.Sound("beast/bite", p, 4, 0.55f, 0.0f);
            }
            {
                Beat kill(fx, 0.9f);
                for (int k = 0; k < 4; ++k) {
                    const float a = turn + kPi * 0.25f + kTau * static_cast<float>(k) / 4.0f;
                    Mark(fx, S::KomodoJaw, At(c.at, a, s * 0.5f), s * 0.3f, a + kPi, WHITE, 0.42f, VfxLayer::Over, 0.72f);
                    Claws(fx, At(c.at, a, s * 0.95f), a + kPi, 1.2f, s * 0.8f, ramp, 3, k % 2 == 0, {0.36f, 0.25f, 0.95f, 0.3f, 0.5f, 2}, 0.5f);
                }
                Blast(fx, c.at, s * 0.62f, ramp, {0.55f, 0.35f, 1.0f, 0.8f, 0.3f, 1}, 0.85f);
                Front(fx, c.at, s * 1.05f, ramp, {0.55f, 0.25f, 0.9f, 0.4f, 0.55f, 1}, 0.0f, 0.0f, 0.5f);
                Throw(fx, c.at, 36, Matter::Slime, ramp, {5.6f, s * 1.5f, 340.0f, 0.0f, kTau, 12.0f, 1.1f, true});
                Skull(fx, c.at, s * 0.26f, Color{210, 230, 150, 255}, ramp);
                Fumes(fx, c.at, s * 1.1f, 8, ramp, 2.0f);
                fx.Sound("beast/impact_heavy", c.at, 5, 0.9f, 0.0f);
                fx.Sound("beast/bite", c.at, 5, 0.9f, 0.0f);
            }
            Beat drain(fx, 1.05f);  // Primal Frenzy heals: what it took flows back into it
            VfxSpec d;
            d.sprite = S::SoftGlow;
            d.blend = VfxBlend::Additive;
            d.color0 = Color{230, 255, 140, 255};
            d.color1 = RampTone(ramp, 2);
            d.color2 = Color{120, 200, 80, 255};
            d.alpha0 = 0.85f;
            d.alpha1 = 0.75f;
            d.alpha2 = 0.0f;
            d.sizeMin = 4.0f;
            d.sizeMax = 7.0f;
            d.drag = 0.6f;
            d.lifeMin = d.lifeMax = 0.5f;
            d.spread = 0.1f;
            for (int k = 0; k < 24; ++k) {
                const float a = kTau * static_cast<float>(k) / 24.0f + Rnd(fx, -0.15f, 0.15f), far = s * Rnd(fx, 0.6f, 0.95f);
                d.speedMin = d.speedMax = far / 0.5f * 0.9f;
                fx.Emit(d, At(c.at, a, far), 1, a + kPi);
            }
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 92.0f, ramp, Matter::Slime);
            Fumes(fx, c.at, 78.0f, 4, ramp, 1.0f);
            break;
        default: break;
    }
}
}  // namespace elymon::vfx::art

namespace elymon::vfx {
using namespace math;

void HairFlickHit(EffectsSystem& fx, Vector2 at, float angle, float size) {
    for (int k = 0; k < 3; ++k) {
        kit::Mark(fx, VfxSprite::HairTuft, kit::Around(fx, at, size * 0.4f), size * kit::Rnd(fx, 0.3f, 0.4f), angle + kit::Rnd(fx, -0.6f, 0.6f), WHITE, 0.8f, VfxLayer::Over, 1.0f);
    }
    kit::Cloud(fx, at, size * 0.7f, VfxRamp::DilloClay, {0.7f, 0.0f, 0.6f, 0.0f, 0.6f, 2});
    kit::Throw(fx, at, 4, kit::Matter::Slime, VfxRamp::TarantulaLime, {3.0f, 90.0f, 140.0f, angle, kTau, 4.0f, 0.7f});
}

void WebTravel(EffectsSystem& fx, Vector2 at, Vector2 velocity, float dt, float& accumulator) {
    accumulator += 18.0f * dt;
    const float back = std::atan2(velocity.y, velocity.x) + kPi;
    while (accumulator >= 1.0f) {
        accumulator -= 1.0f;
        kit::Streak(fx, at, kit::At(at, back + kit::Rnd(fx, -0.35f, 0.35f), kit::Rnd(fx, 30.0f, 56.0f)), 2.6f, VfxRamp::White, {0.26f, 0.1f, 0.8f, 0.0f, 0.1f, 1});
        if (fx.RandomUnit() < 0.4f) kit::Throw(fx, at, 1, kit::Matter::Slime, VfxRamp::TarantulaLime, {2.6f, 20.0f, 40.0f, back, 1.4f, 3.0f, 0.5f});
    }
}

void WebHit(EffectsSystem& fx, Vector2 at) {
    for (int i = 0; i < 10; ++i) {
        const float a = kTau * static_cast<float>(i) / 10.0f + kit::Rnd(fx, -0.15f, 0.15f);
        kit::Streak(fx, kit::At(at, a, 5.0f), kit::At(at, a, kit::Rnd(fx, 32.0f, 54.0f)), 3.0f, VfxRamp::White, {0.4f, 0.1f, 0.95f, 0.0f, 0.1f, 2});
    }
    kit::Blast(fx, at, 24.0f, VfxRamp::TarantulaLime, {0.32f, 0.35f, 0.95f, 0.3f, 0.2f, 1}, 0.8f);
    fx.Sound("beast/web", at, 2, 0.5f, 0.06f);
}

void WebZoneTick(EffectsSystem& fx, Vector2 at, float radius, float fade, float dt, float& accumulator) {
    if (fade <= 0.05f) return;
    accumulator += dt * (2.0f + radius * 0.03f) * fade;  // beads swell on the silk, glint, and drip
    while (accumulator >= 1.0f) {
        accumulator -= 1.0f;
        const Vector2 p = kit::Around(fx, at, radius * 0.9f, 0.2f);
        kit::Throw(fx, p, 2, kit::Matter::Slime, VfxRamp::TarantulaLime, {3.0f, 14.0f, 40.0f, 0.0f, kTau, 0.0f, 0.6f});
        kit::Drift(fx, VfxSprite::Star4, p, 1, {4.4f, 4.0f, 0.0f, kTau, 0.0f, 1.0f, 0.4f, 12.0f, 1.0f, Color{220, 255, 160, 255}, true});
        if (fx.RandomUnit() < 0.25f) kit::Haze(fx, p, 40.0f, 1, VfxRamp::TarantulaLime, 0.35f);
    }
}

void SilkCocoon(EffectsSystem& fx, Vector2 at, float targetRadius, float life) {
    const float r = std::max(16.0f, targetRadius * 1.15f);
    kit::Mark(fx, VfxSprite::SilkWrap, at, r, 0.0f, WHITE, std::max(0.5f, life), VfxLayer::Over, 1.0f);
    for (int i = 0; i < 8; ++i) {
        const float a = kTau * static_cast<float>(i) / 8.0f;
        kit::Streak(fx, kit::At(at, a, r * 2.4f), kit::At(at, a, r * 0.6f), 3.0f, VfxRamp::White, {0.36f, 0.1f, 0.95f, 0.0f, 0.1f, 2});
    }
}

// ---- Toxic Monsoon schedule, shared with the renderer --------------------------------------------------------------------

namespace {
float Hash01(int a, int b) {
    std::uint32_t h = static_cast<std::uint32_t>(a) * 374761393u + static_cast<std::uint32_t>(b) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return static_cast<float>(h & 0xFFFFFFu) / static_cast<float>(0xFFFFFF);
}
}  // namespace

int FrogRain::Count(float radius) { return std::clamp(static_cast<int>(radius / 9.0f), 14, 30); }
float FrogRain::Period(int drop) { return 0.55f + 0.35f * Hash01(drop, 11); }
float FrogRain::Offset(int drop) { return Period(drop) * Hash01(drop, 29); }
float FrogRain::Seed(Vector2 center) { return std::fmod(std::fabs(center.x * 0.013f + center.y * 0.029f), 97.0f); }

Vector2 FrogRain::Spot(Vector2 center, float radius, int drop, int cycle) {
    const int seed = static_cast<int>(Seed(center) * 1000.0f);
    const float a = kTau * Hash01(drop * 131 + seed, cycle * 7 + 3);
    const float d = radius * 0.9f * std::sqrt(Hash01(drop * 71 + seed, cycle * 13 + 5));
    return Add(center, Scale(FromAngle(a), d));
}

void FrogRainTick(EffectsSystem& fx, Vector2 at, float radius, float age, float dt, float duration) {
    const int count = FrogRain::Count(radius);
    for (int k = 0; k < count; ++k) {
        const float period = FrogRain::Period(k);
        const float offset = FrogRain::Offset(k) + FrogRain::kStart;
        // Landing times: offset + n * period. Did one fall inside (age - dt, age]?
        const float n = std::floor((age - offset) / period);
        if (n < 0.0f) continue;
        const float landing = offset + n * period;
        if (landing <= age - dt || landing > duration - 0.35f) continue;
        const Vector2 spot = FrogRain::Spot(at, radius, k, static_cast<int>(n));
        kit::Blast(fx, spot, 17.0f, VfxRamp::FrogAzure, {0.28f, 0.6f, 0.95f, 0.3f, 0.2f, 1}, 0.8f);
        kit::Throw(fx, spot, 4, kit::Matter::Slime, VfxRamp::FrogAzure, {3.0f, 60.0f, 190.0f, 0.0f, kTau, 2.0f, 0.5f});
        kit::Haze(fx, spot, 34.0f, 1, VfxRamp::FrogAzure, 0.45f);
        if (Hash01(k, static_cast<int>(n)) < 0.25f) kit::Drift(fx, VfxSprite::Star4, spot, 1, {5.5f, 4.0f, 0.0f, kTau, 0.0f, 1.0f, 0.35f, 6.0f, 1.0f, Color{255, 224, 74, 255}, true});
        fx.Sound("beast/spit", spot, 1, 0.22f, 0.1f);
        if (Hash01(k + 7, static_cast<int>(n) + 3) < 0.07f) {
            kit::Travel(fx, VfxSprite::DeathSkull, spot, 15.0f, -kPi * 0.5f, 60.0f, 0.6f, 1.3f, false, Color{170, 200, 255, 255}, VfxLayer::Over, VfxBlend::Alpha, 0.92f, 1.35f);
        }
    }
}
}  // namespace elymon::vfx
