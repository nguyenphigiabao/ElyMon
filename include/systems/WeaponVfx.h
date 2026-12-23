#pragma once

#include "core/Weapons.h"
#include "raylib.h"
#include "systems/VfxField.h"
#include "world/Biome.h"

namespace elymon {

class EffectsSystem;

// Weapon Expansion (2026-12-15): particles, ground marks and shockwaves of the seven Shop weapons. Each weapon has
// its own colour family (from the owner's reference sheet): Greatsword steel blue, Dual Daggers violet and pink,
// Warhammer gold and stone, Spear sky blue, Heavy Crossbow white-blue, Arcane Staff violet, Crystal Launcher cyan
// and violet crystal. Visual only (own RNG in EffectsSystem); follows the VFX Quality setting.
namespace weaponvfx {

struct Palette {
    Color dark, mid, light, glow;
};
// `variant`: the ElemenStaff element (StaffElement) or a Crystal Launcher spark's prism colour; ignored otherwise.
Palette Of(WeaponKind weapon, int variant = 0);

void Swing(EffectsSystem& fx, WeaponKind w, Vector2 origin, float angle, float reach, float arc, bool charged);
void Thrust(EffectsSystem& fx, Vector2 from, Vector2 dir, float length, bool charged);
void Slam(EffectsSystem& fx, Vector2 at, float radius, bool charged);
void Hit(EffectsSystem& fx, WeaponKind w, Vector2 at, Vector2 dir, bool crit, bool heavy, int variant = 0);
void Muzzle(EffectsSystem& fx, WeaponKind w, Vector2 at, Vector2 dir, bool charged, int variant = 0);
// Particles left behind a flying shot (kind = GameSession::ShotKind); `acc` keeps the emission rate.
void Trail(EffectsSystem& fx, WeaponKind w, int kind, bool charged, Vector2 at, Vector2 velocity, float dt, float& acc, int variant = 0);
void Explode(EffectsSystem& fx, WeaponKind w, Vector2 at, float radius, bool charged);
void Field(EffectsSystem& fx, Vector2 at, float radius, float dt, float& acc);  // Arcane Nova's lingering field
void Dash(EffectsSystem& fx, WeaponKind w, Vector2 at, Vector2 dir, float dt, float& acc);
void Charge(EffectsSystem& fx, WeaponKind w, Vector2 at, float level, float dt, float& acc, int variant = 0);
void ChargeReady(EffectsSystem& fx, WeaponKind w, Vector2 at, int variant = 0);
// Crystal Launcher (2026-12-21): one crystal spark of the cluster bursting like a firework shell.
void CrystalPop(EffectsSystem& fx, Vector2 at, int color, bool charged);
// ElemenStaff (2026-12-21): the orb bursting (charged: the element's big blast), a lingering field, the aura round the
// player while it is in hand, and the flash when the element changes.
VfxRamp ElemenRamp(int element);
// A gold bolt from one enemy to the next, or (sky) falling on `to`, with its sound.
void ElemenBolt(EffectsSystem& fx, Vector2 from, Vector2 to, bool sky);
void ElemenBurst(EffectsSystem& fx, int element, Vector2 at, float radius, bool charged);
void ElemenField(EffectsSystem& fx, int element, Vector2 at, float radius, float dt, float& acc);
void ElemenAura(EffectsSystem& fx, int element, Vector2 at, float dt, float& acc);
void ElemenSwitch(EffectsSystem& fx, int element, Vector2 at);
// Starfall Glaive (2026-12-22): Celestial Energy stored / full, the Astral Wave leaving the blade, Starfall Nova's
// gathering (stars fall for `seconds`, then the burst) and its burst.
void Resonance(EffectsSystem& fx, Vector2 at, bool full);
void AstralWave(EffectsSystem& fx, Vector2 at, Vector2 dir);
void NovaGather(EffectsSystem& fx, Vector2 at, float radius, float seconds);
// `soil`: the earth thrown up; `ground` false = over water, which splashes instead.
void Nova(EffectsSystem& fx, Vector2 at, float radius, Color soil, bool ground);
Color Soil(Biome biome);  // broken earth of each biome

}  // namespace weaponvfx
}  // namespace elymon
