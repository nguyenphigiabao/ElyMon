#pragma once

#include <array>
#include <future>
#include <random>
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>

#include "core/Armor.h"
#include "core/Bestiary.h"
#include "core/Weapons.h"
#include "core/Config.h"
#include "core/Economy.h"
#include "core/GameTypes.h"
#include "core/Quests.h"
#include "data/PetDatabase.h"
#include "entities/Pet.h"
#include "entities/Player.h"
#include "systems/AudioSystem.h"
#include "systems/CombatSystem.h"
#include "systems/EffectsSystem.h"
#include "systems/EquipmentSystem.h"
#include "systems/Notifications.h"
#include "systems/PetController.h"
#include "systems/ResourceSystem.h"
#include "systems/SkillSystem.h"
#include "systems/UnitSystem.h"
#include "systems/BossSystem.h"
#include "systems/CelestialSystem.h"
#include "systems/WildlifeSystem.h"
#include "systems/WorldEventSystem.h"
#include "systems/EnvironmentSystem.h"
#include "world/CollisionSystem.h"

namespace elymon {

class World;

// Why a pet cannot be equipped right now (Phase 4F).
// MythicLocked: a Mythical pet the player has not unlocked (GameSession::MythicalPicks).
enum class PetSwapBlock { None, PlayerDead, NotOwned, AlreadyActive, KnockedOut, Cooldown, Busy, MythicLocked };
enum class PetOrigin { Starter, Tamed, Purchased };
// Base Pet Expansion: why the Advanced Pet Shop will not sell a pet right now.
enum class PetBuyResult { Success, NotForSale, Locked, Owned, NoGold, NoItem };

enum class CastMode { Indicator, Instant };  // Settings: Quick Cast with Indicator / Instant Quick Cast

// Everything that belongs to one play-through: the player, their tools and items,
// the active pet, training targets, resource nodes and in-world feedback.
class GameSession {
public:
    struct FrameInput {
        Vector2 move{0.0f, 0.0f};
        Vector2 aimWorld{0.0f, 0.0f};
        bool useHeld = false;        // left mouse button held (tools)
        bool usePressed = false;     // left mouse button pressed this frame (Apple, Feeder)
        int selectItem = -1;         // hotbar slot (0-8, keys 1-9) chosen this frame, or -1
        bool commandPressed = false; // right mouse button
        bool commandHeld = false;    // right mouse button held (riding: the mount keeps heading for the cursor)
        bool recallPressed = false;  // Space
        bool sprint = false;         // Shift held
        std::array<bool, kSkillSlotCount> skillPressed{};
        std::array<bool, kSkillSlotCount> skillReleased{};
        bool cancelBowDraw = false;  // building and storage consume the mouse
        bool allowTaming = true;
        bool ctrlDown = false;
        bool mountToggle = false;    // Left Ctrl tapped alone (Saddle: get on / off)
        CastMode castMode = CastMode::Indicator;
    };

    void Init(const GameConfig& config, const EquipmentConfig& equipment, const PetDatabase* pets, World& world,
              AudioSystem* audio);
    // Phase 4B: wild animals (call before Init / StartNewRun; null = no wildlife, e.g. older tests).
    void SetWildlife(const WildlifeDatabase* db) { wildlife_.Init(db); }
    const WildlifeSystem& Wildlife() const { return wildlife_; }
    // Phase 4G: biome bosses (call before Init / StartNewRun; null = none). src/core/BossActions.cpp.
    void SetBosses(const BossDatabase* db) { bosses_.Init(db); }
    const BossSystem& Bosses() const { return bosses_; }
    int NearbyShrine(const World& world) const;   // Main Boss that can be called from here (-1 = none)
    bool OfferSummonItem(World& world);           // G at a shrine: consumes the offering and wakes the Main Boss
    // Screenshots / tests: next to the player (Sub) or at its arena, moving the player there (Main).
    bool DevSpawnBoss(const std::string& id, World& world);
    void DevForceBossMove(const std::string& move) { bosses_.DevForceMove(move); }
    void DevDamageBoss(const std::string& id, float damage, bool weakPoints);
    // Celestial Crystal System (2026-12-13): crystal rules from data/celestials.json (call after SetBosses, before
    // Init / StartNewRun; the Celestial bosses come in the BossDatabase). src/core/BossActions.cpp.
    bool LoadCelestials(const std::string& path) { celestials_.Init(&bosses_); return celestials_.Load(path); }
    const CelestialSystem& Celestials() const { return celestials_; }
    CelestialSystem& MutableCelestials() { return celestials_; }
    // Screenshots / tests: a crystal of `biome` and `tier` at `at` (joins this cycle); returns its index.
    int DevPlaceCrystal(Vector2 at, Biome biome, int tier, int cluster = -1) { return celestials_.DevPlace(at, biome, tier, cluster); }
    // Celestial Test (--celestial-test): a crystal of `biome`/`tier` that always wakes, at `level` (0 = its band),
    // just inside its reach; `prepare` = also the Boss Test kit (player Lv 50 + gear, pet Lv 40 with every skill).
    void DevCelestialTest(Biome biome, int tier, int level, bool prepare, World& world);
    // Celestial Test: Lv 50, the Shop weapons with the ElemenStaff in hand, Meat, Starfall Glaive (also after a respawn).
    void DevCelestialKit();
    // Boss Test (owner 2026-12-24): every weapon (DevArsenal), all 48 pets, 10 000 Gold, the materials every armour
    // set costs, Meat, Salves and what the boss `id` asks for. Also after a respawn.
    void DevBossKit(const std::string& id);
    // Celestial Test: all 30 Base and 18 Mythical pets owned (Lv 40, every rank).
    void DevOwnAllPets();
    // Celestial Test: swap to any pet at once: no swap cooldown, the new pet at full HP. The world (and the
    // Celestials) stays as it is.
    void DevSwapPet(const std::string& petId, World& world);

    // --- Bestiary (2026-12-27, src/core/Bestiary.cpp, docs/BESTIARY_WORLD_EVENTS_PLAN.md) ---
    // Every creature of the data files with what the player knows of it. Reading it never unlocks anything.
    std::vector<BestiaryEntry> BestiaryEntries() const;
    // The lines of its page (label, text): only what the state of the entry allows to tell.
    std::vector<std::pair<std::string, std::string>> BestiaryFacts(const BestiaryEntry& entry) const;

