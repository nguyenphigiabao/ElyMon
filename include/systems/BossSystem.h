#pragma once

#include <array>
#include <random>
#include <string>
#include <vector>

#include "data/BossDatabase.h"
#include "raylib.h"
#include "systems/UnitSystem.h"
#include "world/Terrain.h"

namespace elymon {

class World;
class Player;
class Pet;
class CollisionSystem;
class EffectsSystem;

// Phase 4G biome bosses (docs/BOSS_DESIGN.md). A boss is a Unit (kind Boss) so pets, skills, statuses and
// arrows hit it like any target; this system spawns it, runs its brain and owns its attacks:
//   BossStrike  a telegraphed area (circle, lane, cone, ring) that hits once when its delay ends
//   BossShot    something in flight (thrown log, thorn quill, razor leaf)
//   BossPatch   ground that stays (brambles, ice, gloom, spore clouds)
//   BossMinion  a helper unit of the boss (Duskweaver's shades, the Mycelium King's sporelings)
// Brains live in src/systems/VerdantBosses.cpp, TundraBosses.cpp, ShadowBosses.cpp, DunesBosses.cpp and
// CoastBosses.cpp and InfernoBosses.cpp (one file per biome).
enum class BossState : unsigned char { Idle, Emerge, Hunt, Windup, Act, Recover, Stagger, Return, Dying };
const char* BossStateName(BossState state);

enum class StrikeShape : unsigned char { Circle, Lane, Cone, Ring };
enum class StrikeLook : unsigned char { Slam, Gore, Charge, RootSpike, RootLine, Grasp, RootRing, Log,
                                       IcePillar, Hail, Snowball, FrostCone, Bite, Dive, Crash, Claw, Tail, FrostRing, IceField, Erupt,
                                       Rend, WebLine, ShadowRise, Pounce, Lash, SporePop, FungalRing, Vein, Sprout,
                                       SandBreak, AmberRing, SandLane, ThornBloom, SolarHammer, Sandstorm, Awakening,
                                       TideWing, TideWave, Undertow, Breach, Ripple, TentacleSlam, TentacleSweep, InkSplash,
                                       Whirlpool, Geyser, Tsunami,
                                       // Inferno Highlands (src/systems/InfernoBosses.cpp)
                                       MoltenBite, CoalImpact, MagmaLane, LavaErupt, HeatWave, DragonClaw, FireBreath,
                                       TailSweep, WingGust, Meteor, LavaFlood, SkyCrash,
                                       // Celestials (src/systems/CelestialBosses.cpp): crystal blows tinted by the biome
                                       CrystalSlash, CrystalBurst, CrystalSpire, CrystalLane, CrystalRing, CrystalStar };
inline bool IsCelestialLook(StrikeLook l) { return l >= StrikeLook::CrystalSlash && l <= StrikeLook::CrystalStar; }

struct BossStrike {
    StrikeShape shape = StrikeShape::Circle;
    StrikeLook look = StrikeLook::Slam;
    Vector2 position{0.0f, 0.0f};
    float angle = 0.0f;
    float radius = 80.0f;     // circle / cone / ring outer
    float inner = 0.0f;       // ring / cone inner
    float length = 0.0f;      // lane
    float half = 0.0f;        // lane half width
    float spread = 1.0f;      // cone, radians (full)
    float delay = 1.0f;
    float delayTotal = 1.0f;
    float linger = 0.0f;      // seconds its art stays after the hit
    float damage = 0.0f;      // 0 = telegraph only
    float push = 0.0f;
    float root = 0.0f;
    float patch = 0.0f;       // > 0: leaves a bramble / frost patch of this radius
    float chill = 0.0f;       // > 0: slows what it hits by this much for 2 s (frost)
    float poison = 0.0f;      // > 0: poison stacks added to what it hits (Shadow Woods)
    float stun = 0.0f;        // > 0: stuns what it hits for this long (Golden Dunes, earth)
    int frost = 0;            // > 0: frost stacks added (Frozen Tundra); enough of them freeze the target
    float burn = 0.0f;        // > 0: burn stacks added (Inferno Highlands)
    int boss = -1;            // owner slot
    bool bound = true;        // cancelled when the boss is staggered or dies
    bool quiet = false;       // no telegraph of its own (a lane already shows it)
    bool fired = false;
    bool hitPlayer = false;   // it fired and struck the player
    bool live = true;
    float seed = 0.0f;        // art variation
    int group = 0;            // > 0: strikes of one attack hurt each target once (a lane of spikes)
    int minion = -1;          // unit that delivers it (a shade, a sporeling): cancelled when that one is gone
    int part = 0;             // drawing only: its place in the move (quake step, Thorn Bloom centre = 0, ring number)
};

struct BossShot {
    enum class Look : unsigned char { Log, Quill, Leaf, Snowball, Icicle, Shard, Web, SporePod, Spore, Ink, Venom, Spray, Coal, Meteor, Crystal };
    Look look = Look::Log;
    Vector2 from{0.0f, 0.0f}, to{0.0f, 0.0f};  // Log: an arc that lands on a strike
    Vector2 position{0.0f, 0.0f};
    Vector2 velocity{0.0f, 0.0f};
    float age = 0.0f;
    float life = 1.0f;
    float radius = 16.0f;
    float damage = 0.0f;
    float root = 0.0f;        // Web: holds what it hits in place
    float poison = 0.0f;      // poison stacks on a hit
    int frost = 0;            // frost stacks on a hit
    float burn = 0.0f;        // burn stacks on a hit
    float stun = 0.0f;        // Celestial shards: seconds stunned (Solar)
    float chill = 0.0f;       // Celestial shards: slow (Tidal)
    float spin = 0.0f;
    int boss = -1;
};

struct BossPatch {
    enum class Look : unsigned char { Bramble, Frost, Gloom, Spores, Ink, Lava, Ice };  // Ice: Frostwing's field, one sheet
    Look look = Look::Bramble;
    Vector2 position{0.0f, 0.0f};
    float radius = 70.0f;
    float age = 0.0f;
    float life = 6.0f;
    float damage = 8.0f;
    float slow = 0.5f;
    float poison = 0.0f;      // poison stacks per tick (spore clouds)
    int frost = 0;            // frost stacks per tick (frost ground)
    float burn = 0.0f;        // burn stacks per tick (lava)
    float tick = 0.0f;
    float rotation = 0.0f;
    float grow = 0.0f;        // seconds it takes to spread from its middle to `radius` (0 = there at once)
    int boss = -1;
    float Reach() const {     // how far it has spread: what is drawn is what hurts
        const float left = grow > 0.0f && age < grow ? 1.0f - age / grow : 0.0f;
        return radius * (1.0f - left * left * left);
    }
};

// Body pose for the renderer (smoothed here, so drawing only reads it).
struct BossPose {
    float walk = 0.0f;        // gait phase
    float moving = 0.0f;      // 0..1
    float head = 0.0f;        // head turn (radians, relative to the body)
    float headReach = 0.0f;   // head pushed forward / pulled back (art radii)
    float crouch = 0.0f;      // 0..1 gathered before a charge, slumped when staggered
    float roar = 0.0f;        // 0..1
    float shake = 0.0f;       // trembling (wind-ups)
    float lean = 0.0f;        // body twist (radians)
    std::array<float, 2> armAngle{0.0f, 0.0f};   // left, right: swing outwards from rest (radians)
    std::array<float, 2> armReach{0.0f, 0.0f};   // extra length (0..1)
    std::array<float, 2> armLift{0.0f, 0.0f};    // 0 ground .. 1 raised high
    float core = 0.0f;        // glow of the heart / spirals 0..1
    float wing = 0.0f;        // wing beat phase
    float wingSpread = 0.0f;  // 0 folded .. 1 spread wide
    float tail = 0.0f;        // tail swing (radians)
    float breath = 0.0f;      // 0..1 jaws open / breath pouring out
    float cap = 0.0f;         // Mycelium King: cap tipped back (gills showing) 0..1
    float sink = 0.0f;        // 0 standing .. 1 gone into the ground / the shadows
    float vent = 0.0f;        // Thorn Colossus: core shutters 0 shut .. 1 wide open
    float veins = 0.0f;       // Thorn Colossus: sunlight running through the body veins 0..1
    float turn = 0.0f;        // smoothed turning speed (radians / s), for leaning into turns
    float facing = 0.0f;      // facing seen last frame
    float flinch = 0.0f;      // 1 when just hit, fades out
};

// A helper unit driven by its boss (UnitKind::BossPart, not a weak point): a Duskweaver shade, a sporeling or an
// Abyssal Kraken tentacle (rises from a hole, slams along its lane, lies there to be cut, sinks back).
struct BossMinion {
    enum class Kind : unsigned char { Shade, Sporeling, Tentacle };
    Kind kind = Kind::Shade;
    int unit = -1;
    float angle = 0.0f;       // shade: place on the circle round the prey
    float timer = 0.0f;       // seconds until it pounces / swells (< 0: done)
    float age = 0.0f;
    int step = 0;             // 0 moving, 1 winding up, 2 striking
    Vector2 to{0.0f, 0.0f};   // where it strikes
    float walk = 0.0f;        // gait phase (drawing)
    Vector2 from{0.0f, 0.0f}; // tentacle: the hole it rises from (its lane runs from here along `angle`)
    float length = 0.0f;      // tentacle: lane length
    float lie = 0.0f;         // tentacle: seconds it lies on the ground after the slam
};

struct Boss {
    int def = -1;
    int unit = -1;
    BossState state = BossState::Idle;
    float stateTime = 0.0f;
    float stateLength = 0.0f;
    std::string move;                // running move id
    int step = 0;                    // sub-step of the move (second charge, next slam...)
    std::vector<float> cooldowns;    // per move
    float moveLag = 0.0f;            // pause between moves
    Vector2 home{0.0f, 0.0f};
    Vector2 aim{0.0f, 0.0f};         // locked target point
    Vector2 dir{1.0f, 0.0f};
    float travelled = 0.0f;
    float dropTimer = 0.0f;
    bool hitPlayer = false, hitPet = false;
    int phase = 1;
    bool enraged = false;
    bool engaged = false;            // HUD bar, arena ring, rotation hold
    float idleTimer = 0.0f;
    float outside = 0.0f;            // the player left the arena / leash
    std::vector<int> nodes;          // resin node unit ids
    int nodesBroken = 0;
    float exposed = 0.0f;            // seconds of extra damage left
    float exposedTotal = 1.0f;
    int arm = 0;                     // arm used by the running move (0 left, 1 right, 2 both)
    std::string lastMove;
    bool airborne = false;           // Frostwing Dragon in the air: out of reach, takes little damage
    bool burrowed = false;           // Rimefang under the snow: only a moving mound, takes little damage
    float altitude = 0.0f;           // 0 ground .. 1 high (drawing)
    Vector2 orbit{0.0f, 0.0f};       // centre of a flight / circling run
    std::vector<BossMinion> minions; // shades, sporelings
    float regrow = 99.0f;            // seconds since the weak points last grew back (drawing)
    float clock = 0.0f;              // UnitSystem clock when the running move began (who hit it since)
    float regenShown = 0.0f;         // healing not yet shown as a floating number (Azure Coast)
    float regenTimer = 0.0f;
    int shieldPhase = 1;             // last phase that granted the enrage shield (Thorn Colossus)
    int leaps = 0;                   // Thorn Colossus Leaps this fight: one per phase at most (owner, 2026-12-05)
    bool shielded = false;           // the enrage shield is up (drawing, HUD, "ARMOR BROKEN!")
    // Celestials (2026-12-13): rolled level, damage multiplier for it, the crystal it rose from (CelestialSystem index).
    int level = 0;
    float power = 1.0f;
    int crystal = -1;
    float heal = 0.0f;               // seconds left of the glow of a heal it received (drawing)
    BossPose pose;
};

class BossSystem {
public:
    struct Context {
        World* world = nullptr;
        CollisionSystem* collision = nullptr;
        UnitSystem* units = nullptr;
        EffectsSystem* effects = nullptr;
        Player* player = nullptr;
        Pet* pet = nullptr;             // null when there is no pet
        bool playerProtected = false;
        bool shifting = false;          // a biome shift is under way: no new Sub-Boss until its last step is done
    };
    struct Event {
        enum class Kind : unsigned char { Engaged, Phase, Exposed, Withdrew, NodeBroken } kind = Kind::Engaged;
        int def = -1;
        int value = 0;
    };
    struct Report {
        std::string killer;          // last boss that hurt the player ("" = none)
        std::vector<Event> events;
    };

