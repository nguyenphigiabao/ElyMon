#pragma once

#include <array>
#include <cstdint>
#include <utility>
#include <string>
#include <vector>

#include "combat/HitPayload.h"
#include "core/GameTypes.h"
#include "raylib.h"

namespace elymon {

class EffectsSystem;
class Pet;
class UnitSystem;
class World;

// How a projectile looks; behaviour comes from its fields.
// FlameBolt / Fireball: layered fire look (Red Fox, Phase 3.5H-D).
// Venom = Cobra basic glob, PoisonOrb = Cobra Q (both VFX v2 since D4).
enum class ProjectileLook : std::uint8_t { Orb, Shard, Feather, Bubble, Stone, Boulder, Venom, Apple, FlameBolt, Fireball, PoisonOrb, InfernoOrb, WaterJet, TidalWave,
                                          StormFeather, Plasma, WebBall,  // Base Pet signatures (2026-12-07)
                                          MagmaFeather, MagmaOrb, MagmaBolt,  // Mythical Magma (2026-12-09)
                                          GlacialShard, GlacialOrb, GlacialLance,  // Mythical Glacial (2026-12-10)
                                          AbyssOrb, TideSpear,   // Mythical Tidal (2026-12-10)
                                          ThunderQuill,          // Mythical Thunder (2026-12-10)
                                          VenomGlob, VenomSpike };  // Mythical Venom (2026-12-13)
// GroundZone::style for Mythical Venom zones (render/MythicRenderer.cpp, systems/pets/VenomPets.cpp).
namespace venom_zone {
constexpr std::uint8_t kPool = 0;     // a corrosive pool (spit, spikes, Venom Strike, trails)
constexpr std::uint8_t kStorm = 1;    // Eternal Venom: the toxic storm
constexpr std::uint8_t kStare = 2;    // Death Stare: the field crushed by the stare
constexpr std::uint8_t kCorrode = 3;  // Corrosive Tail: corroding splash round the Basilisk
constexpr std::uint8_t kSpikes = 4;   // Plague Execution: giant venom spikes raining down
constexpr std::uint8_t kPlague = 5;   // Plague Execution: the plague cloud left after the explosion
}  // namespace venom_zone
// GroundZone::style for Mythical Quake zones (render/MythicRenderer.cpp, systems/pets/QuakePets.cpp).
namespace quake_zone {
constexpr std::uint8_t kQuake = 1;      // Worldbreaker: quake ground under boulders (storm of strikes)
constexpr std::uint8_t kFortress = 2;   // Stone Fortress: jagged rock grinding round the Behemoth
constexpr std::uint8_t kShell = 3;      // Fortress Shell: the World Turtle's stored force
constexpr std::uint8_t kWalls = 4;      // Earth Guardian: the ring of stone walls
constexpr std::uint8_t kBroken = 5;     // Continental Collapse: the broken, heaved battlefield
constexpr std::uint8_t kDustWhirl = 6;  // Earthen Wings: a whirl of dust and stone shards
constexpr std::uint8_t kPillars = 7;    // Colossus Awakening: pillars erupting round the landing (storm of strikes)
constexpr std::uint8_t kRuins = 8;      // the Ultimates' aftermath (owner 2026-12-13): broken ground, rock and walls jutting
                                        // up, left standing about 7 s (owner 2026-12-23); never hits
constexpr std::uint8_t kHidden = 9;     // a zone that only does its gameplay (its look is drawn by a kRuins zone)
}  // namespace quake_zone

struct Projectile {
    ProjectileLook look = ProjectileLook::Orb;
    Element element = Element::Neutral;
    Vector2 position{0.0f, 0.0f};
    Vector2 velocity{0.0f, 0.0f};
    float radius = 10.0f;
    float speed = 500.0f;
    float range = 500.0f;
    float traveled = 0.0f;
    int homingUnit = -1;       // basic attacks follow their target
    bool homingPet = false;    // apples fly to the pet
    bool pierce = false;
    float explodeRadius = 0.0f;
    HitPayload payload;
    float groundDuration = 0.0f; // explosion leaves a timed burning area (Inferno)
    float groundDps = 0.0f;
    float groundTickInterval = 0.5f;
    // Base Pet Expansion: the explosion leaves a pool of the element (magma glob, venom eruption).
    float poolDuration = 0.0f;
    float poolDps = 0.0f;
    float poolRadius = 0.0f;
    float poolSlowPct = 0.0f;
    std::vector<int> hits;
    float age = 0.0f;
    float spin = 0.0f;
    std::string signature;  // visual-only: the Base Pet that fired it (its personal hit mark, BeastVfx)
    // Visual-only: recent positions (comet tail) and emitter accumulator.
    std::array<Vector2, 10> trail{};
    int trailCount = 0;
    float trailTimer = 0.0f;
    float fxAccum = 0.0f;
    bool alive = true;
};

// Persistent ground effect (Frozen Field, Toxic Pool, Blazing Dash trail...).
struct GroundZone {
    Element element = Element::Neutral;
    Vector2 position{0.0f, 0.0f};
    float radius = 80.0f;
    float duration = 3.0f;
    float remaining = 3.0f;
    float tickInterval = 0.5f;
    float tickTimer = 0.0f;
    HitPayload tick;          // applied to every enemy inside, each tick
    float endFreeze = 0.0f;   // Frozen Field: freeze whoever is still inside at the end
    bool endBurst = false;    // Maelstrom collapse / Wrath of the Storm thunderclap: one final hit (endHit)
    HitPayload endHit;
    int strikes = 0, strikesDone = 0; // Thunderstorm pulse schedule, not regular area ticks
    bool small = false;       // trail patches
    std::uint8_t visual = 0;  // 0 default look, 2 Inferno, 3 Glacial Bloom
    std::uint8_t style = 0;   // beast signature look: 1 spider web (Tarantula), 2 toxin rain (Poison Dart Frog),
                              // 3 river ambush (Crocodile), 4 stampede quake (Boar), 5 venom eruption (Scorpion)
    float mistDelay = 0.0f;   // Glacial Bloom: frost mist starts after the crystal phase
    // Mythical Quake (2026-12-11): the zone rides with the pet that cast it (Stone Fortress grinding aura, Fortress
    // Shell); it ends early if that pet is gone. `wall`: a ring of stone walls pushes enemies out of the circle
    // and keeps them out (World Turtle Earth Guardian).
    bool followPet = false;
    bool wall = false;
    // Visual-only zone: no ticks, no hits (Quake ruins). Its standing stones rise between riseFrom and
    // riseFrom + riseSpan seconds of age; `visual` picks the stones (0 Behemoth, 1 World Turtle, 2 Gargoyle).
    bool inert = false;
    float riseFrom = 0.0f, riseSpan = 0.0f;
    std::vector<int> burningProps; // visual ignition, no resource destruction/rewards
    float fxAccum = 0.0f;     // visual emitter accumulator
    float age = 0.0f;
    std::string signature;    // visual-only: the Base Pet whose ground this is (AddZone notes who is attacking)
};

struct CombatEvents {
    int applesDelivered = 0;  // Apple Crossbow shots that reached the pet
    std::vector<int> brokenProps;  // obstacles that stopped a skill, bushes it flew through (GameSession::BreakProp)
};

// Owns projectiles and ground zones and applies hits to units.
class CombatSystem {
public:
    void Clear();
    // Phase 4A rotation: props were removed or renumbered (old id -> new id, -1 = gone).
    void RemapProps(const std::vector<int>& remap);
    CombatEvents Update(float dt, const World& world, UnitSystem& units, const Pet* pet, EffectsSystem& effects);

