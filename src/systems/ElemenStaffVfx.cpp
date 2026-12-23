// ElemenStaff (2026-12-21, rebuilt 2026-12-23): seven elements, seven different events. Each one is told with its own
// matter in the owner's colours: vines whip, fire boils over, ice bursts, water crashes, stone is thrown, gold bolts
// fall out of the sky, venom billows. It never borrows a pet's signature. Pictures and two lightning sounds only.
#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossVfx.h"
#include "systems/EffectsSystem.h"
#include "systems/VfxKit.h"
#include "systems/WeaponVfx.h"

namespace elymon {
namespace weaponvfx {

using namespace elymon::math;
using namespace elymon::vfx::kit;
using R = VfxRamp;
using S = VfxSprite;

namespace {
constexpr float kTau = 2.0f * kPi;

// Uneven needles of light or matter thrown out of a point.
void Needles(EffectsSystem& fx, Vector2 at, int count, float reach, float width, R ramp, float glow, float life) {
    const float turn = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < count; ++i) {
        const float a = turn + kTau * static_cast<float>(i) / static_cast<float>(count) + Rnd(fx, -0.18f, 0.18f);
        Streak(fx, At(at, a, reach * 0.22f), At(at, a, reach * Rnd(fx, 0.6f, 1.05f)), width * Rnd(fx, 0.7f, 1.2f), ramp, {life * Rnd(fx, 0.8f, 1.2f), glow, 1.0f, 0.3f, 0.3f, 2});
    }
}

// Puffs rolling outwards: gas, dust or spray.
void Billow(EffectsSystem& fx, Vector2 at, float radius, int puffs, R ramp, float life, float alpha, float glow = 0.0f) {
    const float turn = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < puffs; ++i) {
        const float a = turn + 2.4f * static_cast<float>(i);
        Cloud(fx, At(at, a, radius * Rnd(fx, 0.2f, 0.6f)), radius * Rnd(fx, 0.24f, 0.4f), ramp, {life * Rnd(fx, 0.8f, 1.2f), glow, alpha, 0.0f, 0.6f, 2}, Scale(FromAngle(a), radius * Rnd(fx, 0.4f, 0.8f)));
    }
}

// Tendrils curling out of a point, each one a crescent turning its own way.
void Tendrils(EffectsSystem& fx, Vector2 at, float radius, int count) {
    const float turn = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < count; ++i) {
        const float a = turn + kTau * static_cast<float>(i) / static_cast<float>(count) + Rnd(fx, -0.15f, 0.15f);
        const bool left = i % 2 == 0;
        Beat beat(fx, 0.018f * static_cast<float>(i));
        const float reach = radius * Rnd(fx, 0.42f, 0.56f);
        Claws(fx, At(at, a, reach * 0.95f), a + (left ? 1.2f : -1.2f), 2.7f, reach, R::StaffNature, 1, left, {Rnd(fx, 0.42f, 0.56f), 0.35f, 1.0f, 0.3f, 0.35f, 2}, 0.42f);
    }
}
}  // namespace

VfxRamp ElemenRamp(int element) {
    static constexpr R kRamps[kStaffElements] = {R::StaffNature, R::StaffFire, R::StaffIce, R::StaffWater, R::StaffEarth, R::StaffVolt, R::StaffPoison};
    return kRamps[element >= 0 && element < kStaffElements ? element : 0];
}

void ElemenBolt(EffectsSystem& fx, Vector2 from, Vector2 to, bool sky) {
    constexpr R ramp = R::StaffVolt;
    if (sky) {
        SkyBolt(fx, to, 46.0f, ramp, 1.15f);
        fx.Sound("lightning/zap", to, 4, 0.8f, 0.07f);
        return;
    }
    Current(fx, from, to, 6.0f, ramp, 0.26f, 0.16f);
    Flash(fx, to, 46.0f, ramp, 0.16f);
    Forks(fx, to, 3, 44.0f, 2.4f, ramp, 0.2f);
    Throw(fx, to, 5, Matter::Ember, ramp, {2.8f, 170.0f, 150.0f, 0.0f, kTau, 4.0f, 0.5f});
    fx.Sound("lightning/claw", to, 1, 0.45f, 0.07f);
}

