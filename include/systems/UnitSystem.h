#pragma once

#include <vector>

#include "combat/StatusEffects.h"
#include "core/Config.h"
#include "core/GameTypes.h"
#include "raylib.h"

namespace elymon {

class EffectsSystem;
class Player;
class World;
class CollisionSystem;

// Things that pets can target and damage. Phase 3 only has training targets;
// the Enemy System (Phase 4) adds monsters and bosses to the same list.
// Boss / BossPart (Phase 4G): a biome boss and its weak points (Treant resin nodes), driven by BossSystem.
enum class UnitKind : std::uint8_t { TrainingDummy, MovingTarget, SparringDummy, Wild, Boss, BossPart };
// Units another system moves and removes (no spring back to a post, no respawn here).
inline bool IsDriven(UnitKind k) { return k == UnitKind::Wild || k == UnitKind::Boss || k == UnitKind::BossPart; }

// Phase 4B: who dealt the damage (pet skills and their statuses count as the pet).
enum class DamageSource : std::uint8_t { Pet, Player };

// Phase 4B wild animal AI (docs/WILDLIFE_DESIGN.md section 3). Taming / Tamed arrive in 4E.
enum class WildState : std::uint8_t { Idle, Wander, Rest, Flee, Chase, Attack, Return, Leaving };
const char* UnitKindName(UnitKind kind);

struct Unit {
    int id = -1;
    UnitKind kind = UnitKind::TrainingDummy;
    Vector2 position{0.0f, 0.0f};
    Vector2 home{0.0f, 0.0f};
    Vector2 knockVelocity{0.0f, 0.0f};
    float radius = 30.0f;
    float hp = 100.0f;
    float maxHp = 100.0f;
    float defense = 0.0f;
    float moveSpeed = 0.0f;
    bool alive = true;
    bool isBoss = false;
    bool aquatic = false;     // sea creature (Azure Coast bosses): open water is its ground, land blocks it
    float damageTaken = 1.0f;   // Phase 4G: bark armour < 1, exposed heart > 1, 0 = cannot be hurt now
    int ownerUnit = -1;         // BossPart: the boss it belongs to
    float hiddenSince = -1.0f;  // >= 0: Duskweaver and its shades since this UnitSystem clock; no status sticks, only a fresh direct hit finds it
    float respawnTimer = 0.0f;
    StatusEffects status;
    float hitFlash = 0.0f;
    float wobble = 0.0f;       // dummies sway when hit
    bool wasPetrified = false; // effect trigger only: the stone breaks (VFX + sound) when Petrify ends
    float iceChillVisual = 0.0f; // presentation only; Poison's slow keeps its existing look
    bool brittleFreezeSound = false; // sound of the current Freeze onset/expiry; no gameplay effect
    float glacialGuard = 0.0f;  // bosses: seconds before another Glacial freeze can take hold (2026-12-10)
    float facing = 0.0f;
    Vector2 patrolA{0.0f, 0.0f};
    Vector2 patrolB{0.0f, 0.0f};
    bool patrolForward = true;
    float attackTimer = 0.0f;
    float attackAnim = 0.0f;
    float damageWindow = 0.0f;  // damage taken in the last few seconds (DPS readout)
    float dpsTimer = 0.0f;
    float lastDps = 0.0f;
    // --- Phase 4B wild animals (kind == Wild); driven by WildlifeSystem ---
    int species = -1;
    int region = 0;
    WildState wildState = WildState::Idle;
    Vector2 velocity{0.0f, 0.0f};
    bool swimming = false;        // in water past the wading line (drawn half under water)
    float footSpeed = 1.0f;       // 0.2 while swimming (Terrain::SwimDepth), 1 on land / for flyers
    Vector2 goal{0.0f, 0.0f};
    float territory = 400.0f;
    float stateTimer = 0.0f;
    float attackCooldown = 0.0f;
    float windup = 0.0f;          // > 0 while an attack winds up (telegraph)
    float dash = 0.0f;            // > 0 while charging
    Vector2 dashDir{1.0f, 0.0f};
    bool dashHit = false;
    int threat = 0;               // 0 none, 1 player, 2 pet
    float threatTimer = 0.0f;
    float lastPetTouch = -1000.0f;   // UnitSystem clock: the pet damaged / controlled it
    float activePetTouch = -1000.0f; // Phase 4F: same, but only by the pet that is active now (EXP credit)
    float lastPlayerHit = -1000.0f;
    DamageSource lastHit = DamageSource::Pet;
    bool dormant = false;         // far from the player: no updates at all
    bool slotFree = false;        // dead and gone: the spawner may reuse this id
    float animTime = 0.0f;
    float alert = 0.0f;           // 1 -> 0: "!" above a startled / angry animal
    int generation = 0;           // new animal in this slot (renderer resets its springs)
    int nest = -1;                // WildlifeSystem nest (-1 = none / dev spawn)
    bool herdLeader = false;      // the rare golden animal at the head of a migration: looks only, same numbers
    float fade = 1.0f;            // 0..1 drawn opacity (spawning in / leaving after a biome shift)
    float seenHit = -1000.0f;     // newest hit the AI has already reacted to
    float tired = 0.0f;           // seconds spent running (flee bursts slow down)
    float voiceTimer = 0.0f;      // idle calls
    int buildingTarget = -1;      // stable ID while winding up a bite on a structure
    float nextSpikeHit = 0.0f;
    float lazyAcc = 0.0f;         // far animals think less often
    // --- Phase 4E taming (kind == Wild) ---
    int bondGoal = 0;
    int bondMeals = 0;
    bool bondSuccess = false;
    float brokenHeart = 0.0f;
    float tameTrust = 0.0f;       // 0..1
    float tameChewTimer = 0.0f;   // 2s chew cooldown after feeding
    float timeSinceFeed = 0.0f;
    float tameFeedAnim = 0.0f;    // 1 -> 0 visual pop on feed
    bool tameIndicatorChimed = false;
    // --- Armor Crush (Execution Cleaver): every stack takes 10 % off the defense, up to 6 stacks ---
    static constexpr int kCrushMax = 6;
    static constexpr float kCrushPerStack = 0.1f;
    static constexpr float kCrushSeconds = 6.0f;  // the stacks fall off this long after the last hit
    int crush = 0;
    float crushTimer = 0.0f;