    void Fire(const Projectile& projectile) { projectiles_.push_back(projectile); }
    // Phase 4F: the pet was recalled; apples still flying to it are removed. Returns how many.
    int CancelPetApples();
    void AddZone(const GroundZone& zone);
    void BreakProp(int id) { broken_.push_back(id); }  // reported by the next Update (a pet's dash ran into it)
    // Mythical Quake Ultimates: the broken ground and the rock jutting up stay for `seconds` (visual only).
    void AddQuakeRuins(Vector2 at, float radius, float seconds, float riseFrom, float riseSpan, std::uint8_t variant) {
        GroundZone z;
        z.element = Element::Quake;
        z.position = at;
        z.radius = radius;
        z.duration = z.remaining = seconds;
        z.tickInterval = 1.0e6f;
        z.tickTimer = 1.0e6f;
        z.inert = true;
        z.style = quake_zone::kRuins;
        z.visual = variant;
        z.riseFrom = riseFrom;
        z.riseSpan = riseSpan;
        zones_.push_back(z);
    }

    // Owner 2026-12-23: the lava a Magma Mythical's blow leaves behind burns every enemy standing on it (the Inferno of
    // the skill that left it) and draws its own pool, so what is seen is what burns. `delay`: a rock still falling.
    void LeaveLava(Vector2 at, float radius, float seconds, const HitPayload& from, EffectsSystem& effects, float delay = 0.0f);

    // Damage, statuses and knockback on one unit (shared by every behaviour).
    void ApplyHit(int unitId, const HitPayload& payload, Vector2 from, UnitSystem& units, EffectsSystem& effects);
    // Area hits; return the number of units hit.
    int HitCircle(Vector2 center, float radius, const HitPayload& payload, UnitSystem& units, EffectsSystem& effects);
    // Cyclone Wings (owner 2026-12-11): each tick, bolts lash out of the cyclone and jolt the nearest enemies around it.
    int LashFromCyclone(const GroundZone& z, UnitSystem& units, EffectsSystem& effects);
    int HitCone(Vector2 origin, float angle, float spread, float range, const HitPayload& payload, UnitSystem& units,
                EffectsSystem& effects);

    // Base Pet Expansion: lifesteal earned by a pet's hits since the last call (by Pet::Tag).
    float TakeLifesteal(int petTag);

    const std::vector<Projectile>& Projectiles() const { return projectiles_; }
    const std::vector<GroundZone>& Zones() const { return zones_; }

    static Color ElementColor(Element element);
    static Color ElementAccent(Element element);

private:
    void Explode(const Projectile& p, const World& world, UnitSystem& units, EffectsSystem& effects);
    void SpawnTrail(const Projectile& p, EffectsSystem& effects);

    std::vector<Projectile> projectiles_;
    std::vector<int> broken_;
    std::vector<GroundZone> zones_;
    struct Lava { Vector2 at; float radius, delay, remaining; HitPayload burn; };
    std::vector<Lava> lava_;
    float lavaTimer_ = 0.0f;
    bool ground_ = false;  // zones and pools are ticking: they pass by a hidden unit (Unit::hiddenSince)
    std::vector<std::pair<int, float>> lifesteal_;
    std::uint32_t critRng_ = 0x2545F491u;  // critical hits (own stream: VFX randomness never changes gameplay)
};

}  // namespace elymon
