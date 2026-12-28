#include "core/Inventory.h"
#include "core/Armor.h"
#include "core/GameFiles.h"
#include "core/Weapons.h"

#include <algorithm>
#include <cctype>
#include <vector>

#include <nlohmann/json.hpp>

namespace elymon {

namespace {

std::array<ItemInfo, kItemCount>& Table() {
    static std::array<ItemInfo, kItemCount> table = [] {
        std::array<ItemInfo, kItemCount> t{};
        auto set = [&t](ItemId id, const char* key, const char* name, const char* text, ItemCategory cat, int stack,
                        int home = -1, bool hotbarFirst = false) {
            ItemInfo& i = t[static_cast<std::size_t>(id)];
            i.key = key;
            i.name = name;
            i.description = text;
            i.category = cat;
            i.stack = stack;
            i.homeSlot = home;
            i.hotbarFirst = hotbarFirst;
        };
        set(ItemId::None, "none", "", "", ItemCategory::Special, 0);
        set(ItemId::Wood, "wood", "Wood", "Building and crafting material. Chop trees and logs.", ItemCategory::Resource, 999);
        set(ItemId::Stone, "stone", "Stone", "Building and crafting material. Mine rocks with a Pickaxe.", ItemCategory::Resource, 999);
        set(ItemId::Apple, "apple", "Apple", "Eat to heal, or shoot it to your pet with the Apple Crossbow.", ItemCategory::Consumable,
            999, 4, true);
        set(ItemId::ElementalShard, "elemental_shard", "Elemental Shard", "A rare crystal of elemental power.", ItemCategory::Special, 99);
        set(ItemId::BossCore, "boss_core", "Boss Core", "The heart of a defeated biome boss.", ItemCategory::Special, 99);
        set(ItemId::Sword, "sword", "Sword", "Your weapon. Upgrades with your level.", ItemCategory::Weapon, 1, 0, true);
        set(ItemId::Axe, "axe", "Axe", "Chops trees and logs faster. Upgrades with your level.", ItemCategory::Tool, 1, 1, true);
        set(ItemId::Pickaxe, "pickaxe", "Pickaxe", "Mines stone. Upgrades with your level.", ItemCategory::Tool, 1, 2, true);
        set(ItemId::AppleCrossbow, "apple_crossbow", "Apple Crossbow", "Shoots an Apple to your pet: heals it and gives Pet EXP.",
            ItemCategory::Tool, 1, 5, true);
        set(ItemId::Bow, "bow", "Bow", "Hold to draw, release to shoot an Arrow. A full draw hits hardest.", ItemCategory::Weapon, 1, 6, true);
        set(ItemId::Arrow, "arrow", "Arrow", "Ammunition for the Bow.", ItemCategory::Weapon, 99, -1, false);
        set(ItemId::Meat, "meat", "Meat", "Eat to heal, or press G next to your pet to heal it. Wild animals may like it too.", ItemCategory::Consumable, 50, -1, true);
        set(ItemId::Hide, "hide", "Hide", "Tough animal hide. A crafting material.", ItemCategory::Material, 99);
        set(ItemId::Fang, "fang", "Fang", "A sharp fang from a predator.", ItemCategory::Material, 99);
        set(ItemId::Feather, "feather", "Feather", "A soft feather.", ItemCategory::Material, 99);
        set(ItemId::Silk, "silk", "Silk", "Strong spider silk.", ItemCategory::Material, 99);
        set(ItemId::Chitin, "chitin", "Chitin", "Hard plates from armoured creatures.", ItemCategory::Material, 99);
        set(ItemId::Shell, "shell", "Shell", "A smooth shell from the coast.", ItemCategory::Material, 99);
        set(ItemId::Ember, "ember", "Ember", "A warm glowing stone from Inferno creatures.", ItemCategory::Material, 99);
        set(ItemId::HealingSalve, "healing_salve", "Healing Salve", "Use to restore 150 HP.", ItemCategory::Consumable, 50, -1, true);
        set(ItemId::Berries, "berries", "Berries", "Sweet forest berries. Eat for a small heal or tame a Wild Fox.", ItemCategory::Consumable, 50, -1, true);
        set(ItemId::Fish, "fish", "Fish", "Fresh coastal fish. Eat for a small heal or tame a Wild Otter.", ItemCategory::Consumable, 50, -1, true);
        set(ItemId::FrostBerry, "frost_berry", "Frost Berry", "Chilled tundra berry. Eat for a small heal or tame a Snow Owl.", ItemCategory::Consumable, 50, -1, true);
        set(ItemId::GlowGrub, "glow_grub", "Glow Grub", "Luminous grub from Shadow Woods. Tames a Wild Pangolin.", ItemCategory::Consumable, 50, -1, true);
        set(ItemId::DesertEgg, "desert_egg", "Desert Egg", "Warm dune egg. Eat for a small heal or tame a Wild Cobra.", ItemCategory::Consumable, 50, -1, true);
        set(ItemId::CactusFruit, "cactus_fruit", "Cactus Fruit", "Juicy cactus fruit. Eat for a small heal or tame a Wild Cobra.", ItemCategory::Consumable, 50, -1, true);
        set(ItemId::Heartseed, "heartseed", "Heartseed", "Beats like a heart. Offer it at the Heartwood Shrine in the Verdant Forest to wake the Ancient Treant.",
            ItemCategory::Special, 10);
        set(ItemId::RimeCrystal, "rime_crystal", "Rime Crystal", "Never-melting ice torn from Rimefang's back. Offer it at the Frost Altar in the Frozen Tundra to call the Frostwing Dragon.",
            ItemCategory::Special, 10);
        set(ItemId::DuskSpore, "dusk_spore", "Dusk Spore", "A pulsing spore sac torn from Duskweaver's mane. Offer it at the Fungal Ring in the Shadow Woods to wake the Mycelium King.",
            ItemCategory::Special, 10);
        set(ItemId::SunscarRelic, "sunscar_relic", "Sunscar Relic", "An amber sun seal. Offer it at the Ancient Altar in the Golden Dunes to awaken Thorn Colossus.", ItemCategory::Special, 10);
        set(ItemId::SubBossCore, "sub_boss_core", "Sub Boss Core", "A dense elemental core recovered from a lesser biome guardian.", ItemCategory::Special, 99);
        set(ItemId::DuckFeedBoots, "duckfeed_boots", "DuckFeed Boots",
            "Webbed boots: walk on water as fast as on land. Equip them in the Player Equipments tab.", ItemCategory::Equipment, 1);
        t[static_cast<std::size_t>(ItemId::DuckFeedBoots)].gearSlot = static_cast<int>(GearSlot::Boots);
        set(ItemId::PetFloat, "pet_float", "Pet Float",
            "A float ring for your pet: it swims on water. Equip it in the Pet Equipments tab.", ItemCategory::Equipment, 1);
        t[static_cast<std::size_t>(ItemId::PetFloat)].gearSlot = static_cast<int>(PetGearSlot::Accessory);
        t[static_cast<std::size_t>(ItemId::PetFloat)].petGear = true;
        set(ItemId::Saddle, "saddle", "Saddle",
            "A riding saddle for a Mythical pet. Equip it in the Pet Equipments tab, then press Left Ctrl near your pet to ride "
            "(Left Ctrl again to get off; hold Shift to gallop). While riding, any hit hurts both of you.",
            ItemCategory::Equipment, 1);
        t[static_cast<std::size_t>(ItemId::Saddle)].gearSlot = static_cast<int>(PetGearSlot::Saddle);
        t[static_cast<std::size_t>(ItemId::Saddle)].petGear = true;
        set(ItemId::SerpentFang, "serpent_fang", "Serpent Fang",
            "A sword carved from a sea serpent's fang. Hits rot the wound: the target heals 70% less for 5 s. Counters the sea bosses.",
            ItemCategory::Weapon, 1, 0, true);
        set(ItemId::ExecutionCleaver, "execution_cleaver", "Execution Cleaver",
            "A heavy war cleaver: hits harder than a sword but swings slower. Each hit crushes 10% of the target's armor "
            "(up to 6 stacks, 60%) and hits harder against shields. Counters the Thorn Colossus.",
            ItemCategory::Weapon, 1, 0, true);
        set(ItemId::AbyssalConch, "abyssal_conch", "Abyssal Conch", "A deep-sea conch that hums with the tide. Blow it at the Tidal Altar on the Azure Coast to call the Abyssal Kraken.",
            ItemCategory::Special, 10);
        set(ItemId::InfernoHeart, "inferno_heart", "Inferno Heart",
            "A molten heart still beating inside its obsidian shell, torn from Cindermaw. Offer it at the Inferno Altar in the Inferno Highlands (player level 40+) to call the Infernal Dragon.",
            ItemCategory::Special, 10);
        set(ItemId::FireShard, "fire_shard", "Fire Shard", "An Elemental Shard attuned with Ember. Buys a Fire pet at the Advanced Pet Shop.", ItemCategory::Special, 99);
        set(ItemId::IceShard, "ice_shard", "Ice Shard", "An Elemental Shard attuned with Frost Berries. Buys an Ice pet at the Advanced Pet Shop.", ItemCategory::Special, 99);
        set(ItemId::WaterShard, "water_shard", "Water Shard", "An Elemental Shard attuned with Shells. Buys a Water pet at the Advanced Pet Shop.", ItemCategory::Special, 99);
        set(ItemId::EarthShard, "earth_shard", "Earth Shard", "An Elemental Shard attuned with Stone. Buys an Earth pet at the Advanced Pet Shop.", ItemCategory::Special, 99);
        set(ItemId::LightningShard, "lightning_shard", "Lightning Shard", "An Elemental Shard attuned with Feathers. Buys a Lightning pet at the Advanced Pet Shop.", ItemCategory::Special, 99);
        set(ItemId::CelestialShard, "celestial_shard", "Celestial Shard",
            "A prismatic sliver of a Celestial's body, still faintly humming. Dropped by Celestials woken from biome crystals.",
            ItemCategory::Material, 99);
        set(ItemId::ElementalCore, "elemental_core", "Elemental Core",
            "The glowing heart-gem of a Celestial. Larger crystals wake Celestials whose cores survive more often.",
            ItemCategory::Material, 99);
        set(ItemId::CrystalEssence, "crystal_essence", "Crystal Essence",
            "Starlight distilled from an Ancient Crystal. Only the Ancient Celestials leave it behind, and rarely.",
            ItemCategory::Special, 20);
        set(ItemId::GuardianEmblem, "guardian_emblem", "Guardian Emblem",
            "A royal seal carried by the biome guardians. Every Sub-Boss drops one; Elite beasts rarely. Needed for the Guardian Chestplate.",
            ItemCategory::Special, 20);
        // The five armour sets (core/Armor.h holds their numbers).
        for (int s = 1; s <= kArmorSetCount; ++s) {
            const ArmorSet as = static_cast<ArmorSet>(s);
            for (GearSlot slot : kArmorSlots) {
                const ItemId id = ArmorItem(as, slot);
                const ArmorPiece p = ArmorPieceOf(id);
                const std::string part = slot == GearSlot::Helmet ? "Helmet" : slot == GearSlot::Chestplate ? "Chestplate"
                                         : slot == GearSlot::Pants ? "Pants" : "Boots";
                std::string key = std::string(ArmorSetShort(as)) + "_" + part;
                for (char& ch : key) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                ItemInfo& i = t[static_cast<std::size_t>(id)];
                i.key = key;
                i.name = std::string(ArmorSetShort(as)) + " " + part;
                i.description = std::string(ArmorSetName(as)) + ": Armor +" + std::to_string(p.armor) + ", Max HP +" +
                                std::to_string(p.hp) + ". Wear it in the Player Equipments tab (Tab).";
                i.category = ItemCategory::Equipment;
                i.stack = 1;
                i.gearSlot = static_cast<int>(slot);
            }
        }
        // Weapon Expansion (2026-12-15): numbers and texts in core/Weapons.cpp.
        for (int w = 1; w <= kWeaponCount; ++w) {
            const WeaponDef& d = GetWeaponDef(static_cast<WeaponKind>(w));
            std::string key = d.name;
            for (char& ch : key) ch = ch == ' ' ? '_' : static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            ItemInfo& i = t[static_cast<std::size_t>(d.item)];
            i.key = key;
            i.name = d.name;
            i.description = d.description;
            i.category = ItemCategory::Weapon;
            i.stack = 1;
        }
        set(ItemId::PoisonShard, "poison_shard", "Poison Shard", "An Elemental Shard attuned with Silk. Buys a Poison pet at the Advanced Pet Shop.", ItemCategory::Special, 99);
        return t;
    }();
    return table;
}

int CategoryOrder(ItemCategory c) {
    switch (c) {
        case ItemCategory::Weapon: return 0;
        case ItemCategory::Tool: return 1;
        case ItemCategory::Consumable: return 2;
        case ItemCategory::Resource: return 3;
        case ItemCategory::Material: return 4;
        case ItemCategory::Equipment: return 5;
        case ItemCategory::Special: return 6;
    }
    return 7;
}

}  // namespace

const char* ItemCategoryName(ItemCategory category) {
    switch (category) {
        case ItemCategory::Tool: return "Tool";
        case ItemCategory::Weapon: return "Weapon";
        case ItemCategory::Consumable: return "Food";
        case ItemCategory::Resource: return "Resource";
        case ItemCategory::Material: return "Material";
        case ItemCategory::Special: return "Special";
        case ItemCategory::Equipment: return "Equipment";
    }
    return "";
}

const char* GearSlotName(GearSlot slot) {
    switch (slot) {
        case GearSlot::Helmet: return "Helmet";
        case GearSlot::Chestplate: return "Chestplate";
        case GearSlot::Pants: return "Pants";
        case GearSlot::Boots: return "Boots";
        case GearSlot::Accessory: return "Accessory";
        case GearSlot::Count: break;
    }
    return "";
}

const char* PetGearSlotName(PetGearSlot slot) {
    switch (slot) {
        case PetGearSlot::Armor: return "Armor";
        case PetGearSlot::Collar: return "Collar";
        case PetGearSlot::Accessory: return "Accessory";
        case PetGearSlot::Saddle: return "Saddle";
        case PetGearSlot::Count: break;
    }
    return "";
}

const ItemInfo& GetItemInfo(ItemId id) {
    const std::size_t i = static_cast<std::size_t>(id) < static_cast<std::size_t>(kItemCount) ? static_cast<std::size_t>(id) : 0;
    return Table()[i];
}

ItemInfo& MutableItemInfo(ItemId id) {
    const std::size_t i = static_cast<std::size_t>(id) < static_cast<std::size_t>(kItemCount) ? static_cast<std::size_t>(id) : 0;
    return Table()[i];
}

ItemId ItemFromKey(const std::string& key) {
    for (int i = 1; i < kItemCount; ++i) {
        if (Table()[static_cast<std::size_t>(i)].key == key) return static_cast<ItemId>(i);
    }
    return ItemId::None;
}

bool LoadItemTable(const std::string& path, std::string* error) {
    using json = nlohmann::json;
    std::string text;
    if (!files::ReadText(path, text)) {
        if (error != nullptr) *error = "Could not open " + path;
        return false;
    }
    json root;
    try {
        root = json::parse(text);
    } catch (const json::exception& e) {
        if (error != nullptr) *error = path + ": " + e.what();
        return false;
    }
    if (!root.contains("items") || !root.at("items").is_array()) return false;
    for (const json& n : root.at("items")) {
        if (!n.contains("id") || !n.at("id").is_string()) continue;
        const ItemId id = ItemFromKey(n.at("id").get<std::string>());
        if (id == ItemId::None) continue;  // unknown ids are ignored (code decides which items exist)
        ItemInfo& info = MutableItemInfo(id);
        if (n.contains("name") && n.at("name").is_string()) info.name = n.at("name").get<std::string>();
        if (n.contains("description") && n.at("description").is_string()) info.description = n.at("description").get<std::string>();
        if (n.contains("stack") && n.at("stack").is_number_integer()) info.stack = std::clamp(n.at("stack").get<int>(), 1, 9999);
    }
    return true;
}

// ---------------------------------------------------------------------------------------------
// Inventory
// ---------------------------------------------------------------------------------------------
int Inventory::Count(ItemId id) const {
    int n = 0;
    for (const ItemStack& s : slots_) n += (s.id == id && s.count > 0) ? s.count : 0;
    return n;
}

int Inventory::FreeSlot(bool hotbarFirst) const {
    if (hotbarFirst) {
        // Hotbar slots 7-8 and 3 first (0-2 and 4-6 are home slots of starter items, kept free if possible).
        for (int i : {7, 8, 3}) {
            if (slots_[static_cast<std::size_t>(i)].Empty()) return i;
        }
        for (int i = kHotbar; i < kSlots; ++i) {
            if (slots_[static_cast<std::size_t>(i)].Empty()) return i;
        }
        for (int i = 0; i < kHotbar; ++i) {
            if (slots_[static_cast<std::size_t>(i)].Empty()) return i;
        }
        return -1;
    }
    for (int i = kHotbar; i < kSlots; ++i) {
        if (slots_[static_cast<std::size_t>(i)].Empty()) return i;
    }
    for (int i : {7, 8, 3, 6, 4, 5, 2, 1, 0}) {
        if (slots_[static_cast<std::size_t>(i)].Empty()) return i;
    }
    return -1;
}

int Inventory::Add(ItemId id, int amount) {
    if (id == ItemId::None || amount <= 0) return 0;
    const ItemInfo& info = GetItemInfo(id);
    const int stack = std::max(1, info.stack);
    // 1) top up existing stacks (hotbar first, so food keeps landing in the hand slot)
    for (ItemStack& s : slots_) {
        if (amount <= 0) break;
        if (s.id != id || s.count <= 0 || s.count >= stack) continue;
        const int take = std::min(amount, stack - s.count);
        s.count += take;
        amount -= take;
    }
    // 2) the item's home slot, 3) free slots
    while (amount > 0) {
        int slot = -1;
        if (info.homeSlot >= 0 && slots_[static_cast<std::size_t>(info.homeSlot)].Empty()) slot = info.homeSlot;
        if (slot < 0) slot = FreeSlot(info.hotbarFirst);
        if (slot < 0) break;
        ItemStack& s = slots_[static_cast<std::size_t>(slot)];
        s.id = id;
        s.count = std::min(amount, stack);
        amount -= s.count;
    }
    return amount;
}

int Inventory::SpaceFor(ItemId id) const {
    if (id == ItemId::None) return 0;
    const int stack = std::max(1, GetItemInfo(id).stack);
    int space = 0;
    for (const ItemStack& s : slots_) {
        if (s.Empty()) space += stack;
        else if (s.id == id) space += std::max(0, stack - s.count);
    }
    return space;
}

int Inventory::Remove(ItemId id, int amount, int fromSlot) {
    int removed = 0;
    if (fromSlot >= 0 && fromSlot < kSlots) {
        ItemStack& s = slots_[static_cast<std::size_t>(fromSlot)];
        if (s.id == id && s.count > 0) {
            removed = std::min(amount, s.count);
            s.count -= removed;
            if (s.count <= 0) s = ItemStack{};
        }
    }
    for (int i = kSlots - 1; i >= 0 && removed < amount; --i) {
        ItemStack& s = slots_[static_cast<std::size_t>(i)];
        if (s.id != id || s.count <= 0) continue;
        const int take = std::min(amount - removed, s.count);
        s.count -= take;
        removed += take;
        if (s.count <= 0) s = ItemStack{};
    }
    return removed;
}

void Inventory::Set(ItemId id, int amount) {
    Remove(id, Count(id));
    Add(id, amount);
}

void Inventory::Clear() {
    slots_.fill(ItemStack{});
    gear.fill(ItemId::None);
    gold = 0;
}

bool Inventory::Full() const {
    for (const ItemStack& s : slots_) {
        if (s.Empty()) return false;
    }
    return true;
}

void Inventory::Move(int from, int to) {
    items::MoveSlot(slots_.data(), kSlots, from, slots_.data(), kSlots, to);
}

bool Inventory::QuickMove(int from) {
    if (from < 0 || from >= kSlots) return false;
    const bool toHotbar = !IsHotbar(from);
    return items::QuickTransferTo(slots_.data(), kSlots, from, slots_.data(), toHotbar ? 0 : kHotbar,
                                  toHotbar ? kHotbar : kSlots);
}

int Inventory::Split(int from) {
    const int firstBegin = IsHotbar(from) ? 0 : kHotbar;
    const int firstEnd = IsHotbar(from) ? kHotbar : kSlots;
    const int secondBegin = IsHotbar(from) ? kHotbar : 0;
    const int secondEnd = IsHotbar(from) ? kSlots : kHotbar;
    return items::SplitSlot(slots_.data(), kSlots, from, firstBegin, firstEnd, secondBegin, secondEnd);
}

void Inventory::SortBackpack() { items::SortSlotRange(slots_.data(), kHotbar, kSlots); }

namespace items {

void MoveSlot(ItemStack* fromSlots, int fromCount, int from, ItemStack* toSlots, int toCount, int to) {
    if (fromSlots == nullptr || toSlots == nullptr) return;
    if (from < 0 || from >= fromCount || to < 0 || to >= toCount) return;
    if (fromSlots == toSlots && from == to) return;
    ItemStack& a = fromSlots[from];
    ItemStack& b = toSlots[to];
    if (a.Empty()) return;
    if (b.id == a.id && !b.Empty()) {
        const int stack = std::max(1, GetItemInfo(a.id).stack);
        const int take = std::min(a.count, stack - b.count);
        if (take > 0) {
            b.count += take;
            a.count -= take;
            if (a.count <= 0) a = ItemStack{};
            return;
        }
    }
    std::swap(a, b);
}

bool QuickTransferTo(ItemStack* fromSlots, int fromCount, int from, ItemStack* toSlots, int toBegin, int toEnd) {
    if (fromSlots == nullptr || toSlots == nullptr || from < 0 || from >= fromCount || toBegin >= toEnd) return false;
    ItemStack& a = fromSlots[from];
    if (a.Empty()) return false;
    const int stack = std::max(1, GetItemInfo(a.id).stack);
    const int before = a.count;
    for (int i = toBegin; i < toEnd && a.count > 0; ++i) {
        ItemStack& b = toSlots[i];
        if (b.id != a.id || b.Empty() || b.count >= stack) continue;
        const int take = std::min(a.count, stack - b.count);
        b.count += take;
        a.count -= take;
    }
    for (int i = toBegin; i < toEnd && a.count > 0; ++i) {
        ItemStack& b = toSlots[i];
        if (!b.Empty()) continue;
        const int put = std::min(a.count, stack);
        b.id = a.id;
        b.count = put;
        a.count -= put;
    }
    const bool moved = a.count <= 0 || a.count != before;
    if (a.count <= 0) a = ItemStack{};
    return moved;
}

int SplitSlot(ItemStack* slots, int count, int from, int firstBegin, int firstEnd, int secondBegin, int secondEnd) {
    if (slots == nullptr || from < 0 || from >= count) return -1;
    ItemStack& a = slots[from];
    if (a.Empty() || a.count < 2) return -1;
    auto freeIn = [&](int begin, int end) {
        for (int i = std::max(0, begin); i < std::min(count, end); ++i) {
            if (slots[i].Empty()) return i;
        }
        return -1;
    };
    int to = freeIn(firstBegin, firstEnd);
    if (to < 0) to = freeIn(secondBegin, secondEnd);
    if (to < 0) return -1;
    const int half = a.count / 2;
    slots[to] = ItemStack{a.id, half};
    a.count -= half;
    return to;
}

void SortSlotRange(ItemStack* slots, int begin, int end) {
    if (slots == nullptr || begin >= end) return;
    std::array<int, kItemCount> totals{};
    for (int i = begin; i < end; ++i) {
        ItemStack& s = slots[i];
        if (!s.Empty()) totals[static_cast<std::size_t>(s.id)] += s.count;
        s = ItemStack{};
    }
    std::vector<ItemId> order;
    for (int i = 1; i < kItemCount; ++i) {
        if (totals[static_cast<std::size_t>(i)] > 0) order.push_back(static_cast<ItemId>(i));
    }
    std::stable_sort(order.begin(), order.end(), [](ItemId a, ItemId b) {
        const int ca = CategoryOrder(GetItemInfo(a).category), cb = CategoryOrder(GetItemInfo(b).category);
        return ca != cb ? ca < cb : static_cast<int>(a) < static_cast<int>(b);
    });
    int slot = begin;
    for (ItemId id : order) {
        int left = totals[static_cast<std::size_t>(id)];
        const int stack = std::max(1, GetItemInfo(id).stack);
        while (left > 0 && slot < end) {
            ItemStack& s = slots[slot++];
            s.id = id;
            s.count = std::min(left, stack);
            left -= s.count;
        }
    }
}

}  // namespace items

}  // namespace elymon
