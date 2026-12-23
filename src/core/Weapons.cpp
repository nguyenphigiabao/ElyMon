#include "core/Weapons.h"

#include <array>

namespace elymon {

namespace {

std::array<WeaponDef, kWeaponCount + 1> BuildTable() {
    std::array<WeaponDef, kWeaponCount + 1> t{};
    {
        WeaponDef& w = t[static_cast<int>(WeaponKind::HeavyCrossbow)];
        w.kind = WeaponKind::HeavyCrossbow;
        w.item = ItemId::HeavyCrossbow;
        w.name = "Heavy Crossbow";
        w.role = "Heavy single-target, armour piercing";
        w.charged = "Siege Bolt";
        w.attack = WeaponAttack::Bolt;
        w.ranged = true;
        w.damage = 190.0f;
        w.interval = 1.35f;  // cranks the string back between shots
        w.speed = 1700.0f;
        w.range = 950.0f;
        w.pierce = 3;
        w.pierceFalloff = 0.8f;
        w.bossBonus = 1.25f;
        w.knock = 160.0f;
        w.shake = 0.12f;
        w.chargeTime = 1.0f;
        w.chargedDamage = 320.0f;
        w.chargedRange = 1150.0f;
        w.chargedShake = 0.3f;
        w.description = "A steel-framed crossbow. Slow to crank, but each bolt hits very hard, pierces up to 3 enemies and does +25% "
                        "to Elites, bosses and Celestials. Charged: Siege Bolt pierces 6.";
    }
    {
        WeaponDef& w = t[static_cast<int>(WeaponKind::ArcaneStaff)];
        w.kind = WeaponKind::ArcaneStaff;
        w.item = ItemId::ArcaneStaff;
        w.name = "Arcane Staff";
        w.role = "Magic area damage";
        w.charged = "Arcane Nova";
        w.attack = WeaponAttack::Orb;
        w.ranged = true;
        w.damage = 70.0f;
        w.interval = 1.0f;
        w.aoe = 130.0f;
        w.aoeDamage = 90.0f;
        w.speed = 820.0f;
        w.range = 800.0f;
        w.knock = 90.0f;
        w.shake = 0.08f;
        w.chargeTime = 1.0f;
        w.chargedDamage = 220.0f;
        w.chargedAoe = 200.0f;
        w.chargedShake = 0.25f;
        w.fieldDamage = 25.0f;
        w.fieldSeconds = 2.0f;
        w.description = "A staff crowned with an arcane crystal. Its orb bursts on impact and hurts everything around it. "
                        "Charged: Arcane Nova, a bigger blast that leaves a burning field for 2 s.";
    }
    {
        WeaponDef& w = t[static_cast<int>(WeaponKind::CrystalLauncher)];
        w.kind = WeaponKind::CrystalLauncher;
        w.item = ItemId::CrystalLauncher;
        w.name = "Crystal Launcher";
        w.role = "Heavy area burst (endgame)";
        w.charged = "Crystal Cataclysm";
        w.attack = WeaponAttack::Orb;
        w.ranged = true;
        w.damage = 60.0f;
        w.interval = 2.2f;
        w.aoe = 170.0f;
        w.aoeDamage = 240.0f;
        w.speed = 1000.0f;  // owner 2026-12-21: faster (was 560)
        w.range = 850.0f;
        w.knock = 220.0f;
        w.shards = 6;
        w.shardDamage = 45.0f;
        w.shake = 0.3f;
        w.chargeTime = 1.2f;
        w.chargedDamage = 400.0f;
        w.chargedAoe = 240.0f;
        w.chargedShards = 12;
        w.chargedShake = 0.55f;
        w.description = "Fires a slow crystal shell that explodes into a crystal storm: heavy area damage plus 6 flying shards. "
                        "Long reload. Charged: Crystal Cataclysm, a huge blast with 12 shards.";
    }
    {
        WeaponDef& w = t[static_cast<int>(WeaponKind::Greatsword)];
        w.kind = WeaponKind::Greatsword;
        w.item = ItemId::Greatsword;
        w.name = "Greatsword";
        w.role = "Wide melee damage";
        w.charged = "Sword Wave";
        w.attack = WeaponAttack::Arc;
        w.damage = 175.0f;
        w.interval = 1.1f;
        w.reach = 112.0f;
        w.arc = 2.6f;  // ~150 degrees
        w.knock = 200.0f;
        w.shake = 0.1f;
        w.chargeTime = 0.8f;
        w.chargedDamage = 230.0f;
        w.chargedRange = 560.0f;
        w.width = 90.0f;
        w.chargedShake = 0.2f;
        w.description = "A huge two-handed sword: slow, heavy sweeps that hit every enemy in a wide arc. "
                        "Charged: Sword Wave, a blade of force that cuts everything on its path.";
    }
    {
        WeaponDef& w = t[static_cast<int>(WeaponKind::DualDaggers)];
        w.kind = WeaponKind::DualDaggers;
        w.item = ItemId::DualDaggers;
        w.name = "Dual Daggers";
        w.role = "Fast damage, critical hits";
        w.charged = "Shadow Dash";
        w.attack = WeaponAttack::Arc;
        w.damage = 42.0f;
        w.interval = 0.42f;
        w.hits = 2;
        w.reach = 66.0f;
        w.arc = 1.4f;
        w.critChance = 0.3f;
        w.critMultiplier = 1.8f;
        w.knock = 40.0f;
        w.chargeTime = 0.6f;
        w.chargedDamage = 38.0f;  // per slash, 5 slashes on every enemy on the dash
        w.chargedRange = 280.0f;
        w.width = 70.0f;
        w.chargedShake = 0.12f;
        w.description = "Two curved daggers: very fast double slashes with a 30% chance of a critical hit (x1.8). "
                        "Charged: Shadow Dash, a short dash with five quick slashes on everything you pass.";
    }
    {
        WeaponDef& w = t[static_cast<int>(WeaponKind::Warhammer)];
        w.kind = WeaponKind::Warhammer;
        w.item = ItemId::Warhammer;
        w.name = "Warhammer";
        w.role = "Heavy burst, crowd control";
        w.charged = "Earthshatter";
        w.attack = WeaponAttack::Slam;
        w.damage = 260.0f;
        w.interval = 1.8f;
        w.reach = 70.0f;
        w.aoe = 95.0f;
        w.knock = 320.0f;
        w.stun = 0.5f;
        w.shake = 0.25f;
        w.chargeTime = 1.1f;
        w.chargedDamage = 340.0f;
        w.chargedAoe = 280.0f;
        w.chargedStun = 1.0f;
        w.chargedShake = 0.6f;
        w.description = "A heavy war hammer: very slow, very hard blows that knock enemies back and stagger animals around the "
                        "impact (bosses never stagger). Charged: Earthshatter, a shockwave that cracks the ground around you.";
    }
    {
        WeaponDef& w = t[static_cast<int>(WeaponKind::Spear)];
        w.kind = WeaponKind::Spear;
        w.item = ItemId::Spear;
        w.name = "Spear";
        w.role = "Long reach, piercing";
        w.charged = "Lunge";
        w.attack = WeaponAttack::Thrust;
        w.damage = 140.0f;
        w.interval = 0.87f;
        w.reach = 190.0f;
        w.width = 44.0f;
        w.knock = 140.0f;
        w.shake = 0.06f;
        w.chargeTime = 0.7f;
        w.chargedDamage = 220.0f;
        w.chargedRange = 320.0f;
        w.chargedShake = 0.18f;
        w.description = "A long spear: thrusts reach far and pierce every enemy on the line. "
                        "Charged: Lunge, a running thrust through everything in your way.";
    }
    {
        // Owner 2026-12-21: the Arcane Staff evolved. A little more damage than the Arcane Staff, plus the effect of
        // its element on every hit (GameSession::ElemenEffect); Lightning attacks faster. Trial numbers.
        WeaponDef& w = t[static_cast<int>(WeaponKind::ElemenStaff)];
        w.kind = WeaponKind::ElemenStaff;
        w.item = ItemId::ElemenStaff;
        w.name = "ElemenStaff";
        w.role = "Elemental magic, seven elements";
        w.charged = "Elemental Orb";
        w.attack = WeaponAttack::Orb;
        w.ranged = true;
        w.damage = 85.0f;
        w.interval = 1.0f;
        w.aoe = 140.0f;
        w.aoeDamage = 110.0f;
        w.speed = 860.0f;
        w.range = 820.0f;
        w.knock = 60.0f;
        w.shake = 0.1f;
        w.chargeTime = 1.0f;
        w.chargedDamage = 270.0f;
        w.chargedAoe = 230.0f;
        w.chargedShake = 0.35f;
        w.fieldDamage = 30.0f;
        w.fieldSeconds = 3.0f;
        w.description = "The Arcane Staff evolved. Press its hotbar slot again (key or click) to change the element: Nature roots, "
                        "Fire burns, Ice slows and freezes on the 3rd hit, Water knocks back, Earth stuns, Lightning chains and "
                        "attacks faster, Poison poisons. Charged: a big orb of the element.";
    }
    {
        // Owner 2026-12-22: Celestial endgame weapon. A normal hit is worth a little more than the Greatsword's and comes
        // faster; its single-target damage per second stays near the Dual Daggers' (docs/WEAPONS_DESIGN.md has the table).
        WeaponDef& w = t[static_cast<int>(WeaponKind::StarfallGlaive)];
        w.kind = WeaponKind::StarfallGlaive;
        w.item = ItemId::StarfallGlaive;
        w.name = "Starfall Glaive";
        w.role = "Celestial area melee";
        w.charged = "Starfall Nova";
        w.attack = WeaponAttack::Arc;
        w.damage = 185.0f;
        w.interval = 0.95f;
        w.reach = 150.0f;
        w.arc = 2.8f;
        w.width = kAstralWaveWidth;
        w.critChance = 0.1f;
        w.critMultiplier = 1.6f;
        w.knock = 110.0f;
        w.shake = 0.12f;
        w.chargeTime = 0.9f;
        w.chargedDamage = 600.0f;
        w.chargedAoe = 320.0f;
        w.chargedShake = 0.5f;
        w.description = "A legendary glaive forged from starlight, capable of unleashing the heavens' power.";
    }
    return t;
}

const std::array<WeaponDef, kWeaponCount + 1>& Table() {
    static const auto t = BuildTable();
    return t;
}

}  // namespace

const WeaponDef& GetWeaponDef(WeaponKind kind) {
    const int i = static_cast<int>(kind);
    return Table()[static_cast<std::size_t>(i >= 0 && i <= kWeaponCount ? i : 0)];
}

WeaponKind WeaponKindOf(ItemId item) {
    switch (item) {
        case ItemId::HeavyCrossbow: return WeaponKind::HeavyCrossbow;
        case ItemId::ArcaneStaff: return WeaponKind::ArcaneStaff;
        case ItemId::CrystalLauncher: return WeaponKind::CrystalLauncher;
        case ItemId::Greatsword: return WeaponKind::Greatsword;
        case ItemId::DualDaggers: return WeaponKind::DualDaggers;
        case ItemId::Warhammer: return WeaponKind::Warhammer;
        case ItemId::Spear: return WeaponKind::Spear;
        case ItemId::ElemenStaff: return WeaponKind::ElemenStaff;
        case ItemId::StarfallGlaive: return WeaponKind::StarfallGlaive;
        default: return WeaponKind::None;
    }
}

const WeaponDef& WeaponOf(ItemId item) { return GetWeaponDef(WeaponKindOf(item)); }

ItemId WeaponItem(WeaponKind kind) { return GetWeaponDef(kind).item; }

const char* StaffElementName(int element) {
    static const char* kNames[kStaffElements] = {"Nature", "Fire", "Ice", "Water", "Earth", "Lightning", "Poison"};
    return kNames[element >= 0 && element < kStaffElements ? element : 0];
}

const char* StaffElementKey(int element) {
    static const char* kKeys[kStaffElements] = {"nature", "fire", "ice", "water", "earth", "lightning", "poison"};
    return kKeys[element >= 0 && element < kStaffElements ? element : 0];
}

}  // namespace elymon
