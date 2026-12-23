#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BeastArt.h"
#include "systems/CombatSystem.h"
#include "systems/MythicVfx.h"

// Mythical Quake: the only three (with the yeti) whose blows break the ground. The behemoth is weight: huge brown clods,
// boulders, a wall of dust. The world turtle is land: green slabs with the grass still on them, jade light underneath. The
// gargoyle is cut stone: grey splinters, amber in the cracks, everything out of a dive.
namespace elymon::vfx::art {
using namespace math;
using namespace kit;
using S = VfxSprite;
using R = VfxRamp;

namespace {
constexpr float kUp = -kPi * 0.5f;
constexpr Color kMoss{96, 132, 62, 220};
constexpr Color kGranite{120, 124, 136, 215};

void Rocks(EffectsSystem& fx, Vector2 at, int count, S rock, float size, float speed, float lift, R ramp, float a = 0.0f, float spread = kTau, float life = 2.8f) {
    Throw(fx, at, count, Matter::Stone, ramp, {size, speed, lift, a, spread, size, life, true, rock});
}
void Grit(EffectsSystem& fx, Vector2 at, int count, R ramp, float size, float speed, float lift, float a = 0.0f, float spread = kTau) {
    Throw(fx, at, count, Matter::Stone, ramp, {size, speed, lift, a, spread, size * 2.0f, 1.9f});
}
// The sounds of rock going up and coming down again half a second later.
void Tumble(EffectsSystem& fx, Vector2 at, int count, float reach, float first, float step) {
    for (int i = 0; i < count; ++i) {
        const float t = first + step * static_cast<float>(i);
        const Vector2 p = At(at, 2.4f * static_cast<float>(i), reach);
        SoundAt(fx, t, "quake/boulder", p, 3, 0.7f);
        SoundAt(fx, t + 0.5f, "quake/impact", p, 2, 0.55f);
    }
}
// What the areas share: they rumble a little, they creak, crumbs roll.
void Creak(EffectsSystem& fx, const Cue& c) {
    switch (c.index) {
        case quake_zone::kFortress: if (Chance(fx, c, 0.7f)) fx.Sound("quake/grind", c.at, 1, 0.35f, 0.5f); break;
        case quake_zone::kShell: if (Chance(fx, c, 0.4f)) fx.Shake(0.05f); break;
        case quake_zone::kWalls: if (c.power < 0.95f && fx.RandomUnit() < 2.5f * c.time) fx.Sound("quake/rubble", c.at, 2, 0.5f, 0.15f); break;
        case quake_zone::kBroken: if (Chance(fx, c, 0.6f)) fx.Sound("quake/grind", c.at, 1, 0.4f, 0.4f); break;
        case quake_zone::kRuins: if (Chance(fx, c, 0.32f)) fx.Sound("quake/rubble", c.at, 1, 0.3f, 0.3f); break;
        case quake_zone::kDustWhirl:
        case quake_zone::kPillars:
        case quake_zone::kHidden: break;
        default: if (Chance(fx, c, 0.5f)) fx.Shake(0.06f); break;
    }
}
}  // namespace

// ---- Behemoth: weight. ---------------------------------------------------------------------------------------------------
void Behemoth(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::BehemothDust;
    const float s = c.size;
    const Color ore = Alpha(R::PangolinOre, 1, 0.45f);
    const auto crash = [&](Vector2 at, float r, float force, float life) {
        Shatter(fx, at, r * 0.74f, {force, life, ore, {}, 0.0f, 0.0f});
        Blast(fx, at, r * 0.55f, ramp, {0.46f, 0.12f, 1.0f, 0.0f, 0.5f, 1}, 0.65f);
        Thud(fx, at, r * 1.15f, ramp, 0.5f);
        Grit(fx, at, 14 + static_cast<int>(r * 0.04f), ramp, 6.5f, r * 1.6f, 320.0f * force);
        Dust(fx, at, r * 1.1f, 8, ramp);
    };
    switch (c.act) {
        case Act::Strike:  // Titan Tusk
            for (float side : {-1.0f, 1.0f}) Claws(fx, At(c.at, c.angle, -s * 0.8f), c.angle + side * 0.12f, 1.3f, s * 1.1f, ramp, 1, side < 0.0f, {0.3f, 0.12f, 1.0f, 0.0f, 0.4f, 2}, 0.8f);
            Grit(fx, c.at, 9, ramp, 5.0f, 170.0f, 220.0f, c.angle, 2.4f);
            Dust(fx, c.at, s * 1.1f, 3, ramp, c.angle, 2.4f);
            if (c.last) {
                Shatter(fx, c.at, s * 1.5f, {0.8f, 2.4f, ore, {}, 0.0f, 0.0f});
                Rocks(fx, c.at, 3, S::QuakeBoulder, 10.0f, 130.0f, 270.0f, ramp);
            }
            fx.Sound("quake/tusk", c.at, 2, 0.75f, 0.04f);
            fx.Shake(0.05f);
            break;
        case Act::Hit:
            Blast(fx, c.at, s * 0.9f * c.power, ramp, {0.32f, 0.12f, 1.0f, 0.0f, 0.5f, 2}, 0.7f);
            Grit(fx, c.at, 7, ramp, 4.6f, 150.0f, 210.0f, c.angle, 2.6f);
            break;
        case Act::Pulse:  // Titan Slam: it rears; the feet come down 0.23 s later
            fx.Sound("quake/roar_behemoth", c.at, 4, 0.75f, 0.4f);
            Dust(fx, c.at, s * 0.5f, 5, ramp);
            {
                Beat down(fx, 0.23f);
                crash(c.at, s, 1.5f, 4.2f);
                Flash(fx, c.at, s * 0.5f, ramp, 0.14f);
                Rocks(fx, c.at, 8, S::QuakeBoulder, 17.0f, s * 0.95f, 390.0f, ramp);
                fx.Sound("quake/slam", c.at, 5, 1.0f);
                fx.Sound("quake/rumble", c.at, 3, 0.8f);
                fx.Shake(0.42f);
                Beat after(fx, 0.12f);
                Thud(fx, c.at, s * 1.35f, R::Dust, 0.65f);
                Dust(fx, c.at, s * 1.35f, 8, R::Dust);
            }
            Tumble(fx, c.at, 6, s * 0.6f, 0.35f, 0.018f);
            break;
        case Act::Launch:  // Mountain Charge
            crash(c.at, 92.0f, 0.9f, 2.4f);
            fx.Sound("quake/charge", c.at, 4, 0.95f, 0.2f);
            fx.Sound("quake/roar_behemoth", c.at, 3, 0.6f, 0.3f);
            fx.Shake(0.2f);
            break;
        case Act::Dash:
            if (Chance(fx, c, 24.0f)) Dust(fx, At(c.at, c.angle + kPi, 34.0f), 96.0f, 1, ramp, c.angle + kPi, 1.5f);
            if (Chance(fx, c, 24.0f)) Grit(fx, At(c.at, c.angle, 20.0f), 3, ramp, 6.4f, 210.0f, 260.0f, c.angle, 2.8f);
            if (Chance(fx, c, 12.0f)) Rocks(fx, c.at, 1, S::QuakeBoulder, 12.0f, 150.0f, 280.0f, ramp, c.angle, 2.6f, 2.2f);
            if (Chance(fx, c, 8.0f)) Front(fx, At(c.at, c.angle, 20.0f), 92.0f, ramp, {0.28f, 0.12f, 0.9f, 0.0f, 0.6f, 1}, c.angle, 1.6f, 0.45f);
            if (Chance(fx, c, 8.0f)) fx.Sound("quake/rubble", c.at, 2, 0.55f, 0.1f);
            if (Chance(fx, c, 5.0f)) fx.Shake(0.06f);
            break;
        case Act::RunDown:
            Blast(fx, c.at, 58.0f, ramp, {0.34f, 0.12f, 1.0f, 0.0f, 0.5f, 2}, 0.7f);
            Rocks(fx, c.at, 2, S::QuakeBoulder, 11.0f, 190.0f, 280.0f, ramp, c.angle, 2.0f, 2.2f);
            fx.Sound("quake/impact", c.at, 3, 0.8f, 0.04f);
            fx.Shake(0.08f);
            break;
        case Act::Land:
            Furrow(fx, Lerp(c.from, c.at, 0.12f), c.at, 44.0f, {1.0f, 3.4f, ore, {}, 0.0f, 0.0f});
            crash(c.at, s * 1.1f, 1.25f, 3.6f);
            Rocks(fx, c.at, 6, S::QuakeBoulder, 15.0f, s * 1.3f, 350.0f, ramp, c.angle, 3.2f);
            fx.Sound("quake/slam", c.at, 5, 1.0f, 0.05f);
            fx.Shake(0.35f);
            break;
        case Act::Buff:  // Stone Fortress: the earth climbs up round it (the stones that stay are drawn with the zone)
            Shatter(fx, c.at, s * 0.8f, {0.7f, 2.2f, ore, {}, 0.0f, 0.0f});
            for (int i = 0; i < 10; ++i) {
                const float a = kTau * static_cast<float>(i) / 10.0f;
                Travel(fx, S::QuakeBoulder, At(c.at, a, s * 1.3f), Rnd(fx, 11.0f, 17.0f), a + kPi, s * 2.4f, 1.5f, 0.42f, false, WHITE, VfxLayer::Over, VfxBlend::Alpha, 1.0f, 1.1f);
            }
            Dust(fx, c.at, s * 1.2f, 8, ramp);
            Front(fx, c.at, s * 1.1f, ramp, {0.45f, 0.12f, 0.9f, 0.0f, 0.55f, 1}, 0.0f, 0.0f, 0.45f);
            fx.Sound("quake/fortress", c.at, 4, 0.95f, 0.2f);
            fx.Shake(0.15f);
            break;
        case Act::Gather:
            Gather(fx, c.at, 170.0f, ramp, Matter::Stone);
            Shatter(fx, c.at, 88.0f, {0.6f, 1.8f, ore, {}, 0.0f, 0.0f});
            Dust(fx, c.at, 130.0f, 8, ramp);
            fx.Sound("quake/grind", c.at, 3, 0.7f, 0.2f);
            fx.Sound("quake/roar_behemoth", c.at, 4, 1.0f, 0.4f);
            break;
        case Act::Windup:  // the field can feel it coming: grit starts to jump
            if (Chance(fx, c, 26.0f)) Grit(fx, Around(fx, c.at, s * 0.4f * (0.4f + c.spread)), 2, ramp, 4.6f, 20.0f, 130.0f + 180.0f * c.spread);
            if (Chance(fx, c, 9.0f)) Dust(fx, Around(fx, c.at, 150.0f, 0.3f), 50.0f, 1, ramp);
            if (Chance(fx, c, 4.6f)) fx.Shake(0.04f + 0.12f * c.spread);
            break;
        case Act::Zone:  // Worldbreaker: the first blow; rocks keep bursting out (Act::Fall), then it all gives in (Act::Burst)
            crash(c.at, s * 0.62f, 1.4f, 11.8f);
            Spirit(fx, S::BehemothSpirit, Add(c.at, {0.0f, -s * 0.34f}), s * 0.32f, kUp, 36.0f, 1.0f, true, ramp);
            Rocks(fx, c.at, 9, S::QuakeBoulder, 18.0f, s * 0.8f, 430.0f, ramp);
            Thud(fx, c.at, s * 1.05f, R::Dust, 0.7f);
            fx.SoundLoop("quake/rumble_loop", c.at, c.time, 3, 0.7f);
            fx.Sound("quake/roar_behemoth", c.at, 4, 0.9f, 0.3f);
            fx.Sound("quake/slam", c.at, 5, 1.0f, 0.05f);
            fx.Shake(0.6f);
            break;
        case Act::Fall:
            Blast(fx, c.at, 74.0f * s, ramp, {0.42f, 0.14f, 1.0f, 0.0f, 0.5f, 2}, 0.75f);
            Rocks(fx, c.at, 3, S::QuakeBoulder, 21.0f * s, 90.0f, 330.0f, ramp, 0.0f, kTau, 3.4f);
            Grit(fx, c.at, 12, ramp, 7.0f, 150.0f, 340.0f);
            Dust(fx, c.at, 96.0f * s, 4, ramp);
            SoundAt(fx, 0.08f, "quake/boulder", c.at, 3, 0.7f);
            SoundAt(fx, 0.58f, "quake/impact", c.at, 2, 0.55f);
            fx.Shake(0.1f);
            break;
        case Act::Burst:
            if (c.index == quake_zone::kShell) break;
            Shatter(fx, c.at, s * 0.88f, {2.0f, 8.8f, Alpha(R::PangolinOre, 1, 0.7f), {}, 0.0f, 0.0f});
            Blast(fx, c.at, s * 0.66f, ramp, {0.6f, 0.08f, 1.0f, 0.0f, 0.5f, 1}, 0.65f);  // under the pet: it must stay seen
            Rocks(fx, c.at, 20, S::QuakeBoulder, 25.0f, s * 1.0f, 480.0f, ramp, 0.0f, kTau, 7.0f);  // they lie there until the ground closes
            Grit(fx, c.at, 40, ramp, 8.0f, s * 1.3f, 450.0f);
            for (int w = 0; w < 2; ++w) {
                Beat beat(fx, 0.14f * static_cast<float>(w));
                Thud(fx, c.at, s * (1.0f + 0.22f * static_cast<float>(w)), w == 0 ? ramp : R::Dust, 0.7f);
                Dust(fx, c.at, s * (1.0f + 0.2f * static_cast<float>(w)), 10, w == 0 ? ramp : R::Dust);
            }
            fx.Sound("quake/collapse", c.at, 5, 1.0f, 0.05f);
            SoundAt(fx, 0.35f, "quake/rumble", c.at, 4, 0.9f);
            fx.Shake(0.85f);
            break;
        case Act::Tick:
            Creak(fx, c);
            if (c.index == quake_zone::kRuins) {
                if (Chance(fx, c, 2.4f)) Cloud(fx, Around(fx, c.at, s * 0.8f), Rnd(fx, 24.0f, 40.0f), ramp, {1.3f, 0.0f, 0.4f, 0.0f, 0.7f, 2}, {Rnd(fx, -14.0f, 14.0f), -20.0f});
                if (Chance(fx, c, 2.0f)) Grit(fx, Around(fx, c.at, s * 0.8f), 1, ramp, 4.4f, 24.0f, 120.0f);
            } else if (c.index == quake_zone::kFortress) {
                if (Chance(fx, c, 7.0f)) Grit(fx, Around(fx, c.at, s * 0.7f), 1, ramp, 4.0f, 30.0f, 110.0f);
            } else if (c.index != quake_zone::kHidden && Chance(fx, c, 12.0f)) {
                Grit(fx, Around(fx, c.at, s * 0.9f), 2, ramp, 5.0f, 30.0f, 220.0f);
            }
            break;
        case Act::Aura:  // dust falls off it with every step
            if (Chance(fx, c, 1.4f + 5.0f * c.spread)) Cloud(fx, At(c.at, c.angle + kPi, s * Rnd(fx, 0.3f, 0.9f)), s * 0.3f, ramp, {0.8f, 0.0f, 0.4f, 0.0f, 0.7f, 1}, {0.0f, -12.0f});
            if (Chance(fx, c, 2.2f)) Grit(fx, Around(fx, c.at, s * 0.8f), 1, ramp, 3.4f, 14.0f, 40.0f);
            if (Chance(fx, c, 1.2f)) Motes(fx, c.at, s, 1, R::PangolinOre, 2.6f, 40.0f);
            break;
        default: break;
    }
}

// ---- World Turtle: land. Slabs with the grass still on them, jade light under. -------------------------------------------
void WorldTurtle(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::TurtleMoss;
    const float s = c.size;
    const Color jade = Alpha(ramp, 2, 0.7f);
    const auto leaves = [&](Vector2 at, int count, float speed, float from) {
        Drift(fx, S::Leaf, at, count, {5.6f, speed, 0.0f, kTau, 40.0f, 1.7f, 1.2f, from, 6.0f});
    };
    const auto slabs = [&](Vector2 at, int count, float size, float speed, float lift, float a = 0.0f, float spread = kTau) {
        Throw(fx, at, count, Matter::Clod, ramp, {size, speed, lift, a, spread, size, 2.8f, true});
        Rocks(fx, at, (count + 1) / 2, S::RockShard, size * 0.9f, speed * 1.1f, lift, ramp, a, spread);
    };
    switch (c.act) {
        case Act::Strike:  // Ancient Jaw
            Jaws(fx, c.at, c.angle, s * 0.72f, ramp, {0.36f, 0.16f, 1.0f, 0.0f, 0.4f, 2});
            Grit(fx, c.at, 6, ramp, 4.6f, 130.0f, 200.0f, c.angle, 2.4f);
            if (c.last) {
                Shatter(fx, c.at, s * 1.5f, {0.7f, 2.4f, jade, kMoss, 0.0f, 0.0f});
                leaves(c.at, 5, 110.0f, 20.0f);
            }
            fx.Sound("quake/jaw", c.at, 2, 0.7f, 0.04f);
            break;
        case Act::Hit:
            Blast(fx, c.at, s * 0.85f * c.power, ramp, {0.32f, 0.16f, 1.0f, 0.0f, 0.5f, 2}, 0.7f);
            Grit(fx, c.at, 5, ramp, 4.4f, 130.0f, 200.0f, c.angle, 2.4f);
            break;
        case Act::Cone: {  // Tectonic Stomp: the split runs out from its foot, the land on both sides tips up
            fx.Sound("quake/roar_turtle", c.at, 3, 0.6f, 0.3f);
            Beat down(fx, 0.17f);
            const Vector2 foot = At(c.at, c.angle, 36.0f);
            Shatter(fx, foot, 84.0f, {1.0f, 3.2f, jade, kMoss, 0.0f, 0.0f});
            Furrow(fx, foot, At(c.at, c.angle, s * 0.96f), 40.0f, {1.35f, 3.6f, jade, kMoss, 0.0f, 0.0f});
            Thud(fx, foot, 150.0f, ramp, 0.45f);
            Dust(fx, foot, 130.0f, 6, ramp);
            fx.Sound("quake/stomp", c.at, 5, 1.0f);
            fx.Sound("quake/rumble", c.at, 3, 0.75f);
            fx.Shake(0.3f);
            for (int i = 0; i < 6; ++i) {
                Beat beat(fx, 0.04f + 0.03f * static_cast<float>(i));
                const Vector2 p = At(c.at, c.angle + (i % 2 == 0 ? 1.0f : -1.0f) * c.spread * 0.24f, s * (0.24f + 0.13f * static_cast<float>(i)));
                Blast(fx, p, 48.0f, ramp, {0.4f, 0.16f, 1.0f, 0.0f, 0.5f, 2}, 0.7f);
                slabs(p, 3, 12.0f, 100.0f, 310.0f);
                Dust(fx, p, 62.0f, 2, ramp);
                leaves(p, 2, 90.0f, 16.0f);
                }
            for (int i = 0; i < 4; ++i) SoundAt(fx, i == 0 ? 0.04f : 0.05f, "quake/crack", At(c.at, c.angle, s * (0.3f + 0.2f * static_cast<float>(i))), 3, 0.75f);
            Tumble(fx, At(c.at, c.angle, s * 0.55f), 4, 90.0f, 0.2f, 0.01f);
            break;
        }
        case Act::Buff:  // Fortress Shell
            Dome(fx, c.at, s * 0.72f, ramp, {0.7f, 0.2f, 0.7f, 0.2f, 0.4f, 2});
            Front(fx, c.at, s * 0.9f, ramp, {0.45f, 0.18f, 0.9f, 0.0f, 0.5f, 1}, 0.0f, 0.0f, 0.4f);
            slabs(c.at, 5, 9.0f, 90.0f, 200.0f);
            Dust(fx, c.at, s * 0.9f, 6, ramp);
            leaves(c.at, 6, 100.0f, 30.0f);
            fx.Sound("quake/shell", c.at, 4, 0.9f, 0.2f);
            fx.Shake(0.12f);
            break;
        case Act::Zone:  // Earth Guardian: a rampart thrown up all round (the stones are drawn with the zone)
            Thud(fx, c.at, s * 1.05f, ramp, 0.5f);
            Shatter(fx, c.at, 80.0f, {0.8f, 2.4f, jade, kMoss, 0.0f, 0.0f});
            fx.SoundLoop("quake/grind_loop", c.at, c.time, 2, 0.35f);
            fx.Sound("quake/stomp", c.at, 5, 1.0f, 0.05f);
            fx.Shake(0.3f);
            for (int i = 0; i < 9; ++i) {
                Beat beat(fx, 0.041f * static_cast<float>(i));
                const Vector2 p = At(c.at, kTau * static_cast<float>((i * 4) % 9) / 9.0f, s);
                Blast(fx, p, 44.0f, ramp, {0.36f, 0.16f, 1.0f, 0.0f, 0.5f, 1}, 0.7f);
                Grit(fx, p, 5, ramp, 6.0f, 100.0f, 270.0f);
                Dust(fx, p, 70.0f, 2, ramp);
                leaves(p, 1, 80.0f, 14.0f);
                fx.Sound("quake/wall", p, 3, 0.7f, i == 0 ? 0.04f : 0.0f);
            }
            break;
        case Act::Gather:
            Gather(fx, c.at, 170.0f, ramp, Matter::Clod);
            Shatter(fx, c.at, 92.0f, {0.6f, 1.8f, jade, kMoss, 0.0f, 0.0f});
            leaves(c.at, 12, 90.0f, 90.0f);
            fx.Sound("quake/grind", c.at, 3, 0.7f, 0.2f);
            fx.Sound("quake/roar_turtle", c.at, 4, 0.95f, 0.4f);
            break;
        case Act::Windup:
            if (Chance(fx, c, 20.0f)) Throw(fx, Around(fx, c.at, s * 0.4f * (0.4f + c.spread)), 1, Matter::Clod, ramp, {6.0f, 20.0f, 150.0f + 170.0f * c.spread, 0.0f, kTau, 4.0f, 1.2f});
            if (Chance(fx, c, 14.0f)) Motes(fx, c.at, 150.0f, 1, ramp, 3.4f, 90.0f);
            if (Chance(fx, c, 4.6f)) fx.Shake(0.04f + 0.12f * c.spread);
            break;
        case Act::Nova: {  // Continental Collapse: the land breaks into countries, each lifts, the whole drops back
            Shatter(fx, c.at, s * 0.9f, {2.1f, 8.6f, Alpha(ramp, 2, 0.95f), kMoss, 0.0f, 0.0f});
            Spirit(fx, S::TurtleSpirit, Add(c.at, {0.0f, -s * 0.34f}), s * 0.32f, kUp, 34.0f, 1.1f, true, ramp);
            Blast(fx, c.at, s * 0.48f, ramp, {0.6f, 0.08f, 1.0f, 0.1f, 0.5f, 1}, 0.6f);
            slabs(c.at, 14, 19.0f, s * 0.95f, 470.0f);
            Rocks(fx, c.at, 18, S::QuakeBoulder, 24.0f, s * 1.0f, 460.0f, ramp, 0.0f, kTau, 7.0f);  // they lie there until the ground closes
            Grit(fx, c.at, 30, ramp, 7.0f, s * 1.2f, 420.0f);
            leaves(c.at, 24, s * 0.8f, s * 0.5f);
            Thud(fx, c.at, s * 1.05f, ramp, 0.7f);
            fx.Sound("quake/collapse", c.at, 5, 1.0f, 0.05f);
            fx.Shake(0.7f);
            constexpr float kSplit[3] = {0.12f, 0.27f, 0.43f};
            for (int w = 0; w < 3; ++w) {
                Beat beat(fx, kSplit[w]);
                const float far = s * (0.4f + 0.22f * static_cast<float>(w));
                for (int i = 0; i < 4; ++i) {
                    Beat next(fx, 0.03f * static_cast<float>(i));
                    const Vector2 p = At(c.at, 1.1f * static_cast<float>(w) + kPi * 0.5f * static_cast<float>(i) + Rnd(fx, -0.25f, 0.25f), far);
                    Blast(fx, p, s * 0.17f, ramp, {0.42f, 0.18f, 1.0f, 0.2f, 0.5f, 2}, 0.7f);
                    slabs(p, 3, 15.0f, 90.0f, 380.0f);
                    Dust(fx, p, s * 0.2f, 2, ramp);
                }
                std::vector<Post> blocks;  // whole blocks of the land heaved up, band after band (the old turtle's; owner, 2026-12-23)
                const int n = 5 + 2 * w;
                for (int i = 0; i < n; ++i) blocks.push_back({At(c.at, kTau * (static_cast<float>(i) + Rnd(fx, 0.0f, 0.6f)) / static_cast<float>(n), s * (0.36f + 0.25f * static_cast<float>(w)) * Rnd(fx, 0.88f, 1.12f)), Rnd(fx, 46.0f, 62.0f) * (1.0f + 0.14f * static_cast<float>(w)), Rnd(fx, 0.0f, 0.08f), Rnd(fx, -0.3f, 0.3f)});
                StandAll(fx, S::StrataPlate, blocks, 1.7f, 0.15f);
                fx.Sound("quake/crack", c.at, 4, 0.9f);
                fx.Shake(0.17f);
            }
            Beat drop(fx, 0.6f);
            for (int w = 0; w < 2; ++w) {
                Beat beat(fx, 0.13f * static_cast<float>(w));
                Thud(fx, c.at, s * (1.05f + 0.18f * static_cast<float>(w)), w == 0 ? ramp : R::Dust, 0.75f);
            }
            Dust(fx, c.at, s * 1.15f, 12, R::Dust);
            slabs(c.at, 8, 13.0f, s * 0.8f, 330.0f);
            fx.Sound("quake/rumble", c.at, 4, 1.0f);
            fx.Shake(0.4f);
            break;
        }
        case Act::Fall:
            Blast(fx, c.at, 70.0f * s, ramp, {0.42f, 0.18f, 1.0f, 0.0f, 0.5f, 2}, 0.75f);
            slabs(c.at, 4, 16.0f * s, 90.0f, 340.0f);
            break;
        case Act::Burst:
            if (c.index != quake_zone::kShell) break;
            Shatter(fx, c.at, s * 0.8f, {1.5f, 3.8f, jade, kMoss, 0.0f, 0.0f});  // Fortress Shell lets go of everything it took
            Blast(fx, c.at, s * 0.7f, ramp, {0.5f, 0.2f, 1.0f, 0.4f, 0.5f, 2}, 0.65f);
            Front(fx, c.at, s * 1.08f, ramp, {0.5f, 0.2f, 0.95f, 0.3f, 0.5f, 1}, 0.0f, 0.0f, 0.55f);
            slabs(c.at, 10, 14.0f, s * 1.4f, 360.0f);
            Dust(fx, c.at, s * 1.1f, 8, ramp);
            leaves(c.at, 12, s * 1.1f, 40.0f);
            fx.Sound("quake/shell_burst", c.at, 5, 1.0f, 0.05f);
            fx.Shake(0.4f);
            break;
        case Act::Tick:
            Creak(fx, c);
            if (c.index == quake_zone::kHidden) break;
            if (Chance(fx, c, c.index == quake_zone::kRuins ? 2.4f : 4.0f)) Motes(fx, c.at, s * 0.85f, 1, ramp, 3.4f, 60.0f);
            if (Chance(fx, c, c.index == quake_zone::kRuins ? 1.4f : 2.4f)) leaves(Around(fx, c.at, s * 0.8f), 1, 30.0f, 6.0f);
            if (c.index == quake_zone::kRuins && Chance(fx, c, 2.0f)) Cloud(fx, Around(fx, c.at, s * 0.8f), Rnd(fx, 24.0f, 40.0f), R::Dust, {1.3f, 0.0f, 0.36f, 0.0f, 0.7f, 2}, {Rnd(fx, -14.0f, 14.0f), -18.0f});
            break;
        case Act::Aura:  // a small country of its own: leaves, spores of light
            if (Chance(fx, c, 0.9f)) leaves(Around(fx, c.at, s * 0.8f), 1, 24.0f, 4.0f);
            if (Chance(fx, c, 2.6f)) Motes(fx, c.at, s, 1, ramp, 2.8f, 46.0f);
            if (Chance(fx, c, 2.4f * c.spread)) Cloud(fx, At(c.at, c.angle + kPi, s * 0.7f), s * 0.26f, R::Dust, {0.7f, 0.0f, 0.36f, 0.0f, 0.7f, 1}, {0.0f, -10.0f});
            break;
        default: break;
    }
}

// ---- Gargoyle: cut stone falling out of the sky. -------------------------------------------------------------------------
void Gargoyle(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::GargoyleGranite;
    const float s = c.size;
    const Color amber = Alpha(R::PangolinOre, 2, 0.9f);
    const auto splinters = [&](Vector2 at, int count, float size, float speed, float lift, float a = 0.0f, float spread = kTau) {
        Rocks(fx, at, count, S::RockShard, size, speed, lift, ramp, a, spread, 2.2f);
        Grit(fx, at, count * 2, ramp, size * 0.45f, speed * 1.2f, lift, a, spread);
    };
    const auto gust = [&](Vector2 at, float angle, float spread, float reach, int count) {
        for (int i = 0; i < count; ++i) {
            const float a = angle + ((static_cast<float>(i) + 0.5f) / static_cast<float>(count) - 0.5f) * spread + Rnd(fx, -0.1f, 0.1f);
            const Vector2 from = At(at, a, reach * Rnd(fx, 0.1f, 0.35f));
            Streak(fx, from, At(from, a, reach * Rnd(fx, 0.45f, 0.65f)), reach * Rnd(fx, 0.03f, 0.05f), ramp, {Rnd(fx, 0.28f, 0.4f), 0.15f, 0.7f, 0.0f, 0.6f, 1});
        }
    };
    switch (c.act) {
        case Act::Strike:
            Claws(fx, At(c.at, c.angle, -s * 0.7f), c.angle, 1.6f, s * 1.2f, ramp, 3, fx.RandomUnit() < 0.5f, {0.28f, 0.2f, 1.0f, 0.2f, 0.25f, 2}, 0.6f);
            splinters(c.at, 2, 7.0f, 160.0f, 190.0f, c.angle, 2.0f);
            fx.Sound("quake/claw", c.at, 2, 0.65f, 0.04f);
            if (c.last) {
                Beat beat(fx, 0.05f);
                Shatter(fx, c.at, s * 1.4f, {0.9f, 2.4f, amber, kGranite, 0.0f, 0.0f});
                Blast(fx, c.at, s * 1.1f, ramp, {0.36f, 0.25f, 1.0f, 0.2f, 0.4f, 2}, 0.8f);
                fx.Sound("quake/impact", c.at, 3, 0.85f);
                fx.Shake(0.14f);
            }
            break;
        case Act::Hit:
            Blast(fx, c.at, s * 0.8f * c.power, ramp, {0.3f, 0.2f, 1.0f, 0.1f, 0.4f, 2}, 0.8f);
            splinters(c.at, 2, 6.0f, 150.0f, 190.0f, c.angle, 2.4f);
            break;
        case Act::Bite:
        case Act::Follow: {  // Stone Talons: one foot, then the other
            const bool first = c.act == Act::Bite;
            const float r = std::max(84.0f, s * 2.2f);
            Claws(fx, At(c.at, c.angle, -r * 0.6f), c.angle + (first ? -0.4f : 0.4f), 1.6f, r, ramp, 3, !first, {0.34f, 0.22f, 1.0f, 0.3f, 0.25f, 2}, 0.75f);
            splinters(c.at, first ? 3 : 6, 9.0f, 190.0f, 240.0f);
            Drift(fx, S::Spark, c.at, 6, {3.4f, 220.0f, 0.0f, kTau, 120.0f, 1.5f, 0.5f, 10.0f, 0.0f, RampTone(R::PangolinOre, 2), true, 2});
            if (first) {
                fx.Sound("quake/claw", c.at, 3, 0.85f, 0.03f);
                fx.Sound("quake/shard", c.at, 2, 0.6f, 0.06f);
                fx.Sound("quake/wing", c.at, 3, 0.7f, 0.1f);
                fx.Shake(0.1f);
                break;
            }
            Blast(fx, c.at, r * 0.7f, ramp, {0.36f, 0.25f, 1.0f, 0.3f, 0.4f, 2}, 0.8f);
            fx.Sound("quake/claw", c.at, 3, 0.95f, 0.02f);
            fx.Sound("quake/impact", c.at, 3, 0.7f, 0.05f);
            fx.Shake(0.16f);
            break;
        }
        case Act::Launch:
            for (float side : {-1.0f, 1.0f}) Claws(fx, At(c.at, c.angle + side * 1.3f, 8.0f), c.angle + side * 0.7f, 1.6f, c.ult ? 170.0f : 120.0f, ramp, 4, side < 0.0f, {0.34f, 0.15f, 0.75f, 0.0f, 0.5f, 1}, 0.45f);
            gust(c.at, c.angle + kPi, 2.4f, c.ult ? 210.0f : 150.0f, 7);
            Dust(fx, c.at, c.ult ? 120.0f : 80.0f, 5, ramp);
            if (c.ult) splinters(c.at, 6, 9.0f, 160.0f, 260.0f);
            fx.Sound("quake/dive_wind", c.at, 3, c.ult ? 0.9f : 0.75f, 0.1f);
            fx.Sound("quake/wing", c.at, 4, c.ult ? 1.0f : 0.85f, 0.1f);
            if (c.ult) fx.Shake(0.18f);
            break;
        case Act::Dash:
            if (Chance(fx, c, 26.0f)) Streak(fx, At(c.at, c.angle, 40.0f), At(At(c.at, c.angle + kPi, Rnd(fx, 100.0f, 160.0f)), c.angle + kPi * 0.5f, Rnd(fx, -40.0f, 40.0f)), Rnd(fx, 9.0f, 18.0f), ramp, {0.32f, 0.2f, 0.85f, 0.1f, 0.4f, 1});
            if (Chance(fx, c, 14.0f)) splinters(c.at, 1, 6.0f, 60.0f, 90.0f, c.angle + kPi, 1.6f);
            break;
        case Act::RunDown:
            Blast(fx, c.at, 46.0f, ramp, {0.3f, 0.22f, 1.0f, 0.2f, 0.4f, 2}, 0.8f);
            splinters(c.at, 3, 8.0f, 200.0f, 230.0f, c.angle, 1.8f);
            fx.Sound("quake/impact", c.at, 3, 0.8f, 0.04f);
            fx.Shake(0.08f);
            break;
        case Act::Land: {
            const float r = std::max(150.0f, s);
            Shatter(fx, c.at, r * 0.72f, {c.ult ? 2.0f : 1.4f, c.ult ? 8.6f : 3.6f, amber, kGranite, 0.0f, 0.0f});
            Flash(fx, c.at, r * 0.7f, ramp, 0.16f);
            Blast(fx, c.at, r * 0.6f, ramp, {0.46f, 0.28f, 1.0f, 0.5f, 0.4f, 2}, 0.75f);
            Thud(fx, c.at, r * 1.1f, ramp, 0.5f);
            splinters(c.at, c.ult ? 14 : 9, c.ult ? 16.0f : 12.0f, r * 1.3f, c.ult ? 430.0f : 340.0f);
            Dust(fx, c.at, r * 1.05f, 8, ramp);
            Drift(fx, S::Spark, c.at, 14, {4.0f, r * 1.6f, 0.0f, kTau, 160.0f, 1.4f, 0.7f, 14.0f, 0.0f, RampTone(R::PangolinOre, 2), true, 2});
            fx.Sound("quake/dive_crash", c.at, 5, 1.0f, 0.05f);
            if (!c.ult) {
                SoundAt(fx, 0.27f, "quake/rumble", c.at, 3, 0.7f);
                fx.Shake(0.45f);
                break;
            }
            // Colossus Awakening: the statue it was stands up behind it; stone keeps breaking out (Act::Fall)
            Spirit(fx, S::GargoyleSpirit, Add(c.at, {0.0f, -s * 0.42f}), s * 0.42f, kUp, 38.0f, 1.1f, true, ramp);
            Rocks(fx, c.at, 16, S::QuakeBoulder, 21.0f, s * 1.1f, 420.0f, ramp, 0.0f, kTau, 6.6f);  // they lie there until the ground closes
            fx.Sound("quake/collapse", c.at, 5, 0.9f, 0.05f);
            fx.Shake(0.6f);
            Tumble(fx, c.at, 7, s * 0.6f, 0.08f, 0.018f);
            for (int i = 0; i < 7; ++i) {
                Beat beat(fx, 0.08f + 0.05f * static_cast<float>(i));
                const Vector2 p = At(c.at, 2.4f * static_cast<float>(i), s * (0.45f + 0.07f * static_cast<float>(i)));
                Blast(fx, p, s * 0.18f, ramp, {0.38f, 0.28f, 1.0f, 0.4f, 0.4f, 2}, 0.85f);
                splinters(p, 3, 11.0f, 110.0f, 330.0f);
            }
            Beat after(fx, 0.4f);
            Thud(fx, c.at, s * 1.25f, R::Dust, 0.7f);
            Dust(fx, c.at, s * 1.2f, 9, R::Dust);
            fx.Sound("quake/rumble", c.at, 4, 1.0f);
            fx.Shake(0.25f);
            break;
        }
        case Act::Nova:  // Earthen Wings: one beat, and everything loose on the ground is in the air
            for (float side : {0.0f, kPi}) Breath(fx, c.at, side, 2.4f, s * 0.95f, ramp, {0.5f, 0.15f, 0.8f, 0.0f, 0.65f, 1});
            gust(c.at, 0.0f, kTau, s, 14);
            Dust(fx, c.at, s, 10, ramp);
            fx.Sound("quake/wing", c.at, 4, 0.95f, 0.2f);
            fx.Shake(0.12f);
            {
                Beat beat(fx, 0.13f);
                Front(fx, c.at, s * 1.03f, ramp, {0.5f, 0.2f, 0.9f, 0.1f, 0.6f, 1}, 0.0f, 0.0f, 0.42f);
                splinters(c.at, 14, 10.0f, s * 1.3f, 260.0f);
                fx.Sound("quake/shard", c.at, 3, 0.8f);
                fx.Shake(0.1f);
            }
            break;
        case Act::Gather:
            Gather(fx, c.at, 150.0f, ramp, Matter::Stone);
            splinters(c.at, 8, 8.0f, 90.0f, 260.0f);
            gust(c.at, kUp, kTau, 170.0f, 8);
            fx.Sound("quake/gargoyle_shriek", c.at, 4, 0.9f, 0.4f);
            fx.Sound("quake/grind", c.at, 3, 0.7f, 0.2f);
            break;
        case Act::Windup:
            if (Chance(fx, c, 18.0f)) Travel(fx, S::RockShard, Around(fx, c.at, 190.0f, 0.5f), Rnd(fx, 6.0f, 11.0f), kUp, 60.0f + 90.0f * c.spread, 0.0f, 0.5f, false, WHITE, VfxLayer::Over, VfxBlend::Alpha, 1.0f, 0.8f);
            if (Chance(fx, c, 12.0f)) Drift(fx, S::Spark, c.at, 2, {3.6f, 90.0f, kUp, 2.6f, -30.0f, 1.0f, 0.6f, 50.0f, 0.0f, RampTone(R::PangolinOre, 2), true, 2});
            if (Chance(fx, c, 6.0f)) fx.Shake(0.05f + 0.14f * c.spread);
            break;
        case Act::Fall:  // spikes of stone stab up out of the ground (owner, 2026-12-23), one great one and what it drags along
            StandAll(fx, S::StonePillar, {{c.at, 112.0f * s, 0.0f, Rnd(fx, -0.08f, 0.08f)}, {At(c.at, 2.7f, 44.0f * s), 66.0f * s, 0.05f, -0.34f}, {At(c.at, 0.4f, 44.0f * s), 74.0f * s, 0.08f, 0.32f}, {At(c.at, 1.6f, 34.0f * s), 50.0f * s, 0.11f, Rnd(fx, -0.2f, 0.2f)}}, 1.7f, 0.1f);
            Shatter(fx, c.at, 58.0f * s, {1.2f, 2.6f, amber, kGranite, 0.0f, 0.0f});
            Blast(fx, c.at, 72.0f * s, ramp, {0.42f, 0.3f, 1.0f, 0.5f, 0.4f, 2}, 0.85f);
            splinters(c.at, 6, 15.0f * s, 120.0f, 400.0f);
            Rocks(fx, c.at, 2, S::QuakeBoulder, 18.0f * s, 80.0f, 340.0f, ramp);
            Dust(fx, c.at, 92.0f * s, 4, ramp);
            fx.Sound("quake/pillar", c.at, 3, 0.75f, 0.05f);
            fx.Shake(0.12f);
            break;
        case Act::Tick:
            Creak(fx, c);
            if (c.index == quake_zone::kDustWhirl) {  // Earthen Wings: dust and splinters still flying round
                if (Chance(fx, c, 9.0f)) {
                    const float a = Rnd(fx, 0.0f, kTau);
                    const Vector2 p = At(c.at, a, s * Rnd(fx, 0.5f, 1.0f));
                    Cloud(fx, p, s * Rnd(fx, 0.13f, 0.2f), ramp, {0.9f, 0.0f, 0.5f, 0.0f, 0.7f, 2}, Scale(FromAngle(a + kPi * 0.55f), s * 0.7f));
                }
                if (Chance(fx, c, 12.0f)) {
                    const float a = Rnd(fx, 0.0f, kTau);
                    Travel(fx, S::RockShard, At(c.at, a, s * Rnd(fx, 0.5f, 1.0f)), Rnd(fx, 5.0f, 9.0f), a + kPi * 0.55f, s * 1.1f, 0.5f, 0.6f, true, WHITE, VfxLayer::Over, VfxBlend::Alpha, 1.0f, 0.9f);
                }
                if (Chance(fx, c, 9.0f)) {
                    const float a = Rnd(fx, 0.0f, kTau);
                    const Vector2 p = At(c.at, a, s * Rnd(fx, 0.6f, 1.0f));
                    Streak(fx, p, At(p, a + kPi * 0.6f, s * 0.45f), 8.0f, ramp, {0.32f, 0.15f, 0.7f, 0.0f, 0.5f, 1});
                }
            } else if (c.index == quake_zone::kRuins) {
                if (Chance(fx, c, 2.0f)) Cloud(fx, Around(fx, c.at, s * 0.8f), Rnd(fx, 22.0f, 36.0f), ramp, {1.2f, 0.0f, 0.38f, 0.0f, 0.7f, 2}, {Rnd(fx, -14.0f, 14.0f), -18.0f});
                if (Chance(fx, c, 2.4f)) Motes(fx, c.at, s * 0.8f, 1, R::PangolinOre, 3.0f, 60.0f);
            }
            break;
        case Act::Aura:  // it crumbles, very slowly; something glows inside
            if (Chance(fx, c, 1.8f)) Grit(fx, Around(fx, c.at, s * 0.7f), 1, ramp, 3.2f, 14.0f, 30.0f);
            if (Chance(fx, c, 2.4f)) Motes(fx, c.at, s * 0.8f, 1, R::PangolinOre, 2.6f, 50.0f);
            if (Chance(fx, c, 2.6f * c.spread)) Streak(fx, At(c.at, c.angle + 1.8f, s), At(At(c.at, c.angle + 1.8f, s), c.angle + kPi, s * 0.9f), s * 0.09f, ramp, {0.4f, 0.1f, 0.5f, 0.0f, 0.5f, 1});
            break;
        default: break;
    }
}

}  // namespace elymon::vfx::art
