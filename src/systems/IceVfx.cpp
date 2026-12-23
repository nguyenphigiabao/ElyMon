#include <cmath>

#include "core/MathUtils.h"
#include "systems/BeastArt.h"
#include "systems/VfxLibrary.h"

// Snowy Owl: the names the gameplay code calls, with their sounds. What they look like is art::SnowyOwl (systems/pets).
// Chill and Freeze are shared by everything cold in the game.
namespace elymon::vfx {
using namespace math;
using art::Act;

namespace {
const std::string kPlain;
constexpr VfxRamp kFrost = VfxRamp::OwlFrost;
}  // namespace

void IceCast(EffectsSystem& fx, Vector2 at, float angle, bool shard) {
    art::SnowyOwl(fx, {shard ? Act::Cast : Act::Shot, kPlain, false, at, at, angle});
    fx.Sound(shard ? "ice/shard_cast" : "ice/feather_cast", at, shard ? 4 : 1, shard ? 0.85f : 0.65f, 0.06f);
}

void IceTravel(EffectsSystem& fx, Vector2 at, Vector2 velocity, bool shard, float dt, float&) {
    art::SnowyOwl(fx, {Act::Fly, kPlain, false, at, at, std::atan2(velocity.y, velocity.x), 0.0f, 13.0f, dt, shard ? 1.2f : 1.0f});
}

void IceHit(EffectsSystem& fx, Vector2 at, bool shard) {
    art::SnowyOwl(fx, {Act::Hit, kPlain, false, at, at, 0.0f, 0.0f, 26.0f, 0.0f, shard ? 1.4f : 1.0f});
    fx.Sound(shard ? "ice/shard_hit" : "ice/feather_hit", at, shard ? 3 : 1, shard ? 0.8f : 0.5f, 0.08f);
}

void ChillOn(EffectsSystem& fx, Vector2 at, float radius, bool brittle) {
    kit::Drift(fx, VfxSprite::IceSnow, at, 4, {4.4f, 14.0f, 0.0f, kTau, -14.0f, 1.0f, 0.7f, radius * 0.8f, 2.0f});
    kit::Motes(fx, at, radius * 0.7f, 3, kFrost, 2.4f, 20.0f);
    fx.Sound(brittle ? "ice/fracture_chill" : "ice/chill", at, 2, 0.3f, 0.18f);
}

void FreezeOn(EffectsSystem& fx, Vector2 at, float radius, bool brittle) {
    kit::Flash(fx, at, radius * 1.8f, kFrost, 0.18f);
    kit::Blast(fx, at, radius * 1.4f, kFrost, {0.32f, 0.5f, 1.0f, 0.5f, 0.3f, 1}, 0.9f);
    kit::Throw(fx, at, 8, kit::Matter::Ice, kFrost, {4.4f, 130.0f, 190.0f, 0.0f, kTau, radius * 0.5f, 1.2f});
    fx.Sound(brittle ? "ice/fracture_freeze" : "ice/freeze", at, 3, 0.85f, 0.08f);
}

void FreezeBreak(EffectsSystem& fx, Vector2 at, float radius, bool brittle) {
    kit::Blast(fx, at, radius * 1.3f, kFrost, {0.3f, 0.4f, 1.0f, 0.4f, 0.3f, 2}, 0.95f);
    kit::Throw(fx, at, 14, kit::Matter::Ice, kFrost, {5.4f, 190.0f, 250.0f, 0.0f, kTau, radius * 0.6f, 1.5f});
    kit::Haze(fx, at, radius * 1.4f, 3, VfxRamp::Snow, 0.4f);
    fx.Sound(brittle ? "ice/fracture_thaw" : "ice/thaw", at, 2, 0.45f, 0.12f);
}

void FrostWind(EffectsSystem& fx, Vector2 at, float angle, float spread, float range) {
    art::SnowyOwl(fx, {Act::Cone, kPlain, false, at, at, angle, spread, range});
    fx.Sound("ice/frost_wind", at, 4, 0.85f);
}

void FrozenFieldStart(EffectsSystem& fx, Vector2 at, float radius, float duration) {
    art::SnowyOwl(fx, {Act::Zone, kPlain, false, at, at, 0.0f, 0.0f, radius, duration});
    fx.Sound("ice/field_form", at, 4, 0.8f);
    fx.SoundLoop("ice/frost_bed", at, duration, 2, 0.32f);
}

void FrozenFieldTick(EffectsSystem& fx, Vector2 at, float radius, float dt, float&) {
    art::SnowyOwl(fx, {Act::Tick, kPlain, false, at, at, 0.0f, 0.0f, radius, dt});
}

void FrozenFieldEnd(EffectsSystem& fx, Vector2 at, float radius) {
    art::SnowyOwl(fx, {Act::Land, kPlain, false, at, at, 0.0f, 0.0f, radius});
    fx.Sound("ice/field_break", at, 4, 0.8f);
}

void GlacialChargeStart(EffectsSystem& fx, Vector2 at) {
    art::SnowyOwl(fx, {Act::Gather, kPlain, true, at, at});
    fx.Sound("ice/bloom_charge", at, 5, 0.85f);
}

void GlacialCharge(EffectsSystem& fx, Vector2 at, float radius, float progress, float dt, float& accumulator) {
    accumulator += 60.0f * dt;
    while (accumulator >= 1.0f) {
        accumulator -= 1.0f;
        kit::Motes(fx, kit::Around(fx, at, radius * (1.0f - 0.7f * progress)), 2.0f, 1, kFrost, 3.0f, 50.0f);
    }
}

void GlacialBloom(EffectsSystem& fx, Vector2 at, float radius, float duration) {
    art::SnowyOwl(fx, {Act::Nova, kPlain, true, at, at, 0.0f, 0.0f, radius, duration});
    fx.Sound("ice/bloom_erupt", at, 5, 0.95f);
    fx.SoundLoop("ice/frost_bed", at, duration, 2, 0.18f);
}

}  // namespace elymon::vfx