    void Init(const BossDatabase* db) { db_ = db; }
    bool Enabled() const { return db_ != nullptr && !db_->Bosses().empty(); }
    const BossDatabase* Database() const { return db_; }
    const BossDef* Def(int index) const;
    const BossDef* DefOf(const Boss& b) const { return Def(b.def); }

    void Reset(UnitSystem* units);     // new run: nothing alive, Sub Bosses may appear at once
    Report Update(float dt, const Context& ctx);

    // --- Main Boss summoning ---
    // The shrine where `biome`'s Main Boss is called: the boss clearing of the region that shows the biome.
    bool Shrine(const World& world, Biome biome, Vector2& out) const;
    // Main Boss whose shrine is within reach of `at` (-1 = none).
    int ShrineNear(const World& world, Vector2 at) const;
    bool MainActive() const;
    bool Summon(int def, const Context& ctx);           // false: already active / no clearing
    static ItemId SummonItem(const BossDef& def);

    // Sub Boss lair in the region showing the biome (reproducible per region and number of defeats).
    bool Lair(const World& world, int def, Vector2& out) const;
    // NPCs (2026-12-16): a lair never lands this close to where a quest giver stands.
    void SetLairAvoid(std::vector<Vector2> points, float radius) { lairAvoid_ = std::move(points); lairAvoidRadius_ = radius; }
    int Spawn(int def, Vector2 at, UnitSystem& units, bool engaged = false);  // returns the boss slot

