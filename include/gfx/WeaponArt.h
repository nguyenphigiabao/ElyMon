#pragma once

#include <string>

#include "core/AssetManager.h"
#include "core/Weapons.h"

// Weapon Expansion art (2026-12-15, tools/gen_weapon_svg.py): the seven weapons' inventory/shop icons
// ("items/<key>"), the sprite held in the hand (along +X, pivot on the grip, same scale as the Execution
// Cleaver) and the projectiles (heavy bolt, crystal shell, crystal shard).
namespace elymon {

namespace sprites {
std::string WeaponHeld(WeaponKind kind);  // "weapon/<key>_held"
std::string ElemenHeld(int element);      // "weapon/elemenstaff_<element>_held" (2026-12-21)
std::string ElemenIcon(int element);      // "items/elemenstaff_<element>"
inline constexpr const char* kWeaponBolt = "weapon/bolt";
inline constexpr const char* kCrystalShell = "weapon/crystal_shell";
inline constexpr const char* kCrystalShard = "weapon/crystal_shard";
}  // namespace sprites

// One SVG file as a sprite (pivot and size from the file). Missing file: a warning, nothing registered.
void RegisterSvgSprite(AssetManager& assets, const std::string& path, const std::string& id, float supersample, float baseRadius);
void RegisterWeaponArt(AssetManager& assets, const std::string& assetRoot);

}  // namespace elymon
