#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BeastArt.h"
#include "systems/BeastVfx.h"

// Earth Base Pets. The ground is real here: it breaks into plates with depth,
// stones fly, fall and lie where they landed, dust rolls out. The pangolin rolls ore, the boar churns mud, the rhino splits rock along one line,
// the elephant drops its weight, the armadillo spins stones round itself. No pillars of rock (owner, 2026-12-22).
namespace elymon::vfx::art {
using namespace math;
using namespace kit;
using S = VfxSprite;
using R = VfxRamp;

namespace {
// Dust that rolls outwards along the ground and slows down.
void Dust(EffectsSystem& fx, Vector2 at, float radius, int puffs, R ramp, float angle = 0.0f, float spread = kTau, float speed = 1.0f) {
    for (int i = 0; i < puffs; ++i) {
        const float a = angle + ((static_cast<float>(i) + 0.5f) / static_cast<float>(puffs) - 0.5f) * spread + Rnd(fx, -0.2f, 0.2f);
        Cloud(fx, At(at, a, radius * Rnd(fx, 0.25f, 0.55f)), radius * Rnd(fx, 0.22f, 0.36f), ramp, {Rnd(fx, 0.5f, 0.95f), 0.0f, 0.7f, 0.0f, 0.7f, 1}, Scale(FromAngle(a), radius * speed * Rnd(fx, 1.0f, 1.8f)));
    }
}

void Boulders(EffectsSystem& fx, Vector2 at, int count, float size, float speed, float lift, float angle = 0.0f, float spread = kTau) {
    Toss big{size, speed, lift, angle, spread, size, 3.0f, true};
    big.sprite = S::QuakeBoulder;
    Throw(fx, at, count, Matter::Stone, R::RhinoStone, big);
}

// The pressure of a heavy blow: the ground is seen to jump, dust rides on it.
void Thud(EffectsSystem& fx, Vector2 at, float radius, R ramp, float life = 0.45f) {
    Front(fx, at, radius, ramp, {life, 0.1f, 0.8f, 0.0f, 0.75f, 1}, 0.0f, 0.0f, 0.42f);
}
}  // namespace

// ---- Pangolin: a ball of ore. Small stones that keep rolling, copper light in the cracks it opens. ----------------------
void Pangolin(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::PangolinOre;
    const float s = c.size;
    const Color ore = Alpha(ramp, 1, 0.75f);
    // Pebbles that hit the ground early and roll on.
    const auto roll = [&](Vector2 at, int count, float size, float speed, float a = 0.0f, float spread = kTau) { Throw(fx, at, count, Matter::Stone, ramp, {size, speed, 110.0f, a, spread, 5.0f, 1.9f}); };
    switch (c.act) {
        case Act::Shot:
        case Act::Cast: {
            const bool big = c.act == Act::Cast;
            Dust(fx, c.at, big ? 58.0f : 26.0f, big ? 3 : 1, ramp, c.angle + kPi, 1.6f);
            roll(c.at, big ? 8 : 3, big ? 4.6f : 3.2f, 150.0f, c.angle, 1.4f);
            if (big) Swirl(fx, c.at, 46.0f, ramp, {0.34f, 0.2f, 0.9f, 0.1f, 0.3f, 1}, 1.0f, 4, 0.25f);
            break;
        }
        case Act::Fly:
            if (c.power < 1.0f) { if (Chance(fx, c, 12.0f)) roll(c.at, 1, 2.4f, 40.0f, c.angle + kPi, 1.6f); break; }
            if (Chance(fx, c, 14.0f)) Dust(fx, c.at, 34.0f, 1, ramp, c.angle + kPi, 0.8f);
            if (Chance(fx, c, 26.0f)) roll(c.at, 1, 4.0f, 110.0f, c.angle + kPi, 1.8f);
            if (Chance(fx, c, 9.0f)) Decal(fx, S::EarthCracks, c.at, Rnd(fx, 17.0f, 24.0f), c.angle, WHITE, 1.6f, 0.55f);
            break;
        case Act::Hit:
            if (c.power < 1.0f) {
                Blast(fx, c.at, 18.0f, ramp, {0.26f, 0.15f, 0.95f, 0.0f, 0.5f, 1}, 0.85f);
                roll(c.at, 6, 3.2f, 130.0f);
            } else {  // Boulder Shot breaks where it stops
                Shatter(fx, c.at, 52.0f, {0.8f, 2.4f, ore, {}, 0.0f, 0.0f});
                Blast(fx, c.at, 50.0f, ramp, {0.36f, 0.15f, 1.0f, 0.1f, 0.5f, 1}, 0.85f);
                Boulders(fx, c.at, 4, 11.0f, 150.0f, 230.0f);
                roll(c.at, 14, 4.8f, 210.0f);
                Dust(fx, c.at, 70.0f, 4, ramp);
            }
            break;
        case Act::Buff:
            if (c.last) {  // the armour drops off
                roll(c.at, 14, 4.8f, 150.0f);
                Dust(fx, c.at, s * 1.6f, 4, ramp);
                break;
            }
            Swirl(fx, c.at, s * 1.8f, ramp, {0.6f, 0.2f, 0.9f, 0.2f, 0.35f, 1}, 0.8f, 4, 0.3f);
            for (int i = 0; i < 9; ++i) {
                const float a = kTau * static_cast<float>(i) / 9.0f;
                Beat beat(fx, 0.02f * static_cast<float>(i));
                Travel(fx, S::EarthRock, At(c.at, a, s * 2.4f), Rnd(fx, 6.0f, 9.0f), a + kPi, s * 5.0f, 3.2f, 0.5f, true, WHITE, VfxLayer::Over, VfxBlend::Alpha, 1.0f, 0.95f);
            }
            {
                Beat lock(fx, 0.22f);
                Thud(fx, c.at, s * 2.0f, ramp, 0.34f);
                roll(c.at, 8, 3.4f, 110.0f);
            }
            break;
        case Act::Pulse:  // Seismic Pulse: it drops as a ball; the stones run away from it
            Shatter(fx, c.at, s * 0.66f, {1.0f, 3.0f, ore, {}, 0.0f, 0.0f});
            Blast(fx, c.at, s * 0.5f, ramp, {0.36f, 0.2f, 1.0f, 0.2f, 0.5f, 1}, 0.8f);
            for (int w = 0; w < 2; ++w) {
                Beat beat(fx, 0.09f * static_cast<float>(w));
                Thud(fx, c.at, s * (0.85f + 0.22f * static_cast<float>(w)), ramp, 0.42f);
                roll(c.at, 14, 5.0f, s * (1.7f + 0.5f * static_cast<float>(w)));
            }
            Dust(fx, c.at, s, 6, ramp);
            break;
        case Act::Cone: {  // Earthen Rupture: three seams of ore tear open down the fan
            for (float rel : {-0.34f, 0.0f, 0.34f}) {
                Beat seam(fx, 0.05f * std::fabs(rel) * 3.0f);
                Furrow(fx, At(c.at, c.angle + rel * c.spread * 0.55f, s * 0.12f), At(c.at, c.angle + rel * c.spread, s * 0.94f), s * 0.085f, {1.35f, 5.4f, Alpha(ramp, 1, 1.0f), {}, 0.0f, 0.0f});
            }
            Blast(fx, At(c.at, c.angle, s * 0.2f), s * 0.26f, ramp, {0.4f, 0.3f, 1.0f, 0.4f, 0.5f, 1}, 0.8f);
            for (int w = 0; w < 3; ++w) {
                Beat beat(fx, 0.08f * static_cast<float>(w));
                Front(fx, c.at, s * (0.55f + 0.25f * static_cast<float>(w)), ramp, {0.44f, 0.15f, 0.85f, 0.1f, 0.7f, 1}, c.angle, c.spread * 0.95f, 0.42f);
                for (int i = 0; i < 5; ++i) {
                    const float a = c.angle + (static_cast<float>(i) / 4.0f - 0.5f) * c.spread * 0.85f;
                    const Vector2 p = At(c.at, a, s * (0.28f + 0.28f * static_cast<float>(w)));
                    Throw(fx, p, 4, Matter::Stone, ramp, {6.0f, s * 0.5f, 310.0f, a, 1.6f, 8.0f, 2.4f});
                    if ((i + w) % 2 == 0) Boulders(fx, p, 1, 13.0f, s * 0.4f, 330.0f, a, 1.2f);
                    if (i % 2 == 0) Dust(fx, p, s * 0.2f, 1, ramp, a, 1.0f);
                }
                fx.Shake(0.06f);
            }
            Motes(fx, At(c.at, c.angle, s * 0.5f), s * 0.35f, 18, ramp, 3.6f, 100.0f);
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 90.0f, ramp, Matter::Stone);
            Dust(fx, c.at, 60.0f, 3, ramp);
            break;
        default: break;
    }
}

// ---- Wild Boar: mud. Tusks from below, clods over the shoulder, a herd that ploughs the field. --------------------------
void Boar(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::BoarMud;
    const float s = c.size;
    const auto prints = [&](Vector2 at, float r, int count, float life) {
        for (int i = 0; i < count; ++i) Decal(fx, S::HoofPrint, Around(fx, at, r), Rnd(fx, 9.0f, 13.0f), Rnd(fx, 0.0f, kTau), Color{62, 42, 24, 255}, life, 0.7f);
    };
    const auto muck = [&](Vector2 at, int count, float speed, float lift, float a = 0.0f, float spread = kTau) {
        Throw(fx, at, count, Matter::Clod, ramp, {5.4f, speed, lift, a, spread, 6.0f, 1.5f});
        Throw(fx, at, count, Matter::Slime, ramp, {4.0f, speed * 1.2f, lift, a, spread, 6.0f, 0.8f});
    };
    switch (c.act) {
        case Act::Hit:
            for (float side : {-1.0f, 1.0f}) {
                Mark(fx, S::Tusk, At(c.at, c.angle + kPi * 0.5f, side * s * 0.24f), s * 0.46f * c.power, c.angle - side * 0.35f, WHITE, 0.3f, VfxLayer::Over, 1.05f);
                Claws(fx, At(c.at, c.angle + side * 0.9f, -s * 0.8f), c.angle + side * 0.3f, 1.2f, s * 1.5f, ramp, 1, side < 0.0f, {0.28f, 0.15f, 0.9f, 0.0f, 0.3f, 2}, 0.5f);
            }
            muck(c.at, 5, 150.0f, 200.0f, c.angle, 1.8f);
            Dust(fx, c.at, s, 2, ramp, c.angle, 2.4f);
            break;
        case Act::Launch:
            Shatter(fx, c.at, 44.0f, {0.6f, 1.8f, {}, {}, 0.0f, 0.0f});
            muck(c.at, 9, 190.0f, 210.0f, c.angle + kPi, 1.2f);
            Dust(fx, c.at, 60.0f, 3, ramp, c.angle + kPi, 1.6f);
            break;
        case Act::Dash:  // Tusk Charge: the field goes up behind it, both sides
            if (Chance(fx, c, 34.0f)) muck(At(c.at, c.angle + kPi, 16.0f), 2, 150.0f, 220.0f, c.angle + kPi, 1.7f);
            if (Chance(fx, c, 14.0f)) Dust(fx, c.at, 46.0f, 1, ramp, c.angle + kPi, 1.0f);
            if (Chance(fx, c, 14.0f)) prints(c.at, 14.0f, 1, 2.4f);
            break;
        case Act::RunDown: muck(c.at, 7, 180.0f, 260.0f, c.angle, 1.8f); break;
        case Act::Land:
            Furrow(fx, Lerp(c.from, c.at, 0.1f), c.at, 27.0f, {0.85f, 2.6f, {}, {}, 0.0f, 0.0f});
            Thud(fx, c.at, s, ramp);
            muck(c.at, 12, s * 1.7f, 280.0f, c.angle, 2.2f);
            Dust(fx, c.at, s * 0.9f, 5, ramp);
            break;
        case Act::Buff:  // Mud Wallow: it rolls, and gets up heavier
            Trace(fx, c.at, s * 0.95f, ramp, 2.4f);
            for (int i = 0; i < 3; ++i) {
                Beat beat(fx, 0.12f * static_cast<float>(i));
                muck(c.at, 7, 130.0f, 250.0f);
                Blast(fx, Around(fx, c.at, s * 0.35f), s * 0.55f, ramp, {0.36f, 0.1f, 0.95f, 0.0f, 0.3f, 1}, 0.8f);
            }
            Drift(fx, S::Bubble1, c.at, 7, {5.0f, 8.0f, -kPi * 0.5f, 1.0f, -20.0f, 0.6f, 0.8f, s * 0.8f, 0.0f, RampTone(ramp, 2), false, 1});
            break;
        case Act::Pulse:  // Trample: four hooves, four blows, nothing left standing
            for (int i = 0; i < 4; ++i) {
                Beat beat(fx, 0.07f * static_cast<float>(i));
                const Vector2 p = At(c.at, 0.8f + kPi * 0.5f * static_cast<float>(i) + Rnd(fx, -0.3f, 0.3f), s * 0.42f);
                if (i % 2 == 0) Shatter(fx, p, s * 0.36f, {0.75f, 2.4f, {}, {}, 0.0f, 0.0f});
                Thud(fx, p, s * 0.55f, ramp, 0.36f);
                muck(p, 6, s * 1.1f, 260.0f);
                prints(p, s * 0.45f, 5, 2.8f);
                Dust(fx, p, s * 0.5f, 3, ramp);
                fx.Shake(0.04f);
            }
            break;
        case Act::Zone:  // Stampede Quake: the herd goes over in three waves
            BeastSignatureHit(fx, Element::Earth, c.at, Rnd(fx, 0.0f, kTau), s * 0.3f, 1.4f);
            Shatter(fx, c.at, s * 0.76f, {1.3f, c.time + 1.2f, {}, {}, 0.0f, 0.0f});
            fx.Shake(0.28f);
            fx.Sound("beast/stomp", c.at, 5, 0.9f, 0.0f);
            for (int w = 0; w < 3; ++w) {
                Beat beat(fx, 0.06f + 0.16f * static_cast<float>(w));
                const float far = s * (0.6f + 0.22f * static_cast<float>(w));
                Thud(fx, c.at, far * 1.05f, ramp, 0.5f);
                for (int i = 0; i < 6; ++i) {
                    const Vector2 p = At(c.at, kTau * static_cast<float>(i) / 6.0f + 0.5f * static_cast<float>(w), far * 0.8f);
                    muck(p, 3, 110.0f, 330.0f);
                    if (i % 2 == 0) Boulders(fx, p, 1, 11.0f, 80.0f, 300.0f);
                }
                Dust(fx, c.at, far, 7, ramp);
                prints(c.at, far, 7, c.time + 0.6f);
                fx.Shake(0.12f);
                fx.Sound("earth/slam", c.at, 4, 0.6f, 0.0f);
                fx.Sound("beast/stomp", c.at, 3, 0.6f, 0.0f);
            }
            break;
        case Act::Tick:  // the ground does not settle while they are still coming
            if (Chance(fx, c, 9.0f)) muck(Around(fx, c.at, s * 0.9f), 2, 60.0f, 210.0f);
            if (Chance(fx, c, 2.6f)) {
                const Vector2 p = Around(fx, c.at, s * 0.8f, 0.2f);
                Blast(fx, p, Rnd(fx, 24.0f, 36.0f), ramp, {0.36f, 0.05f, 0.95f, 0.0f, 0.5f, 1}, 0.7f);
                Throw(fx, p, 5, Matter::Stone, R::RhinoStone, {5.0f, 80.0f, 260.0f, 0.0f, kTau, 5.0f, 1.8f});
                prints(p, 26.0f, 2, 1.8f);
            }
            if (Chance(fx, c, 5.0f)) Dust(fx, Around(fx, c.at, s * 0.7f), 48.0f, 1, ramp);
            break;
        case Act::Gather:
            Gather(fx, c.at, 88.0f, ramp, Matter::Clod);
            muck(c.at, 6, 90.0f, 220.0f, c.angle + kPi, 2.0f);
            break;
        default: break;
    }
}

// ---- Rhinoceros: one straight line that nothing stops. Grey rock split open along it. -----------------------------------
void Rhino(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::RhinoStone;
    const float s = c.size;
    const auto chips = [&](Vector2 at, int count, float size, float speed, float lift, float a, float spread) { Throw(fx, at, count, Matter::Stone, ramp, {size, speed, lift, a, spread, 5.0f, 2.2f}); };
    switch (c.act) {
        case Act::Hit:  // the horn goes in, the stone it is made of cracks off
            Streak(fx, At(c.at, c.angle, -s * 1.7f), At(c.at, c.angle, s * 0.9f), s * 0.36f * c.power, ramp, {0.26f, 0.3f, 1.0f, 0.0f, 0.15f, 2});
            Blast(fx, At(c.at, c.angle, s * 0.3f), s * 0.8f * c.power, ramp, {0.3f, 0.1f, 0.95f, 0.0f, 0.5f, 1}, 0.85f);
            chips(c.at, 7, 5.0f, 190.0f, 190.0f, c.angle, 1.2f);
            Decal(fx, S::SeismicCrack, c.at, s * 0.8f, c.angle, WHITE, 2.2f, 0.7f);
            break;
        case Act::Launch:
            Shatter(fx, c.at, c.ult ? 74.0f : 48.0f, {c.ult ? 1.0f : 0.7f, c.ult ? 3.0f : 2.0f, {}, {}, 0.0f, 0.0f});
            chips(c.at, c.ult ? 16 : 8, 5.5f, 230.0f, 230.0f, c.angle + kPi, 1.4f);
            Dust(fx, c.at, c.ult ? 96.0f : 64.0f, c.ult ? 6 : 3, ramp, c.angle + kPi, 1.8f);
            if (c.ult) {
                fx.Shake(0.12f);
                fx.Sound("earth/slam", c.at, 4, 0.7f, 0.0f);
            }
            break;
        case Act::Dash:
            if (Chance(fx, c, 24.0f)) Streak(fx, At(c.at, c.angle, 52.0f), At(c.at, c.angle + kPi, 60.0f), Rnd(fx, 26.0f, 36.0f), ramp, {0.24f, 0.2f, 0.6f, 0.0f, 0.35f, 1});
            for (float side : {-1.0f, 1.0f}) {  // rock breaks away left and right like a bow wave
                if (Chance(fx, c, c.ult ? 30.0f : 20.0f)) chips(At(c.at, c.angle + side * kPi * 0.5f, 26.0f), 2, c.ult ? 7.0f : 5.0f, 170.0f, 230.0f, c.angle + side * 1.9f, 0.9f);
                if (c.ult && Chance(fx, c, 9.0f)) Boulders(fx, At(c.at, c.angle + side * kPi * 0.5f, 34.0f), 1, 12.0f, 150.0f, 260.0f, c.angle + side * 1.8f, 0.7f);
            }
            if (Chance(fx, c, 18.0f)) Dust(fx, At(c.at, c.angle + kPi, 20.0f), 54.0f, 1, ramp, c.angle + kPi, 1.2f);
            break;
        case Act::RunDown:
            Blast(fx, c.at, 50.0f, ramp, {0.32f, 0.1f, 1.0f, 0.0f, 0.5f, 2}, 0.85f);
            chips(c.at, 9, 6.0f, 240.0f, 240.0f, c.angle, 1.5f);
            break;
        case Act::Land:
            if (!c.ult) {
                Furrow(fx, Lerp(c.from, c.at, 0.08f), c.at, 30.0f, {1.0f, 2.8f, {}, {}, 0.0f, 0.0f});
                Thud(fx, c.at, s * 1.05f, ramp);
                Blast(fx, c.at, s * 0.6f, ramp, {0.36f, 0.1f, 1.0f, 0.0f, 0.5f, 1}, 0.8f);
                chips(c.at, 14, 6.5f, s * 2.0f, 260.0f, c.angle, 2.0f);
                Dust(fx, c.at, s, 6, ramp, c.angle, 4.2f);
                break;
            }
            // Earthshaker: the line it ran splits open behind it and everything it carried stops here.
            Furrow(fx, Lerp(c.from, c.at, 0.06f), c.at, 40.0f, {1.35f, 5.2f, Alpha(R::PangolinOre, 1, 0.45f), {}, 0.0f, 0.0f});
            Shatter(fx, c.at, s * 0.92f, {1.75f, 6.0f, Alpha(R::PangolinOre, 1, 0.5f), {}, 0.0f, 0.0f});
            Flash(fx, c.at, s * 0.8f, R::PangolinOre, 0.16f);
            Blast(fx, c.at, s * 0.75f, ramp, {0.45f, 0.1f, 1.0f, 0.0f, 0.55f, 1}, 0.85f);
            for (int w = 0; w < 2; ++w) {
                Beat beat(fx, 0.1f * static_cast<float>(w));
                Thud(fx, c.at, s * (1.05f + 0.3f * static_cast<float>(w)), ramp, 0.5f);
            }
            Boulders(fx, c.at, 11, 17.0f, s * 1.5f, 390.0f, c.angle, 3.4f);
            chips(c.at, 34, 7.0f, s * 2.0f, 400.0f, c.angle, kTau);
            Dust(fx, c.at, s * 1.2f, 11, ramp);
            fx.Shake(0.34f);
            fx.Sound("beast/impact_heavy", c.at, 5, 1.0f, 0.0f);
            fx.Sound("earth/slam", c.at, 5, 0.9f, 0.0f);
            for (int i = 0; i < 6; ++i) {
                Beat beat(fx, 0.12f + 0.05f * static_cast<float>(i));
                const Vector2 p = At(c.at, c.angle + kTau * static_cast<float>(i) / 6.0f, s * Rnd(fx, 0.7f, 1.0f));
                Blast(fx, p, s * 0.24f, ramp, {0.36f, 0.05f, 1.0f, 0.0f, 0.5f, 1}, 0.8f);
                chips(p, 5, 6.0f, 110.0f, 300.0f, 0.0f, kTau);
            }
            {
                Beat after(fx, 0.5f);  // the aftershock
                Thud(fx, c.at, s * 1.25f, R::Dust, 0.6f);
                Dust(fx, c.at, s * 1.1f, 6, R::Dust);
                chips(c.at, 12, 4.0f, s * 1.0f, 170.0f, 0.0f, kTau);
                fx.Shake(0.14f);
                fx.Sound("earth/slam", c.at, 4, 0.6f, 0.0f);
            }
            break;
        case Act::Cone: {  // Horn Toss: the horn goes under the rock and heaves it over
            Furrow(fx, At(c.at, c.angle, s * 0.14f), At(c.at, c.angle, s * 0.95f), s * 0.2f, {1.25f, 2.8f, {}, {}, 0.0f, 0.0f});
            Claws(fx, At(c.at, c.angle, s * 0.1f), c.angle, 1.3f, s * 0.95f, ramp, 1, fx.RandomUnit() < 0.5f, {0.34f, 0.3f, 0.95f, 0.0f, 0.2f, 2}, 0.75f);
            for (int i = 0; i < 4; ++i) {
                Beat beat(fx, 0.04f * static_cast<float>(i));
                const Vector2 p = At(c.at, c.angle, s * (0.3f + 0.2f * static_cast<float>(i)));
                chips(p, 6, 6.5f, s * 0.9f, 320.0f, c.angle, c.spread * 1.4f);
                Boulders(fx, p, 1, 13.0f, s * 0.7f, 340.0f, c.angle, c.spread);
                Dust(fx, p, s * 0.34f, 1, ramp, c.angle, 1.0f);
            }
            break;
        }
        case Act::Buff: {  // Plated Guard: slabs of rock lock over the hide
            for (int i = 0; i < 8; ++i) {
                const float a = kTau * static_cast<float>(i) / 8.0f;
                Beat beat(fx, 0.025f * static_cast<float>(i));
                Travel(fx, S::StrataPlate, At(c.at, a, s * 1.35f), s * 0.24f, a + kPi, s * 2.2f, 3.4f, 0.75f, true, WHITE, VfxLayer::Over, VfxBlend::Alpha, 1.0f, 0.95f);
            }
            Beat lock(fx, 0.24f);
            Thud(fx, c.at, s * 1.35f, ramp, 0.4f);
            chips(c.at, 12, 4.4f, 110.0f, 170.0f, 0.0f, kTau);
            Dust(fx, c.at, s, 4, ramp);
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 100.0f, ramp, Matter::Stone);
            Shatter(fx, c.at, 54.0f, {0.5f, 1.2f, {}, {}, 0.0f, 0.0f});
            Dust(fx, c.at, 60.0f, 4, ramp, c.angle + kPi, 1.6f);
            break;
        default: break;
    }
}

// ---- Elephant: mass. Few blows, far apart, and the whole savanna hears each one. ----------------------------------------
void Elephant(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::ElephantSand;
    const float s = c.size;
    // One foot comes down: a round print pressed deep, the ground round it lifted.
    const auto step = [&](Vector2 at, float r, float force, float life) {
        Shatter(fx, at, r * 0.72f, {force, life, {}, {}, 0.0f, 0.0f});
        Decal(fx, S::RoundPrint, at, r * 0.4f, Rnd(fx, 0.0f, kTau), Color{84, 60, 36, 255}, life, 0.7f);
        Thud(fx, at, r * 1.15f, ramp, 0.5f);
        Throw(fx, at, 12, Matter::Stone, ramp, {6.0f, r * 1.7f, 300.0f * force, 0.0f, kTau, r * 0.3f, 2.2f});
        Dust(fx, at, r * 1.05f, 6, ramp);
    };
    switch (c.act) {
        case Act::Hit:  // the trunk comes down flat
            Mark(fx, S::RoundPrint, c.at, s * 0.85f * c.power, c.angle + kPi * 0.5f, Color{110, 78, 48, 255}, 0.32f, VfxLayer::Over, 1.12f, VfxBlend::Alpha, 0.85f);
            Front(fx, c.at, s * 1.7f * c.power, ramp, {0.36f, 0.1f, 0.85f, 0.0f, 0.6f, 1}, 0.0f, 0.0f, 0.5f);
            Throw(fx, c.at, 9, Matter::Stone, ramp, {5.0f, 150.0f, 210.0f, c.angle, 3.0f, 6.0f, 1.6f});
            Decal(fx, S::EarthCracks, c.at, s * 0.9f, Rnd(fx, 0.0f, kTau), WHITE, 2.0f, 0.6f);
            Dust(fx, c.at, s * 1.1f, 3, ramp);
            break;
        case Act::Launch:
            step(c.at, 62.0f, 0.7f, 2.0f);
            break;
        case Act::Dash:  // Tusk Rampage: it does not run fast; it cannot be asked to stop
            if (Chance(fx, c, 22.0f)) Dust(fx, At(c.at, c.angle + kPi, 24.0f), 66.0f, 1, ramp, c.angle + kPi, 1.4f);
            if (Chance(fx, c, 22.0f)) Throw(fx, c.at, 3, Matter::Stone, ramp, {5.4f, 150.0f, 230.0f, c.angle + kPi, 2.4f, 20.0f, 1.6f});
            if (Chance(fx, c, 9.0f)) {
                Decal(fx, S::RoundPrint, At(c.at, c.angle + kPi * 0.5f, Rnd(fx, -18.0f, 18.0f)), 18.0f, c.angle, Color{84, 60, 36, 255}, 2.6f, 0.7f);
                Thud(fx, c.at, 70.0f, ramp, 0.34f);
            }
            break;
        case Act::RunDown:
            for (float side : {-1.0f, 1.0f}) Mark(fx, S::Tusk, At(c.at, c.angle + kPi * 0.5f, side * 18.0f), 24.0f, c.angle - side * 0.3f, WHITE, 0.3f, VfxLayer::Under);
            Blast(fx, c.at, 48.0f, ramp, {0.34f, 0.1f, 1.0f, 0.0f, 0.5f, 1}, 0.7f);
            break;
        case Act::Land:
            Furrow(fx, Lerp(c.from, c.at, 0.1f), c.at, 34.0f, {0.9f, 2.8f, {}, {}, 0.0f, 0.0f});
            step(c.at, s * 0.9f, 1.0f, 2.8f);
            break;
        case Act::Pulse:  // Earth Stomp
            step(c.at, s * 0.92f, 1.35f, 3.6f);
            Boulders(fx, c.at, 5, 13.0f, s * 1.0f, 340.0f);
            {
                Beat beat(fx, 0.1f);
                Thud(fx, c.at, s * 1.25f, R::Dust, 0.6f);
                Dust(fx, c.at, s * 1.2f, 6, R::Dust);
            }
            Drift(fx, S::Leaf, c.at, 10, {5.4f, s * 1.2f, 0.0f, kTau, 40.0f, 1.8f, 1.0f, s * 0.4f, 6.0f});
            break;
        case Act::Cone:  // Trumpet Blast: the air itself, seen only by what it carries
            for (int w = 0; w < 3; ++w) {
                Beat beat(fx, 0.09f * static_cast<float>(w));
                Front(fx, c.at, s * (0.7f + 0.17f * static_cast<float>(w)), w == 1 ? R::Dust : ramp, {0.44f, 0.2f, 0.6f, 0.0f, 0.8f, 1}, c.angle, c.spread * (0.6f + 0.16f * static_cast<float>(w)), 0.34f);
                Dust(fx, At(c.at, c.angle, s * 0.22f), s * 0.4f, 4, ramp, c.angle, c.spread * 0.8f, 2.2f);
                Drift(fx, S::Leaf, At(c.at, c.angle, s * 0.2f), 5, {5.6f, s * 2.2f, c.angle, c.spread * 0.85f, 0.0f, 1.6f, 0.8f, 20.0f, 7.0f});
                Throw(fx, At(c.at, c.angle, s * 0.3f), 7, Matter::Stone, ramp, {4.0f, s * 1.5f, 130.0f, c.angle, c.spread * 0.8f, s * 0.15f, 1.4f});
                fx.Shake(0.05f);
            }
            Breath(fx, c.at, c.angle, c.spread, s, ramp, {0.6f, 0.15f, 0.55f, 0.0f, 0.75f, 1});
            break;
        case Act::Nova: {  // Titan Quake: four feet, one after another, then the field gives in
            fx.Sound("beast/trumpet", c.at, 5, 0.85f, 0.0f);
            const float turn = Rnd(fx, 0.0f, kTau);
            for (int i = 0; i < 4; ++i) {
                Beat beat(fx, 0.18f * static_cast<float>(i));
                const Vector2 p = At(c.at, turn + kTau * static_cast<float>(i) / 4.0f, s * 0.42f);
                step(p, s * 0.4f, 1.0f, 4.6f);
                Boulders(fx, p, 2, 12.0f, s * 0.5f, 330.0f);
                fx.Shake(0.15f);
                fx.Sound("beast/stomp", p, 5, 0.85f, 0.0f);
                fx.Sound("earth/slam", p, 4, 0.6f, 0.0f);
            }
            Beat all(fx, 0.78f);
            Shatter(fx, c.at, s * 0.84f, {1.8f, 6.4f, Alpha(R::PangolinOre, 1, 0.45f), {}, 0.0f, 0.0f});
            Blast(fx, c.at, s * 0.62f, ramp, {0.5f, 0.1f, 1.0f, 0.0f, 0.5f, 1}, 0.7f);
            for (int w = 0; w < 2; ++w) {
                Beat beat(fx, 0.12f * static_cast<float>(w));
                Thud(fx, c.at, s * (1.0f + 0.25f * static_cast<float>(w)), w == 0 ? ramp : R::Dust, 0.6f);
            }
            Boulders(fx, c.at, 12, 18.0f, s * 1.0f, 430.0f);
            Throw(fx, c.at, 40, Matter::Stone, ramp, {7.0f, s * 1.3f, 420.0f, 0.0f, kTau, s * 0.3f, 2.8f, true});
            Dust(fx, c.at, s * 1.15f, 9, ramp);
            Drift(fx, S::Leaf, c.at, 14, {5.4f, s * 1.0f, 0.0f, kTau, 40.0f, 1.6f, 1.2f, s * 0.6f, 6.0f});
            fx.Shake(0.3f);
            fx.Sound("beast/impact_heavy", c.at, 5, 1.0f, 0.0f);
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 112.0f, ramp, Matter::Stone);
            Dust(fx, c.at, 80.0f, 5, ramp);
            break;
        default: break;
    }
}

// ---- Armadillo: small and round. Stones circle it, the clay drills, and it comes up where nobody looked. ----------------
void Armadillo(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::DilloClay;
    const float s = c.size;
    // Stones caught in its spin: on one ring, at one speed, close to the shell.
    const auto orbit = [&](Vector2 at, float r, int count, float size, float life) {
        const float turn = Rnd(fx, 0.0f, kTau);
        for (int i = 0; i < count; ++i) {
            const float a = turn + kTau * static_cast<float>(i) / static_cast<float>(count);
            Travel(fx, i % 3 == 0 ? S::EarthRock : S::Debris, At(at, a, r), size * Rnd(fx, 0.7f, 1.3f), a + kPi * 0.62f, r * 3.6f, 1.2f, life * Rnd(fx, 0.8f, 1.1f), true, RampTone(ramp, 2), VfxLayer::Over, VfxBlend::Alpha, 1.0f, 0.9f);
        }
    };
    const auto dirt = [&](Vector2 at, int count, float speed, float lift, float a = 0.0f, float spread = kTau) { Throw(fx, at, count, Matter::Clod, ramp, {4.8f, speed, lift, a, spread, 5.0f, 1.6f}); };
    switch (c.act) {
        case Act::Hit: {
            const float r = s * 1.6f * c.power;
            Claws(fx, At(c.at, c.angle, -r * 0.7f), c.angle, 1.2f, r, ramp, 4, fx.RandomUnit() < 0.5f, {0.24f, 0.2f, 1.0f, 0.0f, 0.3f, 2}, 0.5f);
            dirt(c.at, 9, 170.0f, 190.0f, c.angle, 1.4f);
            orbit(c.at, s * 0.55f, 5, 4.4f, 0.32f);
            break;
        }
        case Act::Launch:
            if (c.ult) {  // it is gone; the hole is still falling in
                Shatter(fx, c.at, 60.0f, {0.9f, 2.6f, {}, {}, 0.0f, 0.0f});
                dirt(c.at, 14, 150.0f, 330.0f);
                Dust(fx, c.at, 80.0f, 4, ramp);
                fx.Shake(0.1f);
            } else {
                Swirl(fx, c.at, 52.0f, ramp, {0.4f, 0.1f, 0.95f, 0.0f, 0.4f, 1}, 1.0f, 4, 0.25f);
                orbit(c.at, 34.0f, 8, 5.0f, 0.4f);
                dirt(c.at, 8, 180.0f, 190.0f, c.angle + kPi, 1.2f);
            }
            break;
        case Act::Dash:
            if (c.ult) {  // underground: only a ridge of earth travelling
                if (Chance(fx, c, 34.0f)) Blast(fx, At(c.at, c.angle + kPi * 0.5f, Rnd(fx, -8.0f, 8.0f)), Rnd(fx, 20.0f, 30.0f), ramp, {0.5f, 0.0f, 1.0f, 0.0f, 0.4f, 1}, 0.35f);
                if (Chance(fx, c, 30.0f)) dirt(c.at, 3, 80.0f, 200.0f, c.angle + kPi, 2.6f);
                if (Chance(fx, c, 14.0f)) Decal(fx, S::EarthCracks, c.at, Rnd(fx, 26.0f, 36.0f), c.angle, WHITE, 2.2f, 0.7f);
                if (Chance(fx, c, 10.0f)) Dust(fx, c.at, 44.0f, 1, ramp);
                break;
            }
            if (Chance(fx, c, 26.0f)) Swirl(fx, c.at, 44.0f, ramp, {0.22f, 0.1f, 0.85f, 0.0f, 0.3f, 1}, 1.0f, 5, 0.3f);  // Roll Out: a grinding ball
            if (Chance(fx, c, 24.0f)) orbit(c.at, 30.0f, 3, 4.6f, 0.26f);
            if (Chance(fx, c, 30.0f)) dirt(At(c.at, c.angle + kPi, 16.0f), 3, 190.0f, 180.0f, c.angle + kPi, 0.9f);
            break;
        case Act::RunDown:
            Blast(fx, c.at, 40.0f, ramp, {0.3f, 0.1f, 1.0f, 0.0f, 0.4f, 1}, 0.8f);
            orbit(c.at, 24.0f, 6, 4.6f, 0.36f);
            break;
        case Act::Land:
            if (!c.ult) {
                Furrow(fx, Lerp(c.from, c.at, 0.1f), c.at, 21.0f, {0.75f, 2.4f, {}, {}, 0.0f, 0.0f});
                Thud(fx, c.at, s * 0.95f, ramp);
                orbit(c.at, s * 0.45f, 9, 5.4f, 0.5f);
                dirt(c.at, 12, s * 1.6f, 230.0f);
                Dust(fx, c.at, s * 0.8f, 4, ramp);
                break;
            }
            // Burrow Eruption: the ground swells, then lets go of everything it was holding down.
            Blast(fx, c.at, s * 0.45f, ramp, {0.3f, 0.0f, 1.0f, 0.0f, 0.35f, 1}, 0.25f);
            fx.Sound("beast/dig", c.at, 4, 0.8f, 0.0f);
            {
                Beat beat(fx, 0.08f);
                Shatter(fx, c.at, s * 0.88f, {2.1f, 5.6f, {}, {}, 0.0f, 0.0f});
                for (int i = 0; i < 9; ++i) {
                    const float a = kTau * static_cast<float>(i) / 9.0f + Rnd(fx, -0.15f, 0.15f);
                    Jet(fx, At(c.at, a, s * 0.12f), a, s * Rnd(fx, 0.7f, 1.0f), s * Rnd(fx, 0.12f, 0.17f), ramp, {Rnd(fx, 0.42f, 0.58f), 0.0f, 1.0f, 0.0f, 0.45f, 2}, 0.3f);
                }
                Thud(fx, c.at, s * 1.15f, ramp, 0.55f);
                Boulders(fx, c.at, 9, 15.0f, s * 1.0f, 470.0f);
                Throw(fx, c.at, 30, Matter::Clod, ramp, {7.0f, s * 1.4f, 440.0f, 0.0f, kTau, 14.0f, 2.2f, true});
                Throw(fx, c.at, 18, Matter::Stone, R::RhinoStone, {6.5f, s * 1.2f, 420.0f, 0.0f, kTau, 14.0f, 2.6f, true});
                orbit(c.at, s * 0.4f, 12, 7.0f, 0.7f);
                Dust(fx, c.at, s * 1.1f, 11, ramp);
                fx.Shake(0.32f);
                fx.Sound("earth/slam", c.at, 5, 1.0f, 0.0f);
                fx.Sound("beast/impact_heavy", c.at, 5, 0.9f, 0.0f);
            }
            {
                Beat beat(fx, 0.5f);
                Dust(fx, c.at, s, 6, R::Dust);
                dirt(c.at, 14, s * 0.8f, 190.0f);
            }
            break;
        case Act::Cone:  // Dust Kick: a whole burrow's worth of clay in the eyes
            Breath(fx, c.at, c.angle, c.spread, s, ramp, {0.6f, 0.05f, 0.95f, 0.0f, 0.7f, 2});
            for (int k = 0; k < 2; ++k) {
                Beat beat(fx, 0.09f * static_cast<float>(k));
                dirt(At(c.at, c.angle, 20.0f), 14, s * 1.8f, 170.0f, c.angle, c.spread * 0.95f);
                Dust(fx, At(c.at, c.angle, s * 0.3f), s * 0.45f, 4, ramp, c.angle, c.spread, 1.8f);
            }
            Shatter(fx, c.at, s * 0.5f, {0.5f, 2.0f, {}, {}, c.angle, c.spread});
            break;
        case Act::Buff:  // Burrow: it screws itself into the ground, stones closing over the shell
            Shatter(fx, c.at, s * 0.62f, {0.8f, 2.4f, {}, {}, 0.0f, 0.0f});
            Swirl(fx, c.at, s * 0.95f, ramp, {0.8f, 0.05f, 0.95f, 0.0f, 0.45f, 1}, 1.0f, 4, 0.2f);
            for (int k = 0; k < 3; ++k) {
                Beat beat(fx, 0.14f * static_cast<float>(k));
                orbit(c.at, s * (0.8f - 0.14f * static_cast<float>(k)), 9, 6.0f, 0.6f);
                dirt(c.at, 7, 100.0f, 240.0f);
            }
            Dust(fx, c.at, s, 4, ramp);
            break;
        case Act::Gather:
            Gather(fx, c.at, 84.0f, ramp, Matter::Clod);
            orbit(c.at, 52.0f, 10, 5.4f, 0.5f);
            break;
        default: break;
    }
}

}  // namespace elymon::vfx::art