    float EffectiveDefense() const {
        return (defense + status.DefenseBonus()) * status.DefenseMultiplier() * (1.0f - kCrushPerStack * static_cast<float>(crush));
    }
};

struct DamageResult {
    float dealt = 0.0f;
    bool defeated = false;
};

class UnitSystem {
public:
    void SpawnTrainingGround(const World& world, const TrainingGroundConfig& config);
    void Clear() { units_.clear(); }
    // Phase 4B: a wild animal; reuses a free slot so ids stay small and stable. Returns its id.
    int AddUnit(const Unit& unit);
    struct Death {
        int id = -1;
        UnitKind kind = UnitKind::Wild;
        int species = -1;
        Vector2 position{0.0f, 0.0f};
        DamageSource killer = DamageSource::Pet;
        bool petHelped = false;     // the active pet damaged / controlled it within the assist window
        bool reservePetKill = false; // Phase 4F: a leftover attack of a pet that has since been recalled
        bool playerHelped = false;
    };
    std::vector<Death> TakeDeaths();
    float Clock() const { return clock_; }
    // Phase 4F: the pet that earns EXP now. A change forgets every earlier touch: the new pet only gets
    // credit for what it does itself.
    void SetActivePet(int tag);
    void SetAssistWindow(float seconds) { assistWindow_ = seconds; }

    void Update(float dt, World& world, CollisionSystem& collision, Player& player, EffectsSystem& effects);

    // Final damage = raw x 100 / (100 + Defense) (GAME_DESIGN.md section 17).
    // Phase 4G: a direct hit on a boss close to one of its living weak points counts as a hit on that part.
    int WeakPoint(int id, Vector2 at) const;
    DamageResult Damage(int id, float rawDamage, Color numberColor, EffectsSystem& effects, bool smallNumber = false,
                        DamageSource source = DamageSource::Pet, int petTag = 0);
    void Knockback(int id, Vector2 direction, float strength);
    void ApplyStatus(int id, StatusType type, float duration, float strength, float strength2 = 0.0f, int maxStacks = 1,
                     int petTag = 0);

    // Mythical Glacial freeze (2026-12-10): 3 s on normal targets, 2.5 s on bosses (not cut by the boss hard-CC
    // rule), marked so it shatters off the body when it ends. False when it did not take hold.
    bool ApplyGlacialFreeze(int id, int petTag = 0);

    int UnitAt(Vector2 point, float extraRadius) const;          // -1 when none
    int NearestTo(Vector2 point, float maxDistance, const std::vector<int>& exclude = {}) const;
    bool IsAlive(int id) const;
    Unit* Get(int id);
    const Unit* Get(int id) const;
    const std::vector<Unit>& Units() const { return units_; }
    std::vector<Unit>& MutableUnits() { return units_; }  // WildlifeSystem drives wild units

private:
    TrainingGroundConfig config_;
    std::vector<Unit> units_;
    std::vector<Death> deaths_;
    float clock_ = 0.0f;
    float assistWindow_ = 10.0f;
    int activePet_ = 0;
};

}  // namespace elymon
