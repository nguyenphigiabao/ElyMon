// Base Pet Expansion - Advanced Pet Shop (docs/BASE_PETS_DESIGN.md). Each element's page opens for good
// once any pet of that element reaches Lv 25; a page sells that element's Base Pets for Gold plus one
// attuned element shard. The purchase is checked, paid once and recorded like a tamed pet.
#include <algorithm>
#include <cctype>
#include <string>

#include "core/GameSession.h"
#include "systems/CombatSystem.h"
#include "world/World.h"

namespace elymon {

namespace {
constexpr Color kShopText{255, 226, 140, 255};

int ElementBit(Element e) {
    const int i = static_cast<int>(e);
    return i >= 0 && i < 6 ? i : -1;
}

std::string Upper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}
}  // namespace

bool GameSession::PetShopUnlocked(Element element) const {
    const int bit = ElementBit(element);
    return bit >= 0 && ((petShopUnlocked_ >> bit) & 1u) != 0;
}

void GameSession::CheckPetShopUnlocks(bool announce) {
    if (petDb_ == nullptr) return;
    SyncActivePetToCollection();
    for (const OwnedPetRecord& r : petCollection_) {
        const PetData* data = petDb_->Pet(r.id);
        if (data == nullptr || r.level < kPetShopUnlockLevel) continue;
        const int bit = ElementBit(data->element);
        if (bit < 0 || ((petShopUnlocked_ >> bit) & 1u) != 0) continue;
        petShopUnlocked_ |= 1u << bit;
        if (!announce) continue;
        const std::string element = ElementName(data->element);
        notifications_.Push("Advanced Pet Shop: " + element + " pets unlocked! Visit the Shop (Pets tab).", kShopText, 6.0f);
        const Vector2 p = player_.Position();
        effects_.Text({p.x, p.y - 118.0f}, Upper(element) + " PETS UNLOCKED", CombatSystem::ElementColor(data->element), 24.0f, 2.0f);
        PlaySfx("tame/milestone", p, SoundPriority::Ui, 0.8f, 0.2f);
    }
}

PetBuyResult GameSession::CheckBuyPet(const std::string& petId) const {
    const PetData* data = petDb_ != nullptr ? petDb_->Pet(petId) : nullptr;
    if (data == nullptr || data->shopPrice <= 0) return PetBuyResult::NotForSale;
    if (OwnsPetSpecies(petId)) return PetBuyResult::Owned;
    if (!PetShopUnlocked(data->element)) return PetBuyResult::Locked;
    const Inventory& items = player_.Items();
    if (items.gold < data->shopPrice) return PetBuyResult::NoGold;
    const ItemId shard = ItemFromKey(data->shopItem);
    if (shard != ItemId::None && !items.Has(shard, 1)) return PetBuyResult::NoItem;
    return PetBuyResult::Success;
}

std::string GameSession::PetBuyMessage(PetBuyResult result, const std::string& petId) const {
    const PetData* data = petDb_ != nullptr ? petDb_->Pet(petId) : nullptr;
    const std::string name = data != nullptr ? data->name : petId;
    const std::string element = data != nullptr ? ElementName(data->element) : "";
    const ItemId shard = data != nullptr ? ItemFromKey(data->shopItem) : ItemId::None;
    switch (result) {
        case PetBuyResult::Success: return name + " is ready to join you at Lv " + std::to_string(kShopPetLevel) + ".";
        case PetBuyResult::NotForSale: return name + " is not sold here.";
        case PetBuyResult::Locked: return "Locked: raise any " + element + " pet to Lv " + std::to_string(kPetShopUnlockLevel) + ".";
        case PetBuyResult::Owned: return "You already own " + name + ".";
        case PetBuyResult::NoGold:
            return "Not enough Gold (" + std::to_string(player_.Items().gold) + " / " + std::to_string(data != nullptr ? data->shopPrice : 0) + ").";
        case PetBuyResult::NoItem:
            return "Needs 1 " + (shard != ItemId::None ? GetItemInfo(shard).name : std::string("element shard")) + " (craft it in the Shop).";
    }
    return {};
}

PetBuyResult GameSession::BuyPet(const std::string& petId, World& world) {
    const PetBuyResult check = CheckBuyPet(petId);
    if (check != PetBuyResult::Success) return check;
    const PetData* data = petDb_->Pet(petId);
    Inventory& items = player_.Items();
    const ItemId shard = ItemFromKey(data->shopItem);
    // Pay exactly once: both costs were checked above, nothing between can fail.
    items.gold -= data->shopPrice;
    if (shard != ItemId::None) items.Remove(shard, 1);
    RefreshHeld();

    Pet fresh;
    fresh.Init(data, config_.pets, kShopPetLevel);
    OwnedPetRecord rec;
    rec.id = data->id;
    rec.level = kShopPetLevel;
    rec.hp = fresh.MaxHp();
    rec.origin = PetOrigin::Purchased;
    petCollection_.push_back(rec);
    if (!pet_.Valid()) {
        pet_ = fresh;
        petController_.PlaceNear(pet_, player_, world);
        units_.SetActivePet(pet_.Tag());
    }
    notifications_.Push(data->name + " (Lv " + std::to_string(kShopPetLevel) + ") joined your collection! Press P to equip it.", kShopText, 5.0f);
    PlaySfx("tame/bond", player_.Position(), SoundPriority::Ui, 0.75f, 0.2f);
    return PetBuyResult::Success;
}

}  // namespace elymon
