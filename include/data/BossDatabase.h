#pragma once

#include <string>
#include <vector>

#include "core/Inventory.h"
#include "world/Biome.h"

namespace elymon {

// Phase 4G: biome bosses (data/bosses.json, docs/BOSS_DESIGN.md). Numbers are trial values for play-testing.
struct BossMove {
    std::string id;
    std::string kind;       // Celestials (data/celestials.json): the shape of the move (combo, lane, leap...); empty = id
    float damage = 0.0f;
    float windup = 0.8f;    // telegraph time
    float recover = 0.6f;   // open time after the move (counter window)
    float cooldown = 4.0f;
    float range = 400.0f;   // reach / length of the lane
    float radius = 80.0f;   // blast, patch or projectile radius
    float width = 60.0f;    // half width of lanes, thickness of rings
    float spread = 120.0f;  // cone, degrees
    float speed = 400.0f;   // dash / projectile
    float duration = 0.0f;  // persistent areas
    float slow = 0.0f;
    float root = 0.0f;      // seconds held in place
    int count = 1;
    // Elemental afflictions on whatever the move hits (stamped onto its strikes, shots and patches):
    float poison = 0.0f;    // poison stacks (Shadow Woods)
    float stun = 0.0f;      // seconds stunned (Golden Dunes, earth)
    int frost = 0;          // frost stacks; BossSystem::kFrostToFreeze of them freeze the target (Frozen Tundra)
    float bind = 0.0f;      // seconds bound by vines (Verdant Forest)
    float burn = 0.0f;      // burn stacks (Inferno Highlands)
};

struct BossDrop {
    ItemId item = ItemId::None;
    int count = 1;
};

// Celestial (2026-12-13): a crystal guardian woken by a biome crystal (CelestialSystem); many can live at once.
enum class BossTier { Sub, Main, Celestial };

struct BossDef {
    std::string id;
    std::string name;
    std::string title;
    std::string description;  // Bestiary
    Biome biome = Biome::VerdantForest;
    BossTier tier = BossTier::Sub;
    int level = 20;          // recommended level, shown to the player (never a gate)
    float hp = 5000.0f;
    float defense = 20.0f;
    float speed = 160.0f;
    float radius = 90.0f;    // collision circle
    float artRadius = 100.0f;
    float detect = 560.0f;
    float leash = 1500.0f;
    float enrageAt = 0.4f;
    int summonLevel = 0;  // Optional player level required to offer the relic.
    int exp = 500;
    int petExp = 500;
    int gold = 100;
    int shards = 1;
    int bossCores = 0;
    std::vector<BossDrop> drops;
    // Weak points (Ancient Treant): while nodes stand, the body only takes (1 - armor) of the damage.
    int nodes = 0;
    float nodeHp = 1000.0f;
    float armor = 0.0f;
    float exposedSeconds = 8.0f;
    float exposedBonus = 1.5f;
    float airborneTaken = 0.3f;     // share of damage taken while flying (Frostwing Dragon)
    float nodeRing = 0.0f;          // > 0: the weak points stand round the arena at this share of its radius (Mycelium King nests)
    int severs = 0;                 // > 0 (json "tentacles"): cut this many attack tentacles (nodeHp each) to expose the body (Abyssal Kraken)
    float regen = 0.0f;             // share of max HP healed per second while it lives (Azure Coast; Decay cuts it)
    float enrageShield = 0.0f;      // share of max HP given as a shield when it becomes enraged (Thorn Colossus)
    float scaleArmor = 0.0f;        // share of damage its scales turn while the core is shut (Infernal Dragon)
    bool aquatic = false;           // lives in the open sea: land blocks it (Azure Coast)
    // Presentation (bosses.json): offering, words for its openings, sound names.
    ItemId summonItem = ItemId::None;  // Main Boss: offered at its shrine
    std::string shrineName = "Shrine";
    std::string openText = "DAZED!";            // over the body while staggered
    std::string exposedLabel = "HEART EXPOSED"; // HUD while the opening lasts
    std::string exposedMessage = "The heart is exposed! Strike now!";
    std::string nodeLabel = "Weak points";
    std::string nodeMessage = "Weak point broken!";
    std::string roarSound, hurtSound, dieSound;
    std::vector<BossMove> moves;
    // Celestials: crystal tier (0 Small, 1 Large, 2 Ancient), body build ('s' slender, 'h' massive) and the level band.
    int crystalTier = 0;
    char build = 's';
    int levelMin = 0, levelMax = 0;
    int expMin = 0, expMax = 0;
    bool Elite() const { return tier == BossTier::Celestial && crystalTier == 2; }
    const BossMove* Move(const std::string& moveId) const;
};

struct BossRules {
    float subRespawn = 600.0f;
    float subCampDistance = 3000.0f;
    float subSpawnDistance = 1500.0f;  // appears out of sight
    float arenaRadius = 780.0f;
    float leaveSeconds = 8.0f;         // outside the arena this long: the Main Boss goes back to sleep
    float offerRange = 260.0f;
    // Owner 2026-12-28: EXP for the player and the active pet, in % of what the level they are at needs.
    int subExpPct = 70;
    int mainExpPct = 140;
};

class BossDatabase {
public:
    bool Load(const std::string& path);
    bool Append(const std::string& path);  // more bosses from another file (data/celestials.json)
    const std::vector<BossDef>& Bosses() const { return bosses_; }
    int IndexOf(const std::string& id) const;
    const BossRules& Rules() const { return rules_; }
    const std::vector<std::string>& Errors() const { return errors_; }

private:
    std::vector<BossDef> bosses_;
    BossRules rules_;
    std::vector<std::string> errors_;
};

}  // namespace elymon