    // A boss unit died (UnitSystem::TakeDeaths). Returns the boss def, or -1 (a node, or not a boss).
    int OnDeath(const UnitSystem::Death& death, const Context& ctx);
    void OnPlayerDied(const Context& ctx);              // Sub Bosses go home and heal, the Main Boss sleeps again
    void OnShiftEnd(const Context& ctx);                // idle Sub Bosses move with their biome
    // Celestials: a new one rising from crystal `crystal` (level rolled by the caller); returns the slot or -1.
    int SpawnCelestial(int def, int level, int crystal, Vector2 at, Vector2 face, UnitSystem& units);
    // A Celestial leaves the world (its biome shifted away): it dissolves into light, no reward.
    void DissolveCelestial(int slot, const Context& ctx);
    int CelestialCount() const;
    bool Engaged() const;                               // an encounter holds the biome rotation

    const std::vector<Boss>& Bosses() const { return bosses_; }
    const Boss* ActiveBoss() const;                     // the one on the HUD (null = none)
    int OwnerOf(int unit) const;                        // boss body unit of a boss / weak point / helper (-1 = none)
    const std::vector<BossStrike>& Strikes() const { return strikes_; }
    const std::vector<BossShot>& Shots() const { return shots_; }
    const std::vector<BossPatch>& Patches() const { return patches_; }
    float ArenaRadius() const { return db_ != nullptr ? db_->Rules().arenaRadius : 780.0f; }

