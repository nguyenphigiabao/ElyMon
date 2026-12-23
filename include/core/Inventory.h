#pragma once

#include <array>
#include <cstdint>
#include <string>

// Phase 4C-1: items, stacks and the player's 33-slot inventory (PHASE_4_PLAN section 6).
// Slots 0-8 are the hotbar (keys 1-9), slots 9-32 the backpack: one container, never two copies.
// Gold is a separate balance (not an item).
namespace elymon {

enum class ItemId : std::uint8_t {
    None = 0,
    Wood, Stone, Apple, ElementalShard, BossCore,
    Sword, Axe, Pickaxe, AppleCrossbow, Bow, Arrow,
    Meat, Hide, Fang, Feather, Silk, Chitin, Shell, Ember, HealingSalve,
    Berries, Fish, FrostBerry, GlowGrub, DesertEgg, CactusFruit,
    Heartseed,  // Phase 4G: wakes the Ancient Treant
    RimeCrystal,  // calls the Frostwing Dragon
    DuskSpore,    // wakes the Mycelium King
    SunscarRelic, SubBossCore,
    AbyssalConch,  // calls the Abyssal Kraken
    DuckFeedBoots,  // player equipment: walk on water
    PetFloat,       // pet equipment: swim on water
    SerpentFang,    // a sword whose wounds cut healing (Decay)
    ExecutionCleaver,  // a heavy cleaver whose hits crush armour (Armor Crush stacks)
    InfernoHeart,      // calls the Infernal Dragon (dropped by Cindermaw)
    // Base Pet Expansion: attuned element shards, the element item an Advanced Pet Shop pet costs.
    FireShard, IceShard, WaterShard, EarthShard, LightningShard, PoisonShard,
    // Celestial Crystal System (2026-12-13): dropped by the Celestials.
    CelestialShard, ElementalCore, CrystalEssence,
    // Player Equipment (2026-12-14): Guardian Emblem (Sub-Boss / rare Elite drop) and the 5 armour sets,
    // each Helmet, Chestplate, Pants, Boots in that order (core/Armor.h).
    GuardianEmblem,
    LeatherHelmet, LeatherChestplate, LeatherPants, LeatherBoots,
    KnightHelmet, KnightChestplate, KnightPants, KnightBoots,
    GuardianHelmet, GuardianChestplate, GuardianPants, GuardianBoots,
    ElementalHelmet, ElementalChestplate, ElementalPants, ElementalBoots,
    CelestialHelmet, CelestialChestplate, CelestialPants, CelestialBoots,
    // Weapon Expansion (2026-12-15): seven Shop weapons (core/Weapons.h).
    HeavyCrossbow, ArcaneStaff, CrystalLauncher, Greatsword, DualDaggers, Warhammer, Spear,
    Saddle,  // 2026-12-19: pet gear; Left Ctrl rides a Mythical pet wearing it
    ElemenStaff,  // 2026-12-21: the Arcane Staff evolved (200 evolution stacks), seven elements
    StarfallGlaive,  // 2026-12-22: Celestial endgame weapon (Lv 40, Celestial materials)
    Count
};
constexpr int kItemCount = static_cast<int>(ItemId::Count);

enum class ItemCategory : std::uint8_t { Tool, Weapon, Consumable, Resource, Material, Special, Equipment };
const char* ItemCategoryName(ItemCategory category);

// Equipment slots (Inventory screen tabs "Player Equipments" / "Pet Equipments"). Saves keep the gear by
// slot index, so Pants came last (2026-12-14) and the old Armor slot is now the Chestplate.
enum class GearSlot : std::uint8_t { Helmet, Chestplate, Boots, Accessory, Pants, Count };
enum class PetGearSlot : std::uint8_t { Armor, Collar, Accessory, Saddle, Count };  // Saddle last: saves keep slots by index
constexpr int kGearSlots = static_cast<int>(GearSlot::Count);
constexpr int kPetGearSlots = static_cast<int>(PetGearSlot::Count);
const char* GearSlotName(GearSlot slot);
const char* PetGearSlotName(PetGearSlot slot);

// Built-in description of every item; data/items.json may override names, texts and stack sizes.
struct ItemInfo {
    std::string key;          // "wood", "meat"... (data files and saves)
    std::string name;
    std::string description;
    ItemCategory category = ItemCategory::Material;
    int stack = 99;           // largest stack in one slot
    int homeSlot = -1;        // hotbar slot it returns to when that slot is free (-1 = none)
    bool hotbarFirst = false; // new stacks prefer the hotbar (tools, weapons, food)
    int gearSlot = -1;        // Equipment: GearSlot (player) or PetGearSlot (pet) it goes in
    bool petGear = false;     // Equipment worn by the pet
};
const ItemInfo& GetItemInfo(ItemId id);
ItemInfo& MutableItemInfo(ItemId id);
ItemId ItemFromKey(const std::string& key);  // ItemId::None when unknown
// Loads data/items.json over the built-in table. Returns false (and keeps the defaults) on error.
bool LoadItemTable(const std::string& path, std::string* error = nullptr);

struct ItemStack {
    ItemId id = ItemId::None;
    int count = 0;
    bool Empty() const { return id == ItemId::None || count <= 0; }
};

class Inventory {
public:
    static constexpr int kSlots = 33;
    static constexpr int kHotbar = 9;

