#pragma once

#include <array>
#include <cstdint>

#include "core/Inventory.h"

// Player Equipment (owner brief 2026-12-14): five armour sets of four pieces (Helmet, Chestplate, Pants, Boots).
// Each piece adds Armor (folded into the player's Defense, so the one damage formula reduces it) and Max HP.
// Nothing is stored on the player: GearStatsOf() is recomputed from what is worn, so stats never stack up.
namespace elymon {

enum class ArmorSet : std::uint8_t { None, Leather, Knight, Guardian, Elemental, Celestial, Count };
constexpr int kArmorSetCount = static_cast<int>(ArmorSet::Count) - 1;  // without None

// The four armour slots in display order (helmet on top).
inline constexpr std::array<GearSlot, 4> kArmorSlots{GearSlot::Helmet, GearSlot::Chestplate, GearSlot::Pants, GearSlot::Boots};

struct ArmorPiece {
    ArmorSet set = ArmorSet::None;
    GearSlot slot = GearSlot::Helmet;
    int armor = 0;
    int hp = 0;
};
ArmorPiece ArmorPieceOf(ItemId id);              // set None when the item is no armour
ItemId ArmorItem(ArmorSet set, GearSlot slot);   // ItemId::None for a slot the sets do not cover
const char* ArmorSetName(ArmorSet set);          // "Knight Armor"
const char* ArmorSetShort(ArmorSet set);         // "Knight"
const char* ArmorSetBonusText(ArmorSet set);     // full set bonus ("" when none)
int ArmorSetLevel(ArmorSet set);                 // player level the shop sells it from

struct GearStats {
    int armor = 0;
    int hp = 0;
    ArmorSet fullSet = ArmorSet::None;           // all four pieces of one set
    std::array<ArmorSet, static_cast<int>(GearSlot::Count)> look{};  // which set each slot shows (renderer)
};
GearStats GearStatsOf(const std::array<ItemId, kGearSlots>& gear);

// Full set bonuses (trial numbers).
inline constexpr float kElementalSetResist = 0.08f;       // Elemental: -8 % damage from elemental attacks
inline constexpr float kCelestialWardThreshold = 0.30f;   // Celestial: below 30 % HP a crystal ward forms...
inline constexpr float kCelestialWardShare = 0.25f;       // ...absorbing 25 % of Max HP...
inline constexpr float kCelestialWardSeconds = 8.0f;      // ...for 8 s...
inline constexpr float kCelestialWardCooldown = 60.0f;    // ...once every 60 s.

}  // namespace elymon
