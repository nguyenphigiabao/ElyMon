// Phase 4F - Pet Collection & Swap (docs/PET_COLLECTION_DESIGN.md): the per-pet records, the swap itself
// and the Mythical unlock. One instance per pet, one active pet; the active pet lives in `pet_`, the others
// only as records whose skill cooldowns and knock-out timers keep running with the game time.
#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/Palette.h"
#include "systems/BeastVfx.h"
#include "systems/MythicVfx.h"
#include "systems/ElementVfx.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

namespace {
constexpr Color kGoodText{255, 246, 226, 255};
constexpr float kRecallSeconds = 0.5f;  // the old pet's motes reach the player
}  // namespace

GameSession::OwnedPetRecord* GameSession::FindRecord(const std::string& petId) const {
    for (OwnedPetRecord& r : petCollection_) {
        if (r.id == petId) return &r;
    }
    return nullptr;
}

const GameSession::OwnedPetRecord* GameSession::PetRecord(const std::string& petId) const {
    SyncActivePetToCollection();
    return FindRecord(petId);
}

void GameSession::SyncActivePetToCollection() const {
    if (!pet_.Valid() || pet_.Data() == nullptr) return;
    OwnedPetRecord* found = FindRecord(pet_.Data()->id);
    if (found == nullptr) {
        petCollection_.push_back(OwnedPetRecord{});
        found = &petCollection_.back();
        found->id = pet_.Data()->id;
        found->origin = petCollection_.size() == 1 ? PetOrigin::Starter : PetOrigin::Tamed;
    }
    found->level = pet_.Level();
    found->experience = pet_.Experience();
    found->hp = pet_.Hp();
    for (int i = 0; i < kSkillSlotCount; ++i) {
        found->ranks[static_cast<std::size_t>(i)] = pet_.SkillRank(static_cast<SkillSlot>(i));
    }
    found->knockedOutFor = pet_.IsKnockedOut() ? std::max(0.05f, pet_.respawnTimer) : 0.0f;
    found->cooldowns = pet_.Cooldowns();
    found->cooldownTotals = pet_.CooldownTotals();
    if (pet_.Charging()) {
        // The Ultimate has not fired yet (saved mid-charge, or knocked out on this very frame): it counts
        // as interrupted, with the same cost as in SkillSystem::UpdateCharge.
        const std::size_t slot = static_cast<std::size_t>(pet_.chargeSlot);
        found->cooldowns[slot] = pet_.IsKnockedOut() ? 0.0f : kChargeCancelCooldown;
        found->cooldownTotals[slot] = std::max(0.01f, found->cooldowns[slot]);
    }
    if (pet_.Data()->IsMythicalForm()) found->evolution = EvolutionStage::Mythical;
    else if (found->level >= config_.pets.awakenedLevel) found->evolution = EvolutionStage::Awakened;
}

bool GameSession::IsActivePetSpecies(const std::string& petId) const {
    return pet_.Valid() && pet_.Data() != nullptr && pet_.Data()->id == petId;
}

GameSession::MythicPicks GameSession::MythicalPicks(Element base) const {
    MythicPicks out;
    if (petDb_ == nullptr) return out;
    SyncActivePetToCollection();
    std::vector<const OwnedPetRecord*> bases;
    for (const OwnedPetRecord& r : petCollection_) {
        const PetData* data = petDb_->Pet(r.id);
        if (data == nullptr || petDb_->BaseElement(*data) != base) continue;
        if (data->IsMythicalForm()) ++out.owned;
        else bases.push_back(&r);
    }
    std::stable_sort(bases.begin(), bases.end(), [](const OwnedPetRecord* a, const OwnedPetRecord* b) { return a->level > b->level; });
    int earned = 0;
    for (const OwnedPetRecord* r : bases) earned += r->level >= MythicalLevel() ? 1 : 0;
    const int all = static_cast<int>(petDb_->MythicalsOf(base).size());
    out.ready = std::max(0, std::min(earned, all) - out.owned);
    if (static_cast<std::size_t>(out.owned) < bases.size()) {
        const OwnedPetRecord& next = *bases[static_cast<std::size_t>(out.owned)];
        out.nextPet = next.id;
        out.nextLevel = next.level;
    }
    return out;
}