    int gold = 0;
    // Worn by the player (lost with the rest of the inventory on death, PHASE_4_PLAN 14.1).
    std::array<ItemId, kGearSlots> gear{};
    ItemId Worn(GearSlot slot) const { return gear[static_cast<std::size_t>(slot)]; }

    ItemStack& Slot(int index) { return slots_[static_cast<std::size_t>(index)]; }
    const ItemStack& Slot(int index) const { return slots_[static_cast<std::size_t>(index)]; }
    static bool IsHotbar(int index) { return index >= 0 && index < kHotbar; }

    int Count(ItemId id) const;
    bool Has(ItemId id, int amount = 1) const { return Count(id) >= amount; }
    // Adds what fits: tops up existing stacks, then the item's home slot, then free slots (hotbar first
    // for tools, weapons and food, backpack first for materials). Returns what did NOT fit.
    int Add(ItemId id, int amount);
    int SpaceFor(ItemId id) const;
    // Removes up to `amount`. Returns removed. `fromSlot` (the stack in hand) is used first, so eating or feeding
    // from the hotbar visibly uses that stack; then backpack stacks, so the rest of the hotbar keeps its items.
    int Remove(ItemId id, int amount, int fromSlot = -1);
    void Set(ItemId id, int amount);  // tests / dev: exactly this many (Remove all, then Add)
    void Clear();
    bool Full() const;

    // Inventory screen operations.
    // Moves `from` onto `to`: merges the same item (up to the stack size), otherwise swaps.
    void Move(int from, int to);
    // Shift-click: hotbar <-> backpack (tops up stacks first, then the first free slot). Returns true if anything moved.
    bool QuickMove(int from);
    // Right click: half of the stack (rounded down) to a free slot of the same part (hotbar / backpack),
    // or of the other part when that one is full. Returns the new slot or -1.
    int Split(int from);
    // Backpack only: merges stacks and orders them by category, then item.
    void SortBackpack();

private:
    int FreeSlot(bool hotbarFirst) const;
    std::array<ItemStack, kSlots> slots_{};
};

// Shared stack operations reused by both Player Inventory and Storage Chests (Phase 4C-2).
namespace items {
void MoveSlot(ItemStack* fromSlots, int fromCount, int from, ItemStack* toSlots, int toCount, int to);
bool QuickTransferTo(ItemStack* fromSlots, int fromCount, int from, ItemStack* toSlots, int toBegin, int toEnd);
int SplitSlot(ItemStack* slots, int count, int from, int firstBegin, int firstEnd, int secondBegin = 0, int secondEnd = 0);
void SortSlotRange(ItemStack* slots, int begin, int end);
}  // namespace items

}  // namespace elymon
