#pragma once

#include <string>

#include "core/Armor.h"
#include "core/AssetManager.h"

// Player Equipment art (2026-12-14). Every armour set has its own layered top-down sprites that turn with the
// explorer (all baked once at startup, same frame and radius as player/body):
//   helmet  - over the head; torso - pauldrons + back piece (drawn under player/head, replaces the backpack);
//   cape    - Guardian / Knight cloth behind the torso (sways with the walk); tassets - the pants' hip plates;
//   boot    - one foot (the other is mirrored), stepping with the walk; hand - the chestplate's gauntlets.
// Plus the inventory/shop icons of the 20 pieces ("items/<key>"), the Guardian Emblem and the HUD Shop and Bestiary buttons.
namespace elymon {

namespace sprites {
std::string ArmorLayer(ArmorSet set, const char* part);  // "player/armor/<set>_<part>"
inline constexpr float kBootRadius = 12.0f;
inline constexpr const char* kShopButton = "ui/shop_button";
inline constexpr const char* kBestiaryButton = "ui/bestiary_button";
}  // namespace sprites

void RegisterArmorArt(AssetManager& assets);

}  // namespace elymon