bool GameSession::UnlockMythical(const std::string& petId, World& world) {
    const PetData* form = petDb_ != nullptr ? petDb_->Pet(petId) : nullptr;
    if (dead_ || form == nullptr || !form->IsMythicalForm() || OwnsPetSpecies(petId)) return false;
    if (MythicalPicks(petDb_->BaseElement(*form)).ready <= 0) return false;
    OwnPet(petId, MythicalLevel(), true);
    const float swapWait = std::exchange(switchCooldown_, 0.0f);  // its first arrival does not wait for the swap timer
    if (EquipPet(petId, world) == PetSwapBlock::None) {
        const vfx::BeastSignature signature(form->id);
        vfx::MythicEvolution(effects_, form->element, pet_.position, pet_.Radius() * palette::kPetVisualScale * form->artScale);
        effects_.Text({pet_.position.x, pet_.position.y - 150.0f}, "MYTHICAL AWAKENING!", Color{255, 170, 60, 255}, 34.0f, 2.6f);
    } else {
        switchCooldown_ = swapWait;
        notifications_.Push(form->name + " joined your collection! Press P to equip it.", Color{255, 190, 90, 255}, 5.0f);
    }
    AnnounceEntries({form->name});
    return true;
}

Pet GameSession::BuildPet(const OwnedPetRecord& record) const {
    Pet pet;
    const PetData* data = petDb_ != nullptr ? petDb_->Pet(record.id) : nullptr;
    if (data == nullptr) return pet;
    pet.Init(data, config_.pets, record.level);
    pet.RestoreProgress(record.experience, record.ranks, record.hp, record.knockedOutFor);
    pet.RestoreCooldowns(record.cooldowns, record.cooldownTotals);
    return pet;
}

PetSwapBlock GameSession::CanEquipPet(const std::string& petId) const {
    if (dead_) return PetSwapBlock::PlayerDead;
    const OwnedPetRecord* record = FindRecord(petId);
    if (IsActivePetSpecies(petId)) return PetSwapBlock::AlreadyActive;
    const PetData* data = petDb_ != nullptr ? petDb_->Pet(petId) : nullptr;
    if (record == nullptr && data != nullptr && data->IsMythicalForm()) return PetSwapBlock::MythicLocked;
    if (record == nullptr || data == nullptr) return PetSwapBlock::NotOwned;
    if (record->knockedOutFor > 0.0f) return PetSwapBlock::KnockedOut;
    if (switchCooldown_ > 0.0f) return PetSwapBlock::Cooldown;
    if (pet_.Valid() && !pet_.IsKnockedOut() &&
        (pet_.Charging() || pet_.castTimer > 0.0f || pet_.state == PetState::Casting || pet_.dashing)) {
        return PetSwapBlock::Busy;
    }
    return PetSwapBlock::None;
}

