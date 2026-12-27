#pragma once

#include <array>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "core/Inventory.h"
#include "raylib.h"
#include "systems/BossSystem.h"
#include "world/Biome.h"

namespace elymon {

class World;

// Celestial Crystal System (2026-12-13, docs/CELESTIAL_DESIGN.md). Biome crystals are scattered over the land of
// every region each biome cycle. The player walking up to one makes it glow and tremble; one roll decides
// (summonChance, 70 %) whether a Celestial wakes from it. Each crystal rolls once per cycle. Clusters of 3-4
// crystals can wake several (each its own roll, capped). A Biome Shift removes every crystal of the old cycle
// (its idle Celestials dissolve) and scatters new ones with a new seed. The Celestials themselves are bosses of
// tier Celestial (BossSystem, src/systems/CelestialBosses.cpp).
struct CrystalDrop {
    ItemId item = ItemId::None;
    int min = 0, max = 0;
    float chance = 1.0f;
};

struct CrystalRules {
    float summonChance = 0.7f;
    std::array<float, 3> activateRange{150.0f, 210.0f, 280.0f};
    float chargeSeconds = 0.7f;
    int singles = 140;            // per region and cycle, before the biome's scale (owner 2026-12-21 and 2026-12-22: more crystals)
    int clusters = 16;
    int large = 22;
    float ancientChance = 0.35f;  // one lone Ancient crystal in a region
    float ancientClusterChance = 0.06f;
    std::array<float, 6> biomeScale{1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
    float spacing = 900.0f;
    float clusterSpread = 300.0f;
    float campDistance = 2600.0f;
    float fightRoom = 300.0f;
    int clusterCap = 2;           // Celestials awake at once from one cluster
    int globalCap = 6;            // Celestials awake at once in the world
    std::array<std::vector<CrystalDrop>, 3> drops;
};

struct Crystal {
    enum class State : unsigned char { Dormant, Charging, Awakened, Spent, Defeated };
    Vector2 position{0.0f, 0.0f};
    Biome biome = Biome::VerdantForest;
    int tier = 0;                // 0 Small, 1 Large, 2 Ancient
    int cluster = -1;            // crystals of one cluster share this id
    int region = 0;
    State state = State::Dormant;
    bool summon = false;         // the roll (made once, when it starts glowing)
    float timer = 0.0f;          // charge left / seconds in the current state (drawing)
    float glint = 0.0f;          // drawing: seconds since it last flashed
    int boss = -1;               // BossSystem slot of its Celestial while one is awake
    int bossUnit = -1;
    int level = 0;               // its Celestial's rolled level (kept by the save)
    float seed = 0.0f;           // art variation
    Vector2 rise{0.0f, 0.0f};    // drawing: where its Celestial climbed out of the ground (not saved; zero = none)
    bool fresh = false;          // grew out of the ground during this run (Ancient Crystal Surge): timer < 0 = not up yet
};

class CelestialSystem {
public:
    struct Event {
        enum class Kind : unsigned char { Awakened, Fizzled, Defeated } kind = Kind::Awakened;
        int crystal = -1;
        int def = -1;
        int level = 0;
    };

    bool Load(const std::string& path);  // data/celestials.json "crystals"
    bool Enabled() const { return enabled_ && bosses_ != nullptr; }
    void Init(BossSystem* bosses) { bosses_ = bosses; }
    const CrystalRules& Rules() const { return rules_; }

    // Crystals of cycle `cycle` for the world's current biome layout (deterministic per world seed and cycle).
    void Generate(const World& world, int cycle);
    void Clear() { crystals_.clear(); }
    std::vector<Event> Update(float dt, const BossSystem::Context& ctx);
    // A Biome Shift ended: every crystal of the old cycle goes; idle Celestials dissolve (no reward).
    void OnShiftEnd(const World& world, int cycle, const BossSystem::Context& ctx);
    // A boss unit died: if it was a crystal's Celestial, that crystal is defeated for this cycle.
    // Returns the Celestial's rolled level (0 = not a Celestial of ours).
    int OnBossDeath(int unit);

    const std::vector<Crystal>& Crystals() const { return crystals_; }
    int Cycle() const { return cycle_; }
    int AwakeIn(int cluster) const;
    int Awake() const;
    // Celestial boss def for a biome and tier (-1 = none).
    int DefFor(Biome biome, int tier) const;

    // Save: the crystals of this cycle and what became of them. Restore needs the bosses already reset.
    struct Saved {
        Vector2 position{0.0f, 0.0f};
        int biome = 0, tier = 0, cluster = -1, region = 0, state = 0, level = 0;
        bool summon = false;
    };
    std::vector<Saved> Save() const;
    void Restore(int cycle, const std::vector<Saved>& saved, const BossSystem::Context& ctx);

    // Dev / tests: -1 roll normally, 0 every roll fails, 1 every roll succeeds.
    void DevForceRoll(int roll) { forceRoll_ = roll; }
    // Dev (Celestial Test): every Celestial wakes at this level (0 = rolled in its band).
    void DevForceLevel(int level) { forceLevel_ = level; }
    // Dev / screenshots: put a crystal at `at` (it joins this cycle); returns its index.
    int DevPlace(Vector2 at, Biome biome, int tier, int cluster = -1);

    // World Events (Ancient Crystal Surge, 2026-12-27): spots for `count` crystals round `at` by the rules of the scatter
    // (fewer than 3 = no room), then the cluster itself: ordinary crystals of this cycle, coming up one after another.
    static constexpr float kGrowSeconds = 0.8f;
    std::vector<Vector2> ClusterSpots(const World& world, Vector2 at, Biome biome, int count);
    int AddCluster(const std::vector<Vector2>& spots, Biome biome, int region, bool large);  // the cluster's id
    void SpendCluster(int cluster);  // the crystals nobody touched go dark; an awake Celestial stays

    // Level of a Celestial rolled in its band; EXP interpolated in the band (owner's brief: Small 300-500...).
    static int ExpFor(const BossDef& def, int level);

private:
    void Wake(Crystal& c, int index, const BossSystem::Context& ctx, std::vector<Event>& events);
    Vector2 RisePoint(const Crystal& c, const BossSystem::Context& ctx) const;

    CrystalRules rules_;
    bool enabled_ = false;
    BossSystem* bosses_ = nullptr;
    std::vector<Crystal> crystals_;
    int cycle_ = 0;
    int forceRoll_ = -1;
    int forceLevel_ = 0;
    std::mt19937 rng_{20261213u};
};

}  // namespace elymon