void ElemenBurst(EffectsSystem& fx, int element, Vector2 at, float radius, bool charged) {
    const R ramp = ElemenRamp(element);
    const float s = radius;
    switch (element) {
        case 0:  // Nature: vines whip out and snap shut, a storm of leaves, moss alight where they grew
            Flash(fx, at, s * 0.5f, ramp, 0.18f);
            Blast(fx, at, s * (charged ? 0.62f : 0.5f), ramp, {0.42f, 0.4f, 1.0f, 0.6f, 0.45f, 1}, 0.2f);
            Tendrils(fx, at, s, charged ? 11 : 6);
            bossvfx::VineBind(fx, at, s * (charged ? 0.5f : 0.36f));
            Drift(fx, S::Leaf, at, charged ? 46 : 16, {charged ? 10.0f : 8.0f, s * 3.0f, 0.0f, kTau, 60.0f, 2.4f, charged ? 1.2f : 0.8f, s * 0.2f, 9.0f});
            Motes(fx, at, s * 0.6f, charged ? 26 : 9, ramp, 3.6f, 80.0f);
            Trace(fx, at, s * (charged ? 0.95f : 0.7f), ramp, charged ? 2.6f : 1.3f);
            if (charged) {
                for (int i = 0; i < 6; ++i) {
                    Beat beat(fx, 0.08f + 0.04f * static_cast<float>(i));
                    bossvfx::VineBind(fx, At(at, 1.047f * static_cast<float>(i) + 0.3f, s * 0.64f), s * 0.24f);
                }
            }
            break;
        case 1: {  // Fire: it boils over, tongues stand up where it fell, the ground stays burnt
            Flash(fx, at, s * (charged ? 0.95f : 0.7f), ramp, 0.2f);
            Front(fx, at, s * 1.02f, ramp, {0.36f, 0.6f, 0.8f, 0.6f, 0.75f, 1}, 0.0f, 0.0f, 0.34f);
            Blast(fx, at, s * (charged ? 0.82f : 0.74f), ramp, {charged ? 0.6f : 0.42f, 0.5f, 1.0f, 1.0f, 0.5f, 2}, 0.35f);
            const float turn = Rnd(fx, 0.0f, kTau);
            for (int i = 0; i < (charged ? 7 : 3); ++i) {
                Beat beat(fx, 0.03f + 0.02f * static_cast<float>(i));
                const Vector2 p = At(at, turn + 2.4f * static_cast<float>(i), s * Rnd(fx, 0.4f, 0.68f));
                Blast(fx, p, s * Rnd(fx, 0.28f, 0.4f), ramp, {Rnd(fx, 0.42f, 0.6f), 0.5f, 1.0f, 0.3f, 0.45f, 2}, 0.25f);
                if (charged) { Beat after(fx, 0.12f); Geyser(fx, p, s * Rnd(fx, 0.4f, 0.55f), ramp, 2, 0.7f, {0.5f, 0.65f, 1.0f, 0.3f, 0.7f, 2}); }
            }
            Throw(fx, at, charged ? 46 : 16, Matter::Ember, ramp, {4.4f, s * 2.4f, charged ? 340.0f : 230.0f, 0.0f, kTau, s * 0.18f, 1.0f});
            Trace(fx, at, s * (charged ? 0.95f : 0.72f), ramp, charged ? 3.0f : 1.6f);
            Beat smoke(fx, 0.24f);
            Billow(fx, at, s * 0.8f, charged ? 5 : 2, R::Smoke, 1.2f, 0.5f);
            break;
        }
        case 2:  // Ice: it bursts like glass. Splinters fly flat, frost jumps over the ground, snow hangs after
            Flash(fx, at, s * 0.45f, ramp, 0.14f);
            Blast(fx, at, s * (charged ? 0.66f : 0.55f), ramp, {0.36f, 0.15f, 0.95f, 0.5f, 0.3f, 1}, 0.95f);
            Front(fx, at, s * 1.04f, ramp, {0.45f, 0.2f, 0.85f, 0.4f, 0.85f, 1}, 0.0f, 0.0f, 0.3f);
            Needles(fx, at, charged ? 18 : 9, s * 1.12f, charged ? 9.0f : 6.0f, ramp, 0.2f, 0.32f);
            Throw(fx, at, charged ? 40 : 14, Matter::Ice, ramp, {charged ? 8.5f : 6.5f, s * 2.6f, charged ? 320.0f : 220.0f, 0.0f, kTau, 12.0f, 1.5f});
            Throw(fx, at, charged ? 32 : 10, Matter::Snow, ramp, {4.5f, s * 1.5f, 220.0f, 0.0f, kTau, s * 0.3f, 1.4f});
            Trace(fx, at, s * (charged ? 0.95f : 0.65f), ramp, charged ? 3.2f : 1.6f);
            Haze(fx, at, s, charged ? 9 : 3, ramp, 0.45f);
            if (charged) {  // the second crack
                Beat beat(fx, 0.14f);
                Needles(fx, at, 12, s * 0.95f, 7.0f, ramp, 0.3f, 0.3f);
                Throw(fx, at, 16, Matter::Ice, ramp, {6.0f, s * 1.8f, 260.0f, 0.0f, kTau, s * 0.4f, 1.3f});
            }
            break;
        case 3:  // Water: a wave crashes outwards with foam on its crest, spray fans up and rains back
            Blast(fx, at, s * (charged ? 0.68f : 0.6f), ramp, {0.45f, 0.3f, 1.0f, 0.5f, 0.25f, 2}, 0.5f);
            for (int i = 0; i < (charged ? 2 : 1); ++i) {
                Beat beat(fx, 0.15f * static_cast<float>(i));
                const float reach = s * (i == 0 ? 1.06f : 0.8f);
                Front(fx, at, reach, ramp, {0.55f, 0.25f, 1.0f, 0.3f, 0.35f, 1}, 0.0f, 0.0f, 0.55f);
                Front(fx, at, reach * 1.03f, R::Foam, {0.52f, 0.25f, 0.9f, 0.2f, 0.75f, 1}, 0.0f, 0.0f, 0.2f);
            }
            Geyser(fx, at, s * (charged ? 0.95f : 0.75f), ramp, charged ? 7 : 4, 2.3f, {0.5f, 0.3f, 1.0f, 0.3f, 0.35f, 2});
            Throw(fx, at, charged ? 54 : 18, Matter::Water, ramp, {5.0f, s * 2.0f, charged ? 360.0f : 250.0f, 0.0f, kTau, 12.0f, 1.0f});
            Throw(fx, at, charged ? 20 : 7, Matter::Water, R::Foam, {3.6f, s * 1.6f, 300.0f, 0.0f, kTau, 12.0f, 0.9f});
            Trace(fx, at, s * 0.9f, ramp, charged ? 3.0f : 1.6f);
            Billow(fx, at, s * 0.8f, charged ? 4 : 2, R::Foam, 0.6f, 0.55f);
            break;
        case 4: {  // Earth: a boulder bursting. Slabs and stones thrown wide, a wall of dust rolling out
            Flash(fx, at, s * 0.45f, R::HammerGold, 0.14f);
            Blast(fx, at, s * (charged ? 0.62f : 0.55f), ramp, {0.34f, 0.1f, 1.0f, 0.5f, 0.3f, 2}, 0.9f);
            Front(fx, at, s * 1.05f, R::Dust, {0.55f, 0.0f, 0.85f, 0.0f, 0.85f, 1}, 0.0f, 0.0f, 0.6f);
            Needles(fx, at, charged ? 14 : 7, s * 0.95f, 7.0f, ramp, 0.25f, 0.28f);
            Toss slab{charged ? 15.0f : 11.0f, s * 1.5f, charged ? 360.0f : 250.0f, 0.0f, kTau, s * 0.1f, 2.0f, true, S::QuakeBoulder};
            Throw(fx, at, charged ? 9 : 4, Matter::Stone, ramp, slab);
            Throw(fx, at, charged ? 26 : 9, Matter::Stone, ramp, {charged ? 8.0f : 6.0f, s * 2.1f, charged ? 330.0f : 230.0f, 0.0f, kTau, s * 0.15f, 1.9f});
            Throw(fx, at, charged ? 18 : 6, Matter::Ember, R::HammerGold, {3.0f, s * 2.2f, 220.0f, 0.0f, kTau, 8.0f, 0.6f});
            Billow(fx, at, s, charged ? 9 : 3, R::Dust, charged ? 1.3f : 0.8f, 0.7f);
            Decal(fx, S::Rubble, at, s * 0.5f, Rnd(fx, 0.0f, kTau), WHITE, charged ? 3.0f : 1.5f, 0.7f);
            if (charged) {  // the one element whose own matter is the ground: a single break, on the charged blow only
                Shatter(fx, at, s * 0.4f, {1.2f, 3.4f, Alpha(R::HammerGold, 1, 0.35f), {}, 0.0f, 0.0f});
                Beat after(fx, 0.2f);
                Front(fx, at, s * 0.9f, R::Dust, {0.6f, 0.0f, 0.6f, 0.0f, 0.9f, 1}, 0.0f, 0.0f, 0.7f);
            }
            break;
        }
        case 5:  // Lightning: gold bolts out of the sky, the current running off over the ground
            SkyBolt(fx, at, s * (charged ? 0.62f : 0.5f), ramp, charged ? 2.0f : 1.35f);
            Forks(fx, at, charged ? 9 : 4, s * 1.02f, charged ? 5.0f : 3.4f, ramp, charged ? 0.4f : 0.32f);
            Trace(fx, at, s * (charged ? 0.62f : 0.45f), ramp, charged ? 2.2f : 1.1f);
            Throw(fx, at, charged ? 38 : 12, Matter::Ember, ramp, {3.8f, s * 2.6f, charged ? 320.0f : 210.0f, 0.0f, kTau, s * 0.18f, 0.8f});
            fx.Sound(charged ? "lightning/thunder_strike" : "lightning/claw", at, charged ? 5 : 1, charged ? 0.8f : 0.45f, 0.07f);
            if (charged) {
                const float turn = Rnd(fx, 0.0f, kTau);
                Vector2 last = at;
                for (int i = 0; i < 6; ++i) {  // six more walk round it, each one jumping to the next
                    Beat beat(fx, 0.06f * static_cast<float>(i + 1));
                    const Vector2 q = At(at, turn + 2.4f * static_cast<float>(i), s * Rnd(fx, 0.5f, 0.88f));
                    SkyBolt(fx, q, s * 0.26f, ramp, 1.25f);
                    Arc(fx, last, q, 4.0f, ramp, 0.3f, Rnd(fx, -0.15f, 0.15f));
                    fx.Sound("lightning/zap", q, 4, 0.8f, 0.07f);
                    last = q;
                }
                Beat rest(fx, 0.5f);
                Forks(fx, at, 6, s * 0.8f, 2.6f, ramp, 0.3f);
                Motes(fx, at, s * 0.7f, 20, ramp, 3.2f, 110.0f);
            } else {
                Blast(fx, at, s * 0.52f, ramp, {0.36f, 0.75f, 1.0f, 0.8f, 0.6f, 2}, 0.95f);
                Beat again(fx, 0.09f);
                SkyBolt(fx, At(at, Rnd(fx, 0.0f, kTau), s * 0.4f), s * 0.3f, ramp, 1.0f);
            }
            break;
        default: {  // Poison: it splits like a boil. Slime flies, green gas rolls out and stays low, a skull in it
            Blast(fx, at, s * (charged ? 0.72f : 0.62f), ramp, {0.5f, 0.3f, 1.0f, 0.5f, 0.2f, 2}, 0.75f);
            Front(fx, at, s * 1.0f, ramp, {0.5f, 0.2f, 0.75f, 0.2f, 0.6f, 1}, 0.0f, 0.0f, 0.45f);
            Throw(fx, at, charged ? 48 : 16, Matter::Slime, ramp, {charged ? 7.0f : 5.0f, s * 1.9f, charged ? 330.0f : 230.0f, 0.0f, kTau, 12.0f, 1.0f});
            Billow(fx, at, s * 0.95f, charged ? 10 : 4, ramp, charged ? 1.9f : 1.0f, 0.72f, 0.12f);
            Drift(fx, S::Bubble1, at, charged ? 16 : 5, {charged ? 13.0f : 10.0f, s * 0.7f, 0.0f, kTau, -50.0f, 2.0f, 0.9f, s * 0.5f, 0.0f, RampTone(ramp, 2)});
            if (!charged) Trace(fx, at, s * 0.5f, ramp, 1.6f);
            else {
                const Vector2 up{at.x, at.y - s * 0.1f};
                Beat beat(fx, 0.12f);
                Travel(fx, S::SoftGlow, up, s * 0.5f, -kPi * 0.5f, 46.0f, 0.6f, 1.1f, false, RampTone(ramp, 1), VfxLayer::Top, VfxBlend::Additive, 0.4f, 1.3f);
                Travel(fx, S::DeathSkull, up, s * 0.34f, -kPi * 0.5f, 52.0f, 0.6f, 1.2f, false, RampTone(ramp, 2), VfxLayer::Top, VfxBlend::Alpha, 0.8f, 1.3f);
            }
            break;
        }
    }
}