std::string GameSession::PetSwapMessage(PetSwapBlock block, const std::string& petId) const {
    const PetData* data = petDb_ != nullptr ? petDb_->Pet(petId) : nullptr;
    const std::string name = data != nullptr ? data->name : std::string("This pet");
    const std::string active = pet_.Valid() ? pet_.Data()->name : std::string("Your pet");
    switch (block) {
        case PetSwapBlock::None: return {};
        case PetSwapBlock::PlayerDead: return "You cannot swap pets while you are down.";
        case PetSwapBlock::NotOwned: return "You have not tamed this spirit yet.";
        case PetSwapBlock::MythicLocked: {
            if (data == nullptr) return {};
            const Element base = petDb_->BaseElement(*data);
            const MythicPicks picks = MythicalPicks(base);
            if (picks.ready > 0) return std::string("You can unlock ") + name + " now.";
            return std::string("Raise ") + (picks.owned > 0 ? "another " : "any ") + ElementName(base) + " pet to Lv " +
                   std::to_string(MythicalLevel()) + " to unlock " + name + ".";
        }
        case PetSwapBlock::AlreadyActive: return name + " is already by your side.";
        case PetSwapBlock::KnockedOut: {
            const OwnedPetRecord* r = FindRecord(petId);
            const int s = r != nullptr ? static_cast<int>(std::ceil(r->knockedOutFor)) : 0;
            return name + " is knocked out. It recovers in " + std::to_string(s) + " s.";
        }
        case PetSwapBlock::Cooldown:
            return "Pet swap is ready in " + std::to_string(static_cast<int>(std::ceil(switchCooldown_))) + " s.";
        case PetSwapBlock::Busy:
            return pet_.Charging() ? active + " is charging its Ultimate."
                                   : (pet_.dashing ? active + " is dashing." : active + " is casting a skill.");
    }
    return {};
}

Vector2 GameSession::FindPetSpot(float radius, const World& world) {
    // Beside the player first, then around them, then a little further out.
    const Vector2 c = player_.Position();
    const float base = player_.Radius() + radius + 24.0f;
    for (const float distance : {base, base * 1.35f, base * 1.8f}) {
        for (int i = 0; i < 12; ++i) {
            const float step = static_cast<float>((i + 1) / 2) * (i % 2 == 0 ? 1.0f : -1.0f);
            const float angle = player_.Facing() + kPi * 0.5f + step * (kTau / 12.0f);
            const Vector2 p = Add(c, Scale(FromAngle(angle), distance));
            if (collision_.Overlaps(world, p, radius)) continue;
            // Nothing solid between the player and the spot (a wall, a trunk, deep water).
            if (collision_.Overlaps(world, Lerp(c, p, 0.5f), radius * 0.5f)) continue;
            return p;
        }
    }
    Vector2 p = Add(c, Scale(FromAngle(player_.Facing() + kPi), base));
    collision_.ResolveCircle(world, p, radius, 8, CollisionSystem::Mode::Walker);
    return p;
}

PetSwapBlock GameSession::EquipPet(const std::string& petId, World& world, bool force) {
    const PetSwapBlock block = force ? PetSwapBlock::None : CanEquipPet(petId);
    if (block != PetSwapBlock::None) return block;  // a refused command changes nothing

    SyncActivePetToCollection();  // the old pet's progress, HP, cooldowns and KO timer
    const OwnedPetRecord record = *FindRecord(petId);
    Pet next = BuildPet(record);

    // --- Recall the old pet ---
    const bool hadPet = pet_.Valid();
    if (hadPet) {
        const Element element = pet_.Data()->element;
        StatusEffects& st = player_.Status();
        // Its passive aura ends with it (skill shields and buffs run out by themselves).
        for (const StatusType type : {StatusType::Regeneration, StatusType::Fortify, StatusType::Haste}) {
            const StatusEffect* e = st.Find(type);
            if (e != nullptr && e->owner == pet_.Tag() && e->remaining <= kPassiveAuraSeconds) st.Remove(type);
        }
        // Apples on their way to it come back: they were not eaten.
        const int apples = combat_.CancelPetApples();
        if (apples > 0) GiveItem(ItemId::Apple, apples, player_.Position(), false);
        petSwap_ = PetSwapVisual{};
        if (!pet_.IsKnockedOut()) {
            petSwap_.petId = pet_.Data()->id;
            petSwap_.element = element;
            petSwap_.from = pet_.position;
            petSwap_.facing = pet_.facing;
            petSwap_.duration = kRecallSeconds;
            vfx::PetRecall(effects_, element, pet_.position, pet_.Radius());
        }
    }

    // --- Bring in the new one ---
    next.position = FindPetSpot(next.Radius(), world);
    next.facing = player_.Facing();
    next.emergeTimer = Pet::kEmergeSeconds;
    pet_ = next;
    units_.SetActivePet(pet_.Tag());  // kills and assists count for this pet from now on
    lastPetSupport_ = -1000.0f;
    elementPetBuff_ = false;
    elementPlayerBuff_ = false;
    waterRegenFx_ = 0.0f;
    CancelAim();
    petController_.ClearMarker();
    vfx::PetSummon(effects_, pet_.Data()->element, pet_.position, pet_.Radius());
    switchCooldown_ = kPetSwitchCooldown;
    notifications_.Push(pet_.Data()->name + " joins you!", kGoodText, 2.5f);
    return PetSwapBlock::None;
}