    // --- Dynamic World Events (2026-12-27, src/core/EventActions.cpp, docs/BESTIARY_WORLD_EVENTS_PLAN.md) ---
    bool LoadEvents(const std::string& path) { return events_.Load(path); }  // before StartNewRun; not loaded = no events
    const WorldEventSystem& Events() const { return events_; }
    WorldEventSystem& MutableEvents() { return events_; }  // tests
    // The sky an Elemental Storm holds over its biome (Weather::Count: none). Game hands it to the EnvironmentSystem.
    Weather EventSky() const;
    // A place for an event of `kind`, in the biome the player stands in. False: none among `tries` random spots.
    bool FindEventSpot(const World& world, WorldEventKind kind, int tries, WorldEvent& out, float distance = 0.0f);
    // Dev: this event right now, near the player; warn = with its warning first.
    void DevStartEvent(WorldEventKind kind, bool warn, float distance, World& world);  // distance 0 = the usual one

    // --- NPCs & Quests (2026-12-16, src/core/NpcActions.cpp, docs/NPC_QUEST_DESIGN.md) ---
    static constexpr float kNpcTalkRange = 175.0f;   // player edge to the NPC: "E - Talk"
    static constexpr float kNpcRadius = 34.0f;       // body footprint (drawing and spacing; NPCs never block anyone)
    static constexpr float kNpcSubBossClear = 2400.0f;  // NPCs never stand this close to a Sub-Boss (lair, home, body)
    static constexpr float kNpcArenaClear = 1900.0f;    // ... nor to a boss arena / the sea lair
    const QuestBook& Quests() const { return quests_; }
    QuestBook& MutableQuests() { return quests_; }   // tests
    int NearbyNpc() const;                           // NPC within talk range (-1 = none)
    QuestState NpcState(int npc) const { return quests_.State(npc, player_.Level(), player_.Items()); }
    int QuestProgress(int npc) const { return quests_.Progress(npc, player_.Items()); }
    bool CanAcceptQuests() const { return shiftPhase_ != ShiftPhase::Shifting; }  // the land holds still first
    bool AcceptQuest(int npc, World& world);
    bool TurnInQuest(int npc);
    bool AbandonQuest(int npc);
    bool RotationHeld() const { return quests_.HoldsShift() || bosses_.Engaged(); }
    bool ShiftHeldByQuest() const { return quests_.HoldsShift(); }
    // Music (2026-12-17): the track for the fights in progress - a Sub / Main Boss first, then an Ancient
    // Celestial (smaller Celestials never), else exploring. Music() holds a battle track kMusicHold seconds
    // after the fight lets go, so a boss stepping back for a moment does not flip the music.
    static MusicTrack MusicFor(const BossSystem& bosses);
    MusicTrack Music() const { return music_; }
    static constexpr float kMusicHold = 2.5f;
    // A fresh spot in the region the NPC's biome shows now. Free: every NPC without an accepted quest (shift end,
    // new run); Missing: only NPCs that have no spot (a loaded save); All: everyone (dev jumps).
    enum class NpcPlace { Free, Missing, All };
    void PlaceNpcs(const World& world, NpcPlace which = NpcPlace::Free);
    // Where an NPC of `biome` may stand (tests and placement): its biome, dry walkable land, room round it, away from
    // Sub-Bosses, arenas, the camp, landmarks, buildings, props, dangerous nests and crystals.
    // nests = false: aggressive nests are not held against the spot (a load keeps an NPC that a nest grew near).
    bool NpcSpotOk(const World& world, Biome biome, Vector2 p, bool relaxed = false, bool nests = true) const;
    struct NpcVisual {
        float wave = 0.0f;     // > 0: greeting hop when the player walks up
        float cheer = 0.0f;    // > 0: reward jump
        bool facingLeft = false;
        bool near = false;     // the player is close (name plate)
    };
    const NpcVisual& NpcLook(int npc) const { return npcLook_[static_cast<std::size_t>(npc)]; }
    void SetTalkingNpc(int npc) { talkingNpc_ = npc; }
    int TalkingNpc() const { return talkingNpc_; }
    void DevMeetNpc(int npc, World& world);  // dev / screenshots: the player beside that NPC
    void DevQuestDemo(World& world);         // dev: Lv 20, three quests accepted, one ready to turn in

    // --- Phase 4B: Player Death & Respawn (PHASE_4_PLAN section 14.1) ---
    struct DeathReport {
        int level = 1;                    // what the player had when they died (all of it is lost)
        int experience = 0;
        Inventory items;
        std::vector<std::string> tools;   // crafted tools that were lost
        std::string killer;               // "Wolf", ...
        std::string petName;              // kept
        int petLevel = 0;
        bool petKnockedOut = false;
        int discoveredBiomes = 0;         // world progress (kept)
    };
    bool PlayerDead() const { return dead_; }
    const DeathReport& LastDeath() const { return death_; }
    int Deaths() const { return deaths_; }
    // Back at the camp with full HP and the starter items; the penalty was applied once at death.
    void Respawn(World& world);
    float RespawnProtection() const { return protection_; }

    // --- Demo Save System (Phase 4C-3, docs/SAVE_SYSTEM.md; src/core/SessionSave.cpp) ---
    // The whole play-through as JSON: player, inventory, pet, buildings + chests + windmills, loot
    // bags, rotation, exploration and the death state (always after the death penalty).
    nlohmann::json CaptureSave(const World& world) const;
    // Validates everything first and only then replaces the current run (a bad save never half-loads).
    // Wild animals start fresh; a save made mid-shift resumes on the finished layout.
    bool RestoreSave(const nlohmann::json& data, World& world, std::string* error = nullptr);
    static std::uint32_t SavedWorldSeed(const nlohmann::json& data);  // 0 when absent
    // Tests / screenshots: dies at once (penalty and Death Screen as usual). `sample`: first a Level 8
    // explorer with resources and two tools, killed by a Wolf (a filled-in Death Screen).
    void DevKillPlayer(bool sample = false);
    int DevSpawnWild(const std::string& speciesId, Vector2 at);
    void DevSampleItems();  // screenshots: Lv 6, three tools, a Bow + Arrows, food and animal materials
    void DevDamageWild(int unitId, float damage, bool byPlayer);  // tests: a hit as if from the player / pet
    void DevClearWildlife();  // tests: no nests, no animals (isolated AI checks)
    void RebuildWildlife(World& world);  // fresh nests for the current layout (dev jumps)
    // New Game: bare hands, a free Apple Crossbow and the chosen starter pet at Level 1.
    void StartNewRun(World& world, const std::string& starterPetId = {}, const std::string& playerName = {});
    void Update(float dt, const FrameInput& input, World& world);

