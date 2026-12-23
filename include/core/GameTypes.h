#pragma once

#include <cstdint>
#include <string>

#include "core/Inventory.h"

// Small shared gameplay types used by several systems.
namespace elymon {

constexpr int kTierCount = 5;  // Wooden, Stone, Iron, Golden, Diamond

// Craftable tools (+ bare hands). Indexes match data/equipment.json.
enum class ToolKind : std::uint8_t { Sword = 0, Axe = 1, Pickaxe = 2, Hands = 3, Count = 4 };
constexpr int kToolCount = static_cast<int>(ToolKind::Count);
inline int ToolIndex(ToolKind kind) { return static_cast<int>(kind); }

// What the player holds (decided by the selected hotbar slot, Phase 4C-1). The first four are the tools;
// an empty slot or a material is Hands.
enum class HeldItem : std::uint8_t { Sword = 0, Axe = 1, Pickaxe = 2, Hands = 3, Apple = 4, Feeder = 5, Bow = 6, Food = 7, Weapon = 8, Count = 9 };  // Weapon: the Shop weapons (core/Weapons.h)
constexpr int kHotbarSlotCount = 9;  // keys 1-9 = inventory slots 0-8

inline bool IsTool(HeldItem item) { return static_cast<int>(item) < kToolCount; }
inline ToolKind ToolOf(HeldItem item) { return IsTool(item) ? static_cast<ToolKind>(item) : ToolKind::Hands; }
inline HeldItem ItemOf(ToolKind kind) { return static_cast<HeldItem>(kind); }

enum class ResourceType : std::uint8_t { Wood, Stone };

inline const char* ResourceName(ResourceType type) { return type == ResourceType::Wood ? "Wood" : "Stone"; }

// Six basic elements and their mythical counterparts (GAME_DESIGN.md section 10).
enum class Element : std::uint8_t {
    Fire, Ice, Water, Earth, Lightning, Poison,
    Magma, Glacial, Tidal, Quake, Thunder, Venom,
    Neutral,
    Count
};

const char* ElementName(Element element);
Element ElementFromName(const std::string& name);  // Neutral when unknown

// Pet skill slots. R is the Ultimate.
enum class SkillSlot : std::uint8_t { Q = 0, E = 1, F = 2, R = 3, Count = 4 };
constexpr int kSkillSlotCount = static_cast<int>(SkillSlot::Count);
inline const char* SkillSlotKey(SkillSlot slot) {
    switch (slot) {
        case SkillSlot::Q: return "Q";
        case SkillSlot::E: return "E";
        case SkillSlot::F: return "F";
        case SkillSlot::R: return "R";
        default: return "?";
    }
}

}  // namespace elymon

namespace elymon {
// Item <-> tool / held item (Phase 4C-1).
inline ItemId ToolItem(ToolKind kind) {
    switch (kind) {
        case ToolKind::Sword: return ItemId::Sword;
        case ToolKind::Axe: return ItemId::Axe;
        case ToolKind::Pickaxe: return ItemId::Pickaxe;
        default: return ItemId::None;
    }
}
inline ItemId ResourceItem(ResourceType type) { return type == ResourceType::Wood ? ItemId::Wood : ItemId::Stone; }
inline HeldItem HeldOf(ItemId id) {
    switch (id) {
        case ItemId::Sword:
        case ItemId::SerpentFang:
        case ItemId::ExecutionCleaver: return HeldItem::Sword;
        case ItemId::Axe: return HeldItem::Axe;
        case ItemId::Pickaxe: return HeldItem::Pickaxe;
        case ItemId::Apple: return HeldItem::Apple;
        case ItemId::AppleCrossbow: return HeldItem::Feeder;
        case ItemId::Bow: return HeldItem::Bow;
        case ItemId::HealingSalve:
        case ItemId::Berries:
        case ItemId::Fish:
        case ItemId::FrostBerry:
        case ItemId::GlowGrub:
        case ItemId::DesertEgg:
        case ItemId::CactusFruit:
        case ItemId::Meat: return HeldItem::Food;
        case ItemId::HeavyCrossbow:
        case ItemId::ArcaneStaff:
        case ItemId::CrystalLauncher:
        case ItemId::Greatsword:
        case ItemId::DualDaggers:
        case ItemId::Warhammer:
        case ItemId::Spear:
        case ItemId::ElemenStaff:
        case ItemId::StarfallGlaive: return HeldItem::Weapon;
        default: return HeldItem::Hands;
    }
}
}  // namespace elymon
