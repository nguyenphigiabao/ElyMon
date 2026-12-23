#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BeastArt.h"
#include "systems/MythicVfx.h"

// Mythical Glacial. The yeti is mass: packed snow, slabs of glacier, the ground giving way under its fists (the only one of
// the three that breaks it). The qilin is precision: clear crystal, thin straight cuts of light, lances out of the sky. The
// wyrm is weather: deep blue breath and wind that carries ice.
namespace elymon::vfx {
namespace art {
using namespace math;
using namespace kit;
using S = VfxSprite;
using R = VfxRamp;

namespace {
constexpr float kUp = -kPi * 0.5f;

void Powder(EffectsSystem& fx, Vector2 at, float r, int puffs, float alpha = 0.7f) {  // thrown snow: billows, then flakes coming down
    for (int i = 0; i < puffs; ++i) {
        Beat beat(fx, 0.02f * static_cast<float>(i));
        Cloud(fx, Around(fx, at, r * 0.7f), r * Rnd(fx, 0.3f, 0.46f), R::Snow, {Rnd(fx, 0.8f, 1.2f), 0.1f, alpha, 0.0f, 0.6f, 2}, {Rnd(fx, -24.0f, 24.0f), -30.0f});
    }
    Throw(fx, at, puffs * 4, Matter::Snow, R::Snow, {4.0f, r * 1.8f, 220.0f, 0.0f, kTau, r * 0.25f, 1.3f});
}
void Shards(EffectsSystem& fx, Vector2 at, int count, float size, float speed, float lift, float a = 0.0f, float spread = kTau) {
    Throw(fx, at, count, Matter::Ice, R::QilinCrystal, {size, speed, lift, a, spread, size, 1.3f, true});
}
void Glints(EffectsSystem& fx, Vector2 at, int count, float from, float size = 9.0f) {
    Drift(fx, S::Star4, at, count, {size, 14.0f, 0.0f, kTau, -12.0f, 1.0f, 0.7f, from, 0.6f, RampTone(R::QilinCrystal, 3), true, 2});
}
// Low mist of ice rolling over the ground.
void Mist(EffectsSystem& fx, Vector2 at, float r, int count, float size, float alpha = 0.55f) {
    for (int i = 0; i < count; ++i) {
        Beat beat(fx, 0.03f * static_cast<float>(i));
        const float a = Rnd(fx, 0.0f, kTau), run = Rnd(fx, 20.0f, 60.0f);
        Cloud(fx, At(at, a, r * std::sqrt(fx.RandomUnit())), size * Rnd(fx, 0.75f, 1.3f), i % 3 == 0 ? R::YetiAvalanche : R::FoxSnow, {Rnd(fx, 1.5f, 2.3f), 0.05f, i % 3 == 1 ? alpha * 0.6f : alpha, 0.0f, 0.65f, i % 3 == 1 ? 2 : 1}, {std::cos(a) * run, std::sin(a) * run * 0.6f - 8.0f});
    }
}
// A pillar of ice breaking up out of the ground (the old wyrm's; owner, 2026-12-23).
void Pillar(EffectsSystem& fx, Vector2 at, float height, float life) {
    Stand(fx, S::GlacialPillar, at, height * 0.5f, Rnd(fx, -0.05f, 0.05f), life, 0.16f);
    Shards(fx, at, 6, 5.0f + height * 0.02f, height * 1.1f, 260.0f);
    Cloud(fx, at, height * 0.3f, R::Snow, {0.9f, 0.1f, 0.6f, 0.0f, 0.6f, 2}, {0.0f, -20.0f});
}
}  // namespace

// ---- Yeti: an avalanche with fists. -------------------------------------------------------------------------------------
void Yeti(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::YetiAvalanche;
    const float s = c.size;
    const Color frost = Alpha(R::FoxSnow, 1, 0.9f);
    const auto slabs = [&](Vector2 at, int count, float size, float speed, float lift, float a = 0.0f, float spread = kTau) {
        Throw(fx, at, count, Matter::Ice, ramp, {size, speed, lift, a, spread, size, 2.6f, true, S::IceCluster1});
        Throw(fx, at, count * 2, Matter::Ice, ramp, {size * 0.5f, speed * 1.3f, lift * 1.1f, a, spread, size, 1.6f});
    };
    // Blocks of glacier shoved up out of the ground (the old yeti's; owner, 2026-12-23: in every skill). They stand, then break.
    const auto blocks = [&](const std::vector<Post>& posts, float life) {
        StandAll(fx, S::GlacialBlock, posts, life, 0.16f);
        for (const Post& p : posts) {
            Beat beat(fx, p.delay);
            Throw(fx, p.at, 4, Matter::Ice, ramp, {p.size * 0.16f, p.size * 4.0f, 250.0f, 0.0f, kTau, p.size * 0.5f, 1.2f});
            Cloud(fx, p.at, p.size * 0.8f, R::Snow, {0.8f, 0.1f, 0.6f, 0.0f, 0.6f, 2}, {0.0f, -16.0f});
            Beat gone(fx, life - 0.22f);
            slabs(Add(p.at, {0.0f, -p.size * 0.6f}), 1, p.size * 0.2f, 130.0f, 120.0f);
        }
    };
    const auto tilt = [&] { return Rnd(fx, -0.1f, 0.1f); };
    switch (c.act) {
        case Act::Strike:  // Frost Fist: a straight punch, the air in front of it turning to snow
            Front(fx, At(c.at, c.angle + kPi, s * 0.7f), s * 1.9f * c.power, ramp, {0.34f, 0.3f, 1.0f, 0.5f, 0.4f, 2}, c.angle, 1.7f, 0.75f);
            Blast(fx, c.at, s * 0.9f, ramp, {0.32f, 0.32f, 1.0f, 0.5f, 0.4f, 2}, 0.5f);
            slabs(c.at, 2, 7.0f, 170.0f, 190.0f, c.angle, 1.8f);
            Powder(fx, c.at, s * 0.9f, 2, 0.55f);
            fx.Sound("glacial/punch", c.at, 2, 0.8f, 0.06f);
            for (float side : {-1.0f, 1.0f}) {
                const float a = c.angle + side * (c.last ? 0.75f : 0.55f);
                if (side > 0.0f && !c.last) break;
                blocks({{At(c.at, a, s * 1.35f), s * (c.last ? 0.78f : 0.62f), 0.04f, tilt()}}, 1.1f);
            }
            if (c.last) {
                blocks({{At(c.at, c.angle, s * 1.7f), s * 0.95f, 0.09f, tilt()}}, 1.3f);
                Shatter(fx, c.at, s * 1.4f, {0.9f, 2.4f, Alpha(ramp, 1, 0.6f), frost, 0.0f, 0.0f});
                slabs(c.at, 4, 9.0f, 170.0f, 260.0f);
                fx.Shake(0.12f);
            }
            break;
        case Act::Hit:
            Blast(fx, c.at, s * 1.0f * c.power, ramp, {0.32f, 0.3f, 1.0f, 0.4f, 0.4f, 2}, 0.6f);
            slabs(c.at, 2, 6.0f, 140.0f, 190.0f, c.angle, 2.2f);
            Powder(fx, c.at, s * 0.8f, 1, 0.6f);
            fx.Sound("glacial/fist_hit", c.at, 2, 0.6f, 0.05f);
            break;
        case Act::Zone:  // Frozen Smash: both fists; the crust breaks and the cold comes out of it
            Shatter(fx, c.at, s * 0.78f, {1.3f, std::max(3.0f, c.time), Alpha(ramp, 1, 0.8f), frost, 0.0f, 0.0f});
            Flash(fx, c.at, s * 0.9f, ramp, 0.16f);
            Blast(fx, c.at, s * 0.72f, ramp, {0.46f, 0.32f, 1.0f, 0.7f, 0.4f, 2}, 0.5f);
            for (int w = 0; w < 2; ++w) {
                Beat beat(fx, 0.09f * static_cast<float>(w));
                Front(fx, c.at, s * (0.92f + 0.2f * static_cast<float>(w)), w == 0 ? ramp : R::Snow, {0.46f, 0.28f, 0.95f - 0.25f * static_cast<float>(w), 0.4f, 0.55f, 1}, 0.0f, 0.0f, 0.55f);
            }
            slabs(c.at, 10, 11.0f, s * 1.5f, 330.0f);
            Powder(fx, c.at, s * 0.9f, 7);
            {
                std::vector<Post> posts;
                for (int i = 0; i < 6; ++i) posts.push_back({At(c.at, 2.4f * static_cast<float>(i) + 0.5f, s * Rnd(fx, 0.42f, 0.86f)), Rnd(fx, 30.0f, 42.0f), 0.05f + 0.035f * static_cast<float>(i), tilt()});
                blocks(posts, 2.0f);
            }
            fx.SoundLoop("glacial/frost_loop", c.at, c.time, 2, 0.4f);
            fx.Sound("glacial/smash", c.at, 4, 0.85f, 0.04f);
            fx.Shake(0.35f);
            break;
        case Act::Launch:  // Avalanche Charge: the snow starts to move with it
            Shatter(fx, c.at, 66.0f, {0.9f, 2.0f, {}, frost, 0.0f, 0.0f});
            Powder(fx, At(c.at, c.angle + kPi, 20.0f), 92.0f, 6);
            slabs(c.at, 4, 8.0f, 170.0f, 230.0f, c.angle + kPi, 2.0f);
            for (float side : {-1.0f, 1.0f}) blocks({{At(c.at, c.angle + kPi + side * 0.7f, 62.0f), 32.0f, 0.02f, side * 0.12f}}, 1.4f);
            fx.Sound("glacial/avalanche", c.at, 4, 0.9f, 0.1f);
            fx.Sound("glacial/yeti_roar", c.at, 3, 0.6f, 0.3f);
            break;
        case Act::Dash:
            if (Chance(fx, c, 34.0f)) Cloud(fx, At(At(c.at, c.angle, Rnd(fx, -10.0f, 44.0f)), c.angle + kPi * 0.5f, Rnd(fx, -46.0f, 46.0f)), Rnd(fx, 30.0f, 48.0f), R::Snow, {0.6f, 0.12f, 0.85f, 0.0f, 0.6f, 2}, {0.0f, -22.0f});
            if (Chance(fx, c, 26.0f)) Throw(fx, c.at, 3, Matter::Snow, R::Snow, {4.6f, 170.0f, 200.0f, c.angle + kPi, 2.6f, 30.0f, 1.1f});
            if (Chance(fx, c, 20.0f)) slabs(c.at, 1, 8.0f, 120.0f, 230.0f, c.angle, 2.8f);
            if (Chance(fx, c, 7.0f)) fx.Sound("glacial/step", c.at, 2, 0.5f, 0.15f);
            break;
        case Act::RunDown:
            Blast(fx, c.at, 52.0f, ramp, {0.34f, 0.3f, 1.0f, 0.4f, 0.4f, 2}, 0.5f);
            slabs(c.at, 3, 7.0f, 190.0f, 230.0f, c.angle, 2.0f);
            fx.Sound("glacial/fist_hit", c.at, 3, 0.8f, 0.05f);
            break;
        case Act::Land:
            Furrow(fx, Lerp(c.from, c.at, 0.1f), c.at, 38.0f, {0.9f, 3.0f, Alpha(ramp, 1, 0.5f), frost, 0.0f, 0.0f});
            Blast(fx, c.at, s * 0.8f, ramp, {0.46f, 0.3f, 1.0f, 0.6f, 0.4f, 2}, 0.5f);
            Front(fx, c.at, s * 1.1f, R::Snow, {0.5f, 0.2f, 0.95f, 0.4f, 0.55f, 1}, 0.0f, 0.0f, 0.6f);
            slabs(c.at, 9, 11.0f, s * 1.7f, 310.0f, c.angle, 3.4f);
            Powder(fx, c.at, s * 1.0f, 8);
            {
                std::vector<Post> posts;
                for (int i = 0; i < 8; ++i) {  // both sides of the track it ploughed, one after another
                    const float side = i % 2 == 0 ? -1.0f : 1.0f;
                    posts.push_back({At(Lerp(c.from, c.at, 0.2f + 0.09f * static_cast<float>(i)), c.angle + side * kPi * 0.5f, Rnd(fx, 52.0f, 66.0f)), Rnd(fx, 24.0f, 34.0f), 0.03f * static_cast<float>(i), side * std::cos(c.angle) * 0.1f});
                }
                for (int i = 0; i < 5; ++i) posts.push_back({At(c.at, c.angle + 0.62f * static_cast<float>(i - 2), s * Rnd(fx, 0.75f, 0.98f)), Rnd(fx, 38.0f, 52.0f), 0.05f + 0.04f * static_cast<float>(i), tilt()});
                blocks(posts, 1.9f);
            }
            fx.Sound("glacial/avalanche_hit", c.at, 4, 0.85f, 0.04f);
            fx.Sound("glacial/block_rise", c.at, 4, 0.6f, 0.05f);
            fx.Shake(0.45f);
            break;
        case Act::Pulse:  // Absolute Frost: the roar comes first, then the blizzard it called
            Spirit(fx, S::YetiSpirit, Add(c.at, {0.0f, -s * 0.36f}), s * 0.34f, kUp, 46.0f, 0.75f, true, ramp);
            Front(fx, c.at, s * 0.7f, ramp, {0.36f, 0.35f, 1.0f, 0.6f, 0.4f, 1}, 0.0f, 0.0f, 0.6f);
            slabs(c.at, 6, 8.0f, s * 1.0f, 240.0f);
            fx.Sound("glacial/yeti_roar", c.at, 5, 1.0f, 0.15f);
            fx.Shake(0.3f);
            {
                Beat storm(fx, 0.13f);
                Front(fx, c.at, s * 1.05f, ramp, {0.6f, 0.28f, 0.95f, 0.5f, 0.6f, 1}, 0.0f, 0.0f, 0.55f);
                Swirl(fx, c.at, s * 0.95f, R::FoxSnow, {0.9f, 0.3f, 0.7f, 0.3f, 0.7f, 2}, 0.5f, 4, 0.25f);
                Drift(fx, S::IceSnow, c.at, 40, {4.6f, s * 0.9f, 0.0f, kTau, 20.0f, 1.2f, 1.4f, s * 0.5f, 3.0f});
                fx.Sound("glacial/blizzard", c.at, 4, 0.9f);
            }
            Powder(fx, c.at, s * 0.8f, 8, 0.55f);
            Trace(fx, c.at, s * 0.95f, ramp, 3.4f);
            {
                std::vector<Post> posts;
                for (int i = 0; i < 9; ++i) posts.push_back({At(c.at, 2.4f * static_cast<float>(i), s * Rnd(fx, 0.55f, 0.95f)), Rnd(fx, 34.0f, 50.0f), 0.13f + 0.035f * static_cast<float>(i), tilt()});
                blocks(posts, 2.2f);
            }
            break;
        case Act::Gather:
            Gather(fx, c.at, 140.0f, ramp, Matter::Ice);
            Shatter(fx, c.at, 74.0f, {0.6f, 1.6f, Alpha(ramp, 1, 0.7f), frost, 0.0f, 0.0f});
            Powder(fx, c.at, 110.0f, 5, 0.55f);
            fx.Sound("glacial/gather", c.at, 5, 0.9f, 0.2f);
            fx.Sound("glacial/yeti_roar", c.at, 4, 0.7f, 0.2f);
            break;
        case Act::Windup:
            if (Chance(fx, c, 22.0f)) Cloud(fx, Around(fx, c.at, 90.0f + 60.0f * c.spread, 0.4f), Rnd(fx, 24.0f, 40.0f), R::Snow, {0.7f, 0.1f, 0.6f, 0.0f, 0.6f, 1}, {0.0f, -30.0f - 40.0f * c.spread});
            if (Chance(fx, c, 14.0f)) slabs(Around(fx, c.at, 110.0f, 0.3f), 1, 6.0f, 30.0f, 160.0f + 140.0f * c.spread);
            if (Chance(fx, c, 6.0f)) fx.Shake(0.05f + 0.1f * c.spread);
            break;
        case Act::Nova: {  // Glacial Cataclysm: the glacier breaks from the middle outwards, then the whole mountain of snow lets go
            Shatter(fx, c.at, s * 0.82f, {1.8f, 5.8f, Alpha(ramp, 1, 0.95f), frost, 0.0f, 0.0f});
            Flash(fx, c.at, s * 0.9f, ramp, 0.2f);
            Blast(fx, c.at, s * 0.62f, ramp, {0.55f, 0.34f, 1.0f, 0.9f, 0.4f, 2}, 0.5f);
            Front(fx, c.at, s * 0.95f, ramp, {0.55f, 0.3f, 0.95f, 0.6f, 0.45f, 1}, 0.0f, 0.0f, 0.6f);
            Spirit(fx, S::YetiSpirit, Add(c.at, {0.0f, -s * 0.34f}), s * 0.3f, kUp, 40.0f, 0.95f, true, ramp);
            slabs(c.at, 14, 14.0f, s * 1.1f, 420.0f);
            Powder(fx, c.at, s * 0.7f, 8);
            {
                std::vector<Post> posts;  // the old spiral of giant blocks, a few more of them, standing longer
                for (int i = 0; i < 18; ++i) {
                    const float t = static_cast<float>(i) / 17.0f;
                    posts.push_back({At(c.at, kTau * 1.6f * t + Rnd(fx, -0.1f, 0.1f), s * (0.3f + 0.64f * t)), Rnd(fx, 48.0f, 70.0f), 0.1f + 0.055f * static_cast<float>(i), tilt()});
                }
                blocks(posts, 3.2f);
            }
            fx.Sound("glacial/cataclysm", c.at, 4, 0.85f, 0.04f);
            fx.SoundLoop("glacial/storm_loop", c.at, c.time > 0.0f ? c.time : 5.0f, 3, 0.5f);
            fx.Sound("glacial/yeti_roar", c.at, 5, 0.9f, 0.2f);
            fx.Shake(0.5f);
            for (int i = 0; i < 8; ++i) {
                Beat beat(fx, 0.12f + 0.118f * static_cast<float>(i));
                const Vector2 p = At(c.at, 2.4f * static_cast<float>(i), s * (0.36f + 0.075f * static_cast<float>(i)));
                Blast(fx, p, s * 0.24f, ramp, {0.42f, 0.34f, 1.0f, 0.5f, 0.45f, 2}, 0.65f);
                Front(fx, p, s * 0.36f, R::Snow, {0.4f, 0.2f, 0.8f, 0.2f, 0.6f, 1}, 0.0f, 0.0f, 0.5f);
                slabs(p, 4, 12.0f, 180.0f, 340.0f);
                Powder(fx, p, s * 0.22f, 2);
                fx.Sound("glacial/block_rise", p, 4, 0.6f);
                fx.Shake(0.05f);
            }
            Beat last(fx, 1.02f);
            for (int w = 0; w < 2; ++w) {
                Beat beat(fx, 0.12f * static_cast<float>(w));
                Front(fx, c.at, s * (1.0f + 0.14f * static_cast<float>(w)), w == 0 ? ramp : R::Snow, {0.75f, 0.25f, 0.95f - 0.2f * static_cast<float>(w), 0.5f, 0.6f, 1}, 0.0f, 0.0f, 0.62f);
            }
            slabs(c.at, 10, 12.0f, s * 1.3f, 380.0f);
            Drift(fx, S::IceSnow, c.at, 60, {5.0f, s * 0.8f, 0.0f, kTau, 24.0f, 1.0f, 1.8f, s * 0.7f, 2.6f});
            Powder(fx, c.at, s, 12, 0.6f);
            fx.Sound("glacial/blizzard_big", c.at, 5, 1.0f);
            fx.Shake(0.4f);
            break;
        }
        case Act::Tick:  // snow driven over the broken ground
            if (Chance(fx, c, c.last ? 3.0f : 16.0f)) Drift(fx, S::IceSnow, Around(fx, c.at, s), 2, {4.4f, 90.0f, 0.35f, 0.8f, 14.0f, 0.6f, 1.1f, 6.0f, 2.4f});
            if (!c.last && Chance(fx, c, s > 200.0f ? 5.0f : 2.0f)) Cloud(fx, Around(fx, c.at, s * 0.9f), Rnd(fx, 24.0f, 44.0f), R::Snow, {1.2f, 0.1f, 0.42f, 0.0f, 0.65f, 2}, {46.0f, -14.0f});
            if (!c.last && Chance(fx, c, 3.0f)) Glints(fx, Around(fx, c.at, s * 0.8f), 1, 4.0f);
            break;
        case Act::Aura:  // its fur sheds snow, its breath smokes
            if (Chance(fx, c, 5.0f)) Drift(fx, S::IceSnow, c.at, 1, {4.0f, 18.0f, kPi * 0.5f, 2.4f, 26.0f, 1.0f, 1.0f, s * 0.9f, 2.0f});
            if (Chance(fx, c, 1.5f)) Cloud(fx, At(c.at, c.angle, s * 1.05f), s * 0.26f, R::Snow, {0.9f, 0.1f, 0.5f, 0.0f, 0.6f, 2}, {std::cos(c.angle) * 34.0f, std::sin(c.angle) * 34.0f - 10.0f});
            if (c.spread > 0.3f && Chance(fx, c, 2.0f)) Cloud(fx, At(c.at, c.angle + kPi, s * 0.7f), s * 0.3f, R::Snow, {0.7f, 0.05f, 0.4f, 0.0f, 0.6f, 1});
            break;
        default: break;
    }
}

// ---- Glacial Qilin: precision. Thin straight cuts, clear shards, a star where each one lands. ---------------------------
void GlacialQilin(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::QilinCrystal;
    const float s = c.size;
    // A cut star: three thin blades of light through one point.
    const auto star = [&](Vector2 at, float r, float turn, float life) {
        for (int i = 0; i < 3; ++i) {
            const float a = turn + kPi * static_cast<float>(i) / 3.0f, len = r * (i == 0 ? 1.0f : 0.62f);
            Streak(fx, At(at, a + kPi, len), At(at, a, len), r * (i == 0 ? 0.13f : 0.1f), ramp, {life, 0.7f, 1.0f, 0.5f, 0.15f, 2});
        }
        Mark(fx, S::Star4, at, r * 0.5f, turn, RampTone(ramp, 3), life * 0.8f, VfxLayer::Over, 1.3f, VfxBlend::Additive, 0.8f);
    };
    switch (c.act) {
        case Act::Shot:
            Streak(fx, c.at, At(c.at, c.angle, 62.0f), 7.0f, ramp, {0.18f, 0.7f, 1.0f, 0.4f, 0.15f, 2});
            Glints(fx, At(c.at, c.angle, 14.0f), 2, 5.0f);
            fx.Sound("glacial/bolt_shot", c.at, 1, 0.55f, 0.05f);
            break;
        case Act::Hit:
            star(c.at, s * 1.5f * c.power, c.angle, 0.3f);
            Shards(fx, c.at, 5, 5.0f, 170.0f, 170.0f, c.angle, 2.4f);
            Glints(fx, c.at, 3, s * 0.5f);
            fx.Sound("glacial/shard_hit", c.at, 2, 0.55f, 0.05f);
            break;
        case Act::Fly:
            if (Chance(fx, c, s > 15.0f ? 34.0f : 14.0f)) Glints(fx, At(c.at, c.angle + kPi, s), 1, s * 0.6f, s > 15.0f ? 9.0f : 6.0f);
            if (s > 15.0f && Chance(fx, c, 20.0f)) Streak(fx, c.at, At(c.at, c.angle + kPi, Rnd(fx, 70.0f, 120.0f)), 6.0f, ramp, {0.22f, 0.65f, 0.8f, 0.3f, 0.15f, 1});
            if (s > 15.0f && Chance(fx, c, 14.0f)) Shards(fx, c.at, 1, 3.6f, 60.0f, 80.0f, c.angle + kPi, 1.6f);
            break;
        case Act::Cast:  // Frost Lance: it is put together out of the air, then gone
            for (int i = 0; i < 6; ++i) {
                const float a = c.angle + 2.0f * (static_cast<float>(i) / 5.0f - 0.5f) * 2.4f;
                Streak(fx, At(At(c.at, c.angle, 26.0f), a, 92.0f), At(c.at, c.angle, 26.0f), 6.0f, ramp, {0.22f, 0.7f, 1.0f, 0.3f, 0.15f, 2});
            }
            Streak(fx, At(c.at, c.angle, 10.0f), At(c.at, c.angle, 210.0f), 17.0f, ramp, {0.26f, 0.65f, 1.0f, 0.6f, 0.2f, 1});
            Flash(fx, At(c.at, c.angle, 26.0f), 70.0f, ramp, 0.16f);
            Shards(fx, c.at, 6, 4.4f, 210.0f, 110.0f, c.angle, 1.4f);
            fx.Sound("glacial/lance_form", c.at, 3, 0.75f, 0.05f);
            fx.Sound("glacial/lance_throw", c.at, 3, 0.85f, 0.05f);
            break;
        case Act::Launch:
            star(c.at, 86.0f, c.angle, 0.32f);
            Spirit(fx, S::QilinSpirit, At(c.at, c.angle, 40.0f), 58.0f, c.angle, 480.0f, 0.38f, true, ramp);
            Shards(fx, c.at, 8, 5.0f, 190.0f, 180.0f, c.angle + kPi, 1.6f);
            fx.Sound("glacial/dash", c.at, 3, 0.85f, 0.05f);
            break;
        case Act::Dash:
            for (float side : {-1.0f, 1.0f}) {
                if (!Chance(fx, c, 24.0f)) continue;
                const Vector2 p = At(c.at, c.angle + side * kPi * 0.5f, Rnd(fx, 8.0f, 30.0f));
                Streak(fx, At(p, c.angle, 40.0f), At(p, c.angle + kPi, Rnd(fx, 110.0f, 170.0f)), Rnd(fx, 6.0f, 11.0f), ramp, {0.34f, 0.65f, 1.0f, 0.4f, 0.2f, 1});
            }
            if (Chance(fx, c, 30.0f)) Glints(fx, c.at, 1, 26.0f);
            if (Chance(fx, c, 16.0f)) Shards(fx, c.at, 1, 4.6f, 70.0f, 140.0f);
            break;
        case Act::RunDown:
            star(c.at, 78.0f, c.angle + 0.7f, 0.3f);
            Shards(fx, c.at, 6, 5.0f, 200.0f, 190.0f, c.angle, 1.8f);
            fx.Sound("glacial/slash", c.at, 3, 0.8f, 0.05f);
            break;
        case Act::Land:  // one line of light the whole way it came, and the cold along it breaks a moment later
            Streak(fx, c.from, At(c.at, c.angle, 60.0f), 20.0f, ramp, {0.4f, 0.6f, 1.0f, 0.6f, 0.2f, 1});
            star(c.at, std::max(80.0f, s), c.angle, 0.36f);
            Shards(fx, c.at, 10, 6.0f, 220.0f, 230.0f);
            for (int i = 0; i < 6; ++i) {
                Beat beat(fx, 0.06f + 0.03f * static_cast<float>(i));
                const Vector2 p = Lerp(c.from, c.at, (static_cast<float>(i) + 0.5f) / 6.0f);
                Blast(fx, p, 26.0f, ramp, {0.28f, 0.5f, 1.0f, 0.3f, 0.3f, 2}, 0.9f);
                Shards(fx, p, 3, 4.6f, 120.0f, 210.0f);
            }
            fx.Sound("glacial/shard_hit", c.at, 4, 0.85f, 0.04f);
            fx.Shake(0.15f);
            break;
        case Act::Bite: {  // Crystal Prison: blades of crystal come in from all round and close on it
            const float r = std::max(110.0f, s * 3.0f);
            for (int i = 0; i < 9; ++i) {
                const float a = kTau * static_cast<float>(i) / 9.0f;
                Beat beat(fx, 0.012f * static_cast<float>(i % 3));
                Travel(fx, S::IceShard, At(c.at, a, r), 19.0f, a + kPi, r / 0.3f * 0.86f, 0.0f, 0.29f, true, WHITE, VfxLayer::Over, VfxBlend::Alpha, 1.0f, 1.1f);
                Streak(fx, At(c.at, a, r), At(c.at, a, r * 0.2f), 7.0f, ramp, {0.34f, 0.65f, 0.85f, 0.3f, 0.2f, 1});
            }
            Glints(fx, c.at, 8, r * 0.8f);
            fx.Sound("glacial/crystal_rise", c.at, 3, 0.8f, 0.05f);
            fx.Shake(0.1f);
            Beat shut(fx, 0.3f);
            Flash(fx, c.at, r * 0.8f, ramp, 0.18f);
            star(c.at, r * 0.95f, 0.5f, 0.4f);
            Blast(fx, c.at, s * 1.9f, ramp, {0.4f, 0.5f, 1.0f, 0.6f, 0.3f, 2}, 0.95f);
            Shards(fx, c.at, 14, 6.4f, 230.0f, 280.0f);
            Trace(fx, c.at, s * 1.8f, ramp, 2.8f);
            fx.Sound("glacial/prison", c.at, 4, 0.9f);
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 130.0f, ramp, Matter::Ice);
            star(c.at, 110.0f, kUp, 0.5f);
            Glints(fx, c.at, 10, 90.0f);
            fx.Sound("glacial/crystal_rise", c.at, 4, 0.7f, 0.2f);
            fx.Sound("glacial/gather", c.at, 5, 0.9f, 0.2f);
            break;
        case Act::Windup:
            if (Chance(fx, c, 26.0f)) {
                const Vector2 p = Around(fx, c.at, 130.0f, 0.4f);
                Streak(fx, p, Lerp(p, c.at, 0.8f), 5.0f, ramp, {0.26f, 0.7f, 0.9f, 0.3f, 0.15f, 1});
            }
            if (Chance(fx, c, 24.0f)) Glints(fx, Add(c.at, {0.0f, -30.0f - 60.0f * c.spread}), 1, 60.0f, 11.0f);
            break;
        case Act::Zone: {  // Eternal Winter: the sky over the field turns to crystal; the lances themselves are Act::Fall
            Spirit(fx, S::QilinSpirit, Add(c.at, {0.0f, -s * 0.3f}), s * 0.3f, kUp, 44.0f, 1.0f, true, ramp);
            Flash(fx, c.at, s * 0.9f, ramp, 0.2f);
            star(c.at, s * 0.98f, 0.26f, 0.55f);
            Front(fx, c.at, s * 1.02f, ramp, {0.6f, 0.45f, 0.9f, 0.6f, 0.4f, 1}, 0.0f, 0.0f, 0.32f);
            Glints(fx, c.at, 26, s * 0.9f, 12.0f);
            Mist(fx, c.at, s * 0.85f, 16, s * 0.26f, 0.62f);
            for (int w = 0; w < 2; ++w) {  // the cold comes down and runs out over the ground
                Beat beat(fx, 0.16f + 0.18f * static_cast<float>(w));
                Front(fx, c.at, s * (0.95f + 0.12f * static_cast<float>(w)), w == 0 ? R::FoxSnow : ramp, {0.8f, 0.25f, 0.85f, 0.4f, 0.65f, 1}, 0.0f, 0.0f, 0.6f);
                Shards(fx, c.at, 14, 7.0f, s * 1.4f, 320.0f);
            }
            {
                std::vector<Post> posts;  // crystals open all over the field
                for (int i = 0; i < 14; ++i) posts.push_back({At(c.at, 2.4f * static_cast<float>(i), s * (0.25f + 0.05f * static_cast<float>(i))), Rnd(fx, 17.0f, 30.0f), 0.2f + 0.05f * static_cast<float>(i), Rnd(fx, -0.3f, 0.3f)});
                StandAll(fx, S::IceCluster2, posts, 3.4f, 0.2f);
            }
            Drift(fx, S::IceSnow, c.at, 36, {4.4f, 30.0f, 0.0f, kTau, 40.0f, 0.8f, 1.8f, s * 0.95f, 2.0f});
            for (int i = 0; i < 6; ++i) {  // six lances come down with the first beat, to mark the field
                Beat beat(fx, 0.05f * static_cast<float>(i));
                const Vector2 p = At(c.at, kTau * static_cast<float>(i) / 6.0f, s * 0.86f);
                Drop(fx, S::GlacialLance, p, 30.0f, {70.0f, -330.0f}, 0.24f, true, ramp);
                Beat land(fx, 0.24f);
                star(p, 62.0f, 1.8f, 0.3f);
                Shards(fx, p, 5, 6.0f, 150.0f, 230.0f);
            }
            fx.SoundLoop("glacial/storm_loop", c.at, c.time, 3, 0.55f);
            fx.Sound("glacial/winter_cast", c.at, 5, 1.0f, 0.2f);
            break;
        }
        case Act::Fall: {
            Drop(fx, S::GlacialLance, s < 1.0f ? Planted(c.at, 40.0f * s, 0.25f, 2.8f) : c.at, 44.0f * s, {110.0f, -430.0f}, 0.25f, true, ramp);
            Beat land(fx, 0.25f);
            Flash(fx, c.at, 74.0f * s, ramp, 0.13f);
            star(c.at, 92.0f * s, 1.82f, 0.32f);
            Blast(fx, c.at, 46.0f * s, ramp, {0.34f, 0.45f, 1.0f, 0.5f, 0.3f, 2}, 0.95f);
            Shards(fx, c.at, 12, 7.0f * s, 210.0f, 300.0f);
            Cloud(fx, c.at, 40.0f * s, R::Snow, {0.8f, 0.1f, 0.6f, 0.0f, 0.6f, 2}, {0.0f, -26.0f});
            Trace(fx, c.at, 44.0f * s, ramp, 2.4f);
            Mist(fx, c.at, 40.0f * s, 3, 54.0f * s, 0.6f);
            if (s < 1.0f) Plant(fx, S::GlacialLance, c.at, 40.0f * s, 0.25f, 1.6f, 2.8f, Color{196, 226, 255, 255});  // it stays stuck in the ground
            for (int i = 0; i < 4; ++i) {  // and ice opens round it
                const float a = kTau * (static_cast<float>(i) + 0.5f * fx.RandomUnit()) / 4.0f;
                Beat grow(fx, 0.03f * static_cast<float>(i));
                Stand(fx, i % 2 == 0 ? S::IceCluster1 : S::IceCluster3, At(c.at, a, Rnd(fx, 26.0f, 44.0f) * s), Rnd(fx, 15.0f, 24.0f) * s, Rnd(fx, -0.4f, 0.4f), 1.7f, 0.14f);
            }
            if (s < 1.0f && fx.RandomUnit() > 0.69f) break;
            fx.Sound("glacial/spear_impact", c.at, 3, 0.65f);
            fx.Sound("glacial/shatter", c.at, 2, 0.4f);
            break;
        }
        case Act::Tick:
            if (Chance(fx, c, c.last ? 4.0f : 14.0f)) Glints(fx, Around(fx, c.at, s * 0.95f), 1, 4.0f, c.last ? 7.0f : 10.0f);
            if (!c.last && Chance(fx, c, s > 200.0f ? 6.0f : 2.0f)) Mist(fx, Around(fx, c.at, s * 0.9f), 10.0f, 1, Clamp(s * 0.24f, 30.0f, 86.0f), 0.55f);
            if (!c.last && Chance(fx, c, 26.0f)) Drift(fx, S::IceSnow, Add(Around(fx, c.at, s), {0.0f, -40.0f}), 1, {4.4f, 40.0f, kPi * 0.5f, 0.7f, 30.0f, 0.5f, 1.3f, 4.0f, 2.0f});
            break;
        case Act::Aura:  // glints hang in the air round it, now and then a sliver of crystal falls off
            if (Chance(fx, c, 4.0f)) Glints(fx, c.at, 1, s * 1.2f, 7.0f);
            if (Chance(fx, c, 1.2f)) Shards(fx, c.at, 1, 3.4f, 24.0f, 110.0f);
            if (Chance(fx, c, 1.4f)) Drift(fx, S::IceShard, c.at, 1, {5.0f, 12.0f, kUp, 1.2f, -14.0f, 0.6f, 1.1f, s, 1.4f});
            break;
        default: break;
    }
}

// ---- Frost Wyrm: weather. Deep blue breath, wind with ice in it; it never touches the ground. ---------------------------
void FrostWyrm(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::WyrmStorm;
    const float s = c.size;
    const auto gust = [&](Vector2 at, float angle, float spread, float reach, int count, float life) {  // wind you can see: long blue strokes and flakes
        for (int i = 0; i < count; ++i) {
            const float a = angle + ((static_cast<float>(i) + 0.5f) / static_cast<float>(count) - 0.5f) * spread + Rnd(fx, -0.06f, 0.06f);
            Beat beat(fx, Rnd(fx, 0.0f, 0.08f));
            const Vector2 start = At(at, a, reach * Rnd(fx, 0.08f, 0.3f));
            Streak(fx, start, At(start, a + Rnd(fx, -0.1f, 0.1f), reach * Rnd(fx, 0.55f, 0.75f)), reach * Rnd(fx, 0.028f, 0.05f), ramp, {life * Rnd(fx, 0.8f, 1.2f), 0.45f, 0.95f, 0.3f, 0.45f, 2});
        }
        Drift(fx, S::IceSnow, at, count * 3, {4.6f, reach * 1.5f, angle, spread, 10.0f, 1.6f, 1.0f, reach * 0.12f, 3.0f});
    };
    const auto icebreak = [&](Vector2 at, float r) {  // cold that cannot be held any longer: a burst, splinters, a low spray of frost
        Blast(fx, at, r * 0.8f, ramp, {0.42f, 0.42f, 1.0f, 0.6f, 0.4f, 2}, 0.8f);
        Geyser(fx, at, r * 1.15f, ramp, 5, 2.2f, {0.42f, 0.4f, 0.95f, 0.3f, 0.4f, 2});
        Shards(fx, at, 7, r * 0.12f, r * 2.2f, 270.0f);
    };
    switch (c.act) {
        case Act::Shot:
            Breath(fx, c.at, c.angle, 0.8f, 50.0f, ramp, {0.22f, 0.45f, 1.0f, 0.4f, 0.4f, 2});
            fx.Sound("glacial/orb_shot", c.at, 1, 0.6f, 0.05f);
            break;
        case Act::Hit:
            Blast(fx, c.at, s * 1.1f * c.power, ramp, {0.34f, 0.42f, 1.0f, 0.5f, 0.45f, 2}, 0.7f);
            Swirl(fx, c.at, s * 1.4f, ramp, {0.45f, 0.4f, 0.85f, 0.3f, 0.5f, 1}, 0.7f, 3, 0.25f);
            Shards(fx, c.at, 4, 5.0f, 160.0f, 190.0f);
            fx.Sound("glacial/orb_hit", c.at, 2, 0.6f, 0.05f);
            break;
        case Act::Fly:
            if (Chance(fx, c, 22.0f)) Drift(fx, S::IceSnow, c.at, 1, {4.0f, 20.0f, c.angle + kPi, 1.2f, 0.0f, 1.0f, 0.6f, s * 0.6f, 3.0f});
            if (Chance(fx, c, 12.0f)) Cloud(fx, At(c.at, c.angle + kPi, s), s * 0.8f, ramp, {0.45f, 0.3f, 0.6f, 0.2f, 0.6f, 1});
            break;
        case Act::Cone:
            if (c.style == "g_breath") {  // Frost Breath: it does not stop at the first gust
                for (int w = 0; w < 3; ++w) {
                    Beat beat(fx, 0.09f * static_cast<float>(w));
                    Breath(fx, c.at, c.angle, c.spread * (0.8f + 0.1f * static_cast<float>(w)), s * (0.78f + 0.12f * static_cast<float>(w)), ramp, {0.55f, 0.42f, 0.95f, 0.7f, 0.5f, w == 1 ? 2 : 1});
                    gust(c.at, c.angle, c.spread * 0.92f, s, 5, 0.36f);
                    Shards(fx, At(c.at, c.angle, s * 0.35f), 6, 6.0f, s * 1.4f, 130.0f, c.angle, c.spread * 0.8f);
                }
                {
                    Beat beat(fx, 0.2f);
                    Front(fx, c.at, s * 1.02f, ramp, {0.5f, 0.4f, 1.0f, 0.5f, 0.5f, 2}, c.angle, c.spread, 0.4f);
                    for (float rel : {-0.32f, 0.0f, 0.32f}) Cloud(fx, At(c.at, c.angle + rel * c.spread, s * 0.8f), s * 0.17f, R::Snow, {1.1f, 0.1f, 0.6f, 0.0f, 0.6f, 2}, {std::cos(c.angle) * 40.0f, std::sin(c.angle) * 40.0f - 10.0f});
                }
                for (float rel : {-0.3f, 0.0f, 0.3f}) Trace(fx, At(c.at, c.angle + rel * c.spread, s * 0.68f), s * 0.2f, ramp, 2.8f);
                fx.Sound("glacial/breath", c.at, 4, 0.95f, 0.05f);
                fx.Sound("glacial/dragon_roar", c.at, 4, 0.85f, 0.15f);
                fx.Shake(0.15f);
                break;
            }
            // Ice Spikes: the cold runs out under the ground and breaks through in a line, faster than you can step aside
            fx.Sound("glacial/ground_crack", c.at, 3, 0.8f, 0.05f);
            Streak(fx, c.at, At(c.at, c.angle, s), 26.0f, ramp, {0.36f, 0.45f, 0.9f, 0.4f, 0.4f, 1});
            for (int i = 0; i < 9; ++i) {
                Beat beat(fx, 0.05f + 0.033f * static_cast<float>(i));
                const float rel = static_cast<float>(i) / 8.0f;
                const Vector2 p = At(c.at, c.angle + (i % 2 == 0 ? 1.0f : -1.0f) * c.spread * 0.2f, s * (0.16f + 0.8f * rel));
                icebreak(p, 40.0f + 34.0f * rel);
                Trace(fx, p, 34.0f + 16.0f * rel, ramp, 2.6f);
            }
            {
                std::vector<Post> posts;  // and the pillars it always had
                const int n = std::max(6, static_cast<int>(s / 52.0f));
                for (int i = 0; i < n; ++i) {
                    const float rel = static_cast<float>(i) / static_cast<float>(n - 1);
                    posts.push_back({At(At(c.at, c.angle, s * (0.17f + 0.81f * rel)), c.angle + kPi * 0.5f, Rnd(fx, -16.0f, 16.0f)), Rnd(fx, 60.0f, 78.0f) * (0.82f + 0.36f * rel), 0.06f + 0.036f * static_cast<float>(i), Rnd(fx, -0.08f, 0.08f)});
                }
                StandAll(fx, S::GlacialPillar, posts, 1.25f, 0.15f);
            }
            for (float t : {0.08f, 0.2f, 0.3f}) SoundAt(fx, t, "glacial/pillar", At(c.at, c.angle, s * 2.6f * t), 4, 0.6f);
            fx.Shake(0.16f);
            break;
        case Act::Pulse:  // Blizzard Wings: one beat to each side, then the storm closes over it
            Spirit(fx, S::WyrmSpirit, Add(c.at, {0.0f, -s * 0.36f}), s * 0.32f, kUp, 46.0f, 0.75f, true, ramp);
            for (float side : {0.0f, kPi}) {
                Breath(fx, c.at, side, 2.3f, s, ramp, {0.55f, 0.42f, 0.9f, 0.7f, 0.5f, 1});
                gust(c.at, side, 2.6f, s, 9, 0.42f);
            }
            fx.Sound("glacial/wing_beat", c.at, 4, 1.0f, 0.1f);
            fx.Shake(0.22f);
            {
                Beat beat(fx, 0.12f);
                Front(fx, c.at, s * 1.04f, ramp, {0.55f, 0.4f, 0.95f, 0.6f, 0.55f, 1}, 0.0f, 0.0f, 0.42f);
                Swirl(fx, c.at, s * 0.86f, ramp, {0.8f, 0.35f, 0.75f, 0.4f, 0.6f, 2}, 0.7f, 4, 0.2f);
                Shards(fx, c.at, 20, 6.4f, s * 1.5f, 220.0f);
                fx.Sound("glacial/gust", c.at, 4, 0.9f);
            }
            Powder(fx, c.at, s * 0.8f, 6, 0.5f);
            Trace(fx, c.at, s * 0.9f, ramp, 2.8f);
            break;
        case Act::Gather:
            Gather(fx, c.at, 150.0f, ramp, Matter::Ice);
            gust(c.at, 0.0f, kTau, 150.0f, 9, 0.4f);
            fx.Sound("glacial/dragon_roar", c.at, 4, 0.9f, 0.15f);
            fx.Sound("glacial/gather", c.at, 5, 0.9f, 0.2f);
            fx.Sound("glacial/wing_beat", c.at, 4, 0.8f, 0.1f);
            break;
        case Act::Windup:  // the storm is drawn in to the throat
            if (Chance(fx, c, 9.0f)) Swirl(fx, c.at, 110.0f - 40.0f * c.spread, ramp, {0.36f, 0.45f, 0.8f, 0.3f, 0.5f, 1}, 0.9f, 3, 0.25f);
            if (Chance(fx, c, 30.0f)) {
                const float a = Rnd(fx, 0.0f, kTau);
                Streak(fx, At(c.at, a, 190.0f), At(c.at, a + 0.4f, 40.0f), 7.0f, ramp, {0.28f, 0.5f, 0.9f, 0.3f, 0.4f, 1});
            }
            break;
        case Act::Zone: {  // Absolute Zero: a beam out of the storm cloud, and everything round it stops moving
            Spirit(fx, S::WyrmSpirit, Add(c.at, {0.0f, -s * 0.46f}), s * 0.28f, kUp, 30.0f, 0.95f, true, ramp);
            Mark(fx, S::FrostBeam, c.at, s * 0.55f, 0.0f, WHITE, 0.8f, VfxLayer::Top, 1.0f);  // the old beam, straight down (owner, 2026-12-23)
            Mark(fx, S::SoftGlow, c.at, s * 0.8f, 0.0f, RampTone(ramp, 2), 0.6f, VfxLayer::Under, 1.2f, VfxBlend::Additive, 0.55f);
            Flash(fx, c.at, s * 0.9f, ramp, 0.22f);
            Blast(fx, c.at, s * 0.52f, ramp, {0.6f, 0.45f, 1.0f, 0.9f, 0.4f, 2}, 0.6f);
            Shards(fx, c.at, 24, 9.0f, s * 1.3f, 390.0f);
            gust(c.at, 0.0f, kTau, s * 0.95f, 14, 0.5f);
            fx.SoundLoop("glacial/storm_loop", c.at, c.time, 3, 0.45f);
            fx.Sound("glacial/beam", c.at, 5, 1.0f, 0.1f);
            fx.Shake(0.55f);
            Beat wave(fx, 0.13f);
            for (int w = 0; w < 2; ++w) {
                Beat beat(fx, 0.12f * static_cast<float>(w));
                Front(fx, c.at, s * (0.92f + 0.16f * static_cast<float>(w)), w == 0 ? ramp : R::Snow, {0.6f, 0.38f, 0.95f - 0.2f * static_cast<float>(w), 0.6f, 0.5f, 1}, 0.0f, 0.0f, 0.5f);
            }
            {
                std::vector<Post> posts;
                for (int i = 0; i < 9; ++i) posts.push_back({At(c.at, 2.4f * static_cast<float>(i) + 0.8f, s * (0.3f + 0.075f * static_cast<float>(i))), Rnd(fx, 18.0f, 30.0f), 0.04f * static_cast<float>(i), Rnd(fx, -0.3f, 0.3f)});
                for (const Post& p : posts) {
                    Beat beat(fx, p.delay);
                    Shards(fx, p.at, 4, 6.0f, 150.0f, 240.0f);
                }
                StandAll(fx, S::IceCluster3, posts, 3.0f);
            }
            Mist(fx, c.at, s * 0.85f, 12, s * 0.24f, 0.5f);
            Powder(fx, c.at, s * 0.9f, 4, 0.4f);
            fx.Sound("glacial/freeze_wave", c.at, 4, 0.85f);
            break;
        }
        case Act::Fall:  // the frozen ground bursts here and there
            Pillar(fx, c.at, Rnd(fx, 160.0f, 205.0f) * s, 1.9f);
            icebreak(c.at, 62.0f * s);
            Flash(fx, c.at, 80.0f * s, ramp, 0.14f);
            Cloud(fx, c.at, 40.0f * s, R::Snow, {0.9f, 0.1f, 0.55f, 0.0f, 0.6f, 2}, {0.0f, -30.0f});
            fx.Sound("glacial/pillar", c.at, 4, 0.6f, 0.05f);
            fx.Shake(0.03f);
            break;
        case Act::Tick:
            if (Chance(fx, c, c.last ? 3.0f : 8.0f)) {
                const Vector2 p = Around(fx, c.at, s * 0.9f);
                Streak(fx, p, Add(p, {Rnd(fx, 60.0f, 120.0f), 16.0f}), 5.0f, ramp, {0.4f, 0.4f, 0.7f, 0.2f, 0.4f, 2});
            }
            if (!c.last && Chance(fx, c, 18.0f)) Drift(fx, S::IceSnow, Around(fx, c.at, s), 2, {4.4f, 150.0f, 0.25f, 0.4f, 10.0f, 0.4f, 0.9f, 6.0f, 3.0f});
            if (!c.last && Chance(fx, c, s > 200.0f ? 5.0f : 2.0f)) Cloud(fx, Around(fx, c.at, s * 0.8f), Rnd(fx, 34.0f, 66.0f), R::Snow, {1.2f, 0.1f, 0.34f, 0.0f, 0.65f, 1}, {70.0f, 0.0f});
            break;
        case Act::Aura:  // it carries its own wind
            if (Chance(fx, c, 3.5f)) {
                const float side = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
                const Vector2 p = At(c.at, c.angle + side * kPi * 0.5f, s * Rnd(fx, 0.8f, 1.35f));
                Streak(fx, At(p, c.angle, s * 0.3f), At(p, c.angle + kPi, s * Rnd(fx, 0.5f, 0.9f)), s * 0.09f, ramp, {0.4f, 0.4f, 0.75f, 0.2f, 0.4f, 1});
            }
            if (Chance(fx, c, 5.0f)) Drift(fx, S::IceSnow, c.at, 1, {3.8f, 34.0f, c.angle + kPi, 1.6f, 8.0f, 0.8f, 0.9f, s * 1.2f, 2.6f});
            if (Chance(fx, c, 1.4f)) Cloud(fx, At(c.at, c.angle, s * 1.2f), s * 0.2f, R::Snow, {0.8f, 0.1f, 0.45f, 0.0f, 0.6f, 2}, {std::cos(c.angle) * 40.0f, std::sin(c.angle) * 40.0f});
            break;
        default: break;
    }
}
}  // namespace art

void GlacialFreezeOn(EffectsSystem& fx, Vector2 at, float radius, bool boss) {
    using namespace math;
    const float r = radius * (boss ? 1.25f : 1.0f);
    for (int i = 0; i < 7; ++i) {
        const float a = kTau * static_cast<float>(i) / 7.0f;
        kit::Streak(fx, kit::At(at, a, r * 2.6f), kit::At(at, a, r * 0.7f), r * 0.22f, VfxRamp::QilinCrystal, {0.24f, 0.55f, 0.95f, 0.3f, 0.25f, 2});
    }
    kit::Blast(fx, at, r * 1.5f, VfxRamp::QilinCrystal, {0.34f, 0.4f, 0.9f, 0.5f, 0.35f, 1}, 0.9f);
    art::Powder(fx, at, r * 1.4f, 2, 0.6f);
    fx.Sound("glacial/freeze_on", at, 4, 0.85f, 0.04f);
}

void GlacialShatter(EffectsSystem& fx, Vector2 at, float radius, bool boss) {
    const float r = radius * (boss ? 1.3f : 1.0f);
    kit::Flash(fx, at, r * 2.8f, VfxRamp::QilinCrystal, 0.14f);
    kit::Blast(fx, at, r * 1.8f, VfxRamp::QilinCrystal, {0.36f, 0.45f, 1.0f, 0.5f, 0.3f, 2}, 0.95f);
    kit::Throw(fx, at, boss ? 14 : 8, kit::Matter::Ice, VfxRamp::QilinCrystal, {r * 0.3f, r * 6.0f, 300.0f, 0.0f, math::kTau, r * 0.6f, 1.8f, true, VfxSprite::IceCluster1});
    art::Shards(fx, at, boss ? 30 : 18, r * 0.19f, r * 7.0f, 270.0f);
    art::Powder(fx, at, r * 1.8f, boss ? 5 : 3, 0.6f);
    art::Glints(fx, at, 8, r * 1.4f);
    fx.Sound("glacial/shatter", at, 4, boss ? 1.0f : 0.85f, 0.04f);
    if (boss) fx.Shake(0.12f);
}

}  // namespace elymon::vfx