    const char* PlacementIssue(const World& world, BuildingKind kind, Vector2 position) const;
    bool PlaceBuilding(World& world, BuildingKind kind, Vector2 position);
    bool RemoveBuilding(World& world, int id);
    int NearbyChest(const World& world) const;
    // G next to the pet (owner 2026-12-09): one Meat heals it petMeatHeal HP.
    bool PetWithinMeatReach() const;
    bool FeedPetMeat();   // false = nothing happened (denied with a message)
    void TransferChest(World& world, int id, bool deposit, int slot);
    CraftResult Craft(ToolKind kind);
    // Phase 4C-1: Bow and Arrows (Crafting menu).
    CraftResult CraftItem(ItemId item);
    bool CanCraftItem(ItemId item) const;
    // Hotbar: slot 0-8 in hand. Empty slot or a material = bare hands. Slots 1-3 of tools not crafted yet
    // are locked hints (Q7): selecting one explains how to craft it.
    bool SelectSlot(int slot);
    TradeResult TradeAtShop(const ShopOffer& offer, TradeSide side);
    int SelectedSlot() const { return selectedSlot_; }
    bool SelectTool(ToolKind kind);
    // Inventory screen operations (they keep the hand in sync).
    void InventoryMove(int from, int to);
    void InventoryDrop(int slot);  // the whole stack goes on the ground as a loot bag in front of the player
    void InventoryQuickMove(int from);
    void InventorySplit(int from);
    void InventorySort();
    // Equipment (Inventory tabs "Player Equipments" / "Pet Equipments"). The player's gear is part of the
    // Inventory (lost on death); the pet's gear stays on whichever pet is active and is kept on death.
    bool EquipFromSlot(int slot);               // the Equipment item in that inventory slot goes on (old one comes back)
    bool UnequipGear(bool pet, int gearSlot);   // back into the inventory (false: no room)
    const std::array<ItemId, kPetGearSlots>& PetGear() const { return petGear_; }
    ItemId PetWorn(PetGearSlot slot) const { return petGear_[static_cast<std::size_t>(slot)]; }
    void SyncGear();                            // DuckFeed Boots / Pet Float -> water walking; armour -> Armor, Max HP
    const GearStats& Gear() const { return gearStats_; }  // what the worn armour adds (recomputed every frame)
    float CelestialWardCooldown() const { return wardCooldown_; }
    void DevWearArmor(ArmorSet set);            // dev: the four pieces of a set straight onto the player
    void DevShopSample();
    void DevGiveWeapon(WeaponKind kind, bool select);  // dev: the weapon into the bag (and in hand)                       // dev: Lv 30, Gold, armour materials, Knight helmet + chest worn
    void DevWaterGear();                        // dev: wear the boots + float, carry the Serpent Fang
    bool HoldingSerpentFang() const;
    bool HoldingCleaver() const;
    // Weapon Expansion (2026-12-15, src/core/WeaponActions.cpp): the Shop weapon in hand (None otherwise).
    WeaponKind HeldWeapon() const;
    // Arcane Staff evolution and the ElemenStaff (owner 2026-12-21). Stacks: kills made with the Arcane Staff (animal 1,
    // Elite 3, Small / Large / Ancient Celestial 3 / 5 / 15, Sub-Boss 10, Main Boss 20), up to kStaffEvolution; kept on
    // death and in the save. The element of the ElemenStaff changes when its hotbar slot is pressed again.
    int StaffStacks() const { return staffStacks_; }
    int StaffElement() const { return staffElement_; }
    // Starfall Glaive (owner 2026-12-22): Celestial Energy stored (0..kGlaiveEnergyMax) and the Nova's cooldown left.
    int GlaiveEnergy() const { return glaiveEnergy_; }
    float NovaCooldown() const { return novaCooldown_; }
    void DevGlaiveEnergy(int energy) { glaiveEnergy_ = energy; }
    // The last Starfall Nova burst, for drawing only: where, how long ago, and the seed of its broken ground.
    struct NovaBlast {
        Vector2 at{0.0f, 0.0f};
        float age = 1000.0f;
        float seed = 0.0f;
        bool ground = true;  // false over water: nothing to break
    };
    const NovaBlast& LastNova() const { return nova_; }
    void AddStaffStacks(int stacks, Vector2 at);
    void DevStaffStacks(int stacks) { staffStacks_ = stacks; }
    void DevStaffKit();         // dev: Staff Test - Lv 50, Celestial armour, ElemenStaff + Arcane Staff (200 stacks) + Crystal Launcher, Meat
    void DevArsenal();          // dev: VFX Lab - Lv 50, hotbar 1-9 = the nine weapons, backpack row 1 = the other arms + ammunition
    void DevSwapHotbar();       // dev: VFX Lab (K) - hotbar <-> backpack row 1
    void DevStaffTargets();     // dev: Staff Test - a ring of animals (Elites too) round the player
    void CycleStaffElement();
    static int StaffStacksFor(const UnitSystem::Death& death, const WildSpecies* species, const BossDef* boss);
    // The Shop's answer for a buy (the ElemenStaff also needs the full evolution: LevelTooLow until then).
    TradeResult CheckShopBuy(const ShopOffer& offer) const;
    // Minimap waypoint (world coordinates, kept in the save since 2026-12-15).
    bool HasWaypoint() const { return hasWaypoint_; }
    Vector2 Waypoint() const { return waypoint_; }
    void SetWaypoint(Vector2 at) { waypoint_ = at; hasWaypoint_ = true; }
    void ClearWaypoint() { hasWaypoint_ = false; }
    struct WeaponAnim {
        WeaponKind weapon = WeaponKind::None;
        float time = 10.0f;      // seconds since the last attack started
        float duration = 0.3f;   // how long that attack's motion lasts
        bool charged = false;    // the last attack was the charged one
        int combo = 0;           // attack counter (Dual Daggers alternate hands)
        int step = 0;            // Starfall Glaive: move of the 3-hit combo (starts over after a pause)
        float charge = 0.0f;     // 0..1 while LMB is held after an attack
        bool charging = false;
        float cooldown = 0.0f;   // seconds until the next attack
        float cooldownTotal = 1.0f;  // what `cooldown` started from
        float interval = 1.0f;
        float dash = 0.0f;       // > 0 during Shadow Dash / Lunge
        Vector2 aim{1.0f, 0.0f}; // direction of the last attack
    };
    const WeaponAnim& Weapon() const { return weaponAnim_; }
    enum class ShotKind : std::uint8_t { Bolt, Orb, Shell, Shard, Wave, Field };
    struct WeaponShot {
        WeaponKind weapon = WeaponKind::None;
        ShotKind kind = ShotKind::Bolt;
        bool charged = false;
        Vector2 position{0.0f, 0.0f};
        Vector2 velocity{0.0f, 0.0f};
        float range = 600.0f;
        float travelled = 0.0f;
        float damage = 0.0f;
        float radius = 10.0f;      // collision radius (Wave: half width; Field: area)
        int pierce = 1;
        float age = 0.0f;
        float life = 0.0f;         // Field: seconds left
        float tick = 0.0f;
        float trail = 0.0f;        // VFX emission accumulator
        int element = 0;           // ElemenStaff: StaffElement of the shot / field
        int color = 0;             // Crystal Launcher sparks: prism colour
        bool done = false;
        std::vector<int> hit;      // units already hit (piercing shots / waves)
    };
    const std::vector<WeaponShot>& WeaponShots() const { return weaponShots_; }
    void CrushArmor(Unit& target, bool shieldBroke, Vector2 dir);  // one Armor Crush stack (+ shatter)
    // Execution Cleaver (owner, 2026-12-05; trial numbers): heavier and slower than a sword, crushes armour.
    static constexpr float kCleaverDamage = 180.0f;
    static constexpr float kCleaverSwings = 1.1f;     // swings per second (the sword: 2)
    static constexpr float kEliteEmblemChance = 0.08f;     // Guardian Emblem from an Elite beast (trial number)
    static constexpr float kSerpentFangDamage = 110.0f;    // trial numbers (Phase 4G buff round)
    static constexpr float kSerpentFangDecay = 0.7f;       // healing cut on what it hits
    static constexpr float kSerpentFangDecaySeconds = 5.0f;
    // Gives items to the player; what does not fit drops as a loot bag at `where` (Q6).
    void GiveItem(ItemId item, int amount, Vector2 where, bool showText = true);

