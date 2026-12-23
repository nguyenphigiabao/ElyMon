#include "systems/ElementVfx.h"

#include <cmath>

#include "core/MathUtils.h"
#include "systems/BeastArt.h"

// Otter (Water), Pangolin (Earth) and Cheetah (Lightning): the names the gameplay code calls, with their sounds. What
// they look like is art::Otter, art::Pangolin and art::Cheetah (systems/pets).
namespace elymon::vfx {
using namespace math;
using art::Act;
using art::Cue;

namespace {
const std::string kPlain, kHeal = "heal", kSpring = "spring", kShield = "shield";

void Draw(EffectsSystem& fx, Element e, const Cue& cue) {
    if (e == Element::Water) art::Otter(fx, cue);
    else if (e == Element::Earth) art::Pangolin(fx, cue);
    else art::Cheetah(fx, cue);
}
}  // namespace

void ElementCast(EffectsSystem& fx, Element e, Vector2 p, float a, bool basic) {
    Draw(fx, e, {e == Element::Lightning ? Act::Launch : basic ? Act::Shot : Act::Cast, kPlain, false, p, p, a});
    const char* sound = e == Element::Water ? (basic ? "water/bubble_cast" : "water/jet_cast") : e == Element::Earth ? (basic ? "earth/toss" : "earth/boulder_cast") : (basic ? "lightning/claw" : "lightning/dash");
    fx.Sound(sound, p, basic ? 1 : 4, basic ? 0.5f : 0.85f, 0.06f);
}

void ElementTravel(EffectsSystem& fx, Element e, Vector2 p, Vector2 velocity, bool basic, float dt, float&) {
    const float a = std::atan2(velocity.y, velocity.x);
    Draw(fx, e, {e == Element::Lightning ? Act::Dash : Act::Fly, kPlain, false, p, p, a, 0.0f, 16.0f, dt, basic ? 0.8f : 1.0f});
}

void TidalSurgeTravel(EffectsSystem& fx, Vector2 p, Vector2 velocity, float radius, float dt) {
    art::Otter(fx, {Act::Fly, kPlain, true, p, p, std::atan2(velocity.y, velocity.x), 0.0f, radius, dt, 2.0f});
}

void ElementHit(EffectsSystem& fx, Element e, Vector2 p, bool basic) {
    Draw(fx, e, {Act::Hit, kPlain, false, p, p, 0.0f, 0.0f, 26.0f, 0.0f, basic ? 0.8f : 1.4f});
    fx.Sound(e == Element::Water ? (basic ? "water/bubble_pop" : "water/splash") : e == Element::Earth ? (basic ? "earth/pebble_hit" : "earth/boulder_hit") : "lightning/zap", p, basic ? 1 : 3, basic ? 0.45f : 0.8f, 0.07f);
}

void WaterHeal(EffectsSystem& fx, Vector2 p, float radius, bool passive) {
    art::Otter(fx, {Act::Buff, passive ? kSpring : kHeal, false, p, p, 0.0f, 0.0f, radius});
    fx.Sound(passive ? "water/spring" : "water/heal", p, passive ? 1 : 4, passive ? 0.25f : 0.7f, passive ? 1.2f : 0.08f);
}

void WaterHealWave(EffectsSystem& fx, Vector2 p, float radius) {
    art::Otter(fx, {Act::Pulse, kPlain, false, p, p, 0.0f, 0.0f, radius});  // only a picture: the healing lands at cast time
}

void ElementBuff(EffectsSystem& fx, Element e, Vector2 p, float radius, bool ending) {
    Cue cue{Act::Buff, kShield, false, p, p, 0.0f, 0.0f, radius};
    cue.last = ending;
    Draw(fx, e, cue);
    fx.Sound(e == Element::Water ? (ending ? "water/shield_pop" : "water/shield_form") : e == Element::Earth ? (ending ? "earth/armor_break" : "earth/armor_form") : (ending ? "lightning/discharge" : "lightning/overcharge"), p, 3, 0.7f, 0.1f);
}

void EarthSlam(EffectsSystem& fx, Vector2 p, float radius, float angle, float spread) {
    const bool directed = spread < kTau - 0.1f;
    art::Pangolin(fx, {directed ? Act::Cone : Act::Pulse, kPlain, directed, p, p, angle, spread, radius});
    fx.Shake(directed ? 0.16f : 0.1f);
    fx.Sound(directed ? "earth/rupture" : "earth/slam", p, directed ? 5 : 4, 0.9f);
}

void ElectricStrike(EffectsSystem& fx, Vector2 from, Vector2 to, bool ultimate, bool basic) {
    art::Cheetah(fx, {basic ? Act::Hit : Act::Chain, kPlain, ultimate, to, from});
    fx.Sound(ultimate ? "lightning/thunder_strike" : basic ? "lightning/claw" : "lightning/zap", to, ultimate ? 5 : basic ? 1 : 4, basic ? 0.45f : 0.8f, 0.07f);
}

void ElementChargeStart(EffectsSystem& fx, Element e, Vector2 p) {
    Draw(fx, e, {Act::Gather, kPlain, true, p, p});
    fx.Sound(e == Element::Water ? "water/tidal_charge" : e == Element::Earth ? "earth/charge" : "lightning/storm_charge", p, 5, 0.8f);
}

void ElementCharge(EffectsSystem& fx, Element e, Vector2 p, float radius, float dt, float& acc) {
    acc += 50.0f * dt;
    while (acc >= 1.0f) {
        acc -= 1.0f;
        kit::Motes(fx, p, radius * 0.7f, 1, e == Element::Water ? VfxRamp::OtterBubble : e == Element::Earth ? VfxRamp::PangolinOre : VfxRamp::CheetahVolt, 3.0f, 110.0f);
    }
}

void DashArrive(EffectsSystem& fx, Vector2 p) { art::Cheetah(fx, {Act::Land, kPlain, false, p, p}); }

void TidalLaunch(EffectsSystem& fx, Vector2 p, float angle) {
    art::Otter(fx, {Act::Cast, kPlain, true, p, p, angle});
    fx.Sound("water/tidal_launch", p, 5, 0.95f);
}

}  // namespace elymon::vfx
