#include "systems/VfxLibrary.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BeastArt.h"
#include "systems/BeastVfx.h"
#include "systems/ElementVfx.h"

// Red Fox and Cobra: the names the gameplay code calls, with their sounds. What they look like is art::RedFox and
// art::Cobra (systems/pets, VFX Overhaul 2026-12-22); the Fire Salamander borrows the fox's bolts in its own colours.
namespace elymon::vfx {
using namespace math;
using art::Act;
using art::Cue;

namespace {
// Sound priorities (SoundPriority values).
constexpr int kBasic = 1, kStatus = 2, kImpact = 3, kSkill = 4, kUltimate = 5;

const std::string kPlain, kDash = "dash", kPatch = "patch";

void Fire(EffectsSystem& fx, const Cue& cue) {
    if (CurrentBeastSignature() == "fire_salamander") art::Salamander(fx, cue);
    else art::RedFox(fx, cue);
}

// Energy drawn in from the whole area toward one point while an Ultimate charges.
void DrawnIn(EffectsSystem& fx, Vector2 at, float radius, VfxRamp ramp, float dt, float& accumulator, float angle = 0.0f, float spread = kTau) {
    accumulator += dt * 110.0f;
    VfxSpec s;
    s.sprite = VfxSprite::Spark;
    s.color0 = RampTone(ramp, 1);
    s.color1 = RampTone(ramp, 2);
    s.color2 = RampTone(ramp, 3);
    s.alpha0 = 0.3f;
    s.alpha1 = 1.0f;
    s.alpha2 = 0.6f;
    s.alignToVelocity = true;
    s.randomAngle = false;
    s.stretch = 0.012f;
    s.sizeMin = 2.2f;
    s.sizeMax = 3.6f;
    s.spread = 0.05f;
    s.lifeMin = s.lifeMax = 0.26f;
    s.essential = true;
    while (accumulator >= 1.0f) {
        accumulator -= 1.0f;
        const float a = angle + (fx.RandomUnit() - 0.5f) * spread, far = radius * kit::Rnd(fx, 0.55f, 1.0f);
        s.speedMin = s.speedMax = far / 0.28f;
        fx.Emit(s, kit::At(at, a, far), 1, a + kPi);
        if (fx.RandomUnit() < 0.12f) kit::Motes(fx, at, 18.0f, 1, ramp, 3.4f, 120.0f);
    }
}
}  // namespace

// ---- Fire ---------------------------------------------------------------------------------------------------------------

void FlameShotCast(EffectsSystem& fx, Vector2 at, float direction) {
    Fire(fx, {Act::Shot, kPlain, false, at, at, direction});
    fx.Sound("fire/flame_shot_cast", at, kBasic, 0.4f, 0.06f);
}

void FlameShotHit(EffectsSystem& fx, Vector2 at) {
    Fire(fx, {Act::Hit, kPlain, false, at, at, 0.0f, 0.0f, 26.0f});
    fx.Sound("fire/flame_shot_hit", at, kBasic, 0.45f, 0.05f);
}

void FireTravel(EffectsSystem& fx, Vector2 at, Vector2 velocity, float radius, bool big, float dt, float&) {
    Fire(fx, {Act::Fly, kPlain, false, at, at, std::atan2(velocity.y, velocity.x), 0.0f, radius, dt, big ? (radius > 22.0f ? 1.8f : 1.2f) : 1.0f});
}

void FireballCast(EffectsSystem& fx, Vector2 at, float direction) {
    Fire(fx, {Act::Cast, kPlain, false, at, at, direction});
    fx.Sound("fire/fireball_cast", at, kSkill, 0.8f);
}

void FireballExplode(EffectsSystem& fx, Vector2 at, float radius) {
    Fire(fx, {Act::Land, kPlain, false, at, at, 0.0f, 0.0f, radius});
    fx.Shake(0.32f);
    fx.Sound("fire/fireball_explode", at, kImpact, 0.95f);
}

void FlameWave(EffectsSystem& fx, Vector2 origin, float angle, float spread, float range) {
    art::RedFox(fx, {Act::Cone, kPlain, false, origin, origin, angle, spread, range});
    fx.Sound("fire/flame_wave", origin, kSkill, 0.85f);
}

void BlazingDashStart(EffectsSystem& fx, Vector2 at, float direction) {
    art::RedFox(fx, {Act::Launch, kDash, false, at, at, direction});
    fx.Sound("fire/blazing_dash", at, kSkill, 0.85f);
}

void BlazingDashStep(EffectsSystem& fx, Vector2 at, float direction, float dt, float&) {
    art::RedFox(fx, {Act::Dash, kDash, false, at, at, direction, 0.0f, 40.0f, dt});
}

void BlazingDashEnd(EffectsSystem& fx, Vector2 at) {
    art::RedFox(fx, {Act::Land, kDash, false, at, at});
    fx.Shake(0.12f);
}

void FireTrailPatch(EffectsSystem& fx, Vector2 at, float radius, float dt, float&) {
    art::RedFox(fx, {Act::Tick, kPatch, false, at, at, 0.0f, 0.0f, radius, dt});
}

void BurnTick(EffectsSystem& fx, Vector2 at) {
    kit::Motes(fx, at, 12.0f, 3, VfxRamp::FoxFire, 2.8f, 120.0f);
    fx.Sound("fire/burn_tick", at, kStatus, 0.22f, 0.3f);
}

void InfernoChargeStart(EffectsSystem& fx, Vector2 at) {
    art::RedFox(fx, {Act::Gather, kPlain, true, at, at});
    fx.Sound("fire/inferno_charge", at, kUltimate, 0.95f);
}

void InfernoCharge(EffectsSystem& fx, Vector2 at, float radius, float, float dt, float& accumulator) {
    DrawnIn(fx, at, radius, VfxRamp::FoxFire, dt, accumulator);
}

void InfernoBurst(EffectsSystem& fx, Vector2 at, float radius, float duration) {
    art::RedFox(fx, {Act::Nova, kPlain, true, at, at, 0.0f, 0.0f, radius, duration});
    fx.Shake(0.6f);
    fx.Sound("fire/inferno_burst", at, kUltimate, 1.0f);
    fx.SoundLoop("fire/inferno_ground_loop", at, duration, kSkill, 0.5f);
}

void InfernoLaunch(EffectsSystem& fx, Vector2 at, float angle) {
    art::RedFox(fx, {Act::Cast, kPlain, true, at, at, angle});
    fx.Sound("fire/inferno_launch", at, kUltimate, 0.9f);
}

void InfernoImpact(EffectsSystem& fx, Vector2 at, float radius, float duration) { InfernoBurst(fx, at, radius, duration); }

void InfernoBurning(EffectsSystem& fx, Vector2 at, float radius, float fade, float dt, float&) {
    art::RedFox(fx, {Act::Tick, kPlain, true, at, at, 0.0f, 0.0f, radius, dt, fade * 1.2f});
}

// ---- Poison -------------------------------------------------------------------------------------------------------------

void VenomShotCast(EffectsSystem& fx, Vector2 at, float direction) {
    art::Cobra(fx, {Act::Shot, kPlain, false, at, at, direction});
    fx.Sound("poison/venom_shot_cast", at, kBasic, 0.4f, 0.06f);
}

void VenomShotHit(EffectsSystem& fx, Vector2 at) {
    art::Cobra(fx, {Act::Hit, kPlain, false, at, at});
    fx.Sound("poison/venom_hit", at, kBasic, 0.45f, 0.05f);
}

void VenomTravel(EffectsSystem& fx, Vector2 at, Vector2 velocity, float radius, bool big, float dt, float&) {
    art::Cobra(fx, {Act::Fly, kPlain, false, at, at, std::atan2(velocity.y, velocity.x), 0.0f, radius, dt, big ? 1.2f : 1.0f});
}

void PoisonOrbCast(EffectsSystem& fx, Vector2 at, float direction) {
    art::Cobra(fx, {Act::Cast, kPlain, false, at, at, direction});
    fx.Sound("poison/poison_orb_cast", at, kSkill, 0.8f);
}

void PoisonOrbBurst(EffectsSystem& fx, Vector2 at, float radius) {
    art::Cobra(fx, {Act::Land, kPlain, false, at, at, 0.0f, 0.0f, radius});
    fx.Shake(0.16f);
    fx.Sound("poison/poison_orb_burst", at, kImpact, 0.9f);
}

void ToxicPoolStart(EffectsSystem& fx, Vector2 at, float radius, float duration) {
    art::Cobra(fx, {Act::Zone, kPlain, false, at, at, 0.0f, 0.0f, radius, duration});
    fx.Sound("poison/toxic_pool_start", at, kSkill, 0.8f);
    fx.SoundLoop("poison/toxic_pool_loop", at, duration, kSkill, 0.5f);
}

void ToxicPoolTick(EffectsSystem& fx, Vector2 at, float radius, float fade, float dt, float&) {
    art::Cobra(fx, {Act::Tick, kPlain, false, at, at, 0.0f, 0.0f, radius, dt, fade});
}

void ToxicPoolEnd(EffectsSystem& fx, Vector2 at, float radius) { kit::Haze(fx, at, radius, 7, VfxRamp::CobraViolet, 0.4f); }

void VenomCurse(EffectsSystem& fx, Vector2 from, Vector2 to, float targetRadius) {
    art::Cobra(fx, {Act::Bite, kPlain, false, to, from, std::atan2(to.y - from.y, to.x - from.x), 0.0f, targetRadius});
    fx.Sound("poison/venom_curse", from, kSkill, 0.85f);
}

void PoisonTick(EffectsSystem& fx, Vector2 at, int stacks) {
    kit::Drift(fx, VfxSprite::Bubble1, at, 1 + std::max(0, stacks - 1) / 2, {4.5f, 20.0f, -kPi * 0.5f, 0.8f, -12.0f, 1.0f, 0.45f, 12.0f});
    fx.Sound("poison/poison_tick", at, kStatus, 0.2f, 0.3f);
}

void PetrifyChargeStart(EffectsSystem& fx, Vector2 at, float angle) {
    art::Cobra(fx, {Act::Gather, kPlain, true, at, at, angle});
    fx.Sound("poison/petrify_charge", at, kUltimate, 0.95f);
    fx.Sound("poison/cobra_hiss", at, kUltimate, 0.6f);
}

void PetrifyCharge(EffectsSystem& fx, Vector2 at, float angle, float spread, float range, float, float dt, float& accumulator) {
    DrawnIn(fx, kit::At(at, angle, 22.0f), range, VfxRamp::CobraViolet, dt, accumulator, angle, spread);
}

void PetrifyingVenom(EffectsSystem& fx, Vector2 origin, float angle, float spread, float range) {
    art::Cobra(fx, {Act::Cone, kPlain, true, origin, origin, angle, spread, range});
    fx.Shake(0.45f);
    fx.Sound("poison/petrify_spray", origin, kUltimate, 1.0f);
}

// ---- Petrify (stone: solid matter) ----------------------------------------------------------------------------------------

namespace {
void StoneBits(EffectsSystem& fx, Vector2 at, float radius, int stones, float lift) {
    kit::Throw(fx, at, stones, kit::Matter::Stone, VfxRamp::RhinoStone, {5.0f, 150.0f, lift, 0.0f, kTau, radius * 0.5f, 1.4f, true});
    kit::Toss crystal{radius * 0.24f, 110.0f, lift, 0.0f, kTau, radius * 0.5f, 1.2f, true};
    crystal.sprite = VfxSprite::Crystal;
    kit::Throw(fx, at, 4, kit::Matter::Stone, VfxRamp::RhinoStone, crystal);
    for (int i = 0; i < 3; ++i) kit::Cloud(fx, kit::Around(fx, at, radius * 0.7f), radius * 0.7f, VfxRamp::RhinoStone, {0.7f, 0.0f, 0.65f, 0.0f, 0.5f, 2});
}
}  // namespace

void PetrifyOn(EffectsSystem& fx, Vector2 at, float radius) {
    StoneBits(fx, at, radius, 4, 130.0f);
    kit::Front(fx, at, radius * 1.7f, VfxRamp::RhinoStone, {0.3f, 0.1f, 0.85f, 0.0f, 0.5f, 1});
    fx.Sound("poison/petrify_on", at, kImpact, 0.85f, 0.08f);  // one cue for a whole group
}

void PetrifyBreak(EffectsSystem& fx, Vector2 at, float radius) {
    StoneBits(fx, at, radius, 12, 270.0f);
    kit::Blast(fx, at, radius * 1.5f, VfxRamp::RhinoStone, {0.34f, 0.1f, 0.95f, 0.0f, 0.5f, 1}, 0.8f);
    kit::Haze(fx, at, radius * 1.3f, 2, VfxRamp::CobraViolet, 0.35f);
    fx.Shake(0.08f);
    fx.Sound("poison/petrify_break", at, kImpact, 0.85f, 0.08f);
}

void ChargeFizzle(EffectsSystem& fx, Vector2 at, bool venom) {
    if (venom) {
        kit::Haze(fx, at, 40.0f, 4, VfxRamp::CobraViolet, 0.45f);
        kit::Throw(fx, at, 4, kit::Matter::Slime, VfxRamp::CobraViolet, {3.0f, 80.0f, 110.0f, 0.0f, kTau, 4.0f, 0.5f});
        fx.Sound("poison/fizzle", at, kSkill, 0.6f);
        return;
    }
    for (int i = 0; i < 2; ++i) kit::Cloud(fx, kit::Around(fx, at, 14.0f), 24.0f, VfxRamp::Smoke, {0.8f, 0.0f, 0.5f, 0.0f, 0.6f, 2}, {0.0f, -30.0f});
    fx.Sound("fire/fizzle", at, kSkill, 0.6f);
}

void UltimateChargeStart(EffectsSystem& fx, const std::string& skillId, const ChargeArea& area) {
    if(skillId=="tidal_surge" || skillId=="earthen_rupture" || skillId=="thunderstorm") {
        ElementChargeStart(fx,skillId=="tidal_surge"?Element::Water:skillId=="earthen_rupture"?Element::Earth:Element::Lightning,area.at);return;
    }
    if (skillId == "glacial_bloom") GlacialChargeStart(fx, area.at);
    else if (skillId == "inferno") InfernoChargeStart(fx, area.at);
    else if (skillId == "petrifying_venom") PetrifyChargeStart(fx, area.at, area.angle);
    else if (!area.fx.empty()) BeastChargeStart(fx, area.fx, area.element, area.at);
}

void UltimateCharge(EffectsSystem& fx, const std::string& skillId, const ChargeArea& area, float progress, float dt,
                    float& accumulator) {
    if(skillId=="tidal_surge" || skillId=="earthen_rupture" || skillId=="thunderstorm") {
        ElementCharge(fx,skillId=="tidal_surge"?Element::Water:skillId=="earthen_rupture"?Element::Earth:Element::Lightning,area.at,60,dt,accumulator);return;
    }
    if (skillId == "glacial_bloom") GlacialCharge(fx, area.at, area.radius, progress, dt, accumulator);
    else if (skillId == "inferno") InfernoCharge(fx, area.at, area.radius, progress, dt, accumulator);
    else if (skillId == "petrifying_venom") PetrifyCharge(fx, area.at, area.angle, area.spread, area.range, progress, dt, accumulator);
    else if (!area.fx.empty()) BeastCharge(fx, area.fx, area.element, area.at, std::max(60.0f, area.radius), progress, dt, accumulator);
}

// Every building block of the VFX Overhaul side by side (VFX Lab, key V): the shapes in FieldShape order, then a round
// break, a furrow and thrown matter.
void FoundationDemo(EffectsSystem& fx, Vector2 at) {
    static constexpr VfxRamp kShow[12] = {VfxRamp::FoxFire, VfxRamp::BearGlacier, VfxRamp::MoltenSkin, VfxRamp::TigerFlame,
                                          VfxRamp::CheetahVolt, VfxRamp::LionSun, VfxRamp::EagleGold, VfxRamp::TurtleSea,
                                          VfxRamp::Dust, VfxRamp::CobraViolet, VfxRamp::EelPlasma, VfxRamp::OtterBubble};
    for (int i = 0; i < 12; ++i) {
        VfxField f;
        f.shape = static_cast<FieldShape>(i);
        f.ramp = kShow[i];
        f.position = {at.x + static_cast<float>(i % 6) * 160.0f - 480.0f, at.y + static_cast<float>(i / 6) * 170.0f - 260.0f};
        f.size = 72.0f;
        f.life = 1.2f;
        f.light = 0.4f;
        f.a = i == 2 || i == 3 ? 0.35f : 0.5f;
        f.c = i == 3 ? 0.375f : 0.0f;
        f.b = i == 7 ? 0.375f : 0.5f;
        if (i == 4 || i == 10) { f.size = 34.0f; f.aspect = 2.2f; }
        fx.Field(f);
    }
    kit::Shatter(fx, {at.x - 330.0f, at.y + 170.0f}, 90.0f, {1.0f, 4.0f, kit::Alpha(VfxRamp::FoxFire, 1, 0.9f)});
    kit::Furrow(fx, {at.x - 160.0f, at.y + 220.0f}, {at.x + 140.0f, at.y + 150.0f}, 38.0f, {1.0f, 4.0f, {}, kit::Alpha(VfxRamp::BearGlacier, 2, 0.6f)});
    kit::Shatter(fx, {at.x + 230.0f, at.y + 190.0f}, 130.0f, {1.0f, 4.0f, {}, {}, 0.0f, 1.9f});
    kit::Throw(fx, {at.x - 330.0f, at.y + 170.0f}, 26, kit::Matter::Stone, VfxRamp::RhinoStone);
    kit::Throw(fx, {at.x, at.y + 190.0f}, 26, kit::Matter::Ice, VfxRamp::BearGlacier);
    kit::Throw(fx, {at.x + 230.0f, at.y + 190.0f}, 30, kit::Matter::Water, VfxRamp::CrabDeep);
    fx.Shake(0.3f);
}

}  // namespace elymon::vfx