    struct LootBag {
        Vector2 position{0.0f, 0.0f};
        std::vector<ItemStack> items;
        float life = 600.0f;
        float pickupDelay = 1.0f;  // a fresh bag waits a moment (and until the player has room)
        float bob = 0.0f;
    };
    const std::vector<LootBag>& Bags() const { return bags_; }
    struct ArrowShot {
        Vector2 position{0.0f, 0.0f};
        Vector2 velocity{0.0f, 0.0f};
        float travelled = 0.0f;
        float range = 700.0f;
        float damage = 10.0f;
        float stuck = -1.0f;  // >= 0: stuck in the ground / a tree, fading out
    };
    const std::vector<ArrowShot>& Arrows() const { return arrows_; }
    float BowDraw() const { return bowDraw_; }       // 0..1 while drawing
    float BowCooldown() const { return bowCooldown_; }
    bool UpgradeSkill(SkillSlot slot);  // spends a Skill Point (Ctrl+Q/E/F/R or the + button)

    // Skill aiming (Quick Cast with Indicator).
    bool IsAiming() const { return aimingSlot_ >= 0; }
    int AimingSlot() const { return aimingSlot_; }
    Vector2 AimPoint() const { return aimPoint_; }
    void CancelAim() { aimingSlot_ = -1; }

    Player& GetPlayer() { return player_; }
    const Player& GetPlayer() const { return player_; }
    const EquipmentSystem& Equipment() const { return equipment_; }
    const ResourceSystem& Resources() const { return resources_; }
    const EffectsSystem& Effects() const { return effects_; }
    void SetVfxQuality(int level) { effects_.SetQuality(level); }
    float TakeShakeTrauma() { return effects_.TakeShake(); }  // camera shake requests (visual only)
    const NotificationFeed& Notifications() const { return notifications_; }
    NotificationFeed& Notifications() { return notifications_; }
    const CollisionResult& LastCollision() const { return lastCollision_; }
    const UnitSystem& Units() const { return units_; }
    const CombatSystem& Combat() const { return combat_; }
    const SkillSystem& Skills() const { return skills_; }
    const PetController& PetAI() const { return petController_; }
    const PetDatabase* PetDb() const { return petDb_; }
    const ItemsConfig& Items() const { return config_.items; }
    const PetRulesConfig& PetRules() const { return config_.pets; }

    bool HasPet() const { return pet_.Valid(); }
    // Saddle (2026-12-19): ride a Mythical pet that wears it. The player moves at the pet's speed and footing,
    // Shift gallops on the mount's own stamina, and while riding any HP one of the two loses the other loses too.
    static constexpr float kMountStaminaMax = 100.0f;
    static constexpr float kMountRange = 260.0f;
    bool CanRide() const;
    bool Mounted() const { return mounted_; }
    float MountStamina() const { return mountStamina_; }
    bool ToggleMount();
    void DevMount();  // --mount-at: puts the Saddle on and rides at once
    void DevRideKit();  // --ride-test: Lv 50, every weapon and armour piece (Celestial worn), Saddle on the pet, all pets owned
    Pet& ActivePet() { return pet_; }
    const Pet& ActivePet() const { return pet_; }

    // --- Phase 4E: Taming & Elemental Bond (docs/TAMING_DESIGN.md) ---
    static constexpr float kTameInteractRange = WildlifeSystem::kTameInteractRange;
    static constexpr float kTameIndicatorRange = 260.0f;
    static constexpr float kTameChewSeconds = 2.0f;

