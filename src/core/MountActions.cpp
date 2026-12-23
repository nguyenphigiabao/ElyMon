// Saddle (2026-12-19): riding a Mythical pet. Left Ctrl gets on (near the pet) and off; the rider moves at the
// mount's speed and footing (Mythicals cross water their own way), Shift gallops on the mount's stamina, and
// while riding the two share every hit.
#include <algorithm>
#include <cmath>

#include "core/Armor.h"
#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "systems/BossVfx.h"

namespace elymon {

using namespace elymon::math;

namespace {
constexpr float kGallopDrain = 4.0f;    // stamina per second: 25 s of galloping
constexpr float kGallopRefill = 55.0f;  // per second once it rests: full again in under 2 s
constexpr float kGallopRestDelay = 0.4f;
const Color kMountText{150, 230, 255, 255};
const Color kWarnText{255, 170, 120, 255};
}  // namespace

bool GameSession::CanRide() const {
    return pet_.Valid() && !pet_.IsKnockedOut() && pet_.Data()->IsMythicalForm() && PetWorn(PetGearSlot::Saddle) == ItemId::Saddle &&
           !player_.IsDead();
}

bool GameSession::ToggleMount() {
    if (mounted_) {
        mounted_ = false;
        mountGallop_ = false;
        // Step off beside the mount, on its left.
        const Vector2 side = FromAngle(pet_.facing - kPi * 0.5f);
        player_.SetPosition(Add(pet_.position, Scale(side, pet_.Radius() + player_.Radius() + 6.0f)));
        notifications_.Push("You get off " + pet_.Data()->name + ".", kMountText, 1.6f);
        PlaySfx("ui/equip", player_.Position(), SoundPriority::Ui, 0.6f, 0.0f, 0.8f);
        return true;
    }
    if (!pet_.Valid() || PetWorn(PetGearSlot::Saddle) != ItemId::Saddle) return false;  // Ctrl does nothing without a saddle
    if (!CanRide()) {
        Deny(pet_.IsKnockedOut() ? pet_.Data()->name + " is too hurt to carry you."
                                 : std::string("Only a Mythical pet can be ridden."), 1.6f);
        return false;
    }
    if (Length(Sub(pet_.position, player_.Position())) > kMountRange + pet_.Radius()) {
        Deny("Get closer to " + pet_.Data()->name + " to ride.", 1.4f);
        return false;
    }
    mounted_ = true;
    ShareMountDamage();  // fresh baseline: nothing before this counts
    player_.SetPosition(pet_.position);
    notifications_.Push("Riding " + pet_.Data()->name + "!  Shift: gallop   Left Ctrl: get off", kMountText, 2.6f);
    PlaySfx("ui/equip", pet_.position, SoundPriority::Ui, 0.7f, 0.0f, 1.15f);
    bossvfx::Dust(effects_, pet_.position, pet_.Radius(), 6);
    return true;
}

void GameSession::DevMount() {
    if (!pet_.Valid()) return;
    petGear_[static_cast<std::size_t>(PetGearSlot::Saddle)] = ItemId::Saddle;
    pet_.position = Add(player_.Position(), {60.0f, 0.0f});
    if (!mounted_) ToggleMount();
}

void GameSession::DevRideKit() {
    DevCelestialKit();  // Lv 50, hotbar 1-7 = the seven Shop weapons, 8 = Meat
    DevOwnAllPets();    // P swaps to any form at once
    Inventory& inv = player_.Items();
    inv.Slot(Inventory::kHotbar - 1) = ItemStack{ItemId::StarfallGlaive, 1};  // key 9 (owner 2026-12-22)
    int slot = Inventory::kHotbar;  // the backpack: the two other weapons, then the four sets not worn
    inv.Slot(slot++) = ItemStack{ItemId::SerpentFang, 1};
    inv.Slot(slot++) = ItemStack{ItemId::ExecutionCleaver, 1};
    for (ArmorSet set : {ArmorSet::Leather, ArmorSet::Knight, ArmorSet::Guardian, ArmorSet::Elemental})
        for (GearSlot g : kArmorSlots) inv.Slot(slot++) = ItemStack{ArmorItem(set, g), 1};
    DevWearArmor(ArmorSet::Celestial);
    petGear_[static_cast<std::size_t>(PetGearSlot::Saddle)] = ItemId::Saddle;
    SyncGear();
    RefreshHeld();
    player_.Heal(player_.MaxHp());
}

void GameSession::UpdateMount(float dt, FrameInput& input) {
    if (input.mountToggle) ToggleMount();
    if (!mounted_) rideTarget_ = false;
    if (mounted_ && !CanRide()) {  // knocked out, swapped, saddle taken off, player down
        mounted_ = false;
        mountGallop_ = false;
        if (pet_.Valid() && pet_.IsKnockedOut()) notifications_.Push("You are thrown off!", kWarnText, 2.0f);
    }
    // Riding is steered like a MOBA hero: right click (or hold it) sets where the mount goes, a right click on an
    // enemy also sends the pet at it. WASD still works and cancels the click target.
    if (mounted_ && aimingSlot_ < 0 && (input.commandPressed || input.commandHeld)) {
        const int unit = input.commandPressed ? units_.UnitAt(input.aimWorld, 26.0f) : -1;
        if (unit >= 0) petController_.CommandAttack(pet_, unit);
        rideTarget_ = true;
        rideGoal_ = input.aimWorld;
        rideStop_ = unit >= 0 ? pet_.AttackRange() * 0.8f + pet_.Radius() : 12.0f;
        if (input.commandPressed) effects_.Ring(input.aimWorld, 26.0f, unit >= 0 ? Color{255, 120, 100, 230} : Color{120, 255, 160, 230}, 0.4f);
        input.commandPressed = false;  // not a pet move order as well
    }
    if (mounted_ && Length(input.move) > 0.1f) rideTarget_ = false;
    if (mounted_ && rideTarget_) {
        const Vector2 to = Sub(rideGoal_, player_.Position());
        if (Length(to) <= rideStop_) rideTarget_ = false;
        else input.move = Normalize(to);
    }
    const bool moving = Length(input.move) > 0.1f;
    mountGallop_ = mounted_ && input.sprint && moving && mountStamina_ > 0.0f;
    if (mountGallop_) {
        mountStamina_ = std::max(0.0f, mountStamina_ - kGallopDrain * dt);
        mountRest_ = 0.0f;
    } else {
        mountRest_ += dt;
        if (mountRest_ >= kGallopRestDelay) mountStamina_ = std::min(kMountStaminaMax, mountStamina_ + kGallopRefill * dt);
    }
}

void GameSession::ShareMountDamage() {
    // Only real hits are shared: a pet swap (another pet, its own HP) or a Max HP change (armour off, evolution)
    // used to read as damage, so swapping mid-ride at sea took half the rider's HP (owner bug 2026-12-19).
    const bool sameBody = pet_.Valid() && pet_.Data() == mountPet_ && pet_.MaxHp() == mountMaxPet_ && player_.MaxHp() == mountMaxPlayer_;
    if (mounted_ && sameBody) {
        // HP each lost since the last frame (heals only lower it), dealt to the other one as well.
        const float playerLost = std::max(0.0f, mountHpPlayer_ - player_.Hp());
        const float petLost = std::max(0.0f, mountHpPet_ - pet_.Hp());
        if (petLost > 0.5f && !player_.IsDead()) {
            const float lost = player_.Suffocate(petLost);
            if (lost > 0.5f)
                effects_.Text({player_.Position().x + 18.0f, player_.Position().y - 50.0f}, "-" + std::to_string(static_cast<int>(lost + 0.5f)),
                              Color{255, 150, 130, 255}, 20.0f, 0.8f);
        }
        if (playerLost > 0.5f && !pet_.IsKnockedOut()) {
            const float lost = pet_.Suffocate(playerLost);
            if (lost > 0.5f)
                effects_.Text({pet_.position.x - 18.0f, pet_.position.y - 40.0f}, "-" + std::to_string(static_cast<int>(lost + 0.5f)),
                              Color{255, 150, 130, 255}, 20.0f, 0.8f);
        }
    }
    mountHpPlayer_ = player_.Hp();
    mountMaxPlayer_ = player_.MaxHp();
    mountHpPet_ = pet_.Valid() ? pet_.Hp() : 0.0f;
    mountMaxPet_ = pet_.Valid() ? pet_.MaxHp() : 0.0f;
    mountPet_ = pet_.Valid() ? pet_.Data() : nullptr;
}

}  // namespace elymon
