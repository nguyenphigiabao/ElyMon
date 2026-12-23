#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BeastArt.h"
#include "systems/MythicVfx.h"

// Mythical Thunder, all of it gold (owner, 2026-12-11). The thunderbird is the storm overhead: deep amber bolts out of
// dark cloud, feathers. The raiju is the bolt itself: thin, hot, everywhere at once, always in zigzags. The pegasus is the
// wind in front of the storm: pale gold, long strokes of air, lightning only where a hoof comes down.
namespace elymon::vfx {
namespace art {
using namespace math;
using namespace kit;
using S = VfxSprite;
using R = VfxRamp;

namespace {
constexpr float kUp = -kPi * 0.5f;

void Sparks(EffectsSystem& fx, Vector2 at, int count, R ramp, float speed, float lift = 190.0f, float a = 0.0f, float spread = kTau) {
    Throw(fx, at, count, Matter::Ember, ramp, {3.2f, speed, lift, a, spread, 5.0f, 0.6f});
}
void Feathers(EffectsSystem& fx, Vector2 at, int count, float size, float speed, float a, float spread, float life = 0.9f) {
    Drift(fx, S::StormFeather, at, count, {size, speed, a, spread, 20.0f, 2.2f, life, 8.0f + speed * 0.25f, 4.0f});
}
// The storm hangs over the area: soft dark smoke high above it, thin enough to see the fight through.
void Overcast(EffectsSystem& fx, Vector2 at, float r, int count, float life) {
    for (int i = 0; i < count; ++i) {
        Beat beat(fx, 0.05f * static_cast<float>(i));
        const Vector2 p = Add(at, {r * (1.7f * (static_cast<float>(i) + 0.5f) / static_cast<float>(count) - 0.85f), -r * Rnd(fx, 0.7f, 1.0f)});
        Cloud(fx, p, r * Rnd(fx, 0.3f, 0.42f), R::Smoke, {life * Rnd(fx, 0.8f, 1.0f), 0.0f, 0.5f, 0.0f, 0.65f, 3}, {Rnd(fx, -16.0f, 16.0f), 0.0f});
    }
}
// Black thunderheads, thick, lit from inside now and then (the old Wrath of the Storm's; owner, 2026-12-23). The heavy ones
// roll in under the bodies, only a few thin ones hang over the edge, so the fight still reads.
void Thunderheads(EffectsSystem& fx, Vector2 at, float r, int count, float life, float alpha) {
    for (int i = 0; i < count; ++i) {
        const bool over = i % 4 == 3;
        const float a = 2.4f * static_cast<float>(i) + Rnd(fx, -0.3f, 0.3f), far = r * (over ? Rnd(fx, 0.85f, 1.0f) : std::sqrt((static_cast<float>(i) + 0.5f) / static_cast<float>(count)) * 0.86f);
        VfxSpec v;
        v.sprite = S::StormCloud;
        v.layer = over ? VfxLayer::Top : VfxLayer::Under;
        v.color0 = v.color1 = v.color2 = i % 3 == 0 ? Color{122, 116, 124, 255} : Color{84, 80, 92, 255};
        v.alpha0 = v.alpha1 = alpha * (over ? 0.55f : 1.0f);
        v.popIn = 0.3f / life;
        v.sizeMin = v.sizeMax = r * Rnd(fx, 0.5f, 0.7f);
        v.sizeEnd = 1.1f;
        v.speedMin = 6.0f;
        v.speedMax = 16.0f;
        v.drag = 0.0f;
        v.spinMin = -0.12f;
        v.spinMax = 0.12f;
        v.lifeMin = v.lifeMax = life * Rnd(fx, 0.88f, 1.0f);
        v.delay = 0.03f * static_cast<float>(i);
        v.essential = true;
        fx.Emit(v, Add(at, {std::cos(a) * far, (over ? -std::fabs(std::sin(a)) : std::sin(a)) * far * 0.85f - r * 0.12f}), 1);
    }
}
// A jagged cut of lightning, drawn in three straight strokes.
void Zigzag(EffectsSystem& fx, Vector2 from, Vector2 to, float width, R ramp, float life, float bend) {
    const float a = std::atan2(to.y - from.y, to.x - from.x), len = Distance(from, to);
    const Vector2 p = At(At(from, a, len * 0.36f), a + kPi * 0.5f, len * bend), q = At(At(from, a, len * 0.62f), a - kPi * 0.5f, len * bend);
    Streak(fx, from, p, width, ramp, {life, 0.85f, 1.0f, 0.7f, 0.12f, 2});
    Streak(fx, p, q, width * 0.9f, ramp, {life * 0.95f, 0.85f, 1.0f, 0.7f, 0.12f, 2});
    Streak(fx, q, to, width * 0.8f, ramp, {life * 0.9f, 0.85f, 1.0f, 0.7f, 0.12f, 2});
}
}  // namespace

// ---- Thunderbird: it brings the sky down. --------------------------------------------------------------------------------
void Thunderbird(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::ThunderbirdAmber;
    const float s = c.size;
    switch (c.act) {
        case Act::Shot:
            Streak(fx, At(c.at, c.angle, -8.0f), At(c.at, c.angle, 54.0f), 11.0f, ramp, {0.18f, 0.75f, 1.0f, 0.5f, 0.25f, 2});
            Feathers(fx, c.at, 1, 6.0f, 70.0f, c.angle + kPi, 1.2f, 0.6f);
            fx.Sound("thunder/quill", c.at, 1, 0.5f, 0.05f);
            break;
        case Act::Hit:
            Blast(fx, c.at, s * 0.8f * c.power, ramp, {0.28f, 0.75f, 1.0f, 0.7f, 0.5f, 2}, 0.8f);
            Forks(fx, c.at, 4, s * 1.5f, 3.0f, ramp, 0.22f, c.angle, 2.6f);
            Sparks(fx, c.at, 6, ramp, 170.0f);
            Feathers(fx, c.at, 2, 7.0f, 80.0f, c.angle, 2.0f, 0.7f);
            fx.Sound("thunder/bolt_hit", c.at, 2, 0.5f, 0.05f);
            break;
        case Act::Fly:
            if (Chance(fx, c, 18.0f)) Arc(fx, c.at, At(c.at, c.angle + kPi + Rnd(fx, -0.5f, 0.5f), Rnd(fx, 30.0f, 56.0f)), 2.6f, ramp, 0.16f, Rnd(fx, -0.2f, 0.2f));
            if (Chance(fx, c, 9.0f)) Sparks(fx, c.at, 1, ramp, 50.0f, 60.0f, c.angle + kPi, 1.4f);
            break;
        case Act::Bite: {  // Thunder Talons: out of the dive, both feet, and the sky follows them down
            const float r = std::max(130.0f, s * 3.0f);
            Streak(fx, Add(At(c.at, c.angle + kPi, r * 0.9f), {0.0f, -r * 0.7f}), c.at, 34.0f, ramp, {0.26f, 0.7f, 0.9f, 0.6f, 0.4f, 2});
            fx.Sound("thunder/dive_whoosh", c.at, 3, 0.7f, 0.1f);
            {
                Beat beat(fx, 0.07f);
                for (float side : {-1.0f, 1.0f}) Claws(fx, At(c.at, c.angle + side * 0.9f, -r * 0.34f), c.angle + side * 0.25f, 1.5f, r * 0.62f, ramp, 3, side < 0.0f, {0.36f, 0.7f, 1.0f, 0.7f, 0.3f, 2}, 0.7f);
                Feathers(fx, c.at, 7, 10.0f, 130.0f, 0.0f, kTau);
                fx.Sound("thunder/eagle_cry", c.at, 3, 0.65f);
                fx.Sound("thunder/talon", c.at, 4, 0.9f);
                fx.Shake(0.08f);
            }
            Beat beat(fx, 0.15f);
            SkyBolt(fx, c.at, r * 0.5f, ramp, 1.6f);
            Forks(fx, c.at, 6, r * 0.95f, 3.6f, ramp, 0.3f);
            Sparks(fx, c.at, 12, ramp, r * 1.6f, 260.0f);
            fx.Sound("thunder/clap", c.at, 5, 1.0f);
            fx.Shake(0.15f);
            break;
        }
        case Act::Launch:
            for (float side : {-1.0f, 1.0f}) Claws(fx, At(c.at, c.angle + side * 1.3f, 8.0f), c.angle + side * 0.7f, 1.5f, 120.0f, ramp, 5, side < 0.0f, {0.32f, 0.6f, 0.8f, 0.5f, 0.4f, 1}, 0.4f);  // one beat of both wings
            Feathers(fx, c.at, 7, 9.0f, 130.0f, c.angle + kPi, 2.4f);
            Forks(fx, c.at, 4, 74.0f, 3.0f, ramp, 0.22f, c.angle + kPi, 2.0f);
            if (c.style == "s_dive") {
                fx.Sound("thunder/eagle_cry", c.at, 3, 0.75f, 0.4f);
                fx.Sound("thunder/wing_beat", c.at, 3, 0.9f, 0.1f);
            }
            break;
        case Act::Dash:
            if (Chance(fx, c, 26.0f)) Streak(fx, At(c.at, c.angle, 50.0f), At(c.at, c.angle + kPi, 150.0f), Rnd(fx, 26.0f, 40.0f), ramp, {0.3f, 0.7f, 0.85f, 0.6f, 0.35f, 1});
            for (float side : {-1.0f, 1.0f}) {
                if (Chance(fx, c, 20.0f)) Arc(fx, At(c.at, c.angle + side * 0.5f, 60.0f), At(c.at, c.angle + kPi - side * 0.5f, 140.0f), 4.2f, ramp, 0.2f, side * 0.12f);
            }
            if (Chance(fx, c, 18.0f)) Feathers(fx, c.at, 1, 9.0f, 60.0f, c.angle + kPi, 1.8f);
            break;
        case Act::RunDown:
            Forks(fx, c.at, 5, 80.0f, 3.6f, ramp, 0.24f);
            Blast(fx, c.at, 40.0f, ramp, {0.28f, 0.75f, 1.0f, 0.6f, 0.5f, 2}, 0.8f);
            fx.Sound("thunder/bolt_hit", c.at, 3, 0.75f, 0.03f);
            break;
        case Act::Land:
            SkyBolt(fx, c.at, std::max(74.0f, s * 0.55f), ramp, 2.0f);
            Front(fx, c.at, std::max(110.0f, s * 1.02f), ramp, {0.4f, 0.6f, 0.9f, 0.8f, 0.5f, 1}, 0.0f, 0.0f, 0.42f);
            Feathers(fx, c.at, 10, 10.0f, 210.0f, 0.0f, kTau);
            fx.Sound("thunder/clap", c.at, 5, 1.0f, 0.05f);
            if (c.style != "s_dive") {
                fx.Shake(0.2f);
                break;
            }
            Forks(fx, c.at, 8, s * 1.1f, 4.2f, ramp, 0.34f);
            Sparks(fx, c.at, 18, ramp, s * 1.6f, 280.0f);
            fx.Sound("thunder/roll_short", c.at, 4, 0.8f, 0.2f);
            fx.Shake(0.4f);
            {
                Beat beat(fx, 0.13f);
                for (int i = 0; i < 3; ++i) {
                    Beat next(fx, 0.05f * static_cast<float>(i));
                    SkyBolt(fx, At(c.at, c.angle + 2.1f * static_cast<float>(i), s * 0.7f), s * 0.24f, ramp, 1.0f);
                }
                fx.Sound("thunder/strike", c.at, 4, 0.68f);
                fx.Shake(0.06f);
            }
            break;
        case Act::Gather:
            Gather(fx, c.at, 150.0f, ramp, Matter::Ember);
            Overcast(fx, c.at, 230.0f, 5, 1.1f);
            Thunderheads(fx, c.at, 170.0f, 7, 1.0f, 0.8f);
            Feathers(fx, c.at, 10, 9.0f, 90.0f, kUp, 2.6f);
            Forks(fx, c.at, 6, 120.0f, 3.2f, ramp, 0.36f);
            fx.Sound("thunder/eagle_cry", c.at, 4, 1.0f, 0.3f);
            fx.Sound("thunder/storm_gather", c.at, 4, 0.8f, 0.3f);
            break;
        case Act::Windup:
            if (Chance(fx, c, 14.0f)) Arc(fx, Around(fx, c.at, 150.0f, 0.5f), c.at, 3.0f + 2.0f * c.spread, ramp, 0.2f, Rnd(fx, -0.2f, 0.2f));
            if (c.spread > 0.6f && Chance(fx, c, 6.0f)) {
                SkyBolt(fx, Around(fx, c.at, 120.0f, 0.4f), 34.0f, ramp, 0.9f);
                fx.Sound("thunder/strike", c.at, 4, 0.64f, 0.04f);
                fx.Shake(0.08f);
            }
            break;
        case Act::Zone: {  // Lightning Barrage / Wrath of the Storm: the bolts themselves are Act::Fall
            const bool wrath = c.style == "s_wrath";
            Overcast(fx, c.at, s, wrath ? 8 : 5, std::min(5.5f, c.time + 0.4f));
            if (wrath) Thunderheads(fx, c.at, s, 18, std::min(5.8f, c.time + 0.9f), 0.92f);
            Decal(fx, S::SoftGlow, c.at, s * 1.3f, 0.0f, Color{26, 20, 14, 255}, std::min(5.5f, c.time), 0.34f);  // the shadow of it
            if (!wrath) {
                fx.SoundLoop("thunder/storm_loop", c.at, c.time, 3, 0.55f);
                Forks(fx, c.at, 5, s * 0.7f, 3.4f, ramp, 0.28f);
                Beat beat(fx, 0.13f);
                SkyBolt(fx, c.at, s * 0.34f, ramp, 1.5f);
                Front(fx, c.at, s * 0.95f, ramp, {0.4f, 0.6f, 0.8f, 0.6f, 0.5f, 1}, 0.0f, 0.0f, 0.34f);
                fx.Sound("thunder/storm_gather", c.at, 4, 0.7f);
                fx.Sound("thunder/strike", c.at, 4, 0.74f);
                fx.Shake(0.05f);
                break;
            }
            Spirit(fx, S::ThunderbirdSpirit, Add(c.at, {0.0f, -s * 0.36f}), s * 0.36f, kUp, 40.0f, 1.1f, true, ramp);
            Feathers(fx, c.at, 16, 11.0f, s * 0.7f, 0.0f, kTau, 1.4f);
            fx.SoundLoop("thunder/storm_loop", c.at, c.time, 4, 0.85f);
            fx.Sound("thunder/eagle_cry", c.at, 4, 0.9f, 0.3f);
            fx.Sound("thunder/storm_gather", c.at, 5, 1.0f, 0.3f);
            fx.Shake(0.13f);
            Beat beat(fx, 0.18f);
            SkyBolt(fx, c.at, s * 0.3f, ramp, 2.4f);
            for (int i = 0; i < 5; ++i) {
                Beat next(fx, 0.03f * static_cast<float>(i));
                SkyBolt(fx, At(c.at, 1.2566f * static_cast<float>(i) + 0.3f, s * 0.7f), s * 0.17f, ramp, 1.3f);
            }
            Front(fx, c.at, s * 1.02f, ramp, {0.5f, 0.6f, 0.95f, 0.9f, 0.5f, 1}, 0.0f, 0.0f, 0.45f);
            Forks(fx, c.at, 9, s * 0.8f, 4.6f, ramp, 0.36f);
            fx.Sound("thunder/clap", c.at, 4, 0.9f);
            fx.Shake(0.25f);
            break;
        }
        case Act::Fall: {
            const bool big = c.index == 2, open = s < 1.0f;
            SkyBolt(fx, c.at, (big ? 92.0f : 66.0f) * s, ramp, big ? 1.9f : 1.4f);
            Forks(fx, c.at, big ? 6 : 4, (big ? 150.0f : 100.0f) * s, 3.4f, ramp, 0.3f);
            Sparks(fx, c.at, big ? 12 : 7, ramp, 190.0f, 280.0f);
            if (big) Front(fx, c.at, 100.0f * s, ramp, {0.34f, 0.65f, 0.85f, 0.7f, 0.5f, 1}, 0.0f, 0.0f, 0.4f);
            if (fx.RandomUnit() < 0.5f) Feathers(fx, Add(c.at, {0.0f, -60.0f}), 1, 9.0f, 40.0f, kUp, 2.6f, 1.2f);
            fx.Sound(big ? "thunder/clap" : "thunder/strike", c.at, 4, big ? (open ? 0.77f : 0.84f) : (open ? 0.68f : 0.73f), 0.04f);
            fx.Shake(big ? (open ? 0.07f : 0.09f) : (open ? 0.04f : 0.05f));
            break;
        }
        case Act::Burst:  // the last thunderclap: everything the storm had left, in one place
            Flash(fx, c.at, s * 1.1f, ramp, 0.24f);
            Spirit(fx, S::ThunderBurst, c.at, s * 0.42f, kUp, 0.0f, 0.34f, true, ramp);
            Blast(fx, c.at, s * 0.62f, ramp, {0.55f, 0.65f, 1.0f, 1.0f, 0.5f, 2}, 0.7f);
            Front(fx, c.at, s * 1.05f, ramp, {0.55f, 0.6f, 1.0f, 0.9f, 0.5f, 1}, 0.0f, 0.0f, 0.55f);
            Forks(fx, c.at, 12, s * 1.0f, 5.2f, ramp, 0.42f);
            Sparks(fx, c.at, 36, ramp, s * 1.3f, 390.0f);
            Feathers(fx, c.at, 18, 12.0f, s * 0.9f, 0.0f, kTau, 1.5f);
            Trace(fx, c.at, s * 0.8f, ramp, 3.6f);
            fx.Sound("thunder/clap_huge", c.at, 5, 1.0f, 0.05f);
            fx.Sound("thunder/roll", c.at, 5, 1.0f, 0.3f);
            fx.Shake(0.95f);
            for (int i = 0; i < 6; ++i) {
                Beat beat(fx, 0.03f + 0.045f * static_cast<float>(i));
                const Vector2 p = At(c.at, kTau * static_cast<float>(i) / 6.0f + 0.5f, s * (i % 2 == 0 ? 0.55f : 0.8f));
                SkyBolt(fx, p, s * 0.2f, ramp, 1.9f);
                if (i % 2 == 0) {
                    fx.Sound("thunder/strike", p, 4, 0.76f);
                    fx.Shake(0.05f);
                }
            }
            break;
        case Act::Tick:
            if (Chance(fx, c, c.last ? 2.0f : 6.0f)) {
                const Vector2 p = Around(fx, c.at, s * 0.9f);
                Arc(fx, p, At(p, Rnd(fx, 0.0f, kTau), Rnd(fx, 30.0f, 80.0f)), 2.6f, ramp, 0.18f, Rnd(fx, -0.2f, 0.2f));
            }
            if (!c.last && c.index == 2) {  // sheet lightning inside the thunderheads, rain under them
                if (Chance(fx, c, 7.0f)) {
                    const Vector2 p = Add(Around(fx, c.at, s * 0.9f, 0.4f), {0.0f, -s * 0.3f});
                    Mark(fx, S::SoftGlow, p, s * Rnd(fx, 0.3f, 0.5f), 0.0f, RampTone(ramp, 2), 0.16f, VfxLayer::Under, 1.1f, VfxBlend::Additive, 0.6f);
                    Arc(fx, p, Add(p, {Rnd(fx, -s * 0.45f, s * 0.45f), Rnd(fx, -30.0f, 30.0f)}), 3.6f, ramp, 0.18f, Rnd(fx, -0.14f, 0.14f));
                }
                if (Chance(fx, c, 34.0f)) {
                    const Vector2 p = Around(fx, c.at, s);
                    Streak(fx, Add(p, {16.0f, -74.0f}), p, 3.0f, R::Smoke, {0.16f, 0.5f, 0.55f, 0.0f, 0.1f, 2});
                }
            }
            if (!c.last && Chance(fx, c, 2.0f)) Feathers(fx, Add(Around(fx, c.at, s * 0.8f), {0.0f, -60.0f}), 1, 8.0f, 20.0f, kPi * 0.5f, 1.6f, 1.5f);
            break;
        case Act::Aura:  // a small storm of its own
            if (Chance(fx, c, 3.2f)) Arc(fx, At(c.at, Rnd(fx, 0.0f, kTau), s * 0.7f), At(c.at, Rnd(fx, 0.0f, kTau), s * 1.5f), 2.4f, ramp, 0.16f, Rnd(fx, -0.25f, 0.25f));
            if (Chance(fx, c, 0.9f)) Feathers(fx, c.at, 1, 7.0f, 26.0f, Rnd(fx, 0.0f, kTau), 1.0f, 1.4f);
            if (Chance(fx, c, 2.0f)) Motes(fx, c.at, s, 1, ramp, 2.6f, 60.0f);
            break;
        default: break;
    }
}

// ---- Raiju: the bolt itself. ---------------------------------------------------------------------------------------------
void Raiju(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::RaijuFlare;
    const float s = c.size;
    // One rake of its claws: thin, straight, over before it is seen; a jagged spark jumps off the end.
    const auto rake = [&](Vector2 at, float angle, float r, bool mirror, float width) {
        Claws(fx, At(at, angle, -r * 0.62f), angle, 1.5f, r, ramp, 3, mirror, {0.22f, 0.85f, 1.0f, 0.8f, 0.15f, 2}, width);
        Zigzag(fx, At(at, angle + (mirror ? 0.8f : -0.8f), -r * 0.8f), At(at, angle + (mirror ? 0.8f : -0.8f), r * 0.75f), r * 0.1f, ramp, 0.2f, 0.12f);
    };
    switch (c.act) {
        case Act::Strike:
            rake(c.at, c.angle, s * 1.25f, fx.RandomUnit() < 0.5f, 0.42f);
            fx.Sound("thunder/claw", c.at, 2, 0.6f, 0.04f);
            if (c.last) {  // Static Charge let go
                Beat beat(fx, 0.05f);
                Blast(fx, c.at, s * 1.4f, ramp, {0.3f, 0.85f, 1.0f, 0.9f, 0.4f, 2}, 0.9f);
                Forks(fx, c.at, 6, s * 2.4f, 3.4f, ramp, 0.26f);
                fx.Sound("thunder/crack", c.at, 3, 0.85f);
                fx.Shake(0.04f);
            }
            break;
        case Act::Hit:
            Forks(fx, c.at, 3, s * 1.1f * c.power, 2.6f, ramp, 0.2f, c.angle, 2.4f);
            Sparks(fx, c.at, 5, ramp, 200.0f, 160.0f, c.angle, 2.0f);
            break;
        case Act::Bite:
        case Act::Follow: {  // Lightning Claw: five cuts, each from another side
            const bool first = c.act == Act::Bite;
            const float r = std::max(88.0f, s * 2.2f), a = c.angle + (first ? 0.0f : 2.2f * static_cast<float>(c.index));
            if (first) {
                Zigzag(fx, c.from, c.at, 17.0f, ramp, 0.24f, 0.1f);
                fx.Sound("thunder/flash", c.at, 3, 0.7f, 0.05f);
                fx.Sound("thunder/claw", c.at, 3, 0.85f, 0.02f);
            }
            if (c.index < 4) {
                rake(c.at, a, r, c.index % 2 == 0, 0.42f);
                Sparks(fx, c.at, 4, ramp, 210.0f, 170.0f, a, 1.4f);
                if (!first) {
                    fx.Sound("thunder/claw", c.at, 3, 0.75f);
                    fx.Shake(0.04f);
                }
                break;
            }
            Flash(fx, c.at, r * 1.5f, ramp, 0.15f);  // the last one crosses the others
            for (float side : {-1.0f, 1.0f}) rake(c.at, a + side * 0.8f, r * 1.5f, side < 0.0f, 0.55f);
            Blast(fx, c.at, r * 0.9f, ramp, {0.34f, 0.85f, 1.0f, 0.9f, 0.4f, 2}, 0.9f);
            Forks(fx, c.at, 8, r * 2.0f, 4.0f, ramp, 0.32f);
            Sparks(fx, c.at, 18, ramp, 320.0f, 260.0f);
            fx.Sound("thunder/claw", c.at, 3, 1.0f);
            fx.Sound("thunder/crack", c.at, 5, 1.0f, 0.05f);
            fx.Shake(0.21f);
            break;
        }
        case Act::Chain: {  // from one to the next, faster than the eye: only the broken line it leaves
            const float reach = Distance(c.from, c.at);
            Zigzag(fx, c.from, c.at, c.ult ? 26.0f : 17.0f, ramp, c.ult ? 0.4f : 0.3f, Rnd(fx, 0.08f, 0.16f));
            Arc(fx, c.from, c.at, c.ult ? 5.0f : 3.6f, ramp, 0.34f, 0.12f);
            if (c.ult) {
                Zigzag(fx, At(c.from, c.angle + kPi * 0.5f, 26.0f), c.at, 13.0f, ramp, 0.34f, -0.2f);
                for (int i = 0; i < 3; ++i) {  // it was in all of these places
                    Beat beat(fx, 0.03f * static_cast<float>(i));
                    Spirit(fx, S::RaijuSpirit, Add(Lerp(c.from, c.at, 0.25f + 0.3f * static_cast<float>(i)), {0.0f, -22.0f}), 38.0f + 8.0f * static_cast<float>(i), c.angle, 60.0f, 0.3f, true, ramp);
                }
                Spirit(fx, S::RaijuSpirit, Add(c.at, {0.0f, -40.0f}), 70.0f, c.angle, 90.0f, 0.4f, true, ramp);
                Mark(fx, S::ThunderBurst, c.at, 92.0f, Rnd(fx, 0.0f, kTau), WHITE, 0.24f, VfxLayer::Under, 1.35f);
                Blast(fx, c.at, 84.0f, ramp, {0.36f, 0.85f, 1.0f, 0.9f, 0.4f, 1}, 0.9f);
                SkyBolt(fx, c.at, 82.0f, ramp, 1.9f);
                for (float side : {-1.0f, 1.0f}) {
                    rake(c.at, c.angle + side * 0.8f, 118.0f, side < 0.0f, 0.55f);
                    Beat beat(fx, 0.05f);
                    SkyBolt(fx, At(c.at, c.angle + side * 1.5f, Rnd(fx, 70.0f, 104.0f)), 34.0f, ramp, 1.1f);
                }
                Forks(fx, c.at, 7, 150.0f, 3.8f, ramp, 0.32f);
                Current(fx, c.from, c.at, 5.0f, ramp, 0.8f, 0.05f);  // the channel goes on burning behind it
                Sparks(fx, c.at, 18, ramp, 330.0f, 300.0f);
                {
                    Beat brand(fx, 0.1f);  // its claw mark stays on the ground, charging, and goes off by itself
                    Mark(fx, S::ThunderClaw, c.at, 62.0f, c.angle + 0.8f, WHITE, 0.62f, VfxLayer::Under, 1.25f, VfxBlend::Additive, 0.9f);
                    Beat off(fx, 0.6f);
                    SkyBolt(fx, c.at, 50.0f, ramp, 1.3f);
                    Front(fx, c.at, 92.0f, ramp, {0.3f, 0.8f, 0.9f, 0.7f, 0.4f, 1}, 0.0f, 0.0f, 0.4f);
                    Forks(fx, c.at, 5, 100.0f, 3.2f, ramp, 0.26f);
                    Sparks(fx, c.at, 8, ramp, 210.0f, 260.0f);
                    fx.Sound("thunder/crack", c.at, 3, 0.55f);
                }
                fx.Sound("thunder/flash", c.at, 3, 0.75f);
                fx.Sound("thunder/strike", c.at, 4, 0.85f);
                fx.Shake(0.22f);
                break;
            }
            Blast(fx, c.at, 42.0f, ramp, {0.3f, 0.85f, 1.0f, 0.8f, 0.4f, 2}, 0.9f);
            Forks(fx, c.at, c.last ? 7 : 4, c.last ? 120.0f : 72.0f, 3.2f, ramp, 0.26f);
            Sparks(fx, c.at, reach > 200.0f ? 10 : 7, ramp, 230.0f, 200.0f);
            fx.Sound("thunder/arc", c.at, 3, 0.75f);
            if (c.last) {
                SkyBolt(fx, c.at, 66.0f, ramp, 1.4f);
                fx.Sound("thunder/crack", c.at, 4, 0.85f, 0.05f);
            }
            fx.Shake(0.04f);
            break;
        }
        case Act::Launch:
            Forks(fx, c.at, 7, 110.0f, 4.0f, ramp, 0.26f);
            Flash(fx, c.at, 100.0f, ramp, 0.12f);
            Sparks(fx, c.at, 10, ramp, 260.0f, 200.0f, c.angle + kPi, 2.0f);
            if (c.style == "s_flash") fx.Sound("thunder/flash", c.at, 4, 0.9f, 0.05f);
            break;
        case Act::Dash:  // Flashstep: it is the bolt (drawn with the pet); this is the channel it burns
            if (Chance(fx, c, 34.0f)) Arc(fx, At(c.at, c.angle, 20.0f), At(At(c.at, c.angle + kPi, Rnd(fx, 90.0f, 150.0f)), c.angle + kPi * 0.5f, Rnd(fx, -24.0f, 24.0f)), 5.0f, ramp, 0.3f, Rnd(fx, -0.14f, 0.14f));
            if (Chance(fx, c, 26.0f)) Forks(fx, c.at, 1, Rnd(fx, 50.0f, 90.0f), 2.8f, ramp, 0.24f, c.angle + (fx.RandomUnit() < 0.5f ? -1.3f : 1.3f), 0.8f);
            if (Chance(fx, c, 26.0f)) Sparks(fx, c.at, 2, ramp, 210.0f, 170.0f);
            break;
        case Act::RunDown:
            rake(c.at, c.angle, 74.0f, fx.RandomUnit() < 0.5f, 0.5f);
            Forks(fx, c.at, 5, 82.0f, 3.2f, ramp, 0.24f);
            fx.Sound("thunder/crack", c.at, 3, 0.75f, 0.03f);
            break;
        case Act::Land:
            if (c.style == "s_flash") {
                Current(fx, c.from, c.at, 6.0f, ramp, 0.5f, 0.05f);
                Zigzag(fx, c.from, c.at, 20.0f, ramp, 0.4f, 0.05f);
                Blast(fx, c.at, 64.0f, ramp, {0.32f, 0.85f, 1.0f, 0.9f, 0.4f, 2}, 0.9f);
                Forks(fx, c.at, 7, 120.0f, 3.6f, ramp, 0.3f);
                Sparks(fx, c.at, 12, ramp, 250.0f, 230.0f);
                TraceLine(fx, c.from, c.at, 20.0f, ramp, 2.4f);
                fx.Sound("thunder/crack", c.at, 3, 0.7f, 0.05f);
                break;
            }
            if (c.style != "s_rampage") {  // Lightning Claw arrives
                SkyBolt(fx, c.at, 74.0f, ramp, 1.5f);
                fx.Sound("thunder/clap", c.at, 5, 1.0f, 0.05f);
                fx.Shake(0.2f);
                break;
            }
            // Thunder God Rampage ends: it roars, the sky answers with everything
            Spirit(fx, S::RaijuSpirit, Add(c.at, {0.0f, -s * 0.5f}), s * 0.56f, kUp, 40.0f, 1.25f, true, ramp);
            Decal(fx, S::SoftGlow, c.at, s * 1.5f, 0.0f, Color{22, 16, 12, 255}, 2.0f, 0.5f);  // the light goes out of the field first
            Flash(fx, c.at, s * 0.8f, ramp, 0.16f);
            for (int i = 0; i < 10; ++i) {  // every charge it left out there comes home
                const float a = kTau * static_cast<float>(i) / 10.0f + Rnd(fx, -0.15f, 0.15f);
                Zigzag(fx, At(c.at, a, s * Rnd(fx, 1.2f, 1.5f)), At(c.at, a, s * 0.12f), 11.0f, ramp, 0.2f, i % 2 == 0 ? 0.1f : -0.1f);
            }
            fx.Sound("thunder/roar", c.at, 4, 1.0f, 0.2f);
            fx.Shake(0.2f);
            {
                Beat beat(fx, 0.12f);
                SkyBolt(fx, c.at, s * 0.46f, ramp, 3.0f);
                Flash(fx, c.at, s * 1.2f, ramp, 0.22f);
                Blast(fx, c.at, s * 0.78f, ramp, {0.5f, 0.8f, 1.0f, 1.0f, 0.4f, 2}, 0.85f);
                Front(fx, c.at, s * 1.06f, ramp, {0.48f, 0.75f, 1.0f, 0.9f, 0.35f, 1}, 0.0f, 0.0f, 0.5f);
                Forks(fx, c.at, 11, s * 1.15f, 5.2f, ramp, 0.42f);
                Sparks(fx, c.at, 34, ramp, s * 1.8f, 380.0f);
                Trace(fx, c.at, s * 0.8f, ramp, 3.4f);
                fx.Sound("thunder/clap_huge", c.at, 5, 1.0f);
                fx.Sound("thunder/roll", c.at, 4, 0.9f);
                fx.Shake(0.85f);
            }
            for (int w = 0; w < 2; ++w) {  // two more rounds, claws and bolts by turns
                Beat beat(fx, 0.28f + 0.2f * static_cast<float>(w));
                const float far = s * (0.5f + 0.34f * static_cast<float>(w));
                for (int i = 0; i < 4; ++i) {
                    const Vector2 p = At(c.at, kPi * 0.5f * static_cast<float>(i) + 0.8f * static_cast<float>(w + 1), far);
                    if (i % 2 == 0) SkyBolt(fx, p, s * 0.2f, ramp, 1.5f);
                    else rake(p, 2.0f * static_cast<float>(i + w), s * 0.34f, i == 1, 0.5f);
                }
                Forks(fx, c.at, 6, far * 1.2f, 3.6f, ramp, 0.3f);
                fx.Sound("thunder/clap", c.at, 4, 0.8f);
                fx.Shake(0.32f);
            }
            for (int i = 0; i < 3; ++i) {  // the claws of a thunder god: three rakes as wide as the field, each from another side
                Beat beat(fx, 0.66f + 0.1f * static_cast<float>(i));
                const float a = 0.5f + 2.2f * static_cast<float>(i);
                Claws(fx, At(c.at, a, -s * 0.72f), a, 1.4f, s * 1.3f, ramp, 5, i % 2 == 0, {0.34f, 0.85f, 1.0f, 0.4f, 0.2f, 2}, 0.42f);
                Mark(fx, S::ThunderClaw, c.at, s * 0.62f, a, WHITE, 0.3f, VfxLayer::Under, 1.2f, VfxBlend::Alpha, 0.8f);
                Sparks(fx, c.at, 14, ramp, s * 1.9f, 240.0f, a, 1.6f);
                fx.Sound("thunder/claw", c.at, 4, 1.0f);
                fx.Shake(0.16f);
            }
            {
                Beat god(fx, 1.05f);  // and the last bolt, the biggest: a crown of lightning, a ring of strikes, sparks raining down
                for (int i = 0; i < 5; ++i) Arc(fx, Add(c.at, {-200.0f + 100.0f * static_cast<float>(i), -460.0f}), c.at, 9.0f, ramp, 0.4f, Rnd(fx, -0.08f, 0.08f));
                SkyBolt(fx, c.at, s * 0.56f, ramp, 3.6f);
                Flash(fx, c.at, s * 1.3f, ramp, 0.2f);
                Mark(fx, S::ThunderBurst, c.at, s * 0.8f, Rnd(fx, 0.0f, kTau), WHITE, 0.36f, VfxLayer::Under, 1.35f);
                Blast(fx, c.at, s * 0.95f, ramp, {0.6f, 0.8f, 1.0f, 1.0f, 0.4f, 1}, 0.9f);
                Front(fx, c.at, s * 1.2f, ramp, {0.6f, 0.75f, 1.0f, 0.9f, 0.35f, 1}, 0.0f, 0.0f, 0.6f);
                for (int i = 0; i < 9; ++i) {
                    const float a = kTau * static_cast<float>(i) / 9.0f + Rnd(fx, -0.15f, 0.15f);
                    const Vector2 p = At(c.at, a, s * Rnd(fx, 0.85f, 1.15f));
                    Current(fx, c.at, p, 6.0f, ramp, 0.5f, 0.12f);
                    Beat next(fx, 0.05f + 0.03f * static_cast<float>(i));
                    SkyBolt(fx, p, s * 0.2f, ramp, 1.4f);
                    Sparks(fx, p, 6, ramp, 200.0f, 300.0f);
                }
                Sparks(fx, c.at, 46, ramp, s * 2.0f, 460.0f);
                fx.Sound("thunder/clap_huge", c.at, 5, 1.0f);
                fx.Sound("thunder/roll", c.at, 5, 1.0f);
                fx.Shake(1.0f);
            }
            break;
        case Act::Gather:
            Gather(fx, c.at, 120.0f, ramp, Matter::Ember);
            Spirit(fx, S::RaijuSpirit, Add(c.at, {0.0f, -70.0f}), 96.0f, kUp, 24.0f, 0.65f, true, ramp);
            Forks(fx, c.at, 9, 130.0f, 3.4f, ramp, 0.4f);
            fx.Sound("thunder/growl", c.at, 4, 1.0f, 0.3f);
            fx.Sound("thunder/static_build", c.at, 4, 0.8f, 0.3f);
            break;
        case Act::Windup:  // it can hardly hold it
            if (Chance(fx, c, 24.0f + 20.0f * c.spread)) Forks(fx, c.at, 1, Rnd(fx, 50.0f, 90.0f + 50.0f * c.spread), 2.8f, ramp, 0.18f, Rnd(fx, 0.0f, kTau), 0.4f);
            if (Chance(fx, c, 14.0f)) Sparks(fx, c.at, 2, ramp, 130.0f, 220.0f);
            if (c.spread > 0.35f && Chance(fx, c, 9.0f)) {
                const Vector2 p = Around(fx, c.at, 130.0f, 0.45f);
                SkyBolt(fx, p, 30.0f, ramp, 1.0f);
                Zigzag(fx, p, c.at, 7.0f, ramp, 0.18f, 0.14f);
            }
            if (c.spread > 0.6f && Chance(fx, c, 6.0f)) fx.Shake(0.03f);
            break;
        case Act::Fall:
            SkyBolt(fx, c.at, 70.0f * s, ramp, 1.5f);
            break;
        case Act::Tick:  // the path of the Flashstep stays charged
            if (Chance(fx, c, c.last ? 5.0f : 11.0f)) {
                const Vector2 p = Around(fx, c.at, s);
                Arc(fx, p, At(p, Rnd(fx, 0.0f, kTau), Rnd(fx, 24.0f, 52.0f)), 2.6f, ramp, 0.16f, Rnd(fx, -0.3f, 0.3f));
            }
            if (Chance(fx, c, 4.0f)) Sparks(fx, Around(fx, c.at, s * 0.8f), 1, ramp, 40.0f, 140.0f);
            break;
        case Act::Aura:  // static jumps off its fur, more when it runs
            if (Chance(fx, c, 5.0f + 7.0f * c.spread)) Arc(fx, At(c.at, Rnd(fx, 0.0f, kTau), s * 0.8f), At(c.at, Rnd(fx, 0.0f, kTau), s * 1.25f), 2.2f, ramp, 0.12f, Rnd(fx, -0.3f, 0.3f));
            if (Chance(fx, c, 2.0f + 6.0f * c.spread)) Sparks(fx, At(c.at, c.angle + kPi, s * 0.5f), 1, ramp, 60.0f, 110.0f);
            break;
        default: break;
    }
}

// ---- Storm Pegasus: the wind before the storm. ---------------------------------------------------------------------------
void StormPegasus(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::PegasusSilver;
    const float s = c.size;
    const auto gust = [&](Vector2 at, float angle, float spread, float reach, int count, float life) {  // long strokes of air
        for (int i = 0; i < count; ++i) {
            const float a = angle + ((static_cast<float>(i) + 0.5f) / static_cast<float>(count) - 0.5f) * spread + Rnd(fx, -0.08f, 0.08f);
            Beat beat(fx, Rnd(fx, 0.0f, 0.09f));
            const Vector2 start = At(at, a, reach * Rnd(fx, 0.05f, 0.3f));
            Streak(fx, start, At(start, a + Rnd(fx, -0.12f, 0.12f), reach * Rnd(fx, 0.5f, 0.72f)), reach * Rnd(fx, 0.024f, 0.045f), ramp, {life * Rnd(fx, 0.8f, 1.2f), 0.45f, 0.85f, 0.3f, 0.45f, 2});
        }
    };
    const auto dust = [&](Vector2 at, float r, int count) {
        for (int i = 0; i < count; ++i) Cloud(fx, Around(fx, at, r * 0.8f), r * Rnd(fx, 0.24f, 0.36f), R::Dust, {Rnd(fx, 0.6f, 0.9f), 0.05f, 0.5f, 0.0f, 0.6f, 2}, {Rnd(fx, -30.0f, 30.0f), -26.0f});
    };
    switch (c.act) {
        case Act::Strike:
            Front(fx, At(c.at, c.angle + kPi, s * 0.5f), s * 1.25f, ramp, {0.28f, 0.5f, 1.0f, 0.5f, 0.45f, 2}, c.angle, 1.4f, 0.45f);
            Forks(fx, c.at, 3, s * 1.1f, 2.8f, ramp, 0.2f, c.angle, 1.8f);
            Sparks(fx, c.at, 7, ramp, 190.0f, 170.0f, c.angle, 2.4f);
            dust(c.at, s * 0.6f, 1);
            fx.Sound("thunder/hoof_strike", c.at, 2, 0.65f, 0.04f);
            if (c.last) {
                Beat beat(fx, 0.05f);
                SkyBolt(fx, c.at, s * 1.2f, ramp, 1.3f);
                fx.Sound("thunder/strike", c.at, 4, 0.7f);
                fx.Shake(0.04f);
            }
            break;
        case Act::Hit:
            Blast(fx, c.at, s * 0.75f * c.power, ramp, {0.28f, 0.6f, 1.0f, 0.5f, 0.45f, 2}, 0.8f);
            Forks(fx, c.at, 3, s * 1.2f, 2.6f, ramp, 0.2f, c.angle, 2.4f);
            break;
        case Act::Cone: {  // Storm Hooves: it rears, comes down, and the storm rolls out in front of it, three waves of it
            Spirit(fx, S::PegasusSpirit, Add(c.at, {0.0f, -56.0f}), 78.0f, c.angle, 60.0f, 0.42f, true, ramp);
            fx.Sound("thunder/neigh", c.at, 3, 0.7f, 0.2f);
            Beat down(fx, 0.15f);
            SkyBolt(fx, At(c.at, c.angle, 30.0f), 60.0f, ramp, 1.7f);
            dust(At(c.at, c.angle, 40.0f), 90.0f, 5);
            fx.Sound("thunder/stomp", c.at, 5, 1.0f);
            fx.Sound("thunder/crack", c.at, 4, 0.9f);
            fx.Sound("thunder/roll_short", c.at, 3, 0.7f);
            fx.Shake(0.4f);
            for (int w = 0; w < 3; ++w) {
                Beat beat(fx, 0.09f * static_cast<float>(w));
                const float fw = static_cast<float>(w), far = s * (0.62f + 0.2f * fw);
                Front(fx, c.at, far, ramp, {0.42f, 0.5f, 0.95f, 0.6f, 0.5f, 1}, c.angle, c.spread * (0.78f + 0.1f * fw), 0.42f);
                gust(c.at, c.angle, c.spread * 0.9f, far, 5, 0.34f);
                Sparks(fx, At(c.at, c.angle, far * 0.4f), 7, ramp, far * 1.4f, 210.0f, c.angle, c.spread * 0.9f);
                for (int i = 0; i <= w; ++i) SkyBolt(fx, At(c.at, c.angle + (static_cast<float>(i) - 0.5f * fw) * c.spread * 0.36f, far * 0.86f), 40.0f, ramp, 1.1f);
                fx.Shake(0.04f);
            }
            SoundAt(fx, 0.05f, "thunder/strike", c.at, 4, 0.66f);
            SoundAt(fx, 0.23f, "thunder/strike", At(c.at, c.angle, s * 0.8f), 4, 0.66f);
            break;
        }
        case Act::Launch:
            if (c.ult) {  // Heaven's Thunder: up on one beat of its wings
                Spirit(fx, S::PegasusSpirit, At(c.at, c.angle, 30.0f), 96.0f, c.angle, 620.0f, 0.6f, true, ramp);
                Front(fx, c.at, 190.0f, ramp, {0.42f, 0.5f, 0.95f, 0.6f, 0.45f, 1}, 0.0f, 0.0f, 0.45f);
                gust(c.at, 0.0f, kTau, 210.0f, 12, 0.36f);
                Forks(fx, c.at, 7, 130.0f, 3.6f, ramp, 0.3f);
                dust(c.at, 130.0f, 7);
                fx.Sound("thunder/neigh", c.at, 4, 1.0f, 0.3f);
                fx.Sound("thunder/storm_gather", c.at, 4, 0.9f, 0.3f);
                fx.Sound("thunder/wing_beat", c.at, 4, 1.0f, 0.1f);
                break;
            }
            gust(c.at, c.angle + kPi, 1.6f, 170.0f, 7, 0.32f);
            Front(fx, c.at, 96.0f, ramp, {0.32f, 0.5f, 0.9f, 0.4f, 0.45f, 1}, c.angle + kPi, 2.4f, 0.42f);
            dust(c.at, 60.0f, 3);
            fx.Sound("thunder/wind_gust", c.at, 3, 0.8f, 0.1f);
            fx.Sound("thunder/wing_beat", c.at, 3, 0.9f, 0.1f);
            break;
        case Act::Dash:
            for (float side : {-1.0f, 1.0f}) {
                if (!Chance(fx, c, 22.0f)) continue;
                const Vector2 p = At(c.at, c.angle + side * kPi * 0.5f, Rnd(fx, 16.0f, 52.0f));
                Streak(fx, At(p, c.angle, 40.0f), At(p, c.angle + kPi, Rnd(fx, 100.0f, 180.0f)), Rnd(fx, 7.0f, 13.0f), ramp, {0.34f, 0.45f, 0.9f, 0.3f, 0.4f, 1});
            }
            if (Chance(fx, c, c.ult ? 16.0f : 8.0f)) Arc(fx, c.at, At(c.at, c.angle + kPi + Rnd(fx, -0.7f, 0.7f), 110.0f), 3.4f, ramp, 0.2f, Rnd(fx, -0.16f, 0.16f));
            if (Chance(fx, c, 9.0f)) Feathers(fx, c.at, 1, 8.0f, 50.0f, c.angle + kPi, 1.6f);
            break;
        case Act::RunDown:
            Blast(fx, c.at, 44.0f, ramp, {0.28f, 0.6f, 1.0f, 0.5f, 0.45f, 2}, 0.8f);
            Forks(fx, c.at, 4, 72.0f, 3.0f, ramp, 0.22f);
            fx.Sound("thunder/bolt_hit", c.at, 3, 0.75f, 0.03f);
            break;
        case Act::Land: {
            if (!c.ult) {
                gust(c.at, c.angle, 2.0f, 150.0f, 6, 0.32f);
                dust(c.at, 60.0f, 3);
                Sparks(fx, c.at, 8, ramp, 210.0f, 180.0f, c.angle, 2.6f);
                break;
            }
            const auto smite = [&](float size, float power) {
                for (int i = 0; i < 4; ++i) Arc(fx, Add(c.at, {-150.0f + 100.0f * static_cast<float>(i), -430.0f}), c.at, 7.0f * power, ramp, 0.34f, Rnd(fx, -0.08f, 0.08f));
                SkyBolt(fx, c.at, size, ramp, 2.2f * power);
                Flash(fx, c.at, size * 1.5f, ramp, 0.16f);
                Blast(fx, c.at, size * 1.7f, ramp, {0.52f, 0.3f, 1.0f, 0.7f, 0.42f, 1}, 0.75f);  // under the pet: it must stay seen
                Forks(fx, c.at, 10, size * 2.4f, 5.0f, ramp, 0.42f);
                Sparks(fx, c.at, 28, ramp, size * 3.6f, 380.0f);
            };
            Spirit(fx, S::PegasusSpirit, Add(c.at, {0.0f, -s * 0.44f}), s * 0.4f, c.angle, 40.0f, 0.9f, true, ramp);
            smite(s * 0.42f, 1.2f);
            gust(c.at, 0.0f, kTau, s * 1.0f, 14, 0.42f);
            dust(c.at, s * 0.7f, 9);
            Trace(fx, c.at, s * 0.95f, ramp, 5.0f);
            fx.Sound("thunder/clap_huge", c.at, 5, 1.0f, 0.05f);
            fx.Sound("thunder/neigh", c.at, 4, 1.0f, 0.3f);
            fx.Sound("thunder/roll", c.at, 5, 1.0f, 0.3f);
            fx.Shake(1.21f);
            constexpr float kRound[3] = {0.17f, 0.35f, 0.55f};
            for (int w = 0; w < 3; ++w) {  // three rounds of it, further out each time, never quite a ring
                Beat beat(fx, kRound[w]);
                const float far = s * (0.42f + 0.26f * static_cast<float>(w));
                for (int i = 0; i < 4 + w; ++i) {
                    Beat next(fx, 0.018f * static_cast<float>(i));
                    SkyBolt(fx, At(c.at, 0.9f * static_cast<float>(w) + kTau * static_cast<float>(i) / static_cast<float>(4 + w) + Rnd(fx, -0.2f, 0.2f), far * Rnd(fx, 0.82f, 1.12f)), s * 0.17f, ramp, 1.5f);
                }
                Front(fx, c.at, far * 1.15f, ramp, {0.4f, 0.5f, 0.8f, 0.6f, 0.5f, 1}, 1.9f * static_cast<float>(w), 3.6f, 0.4f);
                gust(c.at, 0.0f, kTau, far * 1.2f, 6, 0.32f);
                fx.Sound("thunder/clap", c.at, 4, 0.85f);
                fx.Shake(0.42f);
            }
            Beat again(fx, 1.17f);  // and when it seems to be over, once more
            smite(s * 0.5f, 1.6f);
            Front(fx, c.at, s * 1.08f, ramp, {0.6f, 0.55f, 1.0f, 0.9f, 0.45f, 1}, 0.0f, 0.0f, 0.55f);
            gust(c.at, 0.0f, kTau, s * 1.25f, 16, 0.46f);
            Feathers(fx, c.at, 9, 9.0f, s * 1.0f, 0.0f, kTau, 1.4f);
            dust(c.at, s * 0.9f, 8);
            fx.Sound("thunder/clap_huge", c.at, 5, 1.0f);
            fx.Sound("thunder/roll", c.at, 5, 1.0f);
            fx.Shake(1.1f);
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 140.0f, ramp, Matter::Ember);
            Overcast(fx, c.at, 210.0f, 4, 1.1f);
            gust(c.at, kUp, kTau, 160.0f, 9, 0.4f);
            fx.Sound("thunder/neigh", c.at, 4, 1.0f, 0.3f);
            fx.Sound("thunder/storm_gather", c.at, 4, 0.8f, 0.3f);
            break;
        case Act::Windup:
            if (Chance(fx, c, 10.0f)) Swirl(fx, c.at, 150.0f - 50.0f * c.spread, ramp, {0.4f, 0.45f, 0.7f, 0.3f, 0.5f, 1}, 0.8f, 3, 0.3f);
            if (Chance(fx, c, 12.0f)) Arc(fx, Around(fx, c.at, 130.0f, 0.5f), c.at, 3.2f, ramp, 0.2f, Rnd(fx, -0.2f, 0.2f));
            if (c.spread > 0.6f && Chance(fx, c, 6.0f)) {
                SkyBolt(fx, Around(fx, c.at, 110.0f, 0.4f), 32.0f, ramp, 0.9f);
                fx.Sound("thunder/strike", c.at, 4, 0.64f, 0.04f);
                fx.Shake(0.08f);
            }
            break;
        case Act::Zone:  // Cyclone Wings (it keeps blowing in Act::Tick, and lashes out: ThunderCycloneLash)
            Swirl(fx, c.at, s * 1.05f, ramp, {0.9f, 0.45f, 0.95f, 0.4f, 0.5f, 1}, 0.85f, 5, 0.12f);
            Swirl(fx, c.at, s * 0.6f, ramp, {0.8f, 0.55f, 0.95f, 0.6f, 0.4f, 2}, 0.95f, 4, 0.1f);
            gust(c.at, 0.0f, kTau, s * 0.9f, 9, 0.34f);
            dust(c.at, s * 0.7f, 6);
            Feathers(fx, c.at, 8, 9.0f, s * 0.8f, 0.0f, kTau);
            Forks(fx, c.at, 6, s * 0.8f, 3.4f, ramp, 0.3f);
            {  // the old standing funnel (owner, 2026-12-23): overlapping frames, swaying, with lightning running down it
                const int frames = std::max(8, static_cast<int>(std::min(c.time, 5.0f) / 0.1f));
                for (int i = 0; i < frames; ++i) {
                    const float t = 0.1f * static_cast<float>(i), open = Clamp(0.6f + t * 2.4f, 0.0f, 1.0f);
                    VfxSpec v;
                    v.sprite = S::StormCyclone;
                    v.layer = VfxLayer::Under;  // the lightning and whoever is caught in it show in front
                    v.alpha0 = i == 0 ? 0.8f : 0.0f;
                    v.alpha1 = 0.88f;
                    v.sizeMin = v.sizeMax = s * 1.08f * open;
                    v.sizeEnd = 1.03f;
                    v.speedMin = v.speedMax = 0.0f;
                    v.randomAngle = false;
                    v.angle = 0.055f * std::sin(t * 4.2f);
                    v.mirror = i % 4 >= 2;
                    v.lifeMin = v.lifeMax = 0.34f;
                    v.delay = t;
                    v.essential = true;
                    fx.Emit(v, Add(c.at, {9.0f * std::sin(t * 5.0f), s * 0.25f}), 1);
                    if (i % 3 != 1) continue;
                    Beat beat(fx, t);
                    if (i % 6 == 1) SkyBolt(fx, Add(c.at, {Rnd(fx, -s * 0.5f, s * 0.5f), s * Rnd(fx, 0.1f, 0.4f)}), 34.0f, R::ThunderbirdAmber, 1.1f);
                    const Vector2 top = Add(c.at, {Rnd(fx, -s * 0.42f, s * 0.42f), -s * 1.4f}), foot = Add(c.at, {Rnd(fx, -s * 0.12f, s * 0.12f), s * 0.2f});
                    Arc(fx, top, foot, 6.5f, R::ThunderbirdAmber, 0.24f, Rnd(fx, -0.1f, 0.1f));
                    if (i % 2 == 0) Arc(fx, Lerp(top, foot, 0.45f), Add(c.at, {(fx.RandomUnit() < 0.5f ? -1.0f : 1.0f) * s * 0.8f, -s * 0.3f}), 4.2f, R::ThunderbirdAmber, 0.22f, 0.12f);
                    Forks(fx, foot, 4, s * 0.45f, 3.4f, R::ThunderbirdAmber, 0.24f);
                    Mark(fx, S::SoftGlow, foot, s * 0.6f, 0.0f, RampTone(R::ThunderbirdAmber, 2), 0.16f, VfxLayer::Under, 1.1f, VfxBlend::Additive, 0.45f);
                }
            }
            fx.SoundLoop("thunder/cyclone_loop", c.at, c.time, 3, 0.65f);
            fx.Sound("thunder/cyclone", c.at, 4, 0.9f, 0.1f);
            break;
        case Act::Fall:
            SkyBolt(fx, c.at, 70.0f * s, ramp, 1.5f);
            Forks(fx, c.at, 4, 110.0f * s, 3.2f, ramp, 0.28f);
            Sparks(fx, c.at, 8, ramp, 190.0f, 260.0f);
            fx.Sound("thunder/strike", c.at, 4, s < 1.0f ? 0.68f : 0.73f, 0.04f);
            fx.Shake(s < 1.0f ? 0.04f : 0.05f);
            break;
        case Act::Tick:
            if (c.index == 1) {  // the cyclone
                if (Chance(fx, c, 5.5f)) Swirl(fx, c.at, s * Rnd(fx, 0.7f, 1.02f), ramp, {0.6f, 0.45f, 0.8f, 0.3f, 0.5f, fx.RandomUnit() < 0.5f ? 1 : 2}, 0.9f, 4, 0.12f);
                if (Chance(fx, c, 14.0f)) {
                    const float a = Rnd(fx, 0.0f, kTau);
                    const Vector2 p = At(c.at, a, s * Rnd(fx, 0.6f, 1.05f));
                    Streak(fx, p, At(p, a + kPi * 0.62f, s * Rnd(fx, 0.35f, 0.55f)), 7.0f, ramp, {0.3f, 0.45f, 0.8f, 0.2f, 0.4f, 2});
                }
                if (Chance(fx, c, 7.0f)) Arc(fx, Around(fx, c.at, s * 0.4f), Around(fx, c.at, s * 0.9f), 3.0f, ramp, 0.16f, Rnd(fx, -0.2f, 0.2f));
                if (Chance(fx, c, 3.0f)) Cloud(fx, Around(fx, c.at, s * 0.8f), s * 0.16f, R::Dust, {0.8f, 0.05f, 0.45f, 0.0f, 0.6f, 2}, {0.0f, -40.0f});
                if (Chance(fx, c, 4.0f)) fx.Sound("thunder/crack", c.at, 2, 0.45f, 0.15f);
                break;
            }
            if (Chance(fx, c, c.last ? 3.0f : 5.0f)) {
                const Vector2 p = Around(fx, c.at, s * 0.9f);
                Streak(fx, p, Add(p, {Rnd(fx, 50.0f, 110.0f), 10.0f}), 5.0f, ramp, {0.4f, 0.4f, 0.65f, 0.2f, 0.4f, 1});
            }
            if (Chance(fx, c, 2.0f)) Sparks(fx, Around(fx, c.at, s * 0.8f), 1, ramp, 40.0f, 130.0f);
            break;
        case Act::Aura:  // the wind never leaves its mane
            if (Chance(fx, c, 2.4f + 5.0f * c.spread)) {
                const float side = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
                const Vector2 p = At(c.at, c.angle + side * kPi * 0.5f, s * Rnd(fx, 0.7f, 1.3f));
                Streak(fx, At(p, c.angle, s * 0.4f), At(p, c.angle + kPi, s * Rnd(fx, 0.6f, 1.0f)), s * 0.08f, ramp, {0.42f, 0.4f, 0.7f, 0.2f, 0.4f, 1});
            }
            if (Chance(fx, c, 1.6f)) Arc(fx, At(c.at, Rnd(fx, 0.0f, kTau), s * 0.7f), At(c.at, Rnd(fx, 0.0f, kTau), s * 1.3f), 2.0f, ramp, 0.14f, Rnd(fx, -0.25f, 0.25f));
            if (Chance(fx, c, 0.6f)) Feathers(fx, c.at, 1, 6.0f, 30.0f, c.angle + kPi, 1.6f, 1.3f);
            break;
        default: break;
    }
}
}  // namespace art

void ThunderSkyStrike(EffectsSystem& fx, Vector2 at, float delay) {  // Sky's Judgement: the feather lands, the sky answers
    kit::Beat beat(fx, delay);
    kit::SkyBolt(fx, at, 58.0f, VfxRamp::ThunderbirdAmber, 1.5f);
    fx.Sound("thunder/strike", at, 4, 0.72f);
    fx.Shake(0.04f);
}

void ThunderCycloneLash(EffectsSystem& fx, Vector2 cyclone, float radius, Vector2 target, int index) {
    constexpr VfxRamp ramp = VfxRamp::ThunderbirdAmber;  // gold bolts out of the pale wind (owner, 2026-12-11)
    const float a = std::atan2(target.y - cyclone.y, target.x - cyclone.x);
    kit::Beat beat(fx, 0.04f * static_cast<float>(index));
    // out of the side of the standing funnel, part-way up
    const Vector2 mouth = math::Add(cyclone, {(std::cos(a) < 0.0f ? -1.0f : 1.0f) * radius * kit::Rnd(fx, 0.18f, 0.32f), -radius * kit::Rnd(fx, 0.35f, 0.85f)});
    kit::Current(fx, mouth, target, 6.0f, ramp, 0.28f, 0.14f);
    kit::Blast(fx, target, 42.0f, ramp, {0.28f, 0.75f, 1.0f, 0.7f, 0.5f, 2}, 0.85f);
    kit::Forks(fx, target, 4, 70.0f, 3.0f, ramp, 0.24f);
    fx.Sound(index == 0 ? "thunder/crack" : "thunder/bolt_hit", target, 3, index == 0 ? 0.8f : 0.55f, 0.1f);
}

void RaijuBoltTick(EffectsSystem& fx, Vector2 at, float radius, float facing, float dt) {  // ridden over water at a gallop
    using namespace math;
    constexpr VfxRamp ramp = VfxRamp::RaijuFlare;
    const auto often = [&](float perSecond) { return fx.RandomUnit() < perSecond * dt; };
    if (often(34.0f)) kit::Arc(fx, kit::At(at, facing + kPi, radius * 0.5f), kit::At(at, facing + kPi + kit::Rnd(fx, -0.2f, 0.2f), radius * 2.8f), 5.0f, ramp, 0.24f, kit::Rnd(fx, -0.16f, 0.16f));
    if (often(22.0f)) kit::Throw(fx, kit::At(at, facing + kPi, radius * 0.5f), 2, kit::Matter::Water, VfxRamp::OtterBubble, {3.6f, 190.0f, 170.0f, facing + kPi, 1.8f, 6.0f, 0.7f});
    if (often(16.0f)) kit::Forks(fx, at, 1, radius * 1.6f, 2.6f, ramp, 0.18f, facing + (fx.RandomUnit() < 0.5f ? -1.8f : 1.8f), 0.8f);
    if (often(4.0f)) fx.Sound("thunder/static", at, 1, 0.3f, 0.3f);
}

}  // namespace elymon::vfx