    struct OwnedPetRecord {
        std::string id;
        int level = 1;
        int experience = 0;
        float hp = 1.0f;
        std::array<int, kSkillSlotCount> ranks{};
        float knockedOutFor = 0.0f;
        // Phase 4F (save v4)
        std::array<float, kSkillSlotCount> cooldowns{};
        std::array<float, kSkillSlotCount> cooldownTotals{};
        PetOrigin origin = PetOrigin::Tamed;
        EvolutionStage evolution = EvolutionStage::Basic;  // Mythical = a Mythical pet's own record
    };
    const std::vector<OwnedPetRecord>& PetCollection() const { SyncActivePetToCollection(); return petCollection_; }
    bool OwnsPetSpecies(const std::string& petId) const;
    // --- Phase 4F: Pet Collection & Swap (src/core/PetCollection.cpp, docs/PET_COLLECTION_DESIGN.md) ---
    static constexpr float kPetSwitchCooldown = 15.0f;
    const OwnedPetRecord* PetRecord(const std::string& petId) const;  // null = not owned
    Pet BuildPet(const OwnedPetRecord& record) const;  // the pet a record describes (stats, ranks...)
    PetSwapBlock CanEquipPet(const std::string& petId) const;
    std::string PetSwapMessage(PetSwapBlock block, const std::string& petId) const;
    // Swaps the active pet. Anything but None means nothing changed (no timer either).
    PetSwapBlock EquipPet(const std::string& petId, World& world, bool force = false);  // force: dev, skip the checks
    float PetSwitchCooldown() const { return switchCooldown_; }
    struct PetSwapVisual {  // the recalled pet fading out (drawing only)
        std::string petId;  // empty = nothing to draw
        Element element = Element::Neutral;
        Vector2 from{0.0f, 0.0f};
        float facing = 0.0f;
        float timer = 0.0f;
        float duration = 0.5f;
        float fxAccum = 0.0f;
    };
    const PetSwapVisual& SwapVisual() const { return petSwap_; }
    // Adds a pet to the collection (nothing if it is owned); allRanks spends every skill point.
    void OwnPet(const std::string& petId, int level, bool allRanks = false);
    bool IsActivePetSpecies(const std::string& petId) const;
    // --- Mythical pets (owner 2026-12-28, docs/MYTHICAL_PETS_DESIGN.md) ---
    // Every Base Pet at Lv 40 earns one pick among the Mythicals of its element, whichever the player likes. The
    // Base Pet stays; the Mythical is a pet of its own, at Lv 40 with every skill ranked (Lv 40 has exactly the
    // points for that). A pick is spent by owning the Mythical, so nothing extra is saved.
    int MythicalLevel() const { return config_.pets.mythicalLevel; }
    struct MythicPicks {
        int ready = 0;         // picks to spend now
        int owned = 0;         // Mythicals of the element already unlocked
        std::string nextPet;   // the best Base Pet that has not paid for a pick yet (empty = none owned)
        int nextLevel = 0;
    };
    MythicPicks MythicalPicks(Element base) const;
    // Spends a pick on `petId` and brings it to the player's side at once (into the collection when it cannot swap now).
    bool UnlockMythical(const std::string& petId, World& world);

    // --- Base Pet Expansion: Advanced Pet Shop (src/core/PetShop.cpp, docs/BASE_PETS_DESIGN.md) ---
    // An element's page opens for good once any pet of that element reaches kPetShopUnlockLevel.
    static constexpr int kPetShopUnlockLevel = 25;
    static constexpr int kShopPetLevel = kPetShopUnlockLevel;  // a bought pet joins at the level that opened its page
    bool PetShopUnlocked(Element element) const;
    std::uint32_t PetShopMask() const { return petShopUnlocked_; }
    PetBuyResult CheckBuyPet(const std::string& petId) const;
    std::string PetBuyMessage(PetBuyResult result, const std::string& petId) const;
    PetBuyResult BuyPet(const std::string& petId, World& world);  // pays once, adds the pet to the collection
    // Opens the pages earned by the pets' levels; `announce` = one notification per newly opened element.
    void CheckPetShopUnlocks(bool announce);
    void DevUnlockPetShop(std::uint32_t mask) { petShopUnlocked_ |= mask; }

    const Unit* NearbyTameable(float maxRange = kTameIndicatorRange) const;

    struct BondVisual {
        Vector2 position{0.0f, 0.0f};
        std::string petId;
        Element element = Element::Fire;
        float facing = 0.0f;
        float timer = 0.0f;
        float duration = 1.2f;
    };
    const std::vector<BondVisual>& BondVisuals() const { return bondVisuals_; }

    struct FoodToss {
        Vector2 from;
        Vector2 to;
        ItemId food;
        float progress = 0.0f;
    };
    const std::vector<FoodToss>& FoodTosses() const { return foodTosses_; }

    int CurrentTier() const { return equipment_.TierIndexForLevel(player_.Level()); }
    ToolStats SelectedToolStats() const;
    float AppleCooldown() const { return appleCooldown_; }
    float FeederCooldown() const { return feederCooldown_; }
    // Attack indicator under the cursor: 0 right after using the held item .. 1 = it can be used again.
    float AttackReady() const;
    float EatAnim() const { return eatAnim_; }
    float FeederAnim() const { return feederAnim_; }

    // Testing helpers (bound to F6-F10 only in builds with ELYMON_DEV_TOOLS).
    void DevGrantResources(int amount);
    void DevAddLevels(int levels, World& world);
    void DevAddPetLevels(int levels);

    // VFX Lab (--vfx-lab, Phase 3.5H-D): a throw-away run used to preview skills.
    // Pet at `petLevel` with every rank it can learn, player + pet moved next to `where`.
    void DevPrepareLab(int petLevel, Vector2 where, World& world);
    void DevSetPetLevel(int level);  // test runs: pet at this level, every skill point spent, full HP
    void DevClearCooldowns();            // --no-cooldown: pet skill cooldowns cleared every frame
    void DevLabTick();                   // unlimited casting: cooldowns cleared, pet kept healthy
    void DevVfxDemo(Vector2 where);
    // --view (Phase 4A screenshots): moves the player (and the pet beside them) to a spot.
    void DevTeleport(Vector2 where, World& world);      // foundation demo burst (shockwave, glow, sparks, smoke, sound)
    void DevCast(SkillSlot slot, Vector2 aim) { TryCast(slot, aim); }   // VFX Lab screenshots
    void DevAttack(int unitId) { petController_.CommandAttack(pet_, unitId); }
    // Tests: copies every sound cue the session sends to the mixer (one vector per frame).
    void DevTapSounds(std::vector<std::vector<SoundCue>>* tap) { soundTap_ = tap; }
    // Tests and --log-sfx: the name of every one-shot and loop asked of the mixer, in order.
    void DevTapSfx(std::vector<std::string>* tap) { sfxTap_ = tap; }
    // VFX Lab: petrify a unit directly (preview of the Petrify status look and sounds).
    void DevPetrify(int unitId, float seconds);
    void DevFreeze(int unitId, float seconds);