void ElemenField(EffectsSystem& fx, int element, Vector2 at, float radius, float dt, float& acc) {
    // The ground itself is drawn from the field (WorldRenderer::DrawWeaponShots); this is what comes out of it.
    const R ramp = ElemenRamp(element);
    const auto due = [&](float perSecond) { return fx.RandomUnit() < perSecond * dt; };
    const auto spot = [&] { return Around(fx, at, radius * 0.92f); };
    for (acc += 16.0f * dt; acc >= 1.0f; acc -= 1.0f) Motes(fx, spot(), 4.0f, 1, ramp, 3.4f, 70.0f);
    switch (element) {
        case 0:
            if (due(6.0f)) bossvfx::VineBind(fx, spot(), Rnd(fx, 28.0f, 40.0f));
            if (due(4.0f)) Tendrils(fx, spot(), 62.0f, 2);
            if (due(12.0f)) Drift(fx, S::Leaf, spot(), 1, {8.0f, 50.0f, 0.0f, kTau, -30.0f, 1.4f, 1.0f, 0.0f, 6.0f});
            break;
        case 1:
            if (due(22.0f)) {
                const float tall = Rnd(fx, 38.0f, 72.0f);
                Jet(fx, spot(), -kPi * 0.5f + Rnd(fx, -0.25f, 0.25f), tall, tall * Rnd(fx, 0.2f, 0.27f), ramp, {Rnd(fx, 0.45f, 0.65f), 0.65f, 1.0f, 0.3f, 0.65f, 1}, 0.45f);
            }
            if (due(8.0f)) Throw(fx, spot(), 1, Matter::Ember, ramp, {3.4f, 60.0f, 200.0f, 0.0f, kTau, 0.0f, 0.8f});
            break;
        case 2:
            if (due(5.0f)) Cloud(fx, spot(), Rnd(fx, 24.0f, 40.0f), R::Snow, {1.1f, 0.1f, 0.4f, 0.0f, 0.6f, 1}, {Rnd(fx, 20.0f, 60.0f), Rnd(fx, -10.0f, 10.0f)});
            if (due(16.0f)) Throw(fx, spot(), 1, Matter::Snow, ramp, {4.0f, 40.0f, 170.0f, 0.0f, kTau, 0.0f, 1.2f});
            if (due(5.0f)) Mark(fx, S::Star4, spot(), Rnd(fx, 14.0f, 24.0f), 0.0f, RampTone(ramp, 3), 0.35f, VfxLayer::Over, 0.4f, VfxBlend::Additive);
            break;
        case 3: {  // the whirlpool: spray torn off along the turn
            if (due(20.0f)) {
                const float a = Rnd(fx, 0.0f, kTau);
                Throw(fx, At(at, a, radius * Rnd(fx, 0.35f, 0.95f)), 2, Matter::Water, fx.RandomUnit() < 0.5f ? ramp : R::Foam, {4.0f, 150.0f, 150.0f, a + kPi * 0.6f, 0.5f, 6.0f, 0.6f});
            }
            if (due(4.0f)) Geyser(fx, spot(), Rnd(fx, 34.0f, 52.0f), ramp, 3, 1.6f, {0.4f, 0.3f, 0.95f, 0.2f, 0.35f, 2});
            break;
        }
        case 6:
            if (due(6.0f)) Cloud(fx, spot(), Rnd(fx, 26.0f, 44.0f), ramp, {1.4f, 0.12f, 0.55f, 0.0f, 0.55f, 2}, {Rnd(fx, -12.0f, 12.0f), -26.0f});
            if (due(9.0f)) Drift(fx, S::Bubble1, spot(), 1, {13.0f, 6.0f, 0.0f, kTau, -14.0f, 1.0f, 0.7f, 0.0f, 0.0f, RampTone(ramp, 2)});
            if (due(5.0f)) Throw(fx, spot(), 4, Matter::Slime, ramp, {4.2f, 60.0f, 190.0f, 0.0f, kTau, 3.0f, 0.7f});
            break;
        default: break;  // Earth and Lightning leave no field (GameSession::ElemenCharged)
    }
}

void ElemenSwitch(EffectsSystem& fx, int element, Vector2 at) {
    const R ramp = ElemenRamp(element);
    Gather(fx, at, 74.0f, ramp, Matter::Ember);
    Beat open(fx, 0.18f);
    Flash(fx, at, 58.0f, ramp, 0.18f);
    Front(fx, at, 92.0f, ramp, {0.34f, 0.5f, 0.85f, 0.5f, 0.8f, 1}, 0.0f, 0.0f, 0.3f);
    Motes(fx, at, 30.0f, 12, ramp, 3.4f, 120.0f);
    float acc = 0.0f;
    ElemenAura(fx, element, at, 0.4f, acc);
}

}  // namespace weaponvfx
}  // namespace elymon
