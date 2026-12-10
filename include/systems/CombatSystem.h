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
                                          AbyssOrb, TideSpear };  // Mythical Tidal (2026-12-10)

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
    bool endBurst = false;    // Mythical Tidal Maelstrom: the whirlpool collapses in a final hit (endHit)
    HitPayload endHit;
    int strikes = 0, strikesDone = 0; // Thunderstorm pulse schedule, not regular area ticks
    bool small = false;       // trail patches
    std::uint8_t visual = 0;  // 0 default look, 2 Inferno, 3 Glacial Bloom
    std::uint8_t style = 0;   // beast signature look: 1 spider web (Tarantula), 2 toxin rain (Poison Dart Frog),
                              // 3 river ambush (Crocodile), 4 stampede quake (Boar), 5 venom eruption (Scorpion)
    float mistDelay = 0.0f;   // Glacial Bloom: frost mist starts after the crystal phase
    std::vector<int> burningProps; // visual ignition, no resource destruction/rewards
    float fxAccum = 0.0f;     // visual emitter accumulator
    float age = 0.0f;
};

struct CombatEvents {
    int applesDelivered = 0;  // Apple Crossbow shots that reached the pet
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
    void AddZone(const GroundZone& zone) { zones_.push_back(zone); }

    // Damage, statuses and knockback on one unit (shared by every behaviour).
    void ApplyHit(int unitId, const HitPayload& payload, Vector2 from, UnitSystem& units, EffectsSystem& effects);
    // Area hits; return the number of units hit.
    int HitCircle(Vector2 center, float radius, const HitPayload& payload, UnitSystem& units, EffectsSystem& effects);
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
    std::vector<GroundZone> zones_;
    std::vector<std::pair<int, float>> lifesteal_;
    std::uint32_t critRng_ = 0x2545F491u;  // critical hits (own stream: VFX randomness never changes gameplay)
};

}  // namespace elymon