    // --- Phase 4A: Dynamic Biome Rotation (world time; menus / pause stop it) ---
    enum class ShiftPhase { Calm, Warning, Shifting };
    ShiftPhase RotationPhase() const { return shiftPhase_; }
    float SecondsToShift() const { return shiftTimer_; }        // until the shift starts
    float ShiftProgress() const { return shiftProgress_; }      // 0..1 while shifting
    int RotationIndex() const { return rotationIndex_; }
    bool RotationPaused() const { return rotationPaused_; }
    bool RotationEnabled() const { return config_.world.rotation.enabled; }
    // The prepared next layout (worker thread), once ready; null otherwise. Read-only.
    const std::vector<WorldProp>* PreparedEcology() const { return preparedReady_ ? &prepared_ : nullptr; }
    const BiomeAssignment& PendingAssignment() const { return pendingAssignment_; }
    // Dev tools (ELYMON_DEV_TOOLS builds and launch flags only).
    void DevForceShift(World& world);                 // start the shift now (prepares the layout first)
    void DevResetRotationTimer() { shiftTimer_ = config_.world.rotation.intervalSeconds; shiftPhase_ = ShiftPhase::Calm; }
    void DevToggleRotationPause() { rotationPaused_ = !rotationPaused_; }
    // Waits for the worker that prepares the next layout and drops its result: it reads the terrain, so this
    // comes before anything that regenerates the world.
    void CancelPreparing();
    void DevJumpRotation(World& world, int index);    // instant layout `index`, no transition (screenshots)
    void DevSetRotationInterval(float seconds) { config_.world.rotation.intervalSeconds = seconds; shiftTimer_ = std::min(shiftTimer_, seconds); }
    void DevFreezeShift(float progress) { frozenShift_ = progress; }  // hold a shift at this progress (screenshots)

    // Phase 4A-2: exploration (World Map fog and biome discovery). Persistent with saves in 4H.
    static constexpr float kExploreCell = 128.0f;     // world units per fog cell
    static constexpr float kExploreRadius = 1150.0f;  // revealed around the player
    const std::vector<std::uint8_t>& Explored() const { return explored_; }
    int ExploredColumns() const { return exploreCols_; }
    int ExploredRevision() const { return exploreRevision_; }
    bool Discovered(Biome biome) const { return (discovered_ >> static_cast<int>(biome)) & 1u; }

    // Stops every in-world sound at once (new run, back to the main menu).
    void SilenceWorld();

    // Named sound through the mixer (skills, impacts); positional by default.
    void PlaySfx(const std::string& name, Vector2 where, SoundPriority priority = SoundPriority::Skill,
                 float volume = 1.0f, float minInterval = 0.0f, float pitch = 1.0f);

private:
    void PerformImpact(World& world);
    void BreakProp(World& world, int id);  // a shot hit it: it shatters and stops being in the way
    bool ShotStopped(World& world, Vector2 at, float radius);  // the player's arrows, bolts, orbs and shells: breaks what they meet
    void RefreshHeld();
    void UpdateBow(float dt, const FrameInput& input);
    // Weapon Expansion (src/core/WeaponActions.cpp)
    void UpdateWeapon(float dt, const FrameInput& input, World& world);
    void UpdateWeaponShots(float dt, World& world);
    void WeaponAttack(const WeaponDef& w, bool charged, Vector2 aim, World& world);
    void WeaponMelee(const WeaponDef& w, bool charged, Vector2 dir, int step = 0, bool energy = false);
    void WeaponExplode(const WeaponShot& s, Vector2 at);
    bool WeaponHit(int unit, const WeaponDef& w, float damage, Vector2 from, Vector2 at, float stun, bool allowCrit = true);
    std::vector<int> WeaponTargets(Vector2 center, float radius) const;  // alive, hittable, bosses not parts
    float WeaponBonus(const WeaponDef& w, int hitsPerAttack) const;      // the player's Attack, per hit
    void UpdateArrows(float dt, World& world);
    void UpdateBags(float dt);
    void EatFood(ItemId food, int heal);
    void GiveStarterItems();
    bool HitUnit(Vector2 hitCenter, const ToolStats& stats);  // tools and hands: the nearest animal, boss or training target
    void StartProtection();  // a respawn or a loaded save: hunters leave the player alone for a moment
    void HandleWildDeaths();
    void RewardKill(const UnitSystem::Death& death);
    void RewardBoss(const UnitSystem::Death& death, const BossDef& def);
    void RewardCelestial(const UnitSystem::Death& death, const BossDef& def, int level);
    void GrantPetKillExp(const UnitSystem::Death& death, int killExp, int assistExp);
    void GivePetExp(int amount, const char* label);  // to the active pet, with its floating text
public:
    bool SupportPet() const;  // Water / Earth pets: an assist earns the full kill EXP
private:
    BossSystem::Context BossContext(World* world);
    void UpdateBosses(float dt, World& world);
    void Die();
    void OnLevelsGained(int gained, int previousTier);
    void OnPetLevelsGained(int gained, int previousPoints);
    void HandleItems(const FrameInput& input);
    bool HandleTaming(float dt, const FrameInput& input, World& world);
    void FeedTarget(Unit& unit, const WildSpecies& species, ItemId heldItem);
    void CompleteElementalBond(Unit& unit, const WildSpecies& species, World& world);
    void SyncActivePetToCollection() const;
    OwnedPetRecord* FindRecord(const std::string& petId) const;
    Vector2 FindPetSpot(float radius, const World& world);
    void UpdateReservePets(float dt);
    void HandlePetInput(const FrameInput& input);
    void TryCast(SkillSlot slot, Vector2 aim);
    void FeedPet();
    void Deny(const std::string& message, float cooldown = 1.2f);
    void Play(SoundId sound, float volume = 1.0f);
    void SprintDust(float dt, const World& world);
    void WaterWake(float dt, const World& world);
public:
    bool OnWater(const World& world, Vector2 p) const;  // open water (not ice, not lava): drawing of walkers
    // Swimming, ice and drowning (owner, 2026-12-05). Without DuckFeed Boots / a Pet Float, water deeper than the
    // wading line is swum at 20 % speed; frozen water is walked on but slippery; the deep sea holds 10 s of air
    // (10 bubbles), then HP drains. The Otter (Water) swims at full speed and never runs out of air.
    struct Footing {
        float speed = 1.0f;     // move speed multiplier
        float traction = 1.0f;  // acceleration multiplier (ice < 1)
        bool swimming = false;
        bool ice = false;
        bool deep = false;      // in the deep sea, holding breath
    };
    static constexpr float kSwimSpeed = 0.2f;
    static constexpr float kIceTraction = 0.1f;
    static constexpr float kBreathMax = 10.0f;        // seconds = bubbles
    static constexpr float kBreathRefill = 4.0f;      // bubbles per second back once out of the deep
    static constexpr float kDrownShare = 0.08f;       // max HP lost per second without air
    // swimSpeed > 0: a natural swimmer, that speed in water and never short of air (0 = swims at kSwimSpeed).
    static Footing FootingAt(const World& world, Vector2 p, bool waterWalker, float swimSpeed);
    bool NaturalSwimmer() const;  // the active pet swims (sea pets, Tidal, Venom Mythicals) and never drowns
    // Pets on water (owner 2026-12-19). Sea pets swim at their land speed (Tidal Mythicals faster, Venom Mythicals
    // at a medium pace); birds and the two storm flyers pass over; Magma / Glacial / Quake Mythicals raise
    // obsidian / ice / earth under their feet, gone after a few seconds. None of them needs a Pet Float.
    enum class PetWater : std::uint8_t { None, Swim, Fly, Obsidian, Ice, Earth, Cobble };
    static PetWater PetWaterOf(const PetData& d, float* swimSpeed = nullptr);
    PetWater PetWaterMode(float* swimSpeed = nullptr) const;
    // Pets on lava (owner 2026-12-20): the five fliers pass over (Fly), Magma Mythicals swim in it (Swim), Glacial
    // freeze it to ice that melts after 3 s (Ice), Quake raise rock (Earth), Tidal raise cobbles (Cobble).
    static PetWater PetLavaOf(const PetData& d);
    struct WaterPlatform {
        Vector2 position{};
        float radius = 0.0f;
        float age = 0.0f;
        float life = 4.5f;
        float melt = 1.3f;   // the last part of life: cools / melts / sinks away
        float angle = 0.0f;
        PetWater kind = PetWater::Obsidian;
        bool lava = false;   // raised on lava (else on water)
        std::uint32_t seed = 0;
    };
    const std::vector<WaterPlatform>& WaterPlatforms() const { return waterPlatforms_; }
    // The player stands on raised ground (water or lava platforms) within margin of one that still holds.
    bool OnPlatform(Vector2 p, float margin, bool lavaOnly) const;
    static bool OnLava(const World& world, Vector2 p);
    float Breath() const { return breath_; }
    float PetBreath() const { return petBreath_; }
    bool InDeepWater() const { return deepPlayer_; }
    bool PetInDeepWater() const { return deepPet_; }
private:
    void UpdateFooting(const World& world);
    void UpdateWaterPlatforms(float dt, const World& world);
    // How the player collides here: Over while riding a lava crosser or standing on ground raised over lava; one
    // step off the edge of that ground puts the player back on it (only a melted slab drops them to the shore).
    CollisionSystem::Mode PlayerGround(const World& world, Vector2& position);
    void UpdateBreath(float dt);
    void UpdateSoundLoops(float dt);
    void UpdateExploration(const World& world);
    void UpdateRotation(float dt, World& world);
    void StartPreparing(const World& world, int index);
    bool CollectPrepared(bool wait);
    void BeginShift(World& world);
    void ApplyRemap(World& world, const std::vector<int>& remap);
    std::vector<ClearCircle> Occupied(const World& world) const;
    void UpdateBuildings(float dt, World& world);
    void DropBuilding(World& world, int id, bool refund);
    int nextBuildingId_ = 1;
    void ResetRotation(World& world);