    // Save: seconds until each Sub Boss returns and how often each boss was defeated.
    float RespawnTimer(int def) const { return def >= 0 && def < static_cast<int>(respawn_.size()) ? respawn_[static_cast<std::size_t>(def)] : 0.0f; }
    int Defeats(int def) const { return def >= 0 && def < static_cast<int>(defeats_.size()) ? defeats_[static_cast<std::size_t>(def)] : 0; }
    void Restore(int def, float respawn, int defeats);

    // Weak point positions (fractions of the art radius, boss space), for the renderer and tests.
    static Vector2 NodeOffset(int node);
    void DevForceMove(const std::string& move) { forced_ = move; }  // screenshots / tests: next move

    // Elemental afflictions from boss attacks (trial numbers, docs/BOSS_DESIGN.md "Hieu ung nguyen to").
    static constexpr int kFrostToFreeze = 4;       // frost stacks that freeze the player / pet
    static constexpr float kFrostWindow = 6.0f;    // stacks fade this long after the last one
    static constexpr float kFreezeGuard = 2.5f;    // after a thaw a blow that freezes at once only slows for this long
    static constexpr float kFreezeSeconds = 1.6f;
    static constexpr float kPoisonDps = 4.0f;      // per stack
    static constexpr float kPoisonSeconds = 5.0f;
    static constexpr int kPoisonMaxStacks = 4;
    static constexpr float kStunMax = 1.2f;
    static constexpr float kStunGuard = 1.4f;      // after a stun ends, no new stun for this long
    static constexpr float kBurnDps = 4.0f;        // per stack (Inferno Highlands)
    static constexpr float kBurnSeconds = 4.0f;
    static constexpr int kBurnMaxStacks = 3;
    static constexpr float kIceGrow = 0.7f;        // Glacial Dominion: the sheet of ice runs out to its rim in this time
    int FrostStacks(bool player) const { return frost_[player ? 0 : 1]; }

private:
    friend struct BossBrain;
    Boss* Find(int def);
    void UpdateBoss(Boss& b, int slot, float dt, const Context& ctx, Report& report);
    void UpdateStrikes(float dt, const Context& ctx, Report& report);
    void UpdateShots(float dt, const Context& ctx, Report& report);
    void UpdatePatches(float dt, const Context& ctx, Report& report);
    void UpdateSpawns(float dt, const Context& ctx);
    void Remove(Boss& b, UnitSystem& units);
    void Withdraw(Boss& b, const Context& ctx, Report& report);
    bool HitPlayer(const BossDef& def, Vector2 from, float damage, float push, float root, const Context& ctx, Report& report);
    bool HitPet(Vector2 from, float damage, float push, float root, const Context& ctx);
    void StampMove(int slot, BossShot& shot) const;  // afflictions of the boss's running move
    // Poison stacks, a stun and frost stacks on the player (true) or the pet (false), after a hit landed.
    void Afflict(bool player, float poison, float stun, int frost, const Context& ctx, float burn = 0.0f);
    void UpdateAfflictions(float dt, const Context& ctx);
    void Regenerate(Boss& b, float dt, const Context& ctx);  // Azure Coast bosses heal over time (Decay cuts it)
    void HitBuildings(Vector2 at, float radius, float damage, const Context& ctx);
    void FireStrike(BossStrike& s, const Context& ctx, Report& report);
    void AddPatch(int slot, Vector2 at, float radius, const char* kind = nullptr);
    int AddMinion(Boss& b, BossMinion::Kind kind, Vector2 at, float hp, float radius, UnitSystem& units);
    void DropMinion(Boss& b, std::size_t index, UnitSystem& units, EffectsSystem& fx, bool pop);
    void CancelStrikes(int slot);
    void BreakNode(Boss& b, int nodeUnit, const Context& ctx);
    void SeverTentacle(Boss& b, Vector2 at, const Context& ctx);  // Abyssal Kraken (src/systems/CoastBosses.cpp)
    void SetState(Boss& b, BossState state, float length);
    void PlaceNodes(Boss& b, UnitSystem& units, bool create);
    float Rand(float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng_); }

    const BossDatabase* db_ = nullptr;
    std::vector<Boss> bosses_;   // slots stay stable while a boss lives
    std::vector<Vector2> lairAvoid_;
    float lairAvoidRadius_ = 0.0f;
    std::vector<BossStrike> strikes_;
    std::vector<BossShot> shots_;
    std::vector<BossPatch> patches_;
    std::vector<float> respawn_;
    std::vector<int> defeats_;
    std::vector<Event> pending_;
    int nextGroup_ = 1;
    int groupHitPlayer_ = 0, groupHitPet_ = 0;  // newest group that already hurt the player / the pet
    Vector2 pushPlayer_{0.0f, 0.0f};
    Vector2 pushPet_{0.0f, 0.0f};
    std::array<int, 2> frost_{0, 0};             // player, pet
    std::array<float, 2> frostTimer_{0.0f, 0.0f};
    std::array<float, 2> stunGuard_{0.0f, 0.0f}, freezeGuard_{0.0f, 0.0f};
    std::string forced_;
    std::mt19937 rng_{20261202u};
};

}  // namespace elymon
