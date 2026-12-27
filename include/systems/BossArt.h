#pragma once

#include <string>

#include "core/MathUtils.h"
#include "systems/BossSystem.h"
#include "systems/BossVfx.h"
#include "systems/VfxKit.h"

// The looks of the twelve biome bosses (VFX Overhaul phase 5, 2026-12-24): every boss has its own four tones and its own
// way of hitting (src/systems/bosses/*Art.cpp, one file per biome). Pictures only: sounds, shakes, sizes and moments stay
// with the brains and BossSystem. The red warnings are the renderer's.
namespace elymon::bossvfx {
VfxRamp BossRamp(const std::string& bossId);
void StrikeArt(EffectsSystem&, const BossStrike&, const std::string& bossId);  // a blow lands
void ShotTick(EffectsSystem&, const BossShot&, const std::string& bossId, float dt);  // every frame of something in flight
void WarnTick(EffectsSystem&, const BossStrike&, const std::string& bossId, float dt);  // every frame of a warning that travels
void PatchTick(EffectsSystem&, const BossPatch&, float dt);                    // every frame of ground that stays
float ShotLift(const BossShot&);                                               // how high a lobbed shot is now
VfxRamp PatchRamp(BossPatch::Look look);
void Roar(EffectsSystem&, Vector2 at, float radius, VfxRamp ramp);             // a voice: torn air running outwards, no rings

namespace art {
using namespace math;
using namespace vfx::kit;
using S = VfxSprite;
using R = VfxRamp;
using vfx::kit::Breath;  // these four also exist in bossvfx with other arguments
using vfx::kit::Furrow;
using vfx::kit::Geyser;
using vfx::kit::Motes;
constexpr float kUp = -kPi * 0.5f;

void Verdant(EffectsSystem&, const BossStrike&, R ramp);
void Tundra(EffectsSystem&, const BossStrike&, R ramp);
void Shadows(EffectsSystem&, const BossStrike&, R ramp);
void Dunes(EffectsSystem&, const BossStrike&, R ramp);
void Coast(EffectsSystem&, const BossStrike&, R ramp);
void Inferno(EffectsSystem&, const BossStrike&, R ramp);
// The Celestials (phase 6, CelestialArt.cpp): `heavy` = Large and Ancient bodies, `move` = the id of the move the blow belongs to.
void Celestial(EffectsSystem&, const BossStrike&, R ramp, bool heavy, const std::string& move);
void CelestialTrail(EffectsSystem&, const BossShot&, R ramp, float dt);
void CelestialBits(EffectsSystem&, Vector2 at, float r, R ramp, int count);
void CelestialFlare(EffectsSystem&, Vector2 at, float r, R ramp, int bits);
void CelestialSeep(EffectsSystem&, Vector2 at, float reach, float r, R ramp);  // its element forced out through heaving ground, one spot
void CelestialBirth(EffectsSystem&, Vector2 at, float r, R ramp);              // it tears its way out of the ground
void VoidStep(EffectsSystem&, Vector2 at, float r, R ramp);
void SnowCrystal(EffectsSystem&, Vector2 at, float r, float turn, float life);
void SunShaft(EffectsSystem&, Vector2 at, float r, float lean, R ramp, float life);

inline bool Chance(EffectsSystem& fx, float perSecond, float dt) { return fx.RandomUnit() < perSecond * dt; }
// One torn crest running outwards inside the band of a ring strike (or a fan of one): the safe middle stays clear.
inline void Crest(EffectsSystem& fx, const BossStrike& s, R ramp, const Look& look, float thick = 0.5f) {
    const float size = s.radius * 1.06f, wide = (s.radius - s.inner) / size;
    Front(fx, s.position, size, ramp, look, s.angle, s.shape == StrikeShape::Cone ? s.spread : 0.0f, (wide * thick - 0.14f) / 0.36f,
          Clamp((s.inner / size + wide * 0.5f) / 0.9f, 0.15f, 0.88f));
}
// The points of a ring strike's band, one every `step` units, scattered across its width: what hurts is what is seen.
template <class F>
void Band(EffectsSystem& fx, const BossStrike& s, float step, F&& each) {
    const float mid = (s.radius + s.inner) * 0.5f, wide = s.radius - s.inner;
    const int n = std::max(8, static_cast<int>(mid * kTau / step));
    const float turn = fx.RandomUnit() * kTau;
    for (int i = 0; i < n; ++i) {
        const float a = turn + kTau * (static_cast<float>(i) + Rnd(fx, -0.2f, 0.2f)) / static_cast<float>(n);
        Beat beat(fx, Rnd(fx, 0.0f, 0.05f));
        each(At(s.position, a, mid + Rnd(fx, -0.28f, 0.28f) * wide), a, i);
    }
}
}  // namespace art
}  // namespace elymon::bossvfx