    // Looping sound beds started by effects (SoundCue::loopSeconds), stopped after their game time.
    struct SoundLoop {
        int handle = 0;
        float remaining = 0.0f;
    };
    std::vector<SoundLoop> soundLoops_;
    std::vector<std::vector<SoundCue>>* soundTap_ = nullptr;  // tests only
    std::vector<std::string>* sfxTap_ = nullptr;

    GameConfig config_;
    const PetDatabase* petDb_ = nullptr;
    Player player_;
    EquipmentSystem equipment_;
    ResourceSystem resources_;
    EffectsSystem effects_;
    NotificationFeed notifications_;
    CollisionSystem collision_;
    CollisionResult lastCollision_{};
    UnitSystem units_;
    CombatSystem combat_;
    SkillSystem skills_;
    PetController petController_;
    WildlifeSystem wildlife_;
    BossSystem bosses_;
    CelestialSystem celestials_;
    Pet pet_;
    mutable std::vector<OwnedPetRecord> petCollection_;
    float switchCooldown_ = 0.0f;
    std::uint32_t petShopUnlocked_ = 0;  // bit = Element (Advanced Pet Shop pages, saved as "petShop")
    PetSwapVisual petSwap_;
    std::vector<BondVisual> bondVisuals_;
    std::vector<FoodToss> foodTosses_;
    bool dead_ = false;
    int selectedSlot_ = 3;
    std::array<ItemId, kPetGearSlots> petGear_{};
    std::vector<LootBag> bags_;
    std::vector<ArrowShot> arrows_;
    WeaponAnim weaponAnim_;
    std::vector<WeaponShot> weaponShots_;
    float weaponHold_ = 0.0f;       // seconds LMB has been held since the last attack
    bool weaponHeld_ = false;       // LMB went down with a weapon in hand and is still held
    float dashTime_ = 0.0f;
    float dashSpeed_ = 0.0f;
    Vector2 dashDir_{1.0f, 0.0f};
    WeaponKind dashWeapon_ = WeaponKind::None;
    std::vector<int> dashHit_;
    float chargeAcc_ = 0.0f;        // VFX accumulator while charging
    bool attackedThisPress_ = false;
    bool chargedQueued_ = false;
    bool hasWaypoint_ = false;
    Vector2 waypoint_{0.0f, 0.0f};
    float aimDistance_ = 600.0f;     // player -> cursor (staff / launcher shells burst there)     // released at full charge while still recovering
    struct PendingStrike {
        float delay;
        WeaponKind weapon;
        bool charged;
        Vector2 dir;
        bool wave;  // Greatsword charged: the Sword Wave leaves the blade; Starfall Glaive: the Astral Wave
        int step = 0;         // Starfall Glaive combo move (2 = the spin: hits all round)
        bool energy = false;  // Starfall Glaive: a hit stores Celestial Energy (not the swing that releases it)
    };
    std::vector<PendingStrike> strikes_;
    void ResetWeapons();
    std::vector<std::pair<int, float>> stunGuard_;  // unit, seconds: weapon staggers never chain
    // Arcane Staff evolution / ElemenStaff (WeaponActions.cpp).
    int staffStacks_ = 0;
    int staffElement_ = 0;
    int glaiveEnergy_ = 0;
    float novaCooldown_ = 0.0f;
    NovaBlast nova_;
    void StarfallNova(const WeaponDef& w, const World& world);
    std::vector<std::pair<int, WeaponKind>> lastWeapon_;  // unit -> the last Shop weapon that hit it (kills credit)
    struct IceMark {
        int unit;
        int stacks;
        float time;  // seconds left before the stacks fade
    };
    std::vector<IceMark> iceMarks_;  // ElemenStaff Ice: the 3rd hit freezes
    float auraAcc_ = 0.0f;
    void ElemenEffect(int unit, int element, Vector2 from, float damage);
    void ElemenCharged(const WeaponShot& s, Vector2 at);
    void ElemenField(WeaponShot& s, float dt);
    void CrystalSpark(const WeaponShot& s, Vector2 at);  // Crystal Launcher: one spark of the cluster bursts
    float bowDraw_ = 0.0f;
    float bowCooldown_ = 0.0f;
    bool wasDrawing_ = false;
    float fullDenyTimer_ = 0.0f;
    DeathReport death_;
    int deaths_ = 0;
    float protection_ = 0.0f;
    GearStats gearStats_;
    float wardCooldown_ = 0.0f;  // Celestial Armor full set bonus
    MusicTrack music_ = MusicTrack::Exploration;
    float musicHold_ = 0.0f;
    void UpdateCelestialWard(float dt);
    int lastKiller_ = -1;
    std::string bossKiller_;  // set when a boss landed the newest hit on the player
    float breath_ = kBreathMax;
    float petBreath_ = kBreathMax;
    float drownTick_ = 0.0f;
    float petDrownTick_ = 0.0f;
    bool deepPlayer_ = false;
    bool deepPet_ = false;
    void UpdateMount(float dt, FrameInput& input);  // also steers: right click sets where the mount goes
    void ShareMountDamage();
    bool mounted_ = false;
    bool mountGallop_ = false;
    float mountStamina_ = kMountStaminaMax;
    float mountRest_ = 0.0f;
    bool rideTarget_ = false;  // riding: heading for rideGoal_ (right click), stops within rideStop_
    Vector2 rideGoal_{0.0f, 0.0f};
    float rideStop_ = 12.0f;
    float mountHpPlayer_ = 0.0f, mountHpPet_ = 0.0f;  // HP at the end of the last frame (shared damage)
    float mountMaxPlayer_ = 0.0f, mountMaxPet_ = 0.0f;  // ...and Max HP: a swap or gear change is not a hit
    const PetData* mountPet_ = nullptr;                 // which pet those were
    std::vector<WaterPlatform> waterPlatforms_;
    float platformFxTimer_ = 0.0f;
    float platformSteamTimer_ = 0.0f;
    std::uint32_t platformSeed_ = 1u;
    bool playerOnLavaGround_ = false;  // last frame the player stood on raised ground over lava
    bool wasSwimming_ = false;
    bool petWasSwimming_ = false;
    float lastPetSupport_ = -1000.0f;  // UnitSystem clock: the pet last healed / shielded / buffed the player
    AudioSystem* audio_ = nullptr;
    std::mt19937 tameRng_{std::random_device{}()};
    std::mt19937 rng_{20261126u};