void GameSession::UpdateReservePets(float dt) {
    switchCooldown_ = std::max(0.0f, switchCooldown_ - dt);
    for (OwnedPetRecord& r : petCollection_) {
        if (IsActivePetSpecies(r.id)) continue;  // the active pet runs its own timers
        for (float& c : r.cooldowns) c = std::max(0.0f, c - dt);
        if (r.knockedOutFor <= 0.0f) continue;  // no HP regeneration in reserve
        r.knockedOutFor = std::max(0.0f, r.knockedOutFor - dt);
        if (r.knockedOutFor > 0.0f) continue;
        Pet revived = BuildPet(r);
        r.hp = revived.MaxHp();  // same rule as an active pet: back with full HP
        if (revived.Valid()) notifications_.Push(revived.Data()->name + " has recovered and can be equipped.", kGoodText, 3.0f);
    }
    if (!petSwap_.petId.empty()) {
        petSwap_.timer += dt;
        const float t = Clamp(petSwap_.timer / petSwap_.duration, 0.0f, 1.0f);
        vfx::PetRecallTrail(effects_, petSwap_.element, Lerp(petSwap_.from, player_.Position(), t * t), dt, petSwap_.fxAccum);
        if (petSwap_.timer >= petSwap_.duration) petSwap_.petId.clear();
    }
}

void GameSession::DevOwnAllPets() {
    if (petDb_ == nullptr) return;
    for (const PetData& p : petDb_->Pets()) {
        OwnPet(p.id, 40, true);
    }
}

void GameSession::DevSwapPet(const std::string& petId, World& world) {
    const PetData* want = petDb_ != nullptr ? petDb_->Pet(petId) : nullptr;
    if (want == nullptr || dead_ || IsActivePetSpecies(petId)) return;
    OwnPet(petId, 40, true);
    FindRecord(petId)->knockedOutFor = 0.0f;
    if (EquipPet(petId, world, true) != PetSwapBlock::None) return;
    switchCooldown_ = 0.0f;
    pet_.Heal(pet_.MaxHp());
}

void GameSession::OwnPet(const std::string& petId, int level, bool allRanks) {
    if (petDb_ == nullptr || petDb_->Pet(petId) == nullptr || OwnsPetSpecies(petId)) return;
    OwnedPetRecord r;
    r.id = petId;
    r.level = level;
    if (petDb_->Pet(petId)->IsMythicalForm()) r.evolution = EvolutionStage::Mythical;
    r.origin = PetOrigin::Tamed;
    Pet pet;
    pet.Init(petDb_->Pet(petId), config_.pets, level);
    for (bool any = allRanks; any;) {  // spend every point, Q/E/F/R in turn
        any = false;
        for (int i = 0; i < kSkillSlotCount; ++i) any = pet.Upgrade(static_cast<SkillSlot>(i)) || any;
    }
    for (int i = 0; i < kSkillSlotCount; ++i) r.ranks[static_cast<std::size_t>(i)] = pet.SkillRank(static_cast<SkillSlot>(i));
    r.hp = pet.MaxHp();
    petCollection_.push_back(r);
}

}  // namespace elymon
