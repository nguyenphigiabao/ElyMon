#pragma once

#include "core/Weapons.h"
#include "raylib.h"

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
Palette Of(WeaponKind weapon);

void Swing(EffectsSystem& fx, WeaponKind w, Vector2 origin, float angle, float reach, float arc, bool charged);
void Thrust(EffectsSystem& fx, Vector2 from, Vector2 dir, float length, bool charged);
void Slam(EffectsSystem& fx, Vector2 at, float radius, bool charged);
void Hit(EffectsSystem& fx, WeaponKind w, Vector2 at, Vector2 dir, bool crit, bool heavy);
void Muzzle(EffectsSystem& fx, WeaponKind w, Vector2 at, Vector2 dir, bool charged);
// Particles left behind a flying shot (kind = GameSession::ShotKind); `acc` keeps the emission rate.
void Trail(EffectsSystem& fx, WeaponKind w, int kind, bool charged, Vector2 at, Vector2 velocity, float dt, float& acc);
void Explode(EffectsSystem& fx, WeaponKind w, Vector2 at, float radius, bool charged);
void Field(EffectsSystem& fx, Vector2 at, float radius, float dt, float& acc);  // Arcane Nova's lingering field
void Dash(EffectsSystem& fx, WeaponKind w, Vector2 at, Vector2 dir, float dt, float& acc);
void Charge(EffectsSystem& fx, WeaponKind w, Vector2 at, float level, float dt, float& acc);
void ChargeReady(EffectsSystem& fx, WeaponKind w, Vector2 at);

}  // namespace weaponvfx
}  // namespace elymon