    int aimingSlot_ = -1;
    Vector2 aimPoint_{0.0f, 0.0f};
    float denyCooldown_ = 0.0f;
    float sprintDust_ = 0.0f;
    float wakeTimer_ = 0.0f;   // splashes behind a player / pet walking on water
    std::string lastDeny_;
    float appleCooldown_ = 0.0f;
    float feederCooldown_ = 0.0f;
    float eatAnim_ = 0.0f;
    float feederAnim_ = 0.0f;
    bool elementPetBuff_ = false, elementPlayerBuff_ = false;
    float waterRegenFx_ = 0.0f;
    // Mythical Pets (2026-12-09): the always-on aura (particles + one looping bed kept by handle, stopped as
    // soon as the pet is gone, knocked out, swapped or the world is silenced: nothing leaks).
    void UpdateMythicAura(float dt);
    float mythicStepTimer_ = 0.0f, mythicLoopRetry_ = 0.0f;
    int mythicAuraLoop_ = 0;
    const char* mythicAuraBed_ = nullptr;  // which aura loop is playing (mythic/aura or glacial/aura)
    std::vector<std::uint8_t> explored_;
    int exploreCols_ = 0;
    int exploreRows_ = 0;
    int exploreRevision_ = 0;
    int lastExploreCell_ = -1;
    std::uint32_t discovered_ = 0;
    // Biome rotation
    ShiftPhase shiftPhase_ = ShiftPhase::Calm;
    float shiftTimer_ = 720.0f;
    float shiftProgress_ = 0.0f;
    // The heavy work round a shift, one part per update so no frame carries all of it: nodes of the new props, the
    // front crossing the land, then the animals, then bosses, crystals and NPCs (and Calm).
    enum class ShiftStep { Nodes, Front, Animals, Crystals };
    ShiftStep shiftStep_ = ShiftStep::Nodes;
    float settleTimer_ = 0.0f;
    float frozenShift_ = -1.0f;
    int rotationIndex_ = 0;
    bool rotationPaused_ = false;
    // Bestiary
    WorldEventSystem events_;
    int eventSearch_ = 0;            // spots tried for the event that is due
    float herdTurn_ = 0.0f;          // seconds until the herd looks where it goes
    float eventAir_ = 0.0f, eventBolt_ = 4.0f;  // the storm's own effects
    void UpdateEvents(float dt, World& world);
    void StartEvent(World& world);
    void UpdateMeteors(float dt);
    void UpdateHerd(float dt, const World& world);
    void UpdateStorm(float dt, const World& world);
    void CompleteEvent(const std::string& reward);
    void EventReward(Vector2 at, int gold, int shards, int stone);
    void RestoreEvent(World& world);  // a loaded event picks up where it was
    Bestiary bestiary_;
    float bestiaryScan_ = 0.0f;
    bool Tamed(const WildSpecies& species) const;
    void ScanWildlife(float dt);  // animals on screen become known
    void NoteKill(const WildSpecies& species);
    void NoteBoss(int def);       // a boss noticed the player, a Celestial woke
    void AnnounceEntries(const std::vector<std::string>& names);
    // NPCs & Quests
    QuestBook quests_;
    std::array<NpcVisual, kNpcCount> npcLook_{};
    std::array<QuestState, kNpcCount> npcSeen_{};  // last state seen (objective-complete banner once)
    int talkingNpc_ = -1;
    void UpdateNpcs(float dt, const World& world);
    void QuestKill(const std::string& id) { quests_.OnKill(id); }
    std::vector<ClearCircle> NpcKeepOut(const World& world, Biome biome) const;
    std::future<std::vector<WorldProp>> preparing_;
    std::vector<WorldProp> prepared_;
    bool preparedReady_ = false;
    int preparedIndex_ = -1;
    BiomeAssignment pendingAssignment_{};
};

}  // namespace elymon
