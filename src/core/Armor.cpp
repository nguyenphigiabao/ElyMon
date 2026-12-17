#include "core/Armor.h"

namespace elymon {

namespace {

struct SetRow {
    ArmorSet set;
    ItemId first;  // Helmet; Chestplate, Pants, Boots follow in the ItemId enum
    int level;
    int armor[4];  // Helmet, Chestplate, Pants, Boots (the brief's numbers)
    int hp[4];
};
constexpr SetRow kSets[kArmorSetCount] = {
    {ArmorSet::Leather, ItemId::LeatherHelmet, 1, {3, 3, 2, 2}, {10, 25, 15, 10}},
    {ArmorSet::Knight, ItemId::KnightHelmet, 17, {5, 6, 4, 4}, {25, 40, 25, 20}},
    {ArmorSet::Guardian, ItemId::GuardianHelmet, 25, {7, 8, 6, 6}, {30, 55, 35, 30}},
    {ArmorSet::Elemental, ItemId::ElementalHelmet, 32, {8, 10, 7, 7}, {35, 65, 40, 35}},
    {ArmorSet::Celestial, ItemId::CelestialHelmet, 40, {10, 12, 9, 9}, {45, 80, 50, 45}},
};

const SetRow* Row(ArmorSet set) {
    for (const SetRow& r : kSets) {
        if (r.set == set) return &r;
    }
    return nullptr;
}

}  // namespace

ArmorPiece ArmorPieceOf(ItemId id) {
    for (const SetRow& r : kSets) {
        const int i = static_cast<int>(id) - static_cast<int>(r.first);
        if (i >= 0 && i < 4) return {r.set, kArmorSlots[static_cast<std::size_t>(i)], r.armor[i], r.hp[i]};
    }
    return {};
}

ItemId ArmorItem(ArmorSet set, GearSlot slot) {
    const SetRow* r = Row(set);
    if (r == nullptr) return ItemId::None;
    for (int i = 0; i < 4; ++i) {
        if (kArmorSlots[static_cast<std::size_t>(i)] == slot) return static_cast<ItemId>(static_cast<int>(r->first) + i);
    }
    return ItemId::None;
}

const char* ArmorSetName(ArmorSet set) {
    switch (set) {
        case ArmorSet::Leather: return "Leather Armor";
        case ArmorSet::Knight: return "Knight Armor";
        case ArmorSet::Guardian: return "Royal Guardian Armor";
        case ArmorSet::Elemental: return "Elemental Armor";
        case ArmorSet::Celestial: return "Celestial Armor";
        default: return "";
    }
}

const char* ArmorSetShort(ArmorSet set) {
    switch (set) {
        case ArmorSet::Leather: return "Leather";
        case ArmorSet::Knight: return "Knight";
        case ArmorSet::Guardian: return "Guardian";
        case ArmorSet::Elemental: return "Elemental";
        case ArmorSet::Celestial: return "Celestial";
        default: return "";
    }
}

const char* ArmorSetBonusText(ArmorSet set) {
    switch (set) {
        case ArmorSet::Elemental: return "Full set: -8% damage from elemental attacks (Fire, Ice, Water, Earth, Lightning, Poison).";
        case ArmorSet::Celestial: return "Full set: below 30% HP a crystal ward absorbs 25% of your Max HP for 8 s (once every 60 s).";
        default: return "";
    }
}

int ArmorSetLevel(ArmorSet set) {
    const SetRow* r = Row(set);
    return r != nullptr ? r->level : 1;
}

GearStats GearStatsOf(const std::array<ItemId, kGearSlots>& gear) {
    GearStats s;
    ArmorSet common = ArmorSet::None;
    int pieces = 0;
    for (int slot = 0; slot < kGearSlots; ++slot) {
        const ArmorPiece p = ArmorPieceOf(gear[static_cast<std::size_t>(slot)]);
        if (p.set == ArmorSet::None || static_cast<int>(p.slot) != slot) continue;  // only a piece in its own slot counts
        s.armor += p.armor;
        s.hp += p.hp;
        s.look[static_cast<std::size_t>(slot)] = p.set;
        if (pieces == 0) common = p.set;
        if (p.set == common) ++pieces;
    }
    if (pieces == 4) s.fullSet = common;
    return s;
}

}  // namespace elymon
