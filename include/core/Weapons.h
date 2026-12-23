#pragma once

#include "core/Inventory.h"

namespace elymon {

// Weapon Expansion (2026-12-15): seven weapons bought in the Shop (Weapons, 900 Gold each). Each has its own
// attack (melee arc / thrust / slam, or a projectile) and a charged attack: tap LMB = attack, keep LMB held =
// charge, release when the charge is full = the charged attack. All numbers are trial values.
enum class WeaponKind : std::uint8_t {
    None,
    HeavyCrossbow,
    ArcaneStaff,
    CrystalLauncher,
    Greatsword,
    DualDaggers,
    Warhammer,
    Spear,
    ElemenStaff,  // 2026-12-21: the Arcane Staff's upgrade (core/Weapons.cpp)
    StarfallGlaive,  // 2026-12-22: Celestial endgame glaive (Astral Resonance, Starfall Nova)
    Count
};
constexpr int kWeaponCount = static_cast<int>(WeaponKind::Count) - 1;

enum class WeaponAttack : std::uint8_t {
    Arc,     // melee sweep: every target in a fan in front (Greatsword, Dual Daggers)
    Thrust,  // melee line: every target on a straight line (Spear)
    Slam,    // melee circle a little ahead (Warhammer)
    Bolt,    // fast piercing projectile (Heavy Crossbow)
    Orb,     // slower projectile that explodes (Arcane Staff, Crystal Launcher)
};

struct WeaponDef {
    WeaponKind kind = WeaponKind::None;
    ItemId item = ItemId::None;
    const char* name = "";
    const char* role = "";
    const char* charged = "";  // name of the charged attack
    WeaponAttack attack = WeaponAttack::Arc;
    bool ranged = false;
    float damage = 0.0f;        // per hit
    float interval = 1.0f;      // seconds between attacks
    int hits = 1;               // hits per attack (Dual Daggers: two blades)
    float reach = 100.0f;       // melee: how far the arc / line / slam reaches from the player's edge
    float arc = 1.0f;           // melee arc, full width (radians)
    float width = 40.0f;        // thrust / wave width
    float aoe = 0.0f;           // explosion / slam radius
    float aoeDamage = 0.0f;     // explosion damage (projectiles: on top of the direct hit)
    float speed = 0.0f;         // projectile speed
    float range = 0.0f;         // projectile range
    int pierce = 1;             // targets a projectile passes through
    float pierceFalloff = 1.0f; // damage kept after each target pierced
    float critChance = 0.0f;
    float critMultiplier = 1.0f;
    float bossBonus = 1.0f;     // damage multiplier on Elite animals, bosses and Celestials
    float knock = 0.0f;         // knock-back speed on wild animals
    float stun = 0.0f;          // seconds of Shock on wild animals (never on bosses / Celestials)
    int shards = 0;             // crystals flying out of the explosion
    float shardDamage = 0.0f;
    float shake = 0.0f;         // screen shake of the hit
    // Charged attack
    float chargeTime = 1.0f;    // seconds of holding (after a short delay) to fill the charge
    float chargedDamage = 0.0f;
    float chargedAoe = 0.0f;
    float chargedRange = 0.0f;  // wave / dash / bolt distance
    int chargedShards = 0;
    float chargedStun = 0.0f;
    float chargedShake = 0.0f;
    float fieldDamage = 0.0f;   // Arcane Staff: lingering field after the charged orb (per tick)
    float fieldSeconds = 0.0f;
    const char* description = "";
};

const WeaponDef& GetWeaponDef(WeaponKind kind);
const WeaponDef& WeaponOf(ItemId item);  // kind None for anything else
WeaponKind WeaponKindOf(ItemId item);
inline bool IsNewWeapon(ItemId item) { return WeaponKindOf(item) != WeaponKind::None; }
ItemId WeaponItem(WeaponKind kind);

// ElemenStaff (owner 2026-12-21): pressing its hotbar slot again (key or click) cycles the element, in this order.
enum class StaffElement : std::uint8_t { Nature, Fire, Ice, Water, Earth, Lightning, Poison, Count };
constexpr int kStaffElements = static_cast<int>(StaffElement::Count);
const char* StaffElementName(int element);
const char* StaffElementKey(int element);  // "nature", "fire"... (art file names)
// Arcane Staff evolution: stacks earned by kills made with it; 200 lets the Shop sell the ElemenStaff.
constexpr int kStaffEvolution = 200;
constexpr int kElemenShards = 20;  // Elemental Shards it costs (plus 2000 Gold and the Arcane Staff itself)
constexpr int kWeaponPrice = 900;
// Starfall Glaive (owner 2026-12-22; trial numbers). Astral Resonance: every normal swing that hits stores one
// Celestial Energy; at the cap the next normal swing also releases the Astral Wave and the energy starts over.
constexpr int kGlaiveEnergyMax = 5;
constexpr float kAstralWaveDamage = 160.0f;
constexpr float kAstralWaveRange = 480.0f;
constexpr float kAstralWaveWidth = 230.0f;
constexpr float kNovaCooldown = 12.0f;     // seconds between two Starfall Novas (its damage / radius: the weapon table)
constexpr int kGlaiveSteps = 3;            // combo: sweep left, sweep back, full spin
constexpr float kChargeDelay = 0.22f;  // a tap never starts a charge

}  // namespace elymon
