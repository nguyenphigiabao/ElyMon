#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BeastArt.h"

// Ice Base Pets: the owl is light and sharp, the fox is powder snow, the bear breaks glaciers, the leopard is
// thin moonlit cuts, the reindeer carries the northern lights. No ice ever stands up out of the ground like a stake:
// it bursts, flies, falls and lies still (owner, 2026-12-22).
namespace elymon::vfx::art {
using namespace math;
using namespace kit;
using S = VfxSprite;
using R = VfxRamp;

namespace {
// Snow thrown up in puffs, then flakes settling.
void Powder(EffectsSystem& fx, Vector2 at, float size, int puffs, float angle = 0.0f, float spread = kTau) {
    for (int i = 0; i < puffs; ++i) {
        const float a = angle + (static_cast<float>(i) / static_cast<float>(std::max(1, puffs)) - 0.5f) * spread + Rnd(fx, -0.3f, 0.3f);
        Cloud(fx, At(at, a, size * Rnd(fx, 0.1f, 0.45f)), size * Rnd(fx, 0.4f, 0.6f), R::Snow, {Rnd(fx, 0.55f, 0.9f), 0.05f, 0.92f, 0.0f, 0.55f, 1}, Scale(FromAngle(a), size * Rnd(fx, 0.8f, 1.6f)));
    }
    Throw(fx, at, puffs * 5, Matter::Snow, R::Snow, {4.4f, size * 2.0f, 150.0f, angle, spread, size * 0.2f, 1.2f});
}

void Frozen(EffectsSystem& fx, Vector2 at) {
    fx.Sound("ice/shard_hit", at, 3, 0.7f, 0.08f);
    fx.Sound("ice/fracture_freeze", at, 3, 0.45f, 0.1f);
}
}  // namespace

// ---- Snowy Owl: light and sharp. Thin frost carried on quiet wings; its flower opens in light and flies apart. ----------
void SnowyOwl(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::OwlFrost;
    const float s = c.size;
    const auto feathers = [&](Vector2 at, int count, float size, float speed, float angle, float spread, float life) {
        Drift(fx, S::IceFeather, at, count, {size, speed, angle, spread, 14.0f, 2.4f, life, 8.0f, speed > 160.0f ? 0.0f : 3.0f});
    };
    const auto splinters = [&](Vector2 at, int count, float speed, float angle, float spread) {
        Drift(fx, S::IceShard, at, count, {5.0f, speed, angle, spread, 0.0f, 3.0f, 0.42f, 4.0f});
    };
    switch (c.act) {
        case Act::Shot:
        case Act::Cast: {
            const bool big = c.act == Act::Cast;
            Streak(fx, At(c.at, c.angle, -12.0f), At(c.at, c.angle, big ? 74.0f : 40.0f), big ? 9.0f : 5.0f, ramp, {0.2f, 0.75f, 1.0f, 0.4f, 0.1f, 2});
            splinters(c.at, big ? 7 : 3, big ? 260.0f : 150.0f, c.angle, 0.8f);
            if (big) feathers(c.at, 3, 6.0f, 60.0f, c.angle + kPi, 1.6f, 0.7f);
            break;
        }
        case Act::Fly:
            if (Chance(fx, c, c.power > 1.0f ? 30.0f : 15.0f)) Motes(fx, c.at, 4.0f, 1, ramp, 2.2f, -20.0f);
            if (Chance(fx, c, c.power > 1.0f ? 14.0f : 5.0f)) Streak(fx, c.at, At(c.at, c.angle + kPi + Rnd(fx, -0.2f, 0.2f), Rnd(fx, 26.0f, 48.0f)), 3.0f, ramp, {0.22f, 0.7f, 0.8f, 0.2f, 0.1f, 1});
            break;
        case Act::Hit: {
            const bool big = c.power > 1.0f;
            Flash(fx, c.at, big ? 46.0f : 22.0f, ramp, 0.16f);
            Blast(fx, c.at, big ? 34.0f : 17.0f, ramp, {0.3f, 0.55f, 1.0f, 0.5f, 0.3f, 2}, 1.0f);
            Throw(fx, c.at, big ? 12 : 4, Matter::Ice, ramp, {big ? 5.0f : 3.4f, big ? 190.0f : 120.0f, big ? 230.0f : 150.0f, 0.0f, kTau, 3.0f, 1.3f});
            splinters(c.at, big ? 8 : 3, big ? 300.0f : 170.0f, 0.0f, kTau);
            if (big) Trace(fx, c.at, 34.0f, ramp, 2.2f);
            break;
        }
        case Act::Cone:  // Frost Wind: one beat of the wings; what it carries cuts
            Breath(fx, c.at, c.angle, c.spread, s, ramp, {0.5f, 0.45f, 0.7f, 0.5f, 0.6f, 1});
            for (int w = 0; w < 3; ++w) {
                Beat beat(fx, 0.06f * static_cast<float>(w));
                Drift(fx, S::IceWind, At(c.at, c.angle, s * 0.14f), 7, {s * 0.085f, s * 2.6f, c.angle, c.spread * 0.9f, 0.0f, 3.0f, 0.4f, 10.0f});
                splinters(At(c.at, c.angle, s * 0.18f), 9, s * 3.0f, c.angle, c.spread * 0.95f);
                feathers(At(c.at, c.angle, s * 0.16f), 3, 7.0f, s * 2.0f, c.angle, c.spread * 0.8f, 0.6f);
            }
            {
                Beat beat(fx, 0.1f);
                Front(fx, c.at, s * 1.02f, ramp, {0.34f, 0.55f, 0.9f, 0.5f, 0.3f, 2}, c.angle, c.spread, 0.24f);
            }
            for (float rel : {-0.34f, 0.0f, 0.34f}) Trace(fx, At(c.at, c.angle + rel * c.spread, s * 0.7f), s * 0.2f, ramp, 2.4f);
            break;
        case Act::Zone:  // Frozen Field: frost runs out over the ground
            Front(fx, c.at, s * 1.0f, ramp, {0.5f, 0.45f, 0.9f, 0.5f, 0.35f, 1}, 0.0f, 0.0f, 0.34f);
            splinters(c.at, 10, s * 2.0f, 0.0f, kTau);
            break;
        case Act::Tick:
            if (Chance(fx, c, 9.0f)) Drift(fx, S::IceSnow, Around(fx, c.at, s * 0.9f), 1, {4.4f, 14.0f, 0.0f, kTau, -14.0f, 1.0f, 1.1f, 4.0f, 2.0f});
            if (Chance(fx, c, 4.0f)) {
                const Vector2 p = Around(fx, c.at, s * 0.9f);
                Blast(fx, p, Rnd(fx, 9.0f, 15.0f), ramp, {0.3f, 0.5f, 0.9f, 0.2f, 0.3f, 1}, 0.9f);
                Throw(fx, p, 2, Matter::Ice, ramp, {3.4f, 50.0f, 150.0f, 0.0f, kTau, 2.0f, 0.9f});
            }
            if (Chance(fx, c, 4.0f)) Haze(fx, Around(fx, c.at, s * 0.6f), s * 0.5f, 1, R::Snow, 0.3f);
            break;
        case Act::Land:  // the field snaps
            Front(fx, c.at, s * 1.02f, ramp, {0.36f, 0.5f, 1.0f, 0.6f, 0.3f, 1}, 0.0f, 0.0f, 0.36f);
            for (int i = 0; i < 8; ++i) {
                const Vector2 p = At(c.at, 2.4f * static_cast<float>(i), s * Rnd(fx, 0.25f, 0.88f));
                Beat beat(fx, 0.015f * static_cast<float>(i));
                Blast(fx, p, s * Rnd(fx, 0.14f, 0.2f), ramp, {0.32f, 0.5f, 1.0f, 0.4f, 0.3f, 2}, 0.95f);
                Throw(fx, p, 4, Matter::Ice, ramp, {4.8f, 130.0f, 230.0f, 0.0f, kTau, 4.0f, 1.4f});
            }
            break;
        case Act::Nova: {  // Glacial Bloom: eight petals of frost light, six inside them; then the flower bursts
            const float turn = Rnd(fx, 0.0f, kTau);
            for (int ring = 0; ring < 2; ++ring) {
                const int petals = ring == 0 ? 8 : 6;
                for (int i = 0; i < petals; ++i) {
                    const float a = turn + kTau * (static_cast<float>(i) + 0.5f * static_cast<float>(ring)) / static_cast<float>(petals);
                    Beat beat(fx, 0.05f * static_cast<float>(ring) + 0.012f * static_cast<float>(i % 3));
                    Jet(fx, At(c.at, a, s * 0.06f), a, s * (ring == 0 ? 1.0f : 0.62f), s * (ring == 0 ? 0.24f : 0.19f), ring == 0 ? ramp : R::FoxSnow, {0.6f, 0.6f, 0.95f, 0.5f, 0.12f, 1}, 0.3f);
                }
            }
            Flash(fx, c.at, s * 0.8f, ramp, 0.22f);
            fx.Shake(0.16f);
            {
                Beat burst(fx, 0.24f);
                Blast(fx, c.at, s * 0.55f, ramp, {0.42f, 0.5f, 1.0f, 0.8f, 0.3f, 2}, 0.95f);
                Front(fx, c.at, s * 1.05f, ramp, {0.44f, 0.5f, 0.95f, 0.7f, 0.3f, 1}, 0.0f, 0.0f, 0.36f);
                splinters(c.at, 34, s * 3.0f, 0.0f, kTau);
                Throw(fx, c.at, 34, Matter::Ice, ramp, {6.0f, s * 1.7f, 340.0f, 0.0f, kTau, 12.0f, 2.0f, true});
                feathers(c.at, 12, 8.0f, s * 1.1f, 0.0f, kTau, 1.2f);
                fx.Shake(0.12f);
            }
            for (int i = 0; i < 9; ++i) {
                Beat beat(fx, 0.3f + 0.04f * static_cast<float>(i));
                const Vector2 p = At(c.at, turn + 2.4f * static_cast<float>(i), s * Rnd(fx, 0.5f, 0.92f));
                Blast(fx, p, s * Rnd(fx, 0.13f, 0.19f), ramp, {0.34f, 0.5f, 1.0f, 0.4f, 0.3f, 2}, 0.95f);
                Throw(fx, p, 4, Matter::Ice, ramp, {5.0f, 110.0f, 230.0f, 0.0f, kTau, 4.0f, 1.6f});
            }
            Beat settle(fx, 0.5f);
            Drift(fx, S::IceSnow, c.at, 34, {4.2f, 26.0f, 0.0f, kTau, 22.0f, 0.8f, 1.5f, s * 0.95f, 2.0f});
            Haze(fx, c.at, s, 8, R::Snow, 0.4f);
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 88.0f, ramp, Matter::Snow);
            feathers(c.at, 6, 6.5f, 50.0f, -kPi * 0.5f, 2.6f, 0.6f);
            break;
        default: break;
    }
}

// ---- Arctic Fox: powder snow. It dives into it, disappears in it, and the sky falls with it. ----------------------------
void ArcticFox(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::FoxSnow;
    const float s = c.size;
    // A lump of ice and snow comes down out of the sky and bursts.
    const auto snowfall = [&](Vector2 at, float size) {
        VfxField f;
        f.shape = FieldShape::Comet;
        f.ramp = ramp;
        f.position = At(at, -kPi * 0.5f - 0.35f, 300.0f);
        f.size = size * 0.42f;
        f.aspect = 2.6f;
        f.rotation = kPi * 0.5f - 0.35f;
        f.velocity = Scale(FromAngle(f.rotation), 300.0f / 0.2f);
        f.drag = 0.0f;
        f.life = 0.21f;
        f.glow = 0.6f;
        f.layer = 3;
        fx.Field(f);
        Beat beat(fx, 0.2f);
        Blast(fx, at, size, ramp, {0.4f, 0.35f, 1.0f, 0.5f, 0.6f, 2}, 0.75f);
        Powder(fx, at, size * 0.8f, 2);
        Throw(fx, at, 6, Matter::Ice, ramp, {5.0f, size * 3.4f, 220.0f, 0.0f, kTau, 4.0f, 1.3f});
        Trace(fx, at, size * 0.8f, ramp, 2.6f);
    };
    switch (c.act) {
        case Act::Hit:
            Jaws(fx, c.at, c.angle, s * 1.05f * c.power, ramp, {0.24f, 0.4f, 1.0f, 0.3f, 0.45f, 2});
            Powder(fx, c.at, s * 0.8f, 2, c.angle, 2.2f);
            Throw(fx, c.at, 4, Matter::Ice, ramp, {4.0f, 130.0f, 150.0f, c.angle, 2.0f, 3.0f, 0.9f});
            break;
        case Act::Launch:
            Powder(fx, c.at, c.ult ? 88.0f : 60.0f, c.ult ? 5 : 3, c.angle + kPi, 2.2f);
            Front(fx, c.at, c.ult ? 100.0f : 64.0f, ramp, {0.36f, 0.3f, 0.8f, 0.3f, 0.5f, 1}, c.angle + kPi, 2.4f, 0.4f);
            if (c.ult) Trace(fx, c.at, 56.0f, ramp, 2.2f);
            break;
        case Act::Dash:  // a comet of snow; it leaves a white road under itself
            if (Chance(fx, c, c.ult ? 30.0f : 22.0f)) Streak(fx, At(c.at, c.angle, 22.0f), At(c.at, c.angle + kPi, c.ult ? 120.0f : 70.0f), Rnd(fx, 14.0f, c.ult ? 30.0f : 20.0f), ramp, {0.32f, 0.35f, 0.95f, 0.4f, 0.6f, 1});
            if (Chance(fx, c, 26.0f)) Powder(fx, At(c.at, c.angle + kPi, 20.0f), 34.0f, 1, c.angle + kPi, 1.0f);
            if (Chance(fx, c, 16.0f)) Trace(fx, c.at, Rnd(fx, 20.0f, 32.0f), ramp, 2.0f);
            Motes(fx, c.at, 16.0f, 1, ramp, 2.6f, 10.0f);
            break;
        case Act::Land:  // head first into the snow: it goes up like water and comes down slowly
            Blast(fx, c.at, s * 0.7f, ramp, {0.45f, 0.3f, 1.0f, 0.5f, 0.55f, 1}, 0.55f);
            Powder(fx, c.at, s * 0.7f, c.ult ? 8 : 5);
            Front(fx, c.at, s * 1.0f, ramp, {0.45f, 0.3f, 0.85f, 0.4f, 0.6f, 1}, 0.0f, 0.0f, 0.4f);
            Throw(fx, c.at, c.ult ? 26 : 12, Matter::Ice, ramp, {5.5f, s * 1.9f, 270.0f, 0.0f, kTau, 8.0f, 1.8f, c.ult});
            Trace(fx, c.at, s * 0.95f, ramp, c.ult ? 4.5f : 2.6f);
            Frozen(fx, c.at);
            if (!c.ult) break;
            fx.Shake(0.26f);
            fx.Sound("beast/impact_heavy", c.at, 5, 0.9f, 0.0f);
            for (int i = 0; i < 9; ++i) {  // Frostfall: the snow it threw up comes back down as ice
                Beat beat(fx, 0.12f + 0.07f * static_cast<float>(i));
                const Vector2 p = At(c.at, 2.4f * static_cast<float>(i) + 0.7f, s * (0.4f + 0.55f * std::sqrt(static_cast<float>(i) / 8.0f)));
                snowfall(p, s * Rnd(fx, 0.17f, 0.24f));
                if (i % 3 == 1) { Beat hit(fx, 0.2f); fx.Sound("ice/shard_hit", p, 3, 0.5f, 0.0f); fx.Shake(0.04f); }
            }
            {
                Beat settle(fx, 0.55f);
                Drift(fx, S::IceSnow, c.at, 40, {4.0f, 26.0f, 0.0f, kTau, 26.0f, 0.8f, 1.6f, s * 0.95f, 2.0f});
                Haze(fx, c.at, s, 8, R::Snow, 0.4f);
            }
            break;
        case Act::Cone:  // Blizzard Tail: one thick sweep of the brush, the drift it lifts blown down the fan
            Claws(fx, c.at, c.angle, c.spread * 1.05f, s * 0.95f, ramp, 1, fx.RandomUnit() < 0.5f, {0.45f, 0.35f, 1.0f, 0.4f, 0.5f, 2}, 0.95f);
            Breath(fx, c.at, c.angle, c.spread, s, ramp, {0.55f, 0.25f, 0.8f, 0.3f, 0.7f, 1});
            for (int i = 0; i < 5; ++i) {
                Beat beat(fx, 0.04f * static_cast<float>(i));
                Powder(fx, At(c.at, c.angle + (static_cast<float>(i) / 4.0f - 0.5f) * c.spread * 0.85f, s * 0.62f), s * 0.2f, 1, c.angle, 1.4f);
            }
            Drift(fx, S::IceSnow, At(c.at, c.angle, s * 0.25f), 24, {4.6f, s * 1.9f, c.angle, c.spread, 0.0f, 2.0f, 0.8f, 14.0f, 5.0f});
            Throw(fx, At(c.at, c.angle, s * 0.4f), 10, Matter::Ice, ramp, {4.4f, s * 1.0f, 170.0f, c.angle, c.spread, s * 0.2f, 1.2f});
            for (float rel : {-0.3f, 0.05f, 0.34f}) Trace(fx, At(c.at, c.angle + rel * c.spread, s * 0.66f), s * 0.2f, ramp, 2.4f);
            break;
        case Act::Buff:  // Whiteout: it wraps itself in its own blizzard
            Swirl(fx, c.at, s * 1.1f, ramp, {1.0f, 0.3f, 0.95f, 0.3f, 0.65f, 2}, 0.75f, 4, 0.38f);
            Swirl(fx, c.at, s * 0.8f, R::Snow, {1.2f, 0.2f, 0.7f, 0.2f, 0.6f, 1}, 0.5f, 3, 0.25f);
            Powder(fx, c.at, s * 0.75f, 5);
            Drift(fx, S::IceSnow, c.at, 26, {4.4f, s * 1.3f, 0.0f, kTau, 14.0f, 1.8f, 1.1f, s * 0.4f, 4.0f});
            break;
        case Act::Gather:
            Gather(fx, c.at, 86.0f, ramp, Matter::Snow);
            Powder(fx, c.at, 46.0f, 4);
            break;
        default: break;
    }
}

// ---- Polar Bear: weight. Slabs of glacier broken loose, deep blue ice under the snow. -----------------------------------
void PolarBear(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::BearGlacier;
    const float s = c.size;
    const Color frost = Alpha(R::FoxSnow, 1, 0.9f);
    const auto slabs = [&](Vector2 at, int count, float size, float speed, float lift, float a = 0.0f, float spread = kTau) {
        Toss big{size, speed, lift, a, spread, size, 2.6f, true};
        big.sprite = S::IceCluster1;
        Throw(fx, at, count, Matter::Ice, ramp, big);
        Throw(fx, at, count * 2, Matter::Ice, ramp, {size * 0.5f, speed * 1.3f, lift * 1.1f, a, spread, size, 1.6f});
    };
    switch (c.act) {
        case Act::Hit: {
            const float r = s * 1.9f * c.power;
            Claws(fx, At(c.at, c.angle, -r * 0.7f), c.angle, 1.7f, r, ramp, 4, fx.RandomUnit() < 0.5f, {0.32f, 0.35f, 1.0f, 0.4f, 0.4f, 2}, 0.85f);
            slabs(c.at, 2, 7.0f, 130.0f, 190.0f, c.angle, 2.0f);
            Decal(fx, S::PawPrint, c.at, s * 0.8f, c.angle + kPi * 0.5f, Color{120, 186, 232, 255}, 2.4f, 0.7f);
            Front(fx, c.at, s * 1.3f, ramp, {0.3f, 0.25f, 0.7f, 0.2f, 0.4f, 1}, c.angle, 2.4f, 0.4f);
            break;
        }
        case Act::Launch:
            Shatter(fx, c.at, 54.0f, {0.8f, 1.8f, {}, frost, 0.0f, 0.0f});
            Powder(fx, c.at, 66.0f, 4, c.angle + kPi, 1.8f);
            break;
        case Act::Dash:
            if (Chance(fx, c, 20.0f)) Streak(fx, At(c.at, c.angle, 34.0f), At(c.at, c.angle + kPi, 70.0f), Rnd(fx, 26.0f, 36.0f), ramp, {0.3f, 0.3f, 0.75f, 0.3f, 0.5f, 1});
            if (Chance(fx, c, 24.0f)) Powder(fx, At(c.at, c.angle + kPi, 26.0f), 42.0f, 1, c.angle + kPi, 1.6f);
            if (Chance(fx, c, 16.0f)) slabs(c.at, 1, 6.0f, 110.0f, 200.0f, c.angle + kPi, 2.4f);
            break;
        case Act::RunDown:
            Blast(fx, c.at, 46.0f, ramp, {0.34f, 0.3f, 1.0f, 0.4f, 0.4f, 2}, 0.5f);
            slabs(c.at, 2, 6.0f, 150.0f, 200.0f, c.angle, 2.0f);
            Frozen(fx, c.at);
            break;
        case Act::Land:  // Ice Charge: the furrow it ploughed freezes behind it
            Furrow(fx, Lerp(c.from, c.at, 0.12f), c.at, 30.0f, {0.8f, 2.6f, Alpha(ramp, 1, 0.55f), frost, 0.0f, 0.0f});
            Blast(fx, c.at, s * 0.62f, ramp, {0.4f, 0.3f, 1.0f, 0.5f, 0.4f, 1}, 0.5f);
            Front(fx, c.at, s * 0.95f, ramp, {0.42f, 0.25f, 0.85f, 0.3f, 0.5f, 1}, 0.0f, 0.0f, 0.45f);
            slabs(c.at, 5, 8.0f, s * 1.4f, 230.0f, c.angle, 2.6f);
            Powder(fx, c.at, s * 0.6f, 4);
            Frozen(fx, c.at);
            break;
        case Act::Pulse:  // Maul Slam: both paws through the crust
            Shatter(fx, c.at, s * 0.66f, {1.25f, 3.4f, Alpha(ramp, 1, 0.75f), frost, 0.0f, 0.0f});
            Blast(fx, c.at, s * 0.58f, ramp, {0.4f, 0.3f, 1.0f, 0.5f, 0.4f, 1}, 0.45f);
            for (int w = 0; w < 2; ++w) {
                Beat beat(fx, 0.09f * static_cast<float>(w));
                Front(fx, c.at, s * (0.88f + 0.2f * static_cast<float>(w)), w == 0 ? ramp : R::Snow, {0.45f, 0.25f, 0.9f - 0.25f * static_cast<float>(w), 0.4f, 0.55f, 1}, 0.0f, 0.0f, 0.5f);
            }
            slabs(c.at, 9, 10.0f, s * 1.25f, 300.0f);
            Powder(fx, c.at, s * 0.8f, 6);
            Trace(fx, c.at, s, ramp, 3.2f);
            Mark(fx, S::PawPrint, c.at, s * 0.42f, Rnd(fx, -0.4f, 0.4f), RampTone(ramp, 2), 0.5f, VfxLayer::Over, 1.15f, VfxBlend::Alpha, 0.85f);
            Frozen(fx, c.at);
            break;
        case Act::Bite: {  // Frost Bite: jaws of glacier close, the cold stays in the wound
            const float a = c.angle;
            Streak(fx, c.from, c.at, 24.0f, ramp, {0.26f, 0.3f, 0.85f, 0.3f, 0.5f, 1});
            Jaws(fx, c.at, a, s * 1.35f, ramp, {0.42f, 0.35f, 1.0f, 0.5f, 0.35f, 2});
            Beat beat(fx, 0.07f);
            Blast(fx, c.at, s * 1.25f, ramp, {0.4f, 0.3f, 1.0f, 0.5f, 0.4f, 1}, 0.7f);
            slabs(c.at, 4, 7.5f, 170.0f, 230.0f);
            Swirl(fx, c.at, s * 1.6f, R::FoxSnow, {0.8f, 0.3f, 0.8f, 0.3f, 0.6f, 1}, 0.6f, 3, 0.35f);
            Trace(fx, c.at, s * 1.4f, ramp, 2.8f);
            Frozen(fx, c.at);
            break;
        }
        case Act::Nova: {  // Glacier Crush: the bear roars, the glacier under it gives way, twice
            Travel(fx, S::SoftGlow, Add(c.at, {0.0f, -s * 0.18f}), s * 0.55f, -kPi * 0.5f, 60.0f, 1.0f, 0.7f, false, RampTone(ramp, 1), VfxLayer::Over, VfxBlend::Additive, 0.35f, 1.3f);
            Travel(fx, S::IceBear, Add(c.at, {0.0f, -s * 0.18f}), s * 0.38f, -kPi * 0.5f, 60.0f, 1.0f, 0.85f, false, WHITE, VfxLayer::Top, VfxBlend::Alpha, 0.95f, 1.2f);
            Shatter(fx, c.at, s * 0.8f, {1.6f, 6.0f, Alpha(ramp, 1, 0.95f), frost, 0.0f, 0.0f});
            Flash(fx, c.at, s * 0.9f, ramp, 0.2f);
            Blast(fx, c.at, s * 0.6f, ramp, {0.5f, 0.35f, 1.0f, 0.8f, 0.4f, 1}, 0.5f);
            Front(fx, c.at, s * 0.95f, ramp, {0.5f, 0.3f, 0.95f, 0.6f, 0.45f, 1}, 0.0f, 0.0f, 0.6f);
            slabs(c.at, 14, 13.0f, s * 1.1f, 380.0f);
            Powder(fx, c.at, s * 0.8f, 7);
            Trace(fx, c.at, s * 1.08f, ramp, 5.8f);
            Frozen(fx, c.at);
            fx.Shake(0.24f);
            fx.Sound("beast/roar", c.at, 5, 0.85f, 0.0f);
            for (int i = 0; i < 7; ++i) {  // the crust goes on breaking outwards
                Beat beat(fx, 0.2f + 0.05f * static_cast<float>(i));
                const Vector2 p = At(c.at, kTau * static_cast<float>(i) / 7.0f + 0.4f, s * Rnd(fx, 0.62f, 0.9f));
                Blast(fx, p, s * Rnd(fx, 0.16f, 0.22f), ramp, {0.36f, 0.35f, 1.0f, 0.4f, 0.45f, 2}, 0.7f);
                slabs(p, 2, 8.0f, 120.0f, 260.0f);
                Powder(fx, p, s * 0.16f, 1);
            }
            Beat second(fx, 0.48f);
            Front(fx, c.at, s * 1.1f, R::Snow, {0.6f, 0.2f, 0.85f, 0.4f, 0.6f, 1}, 0.0f, 0.0f, 0.45f);
            slabs(c.at, 6, 9.0f, s * 0.9f, 300.0f);
            Drift(fx, S::IceSnow, c.at, 34, {4.2f, 30.0f, 0.0f, kTau, 26.0f, 0.8f, 1.6f, s * 0.95f, 2.0f});
            Haze(fx, c.at, s, 9, R::Snow, 0.45f);
            fx.Shake(0.14f);
            fx.Sound("ice/fracture_freeze", c.at, 4, 0.7f, 0.0f);
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 100.0f, ramp, Matter::Ice);
            Shatter(fx, c.at, 58.0f, {0.5f, 1.2f, Alpha(ramp, 1, 0.7f), frost, 0.0f, 0.0f});
            break;
        default: break;
    }
}

// ---- Snow Leopard: silence and thin silver cuts; it is already somewhere else when they open. ---------------------------
void SnowLeopard(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::LeopardSilver;
    const float s = c.size;
    const auto cut = [&](Vector2 at, float a, float len, float width) {
        Streak(fx, At(at, a, -len * 0.5f), At(at, a, len * 0.5f), width, ramp, {0.24f, 0.7f, 1.0f, 0.4f, 0.1f, 2});
    };
    const auto glint = [&](Vector2 at, int count, float r) { Drift(fx, S::Star4, at, count, {5.0f, 34.0f, 0.0f, kTau, 0.0f, 2.0f, 0.5f, r, 3.0f, RampTone(ramp, 2), true}); };
    switch (c.act) {
        case Act::Hit: {
            const float r = s * 1.7f * c.power;
            Claws(fx, At(c.at, c.angle, -r * 0.72f), c.angle, 1.3f, r, ramp, 3, fx.RandomUnit() < 0.5f, {0.2f, 0.6f, 1.0f, 0.4f, 0.15f, 2}, 0.3f);
            cut(c.at, c.angle + 0.5f, r * 1.25f, 4.0f);
            glint(c.at, 3, s * 0.5f);
            Throw(fx, c.at, 4, Matter::Ice, ramp, {3.4f, 170.0f, 140.0f, c.angle, 1.4f, 3.0f, 0.8f});
            break;
        }
        case Act::Launch:
            Powder(fx, c.at, 44.0f, 2, c.angle + kPi, 1.4f);
            glint(c.at, 5, 20.0f);
            break;
        case Act::Dash:
            if (Chance(fx, c, 34.0f)) {
                const Vector2 p = At(c.at, c.angle + kPi * 0.5f, Rnd(fx, -18.0f, 18.0f));
                Streak(fx, At(p, c.angle, 24.0f), At(p, c.angle + kPi, Rnd(fx, 80.0f, 130.0f)), Rnd(fx, 3.5f, 7.0f), ramp, {0.24f, 0.65f, 0.95f, 0.3f, 0.1f, 1});
            }
            if (Chance(fx, c, 20.0f)) glint(c.at, 1, 16.0f);
            break;
        case Act::Land:  // Crag Leap: four cuts cross where it lands, the snow only notices afterwards
            for (int i = 0; i < 4; ++i) {
                Beat beat(fx, 0.03f * static_cast<float>(i));
                cut(c.at, c.angle + 0.4f + kPi * static_cast<float>(i) / 4.0f, s * 1.9f, 5.0f);
            }
            for (float side : {-1.0f, 1.0f}) Claws(fx, At(c.at, c.angle + side * 1.1f, -s * 0.5f), c.angle + side * 1.1f, 1.4f, s * 1.15f, ramp, 3, side < 0.0f, {0.3f, 0.6f, 1.0f, 0.5f, 0.15f, 2}, 0.35f);
            {
                Beat beat(fx, 0.1f);
                Powder(fx, c.at, s * 0.55f, 4);
                Trace(fx, c.at, s * 0.6f, ramp, 2.4f);
                Throw(fx, c.at, 14, Matter::Ice, ramp, {4.6f, s * 2.2f, 210.0f, 0.0f, kTau, 6.0f, 1.3f});
            }
            glint(c.at, 8, s * 0.6f);
            Frozen(fx, c.at);
            break;
        case Act::Cone: {  // Frost Rake: out and back, two paws, shards flying off the edge of each
            const bool left = fx.RandomUnit() < 0.5f;
            for (int k = 0; k < 2; ++k) {
                Beat beat(fx, 0.08f * static_cast<float>(k));
                Claws(fx, c.at, c.angle + (k == 0 ? -0.08f : 0.08f), c.spread * 1.1f, s * (0.96f - 0.14f * static_cast<float>(k)), ramp, 4, (k == 0) == left, {0.32f, 0.6f, 1.0f, 0.5f, 0.12f, 2}, 0.32f);
                Drift(fx, S::IceShard, At(c.at, c.angle, s * 0.45f), 12, {5.2f, s * 3.2f, c.angle, c.spread, 0.0f, 3.2f, 0.45f, s * 0.25f});
                Throw(fx, At(c.at, c.angle, s * 0.55f), 7, Matter::Ice, ramp, {4.0f, s * 1.3f, 150.0f, c.angle, c.spread, s * 0.3f, 1.1f});
            }
            Decal(fx, S::ClawMarks, At(c.at, c.angle, s * 0.66f), s * 0.3f, c.angle + 0.5f, Color{170, 214, 246, 255}, 2.4f, 0.7f);
            glint(At(c.at, c.angle, s * 0.6f), 8, s * 0.35f);
            Haze(fx, At(c.at, c.angle, s * 0.6f), s * 0.5f, 4, R::Snow, 0.4f);
            break;
        }
        case Act::Buff:  // Snow Veil: a thin moonlit veil turning round it
            Swirl(fx, c.at, s * 1.0f, ramp, {1.1f, 0.6f, 0.8f, 0.3f, 0.25f, 2}, 0.35f, 2, 0.5f);
            Swirl(fx, c.at, s * 0.78f, ramp, {0.9f, 0.6f, 0.6f, 0.3f, 0.25f, 1}, 0.7f, 5, 0.4f);
            glint(c.at, 12, s * 0.7f);
            Drift(fx, S::IceSnow, c.at, 14, {3.6f, 40.0f, 0.0f, kTau, 10.0f, 1.2f, 1.2f, s * 0.6f, 3.0f});
            break;
        case Act::Chain: {  // Avalanche Strike: a silver line between two heartbeats, and what it brought down with it
            const float a = c.angle;
            for (float off : {-11.0f, 0.0f, 11.0f}) {
                const Vector2 o = Scale(FromAngle(a + kPi * 0.5f), off);
                Streak(fx, Add(c.from, o), Add(c.at, o), off == 0.0f ? 9.0f : 4.0f, ramp, {0.28f, 0.7f, 1.0f, 0.4f, 0.1f, 2});
            }
            Beat strike(fx, 0.07f);
            for (int k = 0; k < 3; ++k) {
                Beat beat(fx, 0.03f * static_cast<float>(k));
                cut(c.at, a + 0.5f + 1.05f * static_cast<float>(k), 104.0f, 5.0f);
            }
            Claws(fx, At(c.at, a, -46.0f), a, 1.6f, 74.0f, ramp, 4, fx.RandomUnit() < 0.5f, {0.3f, 0.6f, 1.0f, 0.5f, 0.15f, 2}, 0.4f);
            Blast(fx, c.at, 52.0f, R::FoxSnow, {0.4f, 0.3f, 1.0f, 0.4f, 0.55f, 1}, 0.6f);
            Throw(fx, c.at, 9, Matter::Ice, ramp, {4.6f, 180.0f, 210.0f, a, 2.6f, 4.0f, 1.3f});
            Powder(fx, c.at, 38.0f, 2);
            Frozen(fx, c.at);
            fx.Shake(0.05f);
            fx.Sound("beast/claw", c.at, 3, 0.6f, 0.0f);
            if (!c.last) break;
            Beat slide(fx, 0.1f);  // the avalanche it was running ahead of
            Breath(fx, At(c.at, a + kPi, 130.0f), a, 1.1f, 320.0f, R::FoxSnow, {0.7f, 0.25f, 0.95f, 0.5f, 0.7f, 2});
            for (int i = 0; i < 8; ++i) {
                Beat beat(fx, 0.03f * static_cast<float>(i));
                Powder(fx, At(At(c.at, a, -90.0f + 32.0f * static_cast<float>(i)), a + kPi * 0.5f, Rnd(fx, -70.0f, 70.0f)), 52.0f, 1, a, 0.8f);
            }
            Beat crash(fx, 0.12f);
            Blast(fx, c.at, 118.0f, ramp, {0.5f, 0.4f, 1.0f, 0.8f, 0.5f, 1}, 0.7f);
            Front(fx, c.at, 165.0f, R::Snow, {0.5f, 0.2f, 0.85f, 0.4f, 0.6f, 1}, 0.0f, 0.0f, 0.4f);
            for (int k = 0; k < 6; ++k) {
                Beat beat(fx, 0.03f * static_cast<float>(k));
                cut(c.at, a + kPi * static_cast<float>(k) / 6.0f, 250.0f, 7.0f);
            }
            Throw(fx, c.at, 34, Matter::Ice, ramp, {5.6f, 270.0f, 330.0f, 0.0f, kTau, 10.0f, 1.9f, true});
            Powder(fx, c.at, 96.0f, 7);
            Trace(fx, c.at, 135.0f, ramp, 4.2f);
            glint(c.at, 16, 90.0f);
            fx.Shake(0.22f);
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 84.0f, ramp, Matter::Snow);
            glint(c.at, 10, 50.0f);
            break;
        default: break;
    }
}

// ---- Reindeer: the northern lights travel with it; frost runs out from under its hooves. --------------------------------
void Reindeer(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::Aurora;
    const float s = c.size;
    // Curtains of light standing side by side, swaying: the only thing here that stands, and it is only light.
    const auto curtain = [&](Vector2 at, float width, float height, int folds, float life, int layer) {
        for (int i = 0; i < folds; ++i) {
            const float rel = folds == 1 ? 0.0f : static_cast<float>(i) / static_cast<float>(folds - 1) - 0.5f;
            Beat beat(fx, 0.03f * static_cast<float>(i));
            Jet(fx, Add(at, {rel * width, 7.0f * std::sin(static_cast<float>(i) * 1.7f)}), -kPi * 0.5f + rel * 0.35f, height * Rnd(fx, 0.75f, 1.1f), width / static_cast<float>(folds) * 0.95f, ramp,
                {life * Rnd(fx, 0.85f, 1.1f), 0.85f, 0.62f, 0.4f, 0.2f, layer}, 0.8f);
        }
    };
    const auto hooves = [&](Vector2 at, float a, float life) {
        for (float side : {-1.0f, 1.0f}) Decal(fx, S::HoofPrint, At(at, a + kPi * 0.5f, side * 11.0f), 11.0f, a + kPi * 0.5f, Color{150, 226, 226, 255}, life, 0.7f);
    };
    switch (c.act) {
        case Act::Hit:  // two tines of light
            for (float side : {-1.0f, 1.0f}) {
                const float a = c.angle + side * 0.3f;
                Streak(fx, At(c.at, a, -s * 1.3f), At(c.at, a, s * 0.7f), s * 0.24f, ramp, {0.28f, 0.7f, 1.0f, 0.4f, 0.3f, 2});
            }
            Blast(fx, c.at, s * 0.65f * c.power, ramp, {0.3f, 0.6f, 0.9f, 0.5f, 0.4f, 1}, 0.6f);
            Throw(fx, c.at, 5, Matter::Ice, R::OwlFrost, {3.8f, 150.0f, 160.0f, c.angle, 1.6f, 3.0f, 0.9f});
            Motes(fx, c.at, s * 0.4f, 5, ramp, 2.8f);
            break;
        case Act::Launch:
            Powder(fx, c.at, 56.0f, 3, c.angle + kPi, 1.6f);
            if (!c.ult) break;
            curtain(c.at, 150.0f, 130.0f, 6, 0.9f, 1);
            Front(fx, c.at, 130.0f, ramp, {0.45f, 0.6f, 0.85f, 0.6f, 0.4f, 1}, 0.0f, 0.0f, 0.4f);
            fx.Sound("beast/aurora", c.at, 4, 0.7f, 0.0f);
            break;
        case Act::Dash: {
            const float wide = c.ult ? 1.0f : 0.6f;
            if (Chance(fx, c, 22.0f)) Streak(fx, At(c.at, c.angle, 30.0f), At(c.at, c.angle + kPi, 120.0f * wide + 20.0f), Rnd(fx, 18.0f, 28.0f) * wide, ramp, {0.45f, 0.75f, 0.75f, 0.5f, 0.25f, 1});
            if (Chance(fx, c, 12.0f)) hooves(c.at, c.angle, 2.6f);
            if (!c.ult) { if (Chance(fx, c, 20.0f)) Powder(fx, c.at, 30.0f, 1, c.angle + kPi, 1.4f); break; }
            // The herd's road: frost runs out sideways and bursts into shards along both edges.
            if (Chance(fx, c, 11.0f)) Trace(fx, At(c.at, c.angle + kPi * 0.5f, Rnd(fx, -16.0f, 16.0f)), Rnd(fx, 40.0f, 54.0f), ramp, 3.2f);
            for (float side : {-1.0f, 1.0f}) {
                if (Chance(fx, c, 13.0f)) {
                    Beat beat(fx, Rnd(fx, 0.02f, 0.1f));
                    const Vector2 p = At(c.at, c.angle + side * kPi * 0.5f, Rnd(fx, 34.0f, 60.0f));
                    Blast(fx, p, Rnd(fx, 22.0f, 34.0f), ramp, {0.36f, 0.5f, 0.95f, 0.4f, 0.5f, 1}, 0.75f);
                    Throw(fx, p, 4, Matter::Ice, R::OwlFrost, {4.6f, 120.0f, 230.0f, c.angle + side * kPi * 0.5f, 1.8f, 4.0f, 1.4f});
                }
            }
            if (Chance(fx, c, 7.0f)) curtain(c.at, 46.0f, 96.0f, 2, 0.7f, 1);
            if (Chance(fx, c, 20.0f)) Powder(fx, c.at, 40.0f, 1, c.angle + kPi, 1.8f);
            break;
        }
        case Act::RunDown:
            Blast(fx, c.at, c.ult ? 62.0f : 42.0f, ramp, {0.4f, 0.5f, 1.0f, 0.6f, 0.45f, 2}, 0.75f);
            Throw(fx, c.at, c.ult ? 14 : 7, Matter::Ice, R::OwlFrost, {5.0f, 200.0f, 230.0f, c.angle, 2.4f, 5.0f, 1.4f});
            Frozen(fx, c.at);
            break;
        case Act::Land:
            if (!c.ult) for (int i = 1; i < 5; ++i) Trace(fx, Lerp(c.from, c.at, 0.2f * static_cast<float>(i)), Rnd(fx, 28.0f, 38.0f), ramp, 2.6f);
            Blast(fx, c.at, s * (c.ult ? 0.8f : 0.6f), ramp, {0.45f, 0.55f, 1.0f, 0.7f, 0.45f, 1}, 0.65f);
            Front(fx, c.at, s * 1.05f, ramp, {0.46f, 0.5f, 0.85f, 0.5f, 0.35f, 1}, 0.0f, 0.0f, 0.4f);
            Throw(fx, c.at, c.ult ? 26 : 12, Matter::Ice, R::OwlFrost, {5.4f, s * 2.0f, 260.0f, c.angle, c.ult ? kTau : 2.6f, 8.0f, 1.7f, c.ult});
            Powder(fx, c.at, s * 0.6f, c.ult ? 6 : 3);
            Trace(fx, c.at, s * 0.95f, ramp, c.ult ? 4.4f : 2.6f);
            Frozen(fx, c.at);
            if (!c.ult) break;
            curtain(c.at, s * 1.5f, s * 1.05f, 8, 1.1f, 2);
            fx.Shake(0.24f);
            fx.Sound("beast/impact_heavy", c.at, 5, 0.9f, 0.0f);
            for (int i = 0; i < 6; ++i) {
                Beat beat(fx, 0.12f + 0.06f * static_cast<float>(i));
                const Vector2 p = At(c.at, c.angle + kTau * static_cast<float>(i) / 6.0f, s * Rnd(fx, 0.55f, 0.85f));
                Blast(fx, p, s * 0.2f, ramp, {0.38f, 0.5f, 0.95f, 0.4f, 0.45f, 2}, 0.75f);
                Throw(fx, p, 5, Matter::Ice, R::OwlFrost, {5.0f, 130.0f, 240.0f, 0.0f, kTau, 5.0f, 1.5f});
            }
            Motes(fx, c.at, s * 0.9f, 34, ramp, 3.6f, 80.0f);
            break;
        case Act::Buff:
            // Aurora Glow, Winter Coat: light draped over the back
            curtain(Add(c.at, {0.0f, s * 0.32f}), s * 1.7f, s * 1.35f, 6, 1.2f, 1);
            curtain(Add(c.at, {0.0f, s * 0.6f}), s * 1.2f, s * 0.7f, 4, 0.9f, 2);
            Swirl(fx, c.at, s * 0.95f, ramp, {1.0f, 0.75f, 0.5f, 0.4f, 0.2f, 1}, 0.25f, 2, 0.45f);
            Motes(fx, c.at, s * 0.75f, 20, ramp, 3.4f, 70.0f);
            Drift(fx, S::IceSnow, c.at, 12, {3.6f, 26.0f, 0.0f, kTau, 16.0f, 1.0f, 1.3f, s * 0.7f, 3.0f});
            hooves(Add(c.at, {0.0f, s * 0.35f}), -kPi * 0.5f, 1.8f);
            break;
        case Act::Gather:
            Gather(fx, c.at, 92.0f, ramp, Matter::Snow);
            curtain(c.at, 110.0f, 90.0f, 4, 0.5f, 1);
            break;
        default: break;
    }
}

}  // namespace elymon::vfx::art
