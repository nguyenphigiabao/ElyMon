#include "core/GameSession.h"

#include "core/Profiler.h"
#include "systems/BossVfx.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>

#include "core/MathUtils.h"
#include "systems/AudioSystem.h"
#include "systems/VfxLibrary.h"
#include "systems/ElementVfx.h"
#include "systems/MythicVfx.h"
#include "systems/CelestialVfx.h"
#include "systems/WeaponVfx.h"
#include "gfx/Palette.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

namespace {
constexpr Color kGoodText{255, 246, 226, 255};
constexpr Color kGoldText{255, 214, 92, 255};
constexpr Color kWarnText{255, 170, 120, 255};
constexpr Color kWoodText{255, 222, 170, 255};
constexpr Color kStoneText{214, 222, 232, 255};
constexpr Color kExpText{150, 220, 255, 255};

void FeedHearts(EffectsSystem& effects, Vector2 pos) {
    VfxSpec hearts;
    hearts.sprite = VfxSprite::Heart;
    hearts.direction = -kPi * 0.5f;
    hearts.spread = 1.8f;
    hearts.gravity = -35.f;
    hearts.sizeMin = 4.f;
    hearts.sizeMax = 8.f;
    hearts.randomAngle = false;
    hearts.spawnRadius = 10.f;
    hearts.popIn = 0.15f;
    effects.Emit(hearts, pos, 7);
}

std::string Article(const std::string& word) {
    if (word.empty()) return "a";
    const char c = static_cast<char>(std::tolower(static_cast<unsigned char>(word[0])));
    return (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u') ? "an" : "a";
}
}  // namespace

void GameSession::Init(const GameConfig& config, const EquipmentConfig& equipment, const PetDatabase* pets,
                       World& world, AudioSystem* audio) {
    config_ = config;
    world.SetBuildingsConfig(config.buildings);
    petDb_ = pets;
    audio_ = audio;
    equipment_.Init(equipment);
    resources_.Init(world, config_.resources);
    skills_.Init(petDb_, &config_.pets);
    petController_.Init(config_.pets);
    StartNewRun(world);
}

void GameSession::StartNewRun(World& world, const std::string& starterPetId, const std::string& playerName) {
    PlayerConfig playerConfig = config_.player;
    if (!playerName.empty()) playerConfig.defaultName = playerName;
    player_.Reset(playerConfig, config_.progression, world.SpawnPoint());
    equipment_.Reset();
    petGear_.fill(ItemId::None);
    gearStats_ = {};
    wardCooldown_ = 0.0f;
    music_ = MusicTrack::Exploration;
    musicHold_ = 0.0f;
    MutableItemInfo(ItemId::Apple).stack = std::max(1, config_.items.appleMaxStack);
    GiveStarterItems();
    world.Buildings().clear();
    nextBuildingId_ = 1;
    bags_.clear();
    arrows_.clear();
    ResetWeapons();
    hasWaypoint_ = false;
    staffStacks_ = 0;
    staffElement_ = 0;
    bowDraw_ = bowCooldown_ = 0.0f;
    wasDrawing_ = false;
    resources_.Reset(world);
    effects_.Clear();
    SilenceWorld();
    notifications_.Clear();
    combat_.Clear();
    units_.Clear();
    if (config_.world.training.enabled) units_.SpawnTrainingGround(world, config_.world.training);  // Pet Test only
    dead_ = false;
    death_ = DeathReport{};
    deaths_ = 0;
    protection_ = 0.0f;
    lastKiller_ = -1;
    bossKiller_.clear();
    lastPetSupport_ = -1000.0f;
    lastCollision_ = CollisionResult{};
    denyCooldown_ = 0.0f;
    aimingSlot_ = -1;
    appleCooldown_ = 0.0f;
    feederCooldown_ = 0.0f;

    elementPetBuff_ = elementPlayerBuff_ = false;
    waterRegenFx_ = 0.0f;
    petShopUnlocked_ = 0;
    // A new game starts from the world's first biome layout with a full rotation interval.
    ResetRotation(world);
    wildlife_.Reset(world, units_);  // Phase 4B: nests of the first layout, all full
    bosses_.Reset(nullptr);          // Phase 4G: the unit list above is already new
    celestials_.Init(&bosses_);
    celestials_.Generate(world, rotationIndex_);  // Celestial crystals of the first cycle
    bestiary_ = {};
    bestiaryScan_ = 0.0f;
    events_.Reset(std::random_device{}());
    eventSearch_ = 0;
    quests_.Reset();
    npcSeen_ = {};
    talkingNpc_ = -1;
    PlaceNpcs(world);
    // Exploration starts over: only the camp surroundings are known.
    exploreCols_ = static_cast<int>(std::ceil(world.Bounds().width / kExploreCell));
    exploreRows_ = static_cast<int>(std::ceil(world.Bounds().height / kExploreCell));
    explored_.assign(static_cast<std::size_t>(exploreCols_ * exploreRows_), 0);
    discovered_ = 1u << static_cast<int>(Biome::VerdantForest);
    lastExploreCell_ = -1;
    ++exploreRevision_;
    UpdateExploration(world);
    pet_ = Pet{};
    petCollection_.clear();
    switchCooldown_ = 0.0f;
    petSwap_ = PetSwapVisual{};
    petController_.ClearMarker();
    bondVisuals_.clear();
    foodTosses_.clear();
    const PetData* data = (petDb_ != nullptr && !starterPetId.empty()) ? petDb_->Pet(starterPetId) : nullptr;
    if (data != nullptr) {
        pet_.Init(data, config_.pets, 1);  // new pets always start at Level 1
        petController_.PlaceNear(pet_, player_, world);
        SyncActivePetToCollection();
    }
    units_.SetActivePet(pet_.Tag());
}

void GameSession::Play(SoundId sound, float volume) {
    if (audio_ != nullptr) audio_->Play(sound, volume);
}

void GameSession::PlaySfx(const std::string& name, Vector2 where, SoundPriority priority, float volume, float minInterval,
                          float pitch) {
    if (sfxTap_ != nullptr) sfxTap_->push_back(name);
    if (audio_ == nullptr) return;
    SoundParams p;
    p.pitch = pitch;
    p.volume = volume;
    p.priority = priority;
    p.minInterval = minInterval;
    p.positional = true;
    p.position = where;
    audio_->Play(name, p);
}

void GameSession::DevPrepareLab(int petLevel, Vector2 where, World& world) {
    if (!pet_.Valid()) return;
    pet_.SetLevel(petLevel);
    for (bool any = true; any;) {  // spend every point on whatever can be ranked, Q/E/F/R in turn
        any = false;
        for (int i = 0; i < kSkillSlotCount; ++i) any = pet_.Upgrade(static_cast<SkillSlot>(i)) || any;
    }
    player_.SetPosition(where);
    petController_.PlaceNear(pet_, player_, world);
    pet_.Heal(pet_.MaxHp());
}

void GameSession::DevSetPetLevel(int level) {
    if (!pet_.Valid()) return;
    pet_.SetLevel(std::clamp(level, 1, 40));
    for (bool any = true; any;) {  // spend every point, Q/E/F/R in turn
        any = false;
        for (int i = 0; i < kSkillSlotCount; ++i) any = pet_.Upgrade(static_cast<SkillSlot>(i)) || any;
    }
    pet_.Heal(pet_.MaxHp());
    CheckPetShopUnlocks(false);  // the pet's level counts like a real one (Lv 25 opens its Shop page)
}

void GameSession::RebuildWildlife(World& world) {
    for (Unit& u : units_.MutableUnits()) {
        if (u.kind != UnitKind::Wild) continue;
        u.alive = false;
        u.slotFree = true;
    }
    wildlife_.Reset(world, units_);
}

int GameSession::DevSpawnWild(const std::string& speciesId, Vector2 at) {
    return wildlife_.Spawn(wildlife_.SpeciesIndex(speciesId), at, units_);
}

void GameSession::DevDamageWild(int unitId, float damage, bool byPlayer) {
    units_.Damage(unitId, damage, WHITE, effects_, false, byPlayer ? DamageSource::Player : DamageSource::Pet);
    HandleWildDeaths();
}

void GameSession::DevClearWildlife() {
    for (Unit& u : units_.MutableUnits()) {
        if (u.kind != UnitKind::Wild) continue;
        u.alive = false;
        u.slotFree = true;
    }
    wildlife_.ClearNests();
}

void GameSession::DevSampleItems() {
    player_.SetLevel(6);
    Inventory& inv = player_.Items();
    inv.Add(ItemId::Wood, 300);
    inv.Add(ItemId::Stone, 120);
    for (ToolKind k : {ToolKind::Sword, ToolKind::Axe, ToolKind::Pickaxe}) equipment_.Craft(k, inv);
    inv.Add(ItemId::Bow, 1);
    inv.Add(ItemId::Arrow, 34);
    inv.Add(ItemId::Apple, 12);
    inv.Add(ItemId::Meat, 5);
    inv.Add(ItemId::Hide, 7);
    inv.Add(ItemId::Fang, 3);
    inv.Add(ItemId::Feather, 4);
    inv.Add(ItemId::Silk, 6);
    inv.Add(ItemId::Chitin, 2);
    inv.Add(ItemId::Shell, 5);
    inv.Add(ItemId::Ember, 3);
    inv.Add(ItemId::ElementalShard, 2);
    inv.gold += 240;
    selectedSlot_ = GetItemInfo(ItemId::Bow).homeSlot;
    RefreshHeld();
}

void GameSession::DevKillPlayer(bool sample) {
    if (dead_) return;
    if (sample) {
        DevGrantResources(60);
        equipment_.Craft(ToolKind::Axe, player_.Items());
        equipment_.Craft(ToolKind::Pickaxe, player_.Items());
        RefreshHeld();
        player_.SetLevel(8);
        player_.AddExperience(140);
        lastKiller_ = wildlife_.SpeciesIndex("wolf");
    }
    player_.TakeDamage(1.0e6f, true);
    Die();
}

void GameSession::DevTeleport(Vector2 where, World& world) {
    Vector2 p = where;
    collision_.ResolveCircle(world, p, player_.Radius(), 8, CollisionSystem::Mode::Walker);
    player_.SetPosition(p);
    if (pet_.Valid()) petController_.PlaceNear(pet_, player_, world);
}

void GameSession::DevClearCooldowns() {
    if (!pet_.Valid()) return;
    for (int i = 0; i < kSkillSlotCount; ++i) {
        const SkillSlot slot = static_cast<SkillSlot>(i);
        if (pet_.CooldownRemaining(slot) > 0.0f) pet_.StartCooldown(slot, 0.0f);
    }
}

void GameSession::DevLabTick() {
    if (!pet_.Valid()) return;
    for (int i = 0; i < kSkillSlotCount; ++i) {
        const SkillSlot slot = static_cast<SkillSlot>(i);
        if (pet_.CooldownRemaining(slot) > 0.0f) pet_.StartCooldown(slot, 0.0f);
    }
    novaCooldown_ = 0.0f;  // the Starfall Nova as often as the pet's skills
    if (pet_.IsKnockedOut()) pet_.Revive();
    if (pet_.Hp() < pet_.MaxHp() * 0.5f) pet_.Heal(pet_.MaxHp());
}

void GameSession::DevVfxDemo(Vector2 where) {
    vfx::FoundationDemo(effects_, where);
    PlaySfx("common/impact_heavy", where, SoundPriority::Skill, 0.8f);
}

void GameSession::DevPetrify(int unitId, float seconds) {
    HitPayload h;
    h.element = Element::Poison;
    h.petrifyDuration = seconds;
    if (const Unit* u = units_.Get(unitId)) combat_.ApplyHit(unitId, h, u->position, units_, effects_);
}

void GameSession::DevFreeze(int unitId, float seconds) {
    HitPayload h;
    h.element = Element::Ice;
    h.freezeDuration = seconds;
    if (const Unit* u = units_.Get(unitId)) combat_.ApplyHit(unitId, h, u->position, units_, effects_);
}

void GameSession::UpdateSoundLoops(float dt) {
    for (SoundLoop& l : soundLoops_) {
        l.remaining -= dt;
        if (l.remaining <= 0.0f && audio_ != nullptr) audio_->StopLoop(l.handle, 0.45f);
    }
    soundLoops_.erase(std::remove_if(soundLoops_.begin(), soundLoops_.end(), [](const SoundLoop& l) { return l.remaining <= 0.0f; }),
                      soundLoops_.end());
}

void GameSession::UpdateExploration(const World& world) {
    if (exploreCols_ <= 0) return;
    const Vector2 p = player_.Position();
    const int cx = static_cast<int>(p.x / kExploreCell);
    const int cy = static_cast<int>(p.y / kExploreCell);
    const int cell = cy * exploreCols_ + cx;
    if (cell != lastExploreCell_) {
        lastExploreCell_ = cell;
        const int r = static_cast<int>(std::ceil(kExploreRadius / kExploreCell));
        bool changed = false;
        for (int y = std::max(0, cy - r); y <= std::min(exploreRows_ - 1, cy + r); ++y) {
            for (int x = std::max(0, cx - r); x <= std::min(exploreCols_ - 1, cx + r); ++x) {
                const float dx = (static_cast<float>(x) + 0.5f) * kExploreCell - p.x;
                const float dy = (static_cast<float>(y) + 0.5f) * kExploreCell - p.y;
                std::uint8_t& v = explored_[static_cast<std::size_t>(y * exploreCols_ + x)];
                if (v == 0 && dx * dx + dy * dy < kExploreRadius * kExploreRadius) {
                    v = 1;
                    changed = true;
                }
            }
        }
        if (changed) ++exploreRevision_;
    }
    // First steps into a new biome: a discovery banner and chime.
    const Biome here = world.BiomeAt(p);
    if (!Discovered(here) && world.GetTerrain().BiomeWeight(p, here) > 0.7f) {
        discovered_ |= 1u << static_cast<int>(here);
        notifications_.Push(std::string("Discovered: ") + BiomeDisplayName(here), Color{255, 226, 140, 255}, 4.0f);
        PlaySfx("ui/discover", p, SoundPriority::Ui, 0.8f);
    }
}

// ---------------------------------------------------------------------------------------------
// Phase 4A: Dynamic Biome Rotation. Runs on world time inside Update (so menus, pause and a
// minimized window stop it). The next layout is prepared on a worker thread during the warning
// minute; the shift itself only swaps prepared data, so it never stalls a frame.
// ---------------------------------------------------------------------------------------------
void GameSession::CancelPreparing() {
    if (preparing_.valid()) preparing_.wait();
    preparing_ = {};
    prepared_.clear();
    preparedReady_ = false;
    preparedIndex_ = -1;
}

void GameSession::ResetRotation(World& world) {
    CancelPreparing();
    shiftPhase_ = ShiftPhase::Calm;
    shiftProgress_ = 0.0f;
    shiftTimer_ = config_.world.rotation.intervalSeconds;
    if (rotationIndex_ != 0 || world.GetTerrain().Shifting() || !world.Settled() ||
        world.GetTerrain().Assignment() != world.AssignmentFor(0)) {
        rotationIndex_ = 0;
        const BiomeAssignment first = world.AssignmentFor(0);
        world.SetEcology(World::BuildEcology(world.Config(), world.GetTerrain(), world.SpawnPoint(), world.StaticProps(),
                                             world.ProtectedAreas(), first, 0),
                         first);
        resources_.Init(world, config_.resources);
        combat_.Clear();
    }
    rotationIndex_ = 0;
}

void GameSession::StartPreparing(const World& world, int index) {
    if (preparing_.valid() || (preparedReady_ && preparedIndex_ == index)) return;
    pendingAssignment_ = world.AssignmentFor(index);
    preparedIndex_ = index;
    preparedReady_ = false;
    // Everything the builder reads is copied or immutable (terrain grids never change after generation).
    preparing_ = std::async(std::launch::async,
                            [config = world.Config(), terrain = &world.GetTerrain(), spawn = world.SpawnPoint(),
                             statics = world.StaticProps(), areas = world.ProtectedAreas(), assignment = pendingAssignment_, index]() {
                                return World::BuildEcology(config, *terrain, spawn, statics, areas, assignment, index);
                            });
}

bool GameSession::CollectPrepared(bool wait) {
    if (preparedReady_) return true;
    if (!preparing_.valid()) return false;
    if (!wait && preparing_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return false;
    prepared_ = preparing_.get();
    preparedReady_ = true;
    return true;
}

std::vector<ClearCircle> GameSession::Occupied(const World& world) const {
    std::vector<ClearCircle> out{{player_.Position(), player_.Radius() + 8.0f}};
    for (const Building& b : world.Buildings()) out.push_back({b.position, world.BuildingSpecOf(b.kind).radius + world.BuildingRules().placement.protectedPadding});
    if (pet_.Valid() && !pet_.IsKnockedOut()) out.push_back({pet_.position, pet_.Radius() + 8.0f});
    for (const Unit& u : units_.Units()) {
        if (u.alive) out.push_back({u.position, u.radius + 8.0f});
    }
    for (int i = 0; i < kNpcCount; ++i) {
        if (quests_.Npc(i).placed) out.push_back({quests_.Npc(i).position, kNpcRadius + 60.0f});
    }
    return out;
}

void GameSession::ApplyRemap(World& world, const std::vector<int>& remap) {
    resources_.Rebuild(world, remap);
    combat_.RemapProps(remap);
}

void GameSession::BeginShift(World& world) {
    CollectPrepared(true);  // normally ready long before; waits only if the warning was skipped
    // Buildings can be placed after the worker captured its protected areas.
    if (!world.Buildings().empty()) {
        // One box round all of them first: the new land has hundreds of thousands of props.
        Vector2 lo = world.Buildings().front().position, hi = lo;
        float reach = 0.0f;
        for (const Building& b : world.Buildings()) {
            lo = {std::min(lo.x, b.position.x), std::min(lo.y, b.position.y)};
            hi = {std::max(hi.x, b.position.x), std::max(hi.y, b.position.y)};
            reach = std::max(reach, world.BuildingSpecOf(b.kind).radius + world.BuildingRules().placement.protectedPadding);
        }
        prepared_.erase(std::remove_if(prepared_.begin(), prepared_.end(), [&](const WorldProp& prop) {
            if (prop.colliderRadius <= 0) return false;
            const float r = reach + prop.colliderRadius;
            if (prop.position.x < lo.x - r || prop.position.x > hi.x + r || prop.position.y < lo.y - r || prop.position.y > hi.y + r) return false;
            for (const Building& b : world.Buildings())
                if (Distance(prop.position, b.position) < world.BuildingSpecOf(b.kind).radius + world.BuildingRules().placement.protectedPadding + prop.colliderRadius) return true;
            return false;
        }), prepared_.end());
    }
    world.BeginShift(std::move(prepared_), pendingAssignment_);
    prepared_.clear();
    preparedReady_ = false;
    preparedIndex_ = -1;
    shiftPhase_ = ShiftPhase::Shifting;
    shiftProgress_ = 0.0f;
    shiftStep_ = ShiftStep::Nodes;
    ++rotationIndex_;
    PlaySfx("ui/shift", player_.Position(), SoundPriority::Ui, 0.9f);
}

void GameSession::UpdateRotation(float dt, World& world) {
    const BiomeRotationConfig& rc = config_.world.rotation;
    auto busy = [this](int id) { return resources_.Busy(id); };
    if (shiftPhase_ == ShiftPhase::Shifting) {
        if (shiftStep_ == ShiftStep::Nodes) {
            resources_.Rebuild(world, {});  // new resource props get their nodes (ids of old props unchanged)
            shiftStep_ = ShiftStep::Front;
        }
        if (shiftStep_ == ShiftStep::Animals) {
            // Phase 4B: animals of biomes that left a region go away safely, the new ones settle in.
            wildlife_.OnShiftEnd(world, units_, player_.Position());
            shiftStep_ = ShiftStep::Crystals;
            return;
        }
        if (shiftStep_ == ShiftStep::Crystals) {
            bosses_.OnShiftEnd(BossContext(&world));
            celestials_.OnShiftEnd(world, rotationIndex_, BossContext(&world));  // a new scatter of crystals
            PlaceNpcs(world);  // NPCs follow their biome to its new region (those with a quest stay put)
            shiftPhase_ = ShiftPhase::Calm;
            shiftTimer_ = rc.intervalSeconds;
            const Biome here = world.BiomeAt(player_.Position());
            notifications_.Push(std::string("Entering ") + BiomeDisplayName(here), Color{170, 230, 255, 255}, 4.0f);
            // A biome reached by a shift counts as discovered too.
            if (!Discovered(here)) discovered_ |= 1u << static_cast<int>(here);
            return;
        }
        shiftProgress_ = frozenShift_ >= 0.0f ? frozenShift_ : shiftProgress_ + dt / std::max(0.1f, rc.transitionSeconds);
        world.UpdateShift(shiftProgress_, Occupied(world), player_.Position(), busy);
        if (shiftProgress_ >= 1.0f) {
            ApplyRemap(world, world.EndShift());
            shiftStep_ = ShiftStep::Animals;
        }
        return;
    }
    // After a shift: reveal new obstacles once their spot is free, drop lingering old nodes when done.
    if (!world.Settled()) {
        settleTimer_ -= dt;
        if (settleTimer_ <= 0.0f) {
            settleTimer_ = 0.5f;
            const std::vector<int> remap = world.SettleShift(Occupied(world), player_.Position(), busy);
            if (!remap.empty()) ApplyRemap(world, remap);
        }
    }
    if (!rc.enabled || rotationPaused_) return;
    if (bosses_.Engaged()) return;  // Phase 4G: the land holds still while a boss fight lasts
    if (quests_.HoldsShift()) return;  // NPC quests: the timer stops (not reset) until every quest is rewarded
    if (events_.Now().On() && shiftTimer_ - dt <= rc.warningSeconds) return;  // a world event ends before the land moves
    shiftTimer_ -= dt;
    if (shiftPhase_ == ShiftPhase::Calm && shiftTimer_ <= rc.warningSeconds) {
        shiftPhase_ = ShiftPhase::Warning;
        StartPreparing(world, rotationIndex_ + 1);
        notifications_.Push("The world is about to shift!", Color{255, 196, 110, 255}, 5.0f);
        PlaySfx("ui/shift_warning", player_.Position(), SoundPriority::Ui, 0.85f);
    }
    if (shiftPhase_ == ShiftPhase::Warning) {
        CollectPrepared(false);
        if (shiftTimer_ <= 0.0f) BeginShift(world);
    }
}

void GameSession::DevForceShift(World& world) {
    if (shiftPhase_ == ShiftPhase::Shifting) return;
    StartPreparing(world, rotationIndex_ + 1);
    shiftTimer_ = 0.0f;
    shiftPhase_ = ShiftPhase::Warning;
    BeginShift(world);
}

void GameSession::DevJumpRotation(World& world, int index) {
    CancelPreparing();
    index = std::max(0, index);
    const BiomeAssignment a = world.AssignmentFor(index);
    world.SetEcology(World::BuildEcology(world.Config(), world.GetTerrain(), world.SpawnPoint(), world.StaticProps(),
                                         world.ProtectedAreas(), a, index),
                     a);
    resources_.Init(world, config_.resources);
    combat_.Clear();
    rotationIndex_ = index;
    shiftPhase_ = ShiftPhase::Calm;
    shiftTimer_ = config_.world.rotation.intervalSeconds;
    RebuildWildlife(world);
    bosses_.OnShiftEnd(BossContext(&world));
    celestials_.OnShiftEnd(world, rotationIndex_, BossContext(&world));
    PlaceNpcs(world, NpcPlace::All);
}

void GameSession::SprintDust(float dt, const World& world) {
    // Small puffs kicked up behind the feet while sprinting (visual only).
    if (!player_.IsSprinting()) {
        sprintDust_ = 0.0f;
        return;
    }
    sprintDust_ -= dt;
    if (sprintDust_ > 0.0f) return;
    sprintDust_ = 0.09f;
    const Vector2 v = player_.Velocity();
    if (LengthSq(v) < 100.0f) return;
    const float back = std::atan2(-v.y, -v.x);
    VfxSpec dust;
    const Biome biome = world.BiomeAt(player_.Position());
    dust.sprite = biome == Biome::FrozenTundra ? VfxSprite::IceMist : VfxSprite::Dust;  // the dust puff is warm-toned: snow uses the white mist
    dust.layer = VfxLayer::Under;
    dust.color0 = biome == Biome::FrozenTundra ? Color{236, 244, 252, 255} : biome == Biome::GoldenDunes ? Color{232, 204, 150, 255} : Color{196, 176, 140, 255};
    dust.color1 = dust.color0;
    dust.color2 = dust.color0;
    dust.alpha0 = 0.55f;
    dust.alpha1 = 0.35f;
    dust.sizeMin = 7.0f;
    dust.sizeMax = 11.0f;
    dust.sizeEnd = 1.8f;
    dust.direction = back;
    dust.spread = 0.9f;
    dust.speedMin = 30.0f;
    dust.speedMax = 70.0f;
    dust.lifeMin = 0.3f;
    dust.lifeMax = 0.45f;
    effects_.Emit(dust, Add(player_.Position(), Scale(FromAngle(back), player_.Radius() * 0.6f)), 2);
}

bool GameSession::OnWater(const World& world, Vector2 p) const {
    const Terrain& t = world.GetTerrain();
    if (t.Water(p) <= 0.0f) return false;
    const Terrain::Liquid l = t.LiquidAt(p);
    return l != Terrain::Liquid::Lava && l != Terrain::Liquid::Ice;
}

GameSession::Footing GameSession::FootingAt(const World& world, Vector2 p, bool waterWalker, float swimSpeed) {
    const bool naturalSwimmer = swimSpeed > 0.0f;
    Footing f;
    const Terrain& t = world.GetTerrain();
    const float depth = t.Water(p);
    if (depth <= 0.0f) return f;
    const Terrain::Liquid liquid = t.LiquidAt(p);
    if (liquid == Terrain::Liquid::Lava) return f;  // lava blocks (collision), nobody stands in it
    if (liquid == Terrain::Liquid::Ice) {           // frozen lake / river: walkable, slippery
        f.ice = true;
        f.traction = kIceTraction;
        return f;
    }
    if (waterWalker) return f;
    const float swim = t.SwimDepth(p);
    if (swim <= 0.0f) return f;
    f.swimming = swim >= 0.5f;
    f.speed = naturalSwimmer ? Lerp(1.0f, swimSpeed, swim) : Lerp(1.0f, kSwimSpeed, swim);
    f.deep = !naturalSwimmer && t.DeepSea(p);
    return f;
}

GameSession::PetWater GameSession::PetWaterOf(const PetData& d, float* swimSpeed) {
    float speed = 0.0f;
    PetWater mode = PetWater::None;
    if (d.id == "snowy_owl" || d.id == "peregrine_falcon" || d.id == "golden_eagle" || d.id == "thunderbird" ||
        d.id == "storm_pegasus") {
        mode = PetWater::Fly;
    } else if (d.element == Element::Magma) {
        mode = PetWater::Obsidian;
    } else if (d.element == Element::Glacial) {
        mode = PetWater::Ice;
    } else if (d.element == Element::Quake) {
        mode = PetWater::Earth;
    } else if (d.element == Element::Tidal) {
        mode = PetWater::Swim, speed = 1.4f;  // faster in water than on land
    } else if (d.element == Element::Venom) {
        mode = PetWater::Swim, speed = d.id == "hydra" ? 0.85f : 0.6f;  // the Hydra, a swamp python, swims a little faster
    } else if (d.element == Element::Water || d.id == "electric_eel") {
        mode = PetWater::Swim, speed = 1.0f;
    }
    if (swimSpeed != nullptr) *swimSpeed = speed;
    return mode;
}

GameSession::PetWater GameSession::PetWaterMode(float* swimSpeed) const {
    if (swimSpeed != nullptr) *swimSpeed = 0.0f;
    if (!pet_.Valid() || pet_.Data() == nullptr) return PetWater::None;
    return PetWaterOf(*pet_.Data(), swimSpeed);
}

bool GameSession::NaturalSwimmer() const { return PetWaterMode() == PetWater::Swim; }

void GameSession::UpdateFooting(const World& world) {
    // On ground a pet raised (obsidian / ice / earth / cobbles) the player walks, never swims (owner 2026-12-20).
    const bool raised = !mounted_ && OnPlatform(player_.Position(), player_.Radius() * 0.3f, false);
    const Footing f = mounted_ || raised ? Footing{} : FootingAt(world, player_.Position(), player_.WaterWalker(), 0.0f);
    player_.SetFooting(f.speed, f.traction, f.swimming);
    deepPlayer_ = f.deep;
    if (f.swimming && !wasSwimming_) {
        PlaySfx("water/splash", player_.Position(), SoundPriority::Basic, 0.45f, 0.4f, 0.8f);
        bossvfx::Splash(effects_, player_.Position(), player_.Radius() * 0.9f, 8);
    }
    wasSwimming_ = f.swimming;
    if (!pet_.Valid()) return;
    const bool up = !pet_.IsKnockedOut();
    float swimSpeed = 0.0f;
    const PetWater mode = PetWaterMode(&swimSpeed);
    // The ridden Raiju galloping (Shift) runs on water as lightning: no slowing, no drowning (owner 2026-12-19).
    const bool bolt = mounted_ && mountGallop_ && pet_.Data()->id == "raiju";
    const bool overWater = pet_.waterWalk || bolt || (mode != PetWater::None && mode != PetWater::Swim);  // flies or raises ground
    Footing pf = up ? FootingAt(world, pet_.position, overWater, swimSpeed) : Footing{};
    const bool onWater = up && (mode == PetWater::Fly || bolt) && FootingAt(world, pet_.position, false, 0.0f).swimming;
    // Lava (owner 2026-12-20): fliers pass over it, Magma Mythicals swim in it, Glacial / Quake / Tidal raise ground.
    const PetWater lavaMode = PetLavaOf(*pet_.Data());
    const bool onLava = up && OnLava(world, pet_.position);
    pet_.lavaWalk = up && lavaMode != PetWater::None;
    if (onLava && lavaMode == PetWater::Swim && world.GetTerrain().Water(pet_.position) > 30.0f) pf.swimming = true;
    pet_.flying = (onWater || onLava) && mode == PetWater::Fly;
    pet_.boltForm = onWater && bolt;
    pet_.footSpeed = pf.speed;
    pet_.footTraction = pf.traction;
    pet_.swimming = pf.swimming;
    deepPet_ = pf.deep;
    if (pf.swimming && !petWasSwimming_) {
        if (onLava) {  // a Magma Mythical sliding into lava
            PlaySfx("mythic/lava_glug", pet_.position, SoundPriority::Basic, 0.4f, 0.4f, 1.0f);
            bossvfx::LavaBurst(effects_, pet_.position, pet_.Radius() * 0.9f, 5);
        } else {
            PlaySfx("water/splash", pet_.position, SoundPriority::Basic, 0.35f, 0.4f, 1.15f);
            bossvfx::Splash(effects_, pet_.position, pet_.Radius() * 0.9f, 6);
        }
    }
    petWasSwimming_ = pf.swimming;
    if (mounted_) {  // the rider goes at the mount's speed on the mount's footing, never swims or drowns
        const float speed = pet_.MoveSpeed() * pf.speed * (mountGallop_ ? 1.5f : 1.0f) * (pet_.boltForm ? 1.4f : 1.0f);
        player_.SetFooting(speed / std::max(1.0f, player_.MoveSpeed()), pf.traction, false);
    }
}

void GameSession::UpdateBreath(float dt) {
    constexpr Color kDrownText{150, 215, 255, 255};
    // Player: one bubble per second under the deep sea, then HP drains in half-second gulps.
    if (deepPlayer_) {
        const float before = breath_;
        breath_ = std::max(0.0f, breath_ - dt);
        if (std::ceil(breath_) < std::ceil(before)) PlaySfx("water/bubble_pop", player_.Position(), SoundPriority::Status, 0.3f, 0.2f, 1.3f);
        if (breath_ <= 0.0f) {
            if (before > 0.0f) {
                notifications_.Push("You are drowning! Swim back to shallower water.", kWarnText, 3.0f);
                drownTick_ = 0.0f;
            }
            drownTick_ -= dt;
            if (drownTick_ <= 0.0f) {
                drownTick_ += 0.5f;
                const float lost = player_.Suffocate(player_.MaxHp() * kDrownShare * 0.5f);
                if (lost > 0.0f) {
                    effects_.Text({player_.Position().x, player_.Position().y - 44.0f},
                                  "-" + std::to_string(static_cast<int>(lost + 0.5f)), kDrownText, 22.0f, 0.8f);
                    bossvfx::Splash(effects_, player_.Position(), player_.Radius() * 0.6f, 4);
                    lastKiller_ = -1;
                    bossKiller_ = "the deep";
                }
            }
        }
    } else {
        breath_ = std::min(kBreathMax, breath_ + kBreathRefill * dt);
        drownTick_ = 0.0f;
    }
    // Pet: the same, its own air (no HUD row; bubbles above its head).
    if (!pet_.Valid() || pet_.IsKnockedOut()) {
        petBreath_ = kBreathMax;
        petDrownTick_ = 0.0f;
        return;
    }
    if (deepPet_) {
        const float before = petBreath_;
        petBreath_ = std::max(0.0f, petBreath_ - dt);
        if (petBreath_ <= 0.0f) {
            if (before > 0.0f) petDrownTick_ = 0.0f;
            petDrownTick_ -= dt;
            if (petDrownTick_ <= 0.0f) {
                petDrownTick_ += 0.5f;
                const float lost = pet_.Suffocate(pet_.MaxHp() * kDrownShare * 0.5f);
                if (lost > 0.0f) {
                    effects_.Text({pet_.position.x, pet_.position.y - 40.0f}, "-" + std::to_string(static_cast<int>(lost + 0.5f)),
                                  kDrownText, 20.0f, 0.8f);
                }
                if (pet_.IsKnockedOut()) notifications_.Push(pet_.Data()->name + " ran out of air!", kWarnText, 3.0f);
            }
        }
    } else {
        petBreath_ = std::min(kBreathMax, petBreath_ + kBreathRefill * dt);
        petDrownTick_ = 0.0f;
    }
}

void GameSession::WaterWake(float dt, const World& world) {
    // Drops and foam kicked up by DuckFeed Boots / a Pet Float on open water (visual only).
    wakeTimer_ -= dt;
    if (wakeTimer_ > 0.0f) return;
    wakeTimer_ = 0.12f;
    auto wake = [&](Vector2 at, Vector2 v, float radius) {
        if (LengthSq(v) < 400.0f || !OnWater(world, at)) return;
        const float back = std::atan2(-v.y, -v.x);
        bossvfx::Splash(effects_, Add(at, Scale(FromAngle(back), radius * 0.7f)), radius * 0.35f, 3, back, 1.1f);
        bossvfx::Foam(effects_, Add(at, Scale(FromAngle(back), radius * 0.9f)), radius * 0.4f, 1);
    };
    // Ice: a little snow spray kicked up behind whoever slides across it.
    auto skid = [&](Vector2 at, Vector2 v, float radius) {
        if (LengthSq(v) < 3600.0f) return;
        const float back = std::atan2(-v.y, -v.x);
        bossvfx::Foam(effects_, Add(at, Scale(FromAngle(back), radius * 0.8f)), radius * 0.3f, 1);
    };
    if (player_.Traction() < 1.0f) skid(player_.Position(), player_.Velocity(), player_.Radius());
    if (pet_.Valid() && pet_.footTraction < 1.0f && !pet_.IsKnockedOut()) skid(pet_.position, pet_.velocity, pet_.Radius());
    if (player_.WaterWalker() || player_.Swimming()) wake(player_.Position(), player_.Velocity(), player_.Radius());
    if (pet_.Valid() && (pet_.waterWalk || pet_.swimming) && !pet_.IsKnockedOut()) wake(pet_.position, pet_.velocity, pet_.Radius());
}

void GameSession::SilenceWorld() {
    if (audio_ != nullptr) audio_->StopWorld();
    soundLoops_.clear();
    mythicAuraLoop_ = 0;  // StopWorld ended it
}

void GameSession::UpdateMythicAura(float dt) {
    const bool active = pet_.Valid() && pet_.Data() != nullptr && pet_.Data()->IsMythicalForm() && !pet_.IsKnockedOut();
    if (active) {
        const PetData& d = *pet_.Data();
        const float R = pet_.Radius() * palette::kPetVisualScale * d.artScale;
        const float moving = std::min(1.0f, Length(pet_.velocity) / 150.0f);
        const float intensity = 1.0f + 1.5f * pet_.castAnim + 0.8f * pet_.attackAnim + (pet_.Charging() ? 2.0f : 0.0f);
        vfx::MythicAuraTick(effects_, d.id, pet_.position, R, pet_.facing, moving, intensity, dt, mythicStepTimer_);
        if (pet_.boltForm) vfx::RaijuBoltTick(effects_, pet_.position, R, pet_.facing, dt);
    }
    if (audio_ == nullptr) return;
    mythicLoopRetry_ = std::max(0.0f, mythicLoopRetry_ - dt);
    // The aura bed follows the element: molten bubbling (Magma) or howling wind (Glacial, 2026-12-10).
    const Element auraElement = active ? pet_.Data()->element : Element::Neutral;
    const char* bed = auraElement == Element::Glacial ? "glacial/aura" : auraElement == Element::Tidal ? "tidal/aura"
                    : auraElement == Element::Thunder ? "thunder/aura" : auraElement == Element::Quake ? "quake/aura"
                    : auraElement == Element::Venom ? "venom/aura" : "mythic/aura";
    if (active && mythicAuraLoop_ != 0 && mythicAuraBed_ != bed) {  // swapped to a form of another element
        audio_->StopLoop(mythicAuraLoop_, 0.4f);
        mythicAuraLoop_ = 0;
        mythicLoopRetry_ = 0.0f;
    }
    if (active && (mythicAuraLoop_ == 0 || !audio_->LoopActive(mythicAuraLoop_)) && mythicLoopRetry_ <= 0.0f) {
        SoundParams p;
        p.volume = 0.32f;
        p.priority = SoundPriority::Status;
        p.positional = true;
        p.position = pet_.position;
        mythicAuraLoop_ = audio_->StartLoop(bed, p, 0.8f);
        mythicAuraBed_ = bed;
        mythicLoopRetry_ = 1.0f;  // a full mixer is retried once a second, not every frame
    }
    if (active && mythicAuraLoop_ != 0) audio_->SetLoopPosition(mythicAuraLoop_, pet_.position);
    if (!active && mythicAuraLoop_ != 0) {
        audio_->StopLoop(mythicAuraLoop_, 0.5f);
        mythicAuraLoop_ = 0;
    }
}

void GameSession::Deny(const std::string& message, float cooldown) {
    // The same hint is not repeated every frame while a key is held.
    if (denyCooldown_ > 0.0f && message == lastDeny_) return;
    notifications_.Push(message, kWarnText, 2.5f);
    Play(SoundId::Deny, 0.5f);
    lastDeny_ = message;
    denyCooldown_ = cooldown;
}

void GameSession::Update(float dt, const FrameInput& rawInput, World& world) {
    ELYMON_PROF_CPU(Gameplay);
    if (dead_) return;  // the Death Screen holds the world still until Respawn
    // Stunned or frozen by a boss: no swings, no bow, no items (moving is already stopped by the status).
    FrameInput input = rawInput;
    if (!player_.Status().CanAct()) {
        input.useHeld = input.usePressed = false;
        input.cancelBowDraw = true;
        input.sprint = false;
    }
    protection_ = std::max(0.0f, protection_ - dt);
    if (input.selectItem >= 0 && input.selectItem < kHotbarSlotCount) {
        // ElemenStaff: its own slot pressed again (key or click) changes the element.
        if (input.selectItem == selectedSlot_ && HeldWeapon() == WeaponKind::ElemenStaff) CycleStaffElement();
        else SelectSlot(input.selectItem);
    }

    SyncGear();
    UpdateCelestialWard(dt);
    UpdateMount(dt, input);
    UpdateFooting(world);
    player_.Update(dt, input.move, input.aimWorld, input.sprint && !mounted_);
    if (const float dot = player_.TakeDotReport(); dot > 0.5f) {
        effects_.Text({player_.Position().x, player_.Position().y - 44.0f}, "-" + std::to_string(static_cast<int>(dot + 0.5f)),
                      StatusColor(StatusType::Poison), 22.0f, 0.8f);
    }
    SprintDust(dt, world);
    WaterWake(dt, world);
    UpdateWaterPlatforms(dt, world);
    Vector2 position = player_.Position();
    const CollisionSystem::Mode ground = PlayerGround(world, position);
    lastCollision_ = collision_.ResolveCircle(world, position, player_.Radius(), 4, ground);
    player_.SetPosition(position);
    UpdateExploration(world);
    UpdateRotation(dt, world);
    UpdateNpcs(dt, world);

    if (input.cancelBowDraw) {
        bowDraw_ = 0;
        wasDrawing_ = false;
    }
    // Tools: hold the left mouse button to keep swinging.
    if (IsTool(equipment_.SelectedItem()) && input.useHeld && !player_.IsSwinging()) {
        const ToolStats stats = SelectedToolStats();
        const float rate = std::max(0.1f, stats.swingsPerSecond * player_.AttackSpeed());
        player_.StartSwing(1.0f / rate, stats.impactTime);
        Play(SoundId::Swing, 0.35f);
    }
    if (player_.ConsumeImpact()) PerformImpact(world);
    if (!HandleTaming(dt, input, world)) HandleItems(input);
    UpdateBow(dt, input);
    UpdateArrows(dt, world);
    UpdateWeapon(dt, input, world);
    UpdateWeaponShots(dt, world);
    UpdateBags(dt);

    if (pet_.Valid()) {
        aimPoint_ = input.aimWorld;
        // Riding: a skill that moves the pet (dash, leap, teleport) carries the rider along; otherwise the mount
        // stays under the rider. `carried` = the pet moved by itself this frame.
        Vector2 before = pet_.position;
        HandlePetInput(input);
        bool carried = pet_.dashing || Length(Sub(pet_.position, before)) > 1.0f;
        ELYMON_PROF_CPU(PetAi);
        if (petController_.Update(pet_, dt, world, collision_, player_, units_, combat_, skills_, effects_)) {
            notifications_.Push(pet_.Data()->name + " is ready to fight again!", kGoodText, 3.0f);
        }
        // Ultimate charge: fires after its wind-up, or is cancelled by hard CC / knock-out.
        carried = carried || pet_.dashing;
        before = pet_.position;
        if (skills_.UpdateCharge(pet_, dt, player_, units_, combat_, effects_) == ChargeEvent::Cancelled &&
            !pet_.IsKnockedOut()) {
            Deny(pet_.Data()->name + "'s Ultimate was interrupted.", 1.0f);
        }
        carried = carried || pet_.dashing || Length(Sub(pet_.position, before)) > 1.0f;
        if (mounted_ && carried) {  // the rider stays in the saddle through the dash
            player_.SetPosition(pet_.position);
            rideTarget_ = false;
        } else if (mounted_) {  // Saddle: the mount carries the rider (the controller still fights, from here)
            pet_.position = player_.Position();
            pet_.velocity = player_.Velocity();
            if (Length(input.move) > 0.1f) pet_.facing = std::atan2(input.move.y, input.move.x);
        }
    }
    UpdateReservePets(dt);
    if (wildlife_.Enabled()) {
        WildlifeSystem::Context wc;
        wc.world = &world;
        wc.collision = &collision_;
        wc.units = &units_;
        wc.effects = &effects_;
        wc.player = &player_;
        wc.pet = pet_.Valid() ? &pet_ : nullptr;
        wc.playerProtected = protection_ > 0.0f;
        wc.playerFood = (selectedSlot_ >= 0 && selectedSlot_ < Inventory::kSlots) ? player_.Items().Slot(selectedSlot_).id : ItemId::None;
        wc.ownsPet = [this](const std::string& id) { return OwnsPetSpecies(id); };
        const bool petUp = pet_.Valid() && !pet_.IsKnockedOut();
        ELYMON_PROF_CPU(WildAi);
        const WildlifeSystem::Report report = wildlife_.Update(dt, wc);
        if (report.lastAttacker >= 0) {
            lastKiller_ = report.lastAttacker;
            bossKiller_.clear();
        }
        if (petUp && pet_.IsKnockedOut()) {
            notifications_.Push(pet_.Data()->name + " was knocked out!", kWarnText, 3.0f);
        }
        ScanWildlife(dt);
    }
    {
        ELYMON_PROF_CPU(Bosses);
        UpdateBosses(dt, world);
        UpdateEvents(dt, world);
    }
    UpdateBuildings(dt, world);
    {
        ELYMON_PROF_CPU(Units);
        units_.Update(dt, world, collision_, player_, effects_);
    }
    CombatEvents events;
    {
        ELYMON_PROF_CPU(Combat);
        events = combat_.Update(dt, world, units_, pet_.Valid() ? &pet_ : nullptr, effects_);
    }
    for (int i = 0; i < events.applesDelivered; ++i) FeedPet();
    for (int id : events.brokenProps) BreakProp(world, id);
    // Phase 4B: the pet supporting the player (heal, shield, buff) counts towards kill assists.
    {
        const StatusEffects& st = player_.Status();
        for (const StatusType type : {StatusType::Shield, StatusType::Regeneration, StatusType::Fortify, StatusType::Haste,
                                      StatusType::Overcharge}) {
            const StatusEffect* e = st.Find(type);
            // Phase 4F: a buff left behind by a recalled pet is not the new pet's support.
            if (pet_.Valid() && e != nullptr && (e->owner == 0 || e->owner == pet_.Tag())) lastPetSupport_ = units_.Clock();
        }
    }
    UpdateBreath(dt);
    ShareMountDamage();
    HandleWildDeaths();
    if (player_.IsDead() && !dead_) {
        Die();
        effects_.Update(dt);
        return;
    }

    {
        ELYMON_PROF_CPU(Resources);
        resources_.Update(dt, world, player_.Position(), player_.Radius());
    }
    if (pet_.Valid()) {
        const Element e = pet_.Data()->element;
        if (e == Element::Water || e == Element::Earth || e == Element::Lightning) {
            const bool buff = pet_.status.Has(StatusType::Shield) || pet_.status.Has(StatusType::Overcharge) || pet_.status.Has(StatusType::Fortify);
            // Only the timed skill buff (a shield) has an end cue on the player. The passive aura
            // (Fortify / Haste / Regeneration) comes and goes with distance and stays silent;
            // the skill that grants the shield already plays its own start effect.
            const StatusEffect* shield = player_.Status().Find(StatusType::Shield);
            const bool ally = shield != nullptr && (shield->owner == 0 || shield->owner == pet_.Tag());
            if (elementPetBuff_ && !buff && !pet_.IsKnockedOut()) {
                vfx::ElementBuff(effects_, e, pet_.position, pet_.Radius(), true);
            }
            if (elementPlayerBuff_ && !ally) vfx::ElementBuff(effects_, e, player_.Position(), player_.Radius(), true);
            elementPetBuff_ = buff; elementPlayerBuff_ = ally;
            waterRegenFx_ -= dt;
            if (e == Element::Water && player_.Status().Has(StatusType::Regeneration) && waterRegenFx_ <= 0.0f) {
                vfx::WaterHeal(effects_, player_.Position(), player_.Radius(), true);
                waterRegenFx_ = 1.4f;
            }
        }
    }
    UpdateMythicAura(dt);
    const MusicTrack fight = MusicFor(bosses_);
    if (fight != MusicTrack::Exploration) {
        music_ = fight;
        musicHold_ = kMusicHold;
    } else if ((musicHold_ -= dt) <= 0.0f) {
        music_ = MusicTrack::Exploration;
    }
    // Pet Death SFX (2026-12-17): once, the frame its HP ran out (not on recall, swap or a loaded knock-out).
    // UI priority: it is not frozen if the player falls in the same moment.
    if (pet_.Valid() && pet_.fainted) {
        pet_.fainted = false;
        effects_.Sound("pet/death", pet_.position, static_cast<int>(SoundPriority::Ui), 1.0f);
    }
    {
        ELYMON_PROF_CPU(Particles);
        effects_.Update(dt);
    }
    // Sounds queued next to the visuals this frame go to the mixer (positional).
    const std::vector<SoundCue> cues = effects_.TakeSounds();
    if (soundTap_ != nullptr) soundTap_->push_back(cues);
    for (const SoundCue& cue : cues) {
        if (cue.loopSeconds > 0.0f) {
            if (sfxTap_ != nullptr) sfxTap_->push_back(cue.name);
            if (audio_ == nullptr) continue;
            SoundParams p;
            p.volume = cue.volume;
            p.priority = static_cast<SoundPriority>(cue.priority);
            p.positional = true;
            p.position = cue.position;
            const int handle = audio_->StartLoop(cue.name, p, 0.25f);
            if (handle != 0) soundLoops_.push_back(SoundLoop{handle, cue.loopSeconds});
            continue;
        }
        PlaySfx(cue.name, cue.position, static_cast<SoundPriority>(cue.priority), cue.volume, cue.minInterval, cue.pitch);
    }
    UpdateSoundLoops(dt);
    notifications_.Update(dt);
    denyCooldown_ = std::max(0.0f, denyCooldown_ - dt);
    appleCooldown_ = std::max(0.0f, appleCooldown_ - dt);
    feederCooldown_ = std::max(0.0f, feederCooldown_ - dt);
    eatAnim_ = std::max(0.0f, eatAnim_ - dt * 2.5f);
    feederAnim_ = std::max(0.0f, feederAnim_ - dt * 3.0f);
}

void GameSession::HandleItems(const FrameInput& input) {
    if (!input.usePressed) return;
    Inventory& items = player_.Items();
    const ItemsConfig& cfg = config_.items;

    if (equipment_.SelectedItem() == HeldItem::Food) {
        const ItemId item = player_.Items().Slot(selectedSlot_).id;
        const int heal = item == ItemId::HealingSalve ? cfg.salveHeal : (item == ItemId::Meat ? cfg.meatHeal : 10);
        return EatFood(item, heal);
    }
    if (equipment_.SelectedItem() == HeldItem::Apple) {
        if (appleCooldown_ > 0.0f) return;
        if (!items.Has(ItemId::Apple)) return Deny("You have no Apples. Chop trees to find some.");
        if (player_.IsFullHealth()) return Deny("You are already at full health.");
        items.Remove(ItemId::Apple, 1, selectedSlot_);
        RefreshHeld();
        appleCooldown_ = cfg.appleCooldown;
        eatAnim_ = 1.0f;
        const float healed = player_.Heal(static_cast<float>(cfg.appleHeal));
        const Vector2 p = player_.Position();
        effects_.Text({p.x, p.y - 46.0f}, "+" + std::to_string(static_cast<int>(healed + 0.5f)) + " HP",
                      Color{120, 240, 130, 255}, 24.0f, 1.0f);
        BurstStyle crumbs;
        crumbs.colorA = Color{232, 60, 70, 255};
        crumbs.colorB = Color{255, 236, 200, 255};
        crumbs.speedMin = 30.0f;
        crumbs.speedMax = 110.0f;
        crumbs.life = 0.5f;
        effects_.Burst(Add(p, Scale(FromAngle(player_.Facing()), player_.Radius())), 8, crumbs);
        BurstStyle heal;
        heal.colorA = Color{120, 240, 130, 255};
        heal.colorB = Color{220, 255, 220, 255};
        heal.speedMin = 20.0f;
        heal.speedMax = 70.0f;
        heal.life = 0.8f;
        effects_.Burst(p, 10, heal);
        Play(SoundId::Craft, 0.5f);
        return;
    }

    if (equipment_.SelectedItem() == HeldItem::Feeder) {
        if (feederCooldown_ > 0.0f) return;
        if (!items.Has(ItemId::Apple)) return Deny("The Apple Crossbow needs Apples. Chop trees to find some.");
        const bool petReady = pet_.Valid() && !pet_.IsKnockedOut() &&
                              Distance(pet_.position, player_.Position()) <= cfg.feederRange;
        if (!petReady) return Deny("No pet in range to feed.");  // no Apple is used
        items.Remove(ItemId::Apple, 1, selectedSlot_);
        feederCooldown_ = cfg.feederCooldown;
        feederAnim_ = 1.0f;
        Projectile apple;
        apple.look = ProjectileLook::Apple;
        apple.element = Element::Neutral;
        const Vector2 dir = Normalize(Sub(pet_.position, player_.Position()));
        apple.position = Add(player_.Position(), Scale(dir, player_.Radius() + 20.0f));
        apple.speed = cfg.feederProjectileSpeed;
        apple.velocity = Scale(dir, apple.speed);
        apple.radius = 10.0f;
        apple.range = cfg.feederRange * 2.0f;
        apple.homingPet = true;
        combat_.Fire(apple);
        Play(SoundId::Swing, 0.5f);
    }
}

void GameSession::FeedPet() {
    if (!pet_.Valid() || pet_.IsKnockedOut()) return;
    const ItemsConfig& cfg = config_.items;
    const float healed = pet_.Heal(static_cast<float>(cfg.feedHeal));
    const Vector2 p = pet_.position;
    effects_.Text({p.x, p.y - 44.0f}, "+" + std::to_string(static_cast<int>(healed + 0.5f)) + " HP",
                  Color{120, 240, 130, 255}, 20.0f, 1.0f);
    effects_.Text({p.x, p.y - 70.0f}, "+" + std::to_string(cfg.feedExp) + " FEEDING EXP", kExpText, 22.0f, 1.3f);
    FeedHearts(effects_, p);
    effects_.Ring(p, 50.0f, Color{120, 240, 130, 255}, 0.4f);
    Play(SoundId::Craft, 0.6f);
    const int pointsBefore = pet_.AvailableSkillPoints();
    const int gained = pet_.AddExperience(cfg.feedExp);  // EXP even at full health
    if (gained > 0) OnPetLevelsGained(gained, pointsBefore);
}

bool GameSession::PetWithinMeatReach() const {
    if (dead_ || !pet_.Valid()) return false;
    const float gap = Distance(player_.Position(), pet_.position) - player_.Radius() - pet_.Radius();
    return gap <= config_.items.petMeatRange;
}

bool GameSession::FeedPetMeat() {
    if (!PetWithinMeatReach()) return false;
    const std::string& name = pet_.Data()->name;
    if (pet_.IsKnockedOut()) {
        Deny(name + " is knocked out. It cannot eat now.");
        return false;
    }
    Inventory& items = player_.Items();
    if (!items.Has(ItemId::Meat)) {
        Deny("You have no Meat. Hunt wild animals to get some.");
        return false;
    }
    if (pet_.Hp() >= pet_.MaxHp()) {
        Deny(name + " is already at full health.");
        return false;
    }
    items.Remove(ItemId::Meat, 1, selectedSlot_);
    RefreshHeld();
    const float healed = pet_.Heal(static_cast<float>(config_.items.petMeatHeal));
    const Vector2 p = pet_.position;
    effects_.Text({p.x, p.y - 44.0f}, "+" + std::to_string(static_cast<int>(healed + 0.5f)) + " HP",
                  Color{120, 240, 130, 255}, 22.0f, 1.0f);
    FeedHearts(effects_, p);
    BurstStyle crumbs;  // meat scraps at the pet's mouth
    crumbs.colorA = Color{196, 92, 70, 255};
    crumbs.colorB = Color{255, 214, 170, 255};
    crumbs.speedMin = 30.0f;
    crumbs.speedMax = 110.0f;
    crumbs.life = 0.5f;
    effects_.Burst(Add(p, Scale(FromAngle(pet_.facing), pet_.Radius())), 8, crumbs);
    BurstStyle heal;
    heal.colorA = Color{120, 240, 130, 255};
    heal.colorB = Color{220, 255, 220, 255};
    heal.speedMin = 20.0f;
    heal.speedMax = 70.0f;
    heal.life = 0.8f;
    effects_.Burst(p, 10, heal);
    Play(SoundId::Craft, 0.6f);
    return true;
}

void GameSession::HandlePetInput(const FrameInput& input) {
    // Ctrl + Q/E/F/R spends a Skill Point and never casts.
    for (int i = 0; i < kSkillSlotCount; ++i) {
        const SkillSlot slot = static_cast<SkillSlot>(i);
        if (input.skillPressed[static_cast<std::size_t>(i)] && input.ctrlDown) {
            UpgradeSkill(slot);
            continue;
        }
        if (input.ctrlDown) continue;
        if (input.skillPressed[static_cast<std::size_t>(i)]) {
            const CastResult check = skills_.CanCast(pet_, slot);
            if (check != CastResult::Cast) {
                const SkillData* skill = skills_.Skill(pet_, slot);
                const std::string name = skill != nullptr ? skill->name : std::string(SkillSlotKey(slot));
                if (skill == nullptr) {
                    Deny(pet_.Data()->name + "'s " + (slot == SkillSlot::R ? "Ultimate" : "skill") +
                         " is not available yet.");
                } else if (check == CastResult::NotLearned) {
                    Deny(name + " is not learned yet. Spend a Skill Point with Ctrl+" + SkillSlotKey(slot) + ".");
                } else if (check == CastResult::OnCooldown) {
                    Deny(name + " is on cooldown.", 0.6f);
                } else if (check == CastResult::KnockedOut) {
                    Deny(pet_.Data()->name + " is knocked out.");
                } else if (check == CastResult::Charging) {
                    Deny(pet_.Data()->name + " is charging its Ultimate.", 0.6f);
                }
                continue;
            }
            if (input.castMode == CastMode::Instant) {
                TryCast(slot, input.aimWorld);
            } else {
                aimingSlot_ = i;
            }
        }
        if (input.skillReleased[static_cast<std::size_t>(i)] && aimingSlot_ == i) {
            aimingSlot_ = -1;
            TryCast(slot, input.aimWorld);
        }
    }

    // Right click: cancels aiming, otherwise commands the pet.
    if (input.commandPressed) {
        if (aimingSlot_ >= 0) {
            aimingSlot_ = -1;
        } else if (!pet_.IsKnockedOut()) {
            const int unit = units_.UnitAt(input.aimWorld, 26.0f);
            if (unit >= 0) {
                petController_.CommandAttack(pet_, unit);
            } else {
                petController_.CommandMove(pet_, input.aimWorld);
            }
        }
    }
    if (input.recallPressed) {
        aimingSlot_ = -1;
        petController_.CommandRecall(pet_);
    }
}

void GameSession::TryCast(SkillSlot slot, Vector2 aim) {
    const CastResult result = skills_.Cast(pet_, slot, aim, player_, units_, combat_, effects_);
    if (result == CastResult::NoTarget) {
        Deny("No target in range.", 0.8f);
    } else if (result == CastResult::Cast) {
        // Skills with their own effects play their sounds from the VFX presets.
        const SkillData* skill = skills_.Skill(pet_, slot);
        if (skill == nullptr || !SkillSystem::HasOwnEffects(*skill)) Play(SoundId::Swing, 0.6f);
    }
}

bool GameSession::UpgradeSkill(SkillSlot slot) {
    if (!pet_.Valid()) return false;
    const SkillData* skill = skills_.Skill(pet_, slot);
    const std::string name = skill != nullptr ? skill->name : std::string(SkillSlotKey(slot));
    switch (pet_.CanUpgrade(slot)) {
        case UpgradeBlock::None: break;
        case UpgradeBlock::NoPoints: Deny("No Skill Points available."); return false;
        case UpgradeBlock::MaxRank: Deny(name + " is already at max rank."); return false;
        case UpgradeBlock::LevelTooLow:
            Deny(name + " Rank " + std::to_string(pet_.SkillRank(slot) + 1) + " needs pet Level " +
                 std::to_string(pet_.NextRankLevel(slot)) + ".");
            return false;
        case UpgradeBlock::NoSkill:
            Deny(pet_.Data()->name + "'s " + (slot == SkillSlot::R ? "Ultimate" : "skill") + " is not available yet.");
            return false;
    }
    pet_.Upgrade(slot);
    const int rank = pet_.SkillRank(slot);
    notifications_.Push(rank == 1 ? "Learned " + name + "!" : name + " upgraded to Rank " + std::to_string(rank) + "!",
                        kExpText, 2.5f);
    effects_.Ring(pet_.position, 60.0f, CombatSystem::ElementColor(pet_.Data()->element), 0.45f);
    Play(SoundId::TierUp, 0.5f);
    return true;
}

void GameSession::OnPetLevelsGained(int gained, int previousPoints) {
    const Vector2 p = pet_.position;
    pet_.levelUpGlow = 1.0f;
    effects_.Ring(p, 100.0f, CombatSystem::ElementColor(pet_.Data()->element), 0.7f);
    effects_.Text({p.x, p.y - 92.0f}, "PET LEVEL UP!", kGoldText, 26.0f, 1.5f);
    std::string text = pet_.Data()->name + " reached Level " + std::to_string(pet_.Level()) + "!";
    const int newPoints = pet_.AvailableSkillPoints() - previousPoints;
    if (newPoints > 0) text += " +" + std::to_string(newPoints) + " Skill Point";
    if (newPoints > 1) text += "s";
    notifications_.Push(text, kGoldText, 3.5f);
    Play(SoundId::LevelUp, 0.7f);
    CheckPetShopUnlocks(true);
    if (pet_.Level() < MythicalLevel() || pet_.Level() - gained >= MythicalLevel()) return;
    const Element element = pet_.Data()->element;
    if (!pet_.Data()->IsMythicalForm() && MythicalPicks(element).ready > 0) {
        notifications_.Push("Lv " + std::to_string(MythicalLevel()) + "! Choose a " + ElementName(petDb_->MythicalsOf(element).front()->element) +
                                " Mythical pet: press P, Mythical Pets.", Color{255, 190, 90, 255}, 8.0f);
    }
}

bool GameSession::ShotStopped(World& world, Vector2 at, float radius) {
    std::vector<int> near;
    world.BushesAt(at, radius, near);
    for (int id : near) BreakProp(world, id);
    const int wall = world.BlockerAt(at, radius, near);
    if (wall >= 0) BreakProp(world, wall);
    return wall >= 0;
}

void GameSession::BreakProp(World& world, int id) {
    const WorldProp p = world.Props()[static_cast<std::size_t>(id)];
    if (!p.active) return;  // two shots in one frame
    world.BreakProp(id);
    resources_.Smash(id);

    const SceneryDef* def = p.kind == PropKind::Scenery ? &Scenery(p.style) : nullptr;
    const SceneryResource res = def != nullptr ? def->resource : SceneryResource::None;
    const bool crystal = def != nullptr && res == SceneryResource::None && p.colliderRadius > 0.0f && def->layer == SceneryLayer::Object;
    const bool stone = p.kind == PropKind::Rock || res == SceneryResource::Rock;
    const bool wood = p.kind == PropKind::Tree || p.kind == PropKind::Log || res == SceneryResource::Tree || res == SceneryResource::Log;
    const float size = Clamp(std::max(p.colliderRadius, p.radius * 0.45f), 14.0f, 60.0f);

    VfxSpec bits;  // thrown pieces that fall back and lie for a moment
    bits.sprite = stone || crystal ? VfxSprite::Debris : wood ? VfxSprite::WoodChip : VfxSprite::Leaf;
    if (crystal) {
        const Color c = def->glow.a > 0 ? ColorLerp(Color{def->glow.r, def->glow.g, def->glow.b, 255}, WHITE, 0.4f) : Color{120, 96, 150, 255};  // obsidian
        bits.color0 = bits.color1 = bits.color2 = c;
        if (def->biome == Biome::FrozenTundra) bits.sprite = VfxSprite::IceShard;
    }
    bits.sizeMin = size * 0.12f;
    bits.sizeMax = size * 0.3f;
    bits.speedMin = 50.0f;
    bits.speedMax = 190.0f;
    bits.lifeMin = 0.6f;
    bits.lifeMax = 1.1f;
    bits.liftMin = 90.0f;
    bits.liftMax = 230.0f;
    bits.fall = 620.0f;
    bits.bounce = 0.3f;
    bits.spinMin = -8.0f;
    bits.spinMax = 8.0f;
    bits.spawnRadius = size * 0.6f;
    bits.essential = true;
    effects_.Emit(bits, p.position, 10 + static_cast<int>(size * 0.2f));
    if (wood && LayerOf(p) == RenderLayer::Canopy) {
        bits.sprite = VfxSprite::Leaf;
        bits.spawnRadius = p.radius * 0.7f;
        bits.fall = 180.0f;
        bits.bounce = 0.0f;
        bits.liftMax = 120.0f;
        effects_.Emit(bits, p.position, 16);
    }
    VfxSpec dust;
    dust.sprite = VfxSprite::Dust;
    dust.color0 = dust.color1 = dust.color2 = crystal ? bits.color0 : Color{206, 196, 176, 255};
    dust.alpha0 = 0.55f;
    dust.alpha1 = 0.35f;
    dust.sizeMin = size * 0.35f;
    dust.sizeMax = size * 0.6f;
    dust.sizeEnd = 1.6f;
    dust.speedMin = 20.0f;
    dust.speedMax = 90.0f;
    dust.spawnRadius = size * 0.4f;
    effects_.Emit(dust, p.position, 7);
    PlaySfx(crystal ? "glacial/shatter" : stone ? "quake/rubble" : "earth/pebble_hit", p.position, SoundPriority::Impact, crystal ? 0.55f : 0.7f, 0.05f);
}

void GameSession::PerformImpact(World& world) {
    const ToolStats stats = SelectedToolStats();
    const Vector2 forward = FromAngle(player_.Facing());
    const Vector2 hitCenter = Add(player_.Position(), Scale(forward, player_.Radius() + stats.reach));
    if (HitUnit(hitCenter, stats)) return;  // Phase 4B: animals before resources
    const int target = resources_.FindTarget(world, hitCenter, stats.hitRadius);
    if (target < 0) return;  // swinging at the air

    const GatherResult hit = resources_.Gather(world, target, stats, hitCenter);
    if (!hit.hitNode) return;

    const bool stone = hit.type == ResourceType::Stone;
    if (hit.needsBetterTool) {
        BurstStyle sparks;
        sparks.colorA = Color{200, 204, 210, 255};
        sparks.colorB = Color{255, 255, 255, 255};
        sparks.speedMin = 40.0f;
        sparks.speedMax = 120.0f;
        sparks.sizeMin = 1.5f;
        sparks.sizeMax = 3.0f;
        sparks.life = 0.3f;
        effects_.Burst(hit.contactPoint, 5, sparks);
        Play(SoundId::Deny, 0.5f);
        if (denyCooldown_ <= 0.0f) {
            const bool hasPickaxe = equipment_.Owns(ToolKind::Pickaxe);
            notifications_.Push(hasPickaxe ? "Switch to your Pickaxe (3) to mine stone."
                                           : "You need a Pickaxe to mine stone. Press C to craft one.",
                                kWarnText, 2.5f);
            denyCooldown_ = 1.5f;
        }
        return;
    }

    // Particles: wood chips (+ leaves from trees) or stone chips.
    VfxSpec chips;
    chips.sprite = stone ? VfxSprite::Debris : VfxSprite::WoodChip;
    chips.layer = VfxLayer::Top;
    chips.direction = -kPi * 0.5f;
    chips.spread = 2.7f;
    chips.speedMin = 80.f;
    chips.speedMax = 190.f;
    chips.gravity = 350.f;
    chips.spinMin = -7.f;
    chips.spinMax = 7.f;
    effects_.Emit(chips, hit.contactPoint, hit.depleted ? 16 : 7);
    VfxSpec accent = chips;
    accent.sprite = stone ? VfxSprite::Star4 : VfxSprite::Leaf;
    accent.color0 = stone ? Color{224,245,255,255} : WHITE;
    accent.lifeMax = stone ? 0.24f : 0.95f;
    accent.lifeMin = stone ? 0.12f : 0.5f;
    accent.gravity = stone ? 0.f : 55.f;
    effects_.Emit(accent, hit.contactPoint, stone || hit.kind == PropKind::Tree ? 4 : 0);

    Inventory& items = player_.Items();
    const bool isForage = hit.kind == PropKind::BerryBush ||
                          (hit.kind == PropKind::Scenery && Scenery(hit.style).resource == SceneryResource::Forage);
    if (isForage) {
        const ItemId drop = hit.kind == PropKind::BerryBush ? ItemId::Berries : ItemId::CactusFruit;
        GiveItem(drop, 1, hit.nodePosition, false);
        effects_.Text({hit.nodePosition.x, hit.nodePosition.y - 30.0f}, "+1 " + GetItemInfo(drop).name,
                      Color{150, 236, 130, 255});
        Play(SoundId::GatherWood, 0.7f);
    } else {
        GiveItem(ResourceItem(hit.type), hit.amount, hit.nodePosition, false);
        effects_.Text({hit.nodePosition.x, hit.nodePosition.y - 30.0f},
                      "+" + std::to_string(hit.amount) + " " + ResourceName(hit.type), stone ? kStoneText : kWoodText);
        Play(stone ? SoundId::GatherStone : SoundId::GatherWood, 0.8f);

        // Design Update 1: 20% chance of an Apple for every successful hit on a Verdant tree.
        if (hit.kind == PropKind::Tree && hit.amount > 0) {
            std::uniform_real_distribution<float> roll(0.0f, 1.0f);
            if (roll(rng_) < config_.items.appleDropChance && items.Count(ItemId::Apple) < config_.items.appleMaxStack) {
                GiveItem(ItemId::Apple, 1, hit.nodePosition, false);
                effects_.Text({hit.nodePosition.x, hit.nodePosition.y - 56.0f}, "+1 Apple", Color{255, 120, 120, 255}, 22.0f,
                              1.2f);
                BurstStyle leafy;
                leafy.colorA = Color{232, 60, 70, 255};
                leafy.colorB = Color{126, 194, 58, 255};
                leafy.speedMin = 30.0f;
                leafy.speedMax = 90.0f;
                leafy.life = 0.6f;
                effects_.Burst(hit.nodePosition, 6, leafy);
            }
        } else if (hit.kind == PropKind::Scenery && hit.amount > 0) {
            // Phase 4E: biome resources drop regional taming foods.
            const Biome b = Scenery(hit.style).biome;
            ItemId food = ItemId::None;
            float chance = 0.30f;
            if (b == Biome::FrozenTundra) food = ItemId::FrostBerry;
            else if (b == Biome::ShadowWoods) food = ItemId::GlowGrub;
            else if (b == Biome::GoldenDunes) food = ItemId::DesertEgg;
            else if (b == Biome::AzureCoast) {
                food = ItemId::Fish;
                chance = 0.35f;
            }
            if (food != ItemId::None && std::uniform_real_distribution<float>(0.0f, 1.0f)(rng_) < chance) {
                GiveItem(food, 1, hit.nodePosition, false);
                effects_.Text({hit.nodePosition.x, hit.nodePosition.y - 56.0f}, "+1 " + GetItemInfo(food).name,
                              Color{160, 240, 180, 255}, 22.0f, 1.2f);
            }
        }
    }

    if (hit.depleted) {
        items.gold += hit.gold;
        VfxSpec dust;
        dust.sprite = VfxSprite::Dust;
        dust.color0 = dust.color1 = dust.color2 = stone ? Color{168,180,194,255} : Color{211,175,120,255};
        dust.alpha0 = dust.alpha1 = 0.45f;
        dust.sizeMax = 14.f;
        effects_.Emit(dust, hit.nodePosition, 6);
        if (hit.gold > 0) {
            effects_.Text({hit.nodePosition.x, hit.nodePosition.y - 6.0f}, "+" + std::to_string(hit.gold) + " Gold",
                          kGoldText, 22.0f, 1.3f);
        }
    }

    const int previousTier = CurrentTier();
    const int gained = player_.AddExperience(hit.experience);
    if (gained > 0) OnLevelsGained(gained, previousTier);
}

// ---------------------------------------------------------------------------------------------
// Phase 4B: fighting wild animals, rewards, death and respawn
// ---------------------------------------------------------------------------------------------
bool GameSession::HitUnit(Vector2 hitCenter, const ToolStats& stats) {
    int best = -1;
    float bestDist = 1e9f;
    for (const Unit& u : units_.Units()) {
        if (!u.alive || u.wildState == WildState::Leaving) continue;
        const float d = Distance(u.position, hitCenter) - u.radius;
        if (d <= stats.hitRadius && d < bestDist) {
            bestDist = d;
            best = u.id;
        }
    }
    if (best < 0) return false;
    best = units_.WeakPoint(best, hitCenter);
    Unit* u = units_.Get(best);
    float damage = stats.damage + player_.AttackBonus();
    const Vector2 dir = Normalize(Sub(u->position, player_.Position()));
    const bool cleaver = HoldingCleaver();
    const bool shielded = u->status.ShieldAmount() > 0.5f;
    // The cleaver bites into a shield harder with every Armor Crush stack (+10 % each).
    if (cleaver && shielded) damage *= 1.0f + Unit::kCrushPerStack * static_cast<float>(u->crush);
    units_.Damage(best, damage, Color{255, 236, 200, 255}, effects_, false, DamageSource::Player);
    if (cleaver) {
        const int owner = bosses_.OwnerOf(best);
        CrushArmor(*u, shielded && u->alive && u->status.ShieldAmount() <= 0.5f, dir);
        if (owner >= 0 && owner != best) {
            if (Unit* body = units_.Get(owner)) CrushArmor(*body, false, dir);
        }
    }
    if (HoldingSerpentFang()) {
        // The fang's rot: the wound (and the boss it belongs to) heals far less for a while.
        auto rot = [&](Unit& t) {
            if (!t.alive) return;
            const bool fresh = !t.status.Has(StatusType::Decay);
            t.status.Apply(StatusType::Decay, kSerpentFangDecaySeconds, kSerpentFangDecay, 0.0f, 1, t.isBoss);
            if (fresh) effects_.Text({t.position.x, t.position.y - t.radius - 30.0f}, "Healing -70%", StatusColor(StatusType::Decay), 20.0f, 1.0f);
            bossvfx::Venom(effects_, t.position, t.radius * 0.3f, 6);
        };
        rot(*u);
        const int owner = bosses_.OwnerOf(best);
        if (owner >= 0 && owner != best) {
            if (Unit* body = units_.Get(owner)) rot(*body);
        }
    }
    if (u->alive && u->kind == UnitKind::Wild) u->knockVelocity = Add(u->knockVelocity, Scale(dir, 260.0f * Clamp(24.0f / u->radius, 0.5f, 1.4f)));
    BurstStyle tufts;
    tufts.colorA = Color{255, 244, 222, 255};
    tufts.colorB = Color{196, 170, 130, 255};
    tufts.direction = std::atan2(dir.y, dir.x);
    tufts.spread = 1.4f;
    tufts.speedMin = 60.0f;
    tufts.speedMax = 170.0f;
    tufts.sizeMin = 2.0f;
    tufts.sizeMax = 4.5f;
    tufts.life = 0.4f;
    effects_.Burst(Add(u->position, Scale(dir, -u->radius * 0.6f)), 8, tufts);
    PlaySfx("wild/hit", u->position, SoundPriority::Impact, 0.85f, 0.04f);
    return true;
}

void GameSession::HandleWildDeaths() {
    for (const UnitSystem::Death& d : units_.TakeDeaths()) {
        // Arcane Staff evolution: the player's killing blow came from the staff.
        const auto lw = std::find_if(lastWeapon_.begin(), lastWeapon_.end(), [&](const auto& e) { return e.first == d.id; });
        const bool staffKill = d.killer == DamageSource::Player && lw != lastWeapon_.end() && lw->second == WeaponKind::ArcaneStaff;
        if (lw != lastWeapon_.end()) lastWeapon_.erase(lw);
        if (d.kind != UnitKind::Wild) {
            const int boss = bosses_.OnDeath(d, BossContext(nullptr));
            const BossDef* def = bosses_.Def(boss);
            if (staffKill && def != nullptr) AddStaffStacks(StaffStacksFor(d, nullptr, def), d.position);
            if (def != nullptr && def->tier == BossTier::Celestial) {
                // Once per Celestial: OnDeath answers only for a body not already dying, the crystal is spent.
                const WorldEvent& event = events_.Now();
                const bool surge = event.Is(WorldEventKind::CrystalSurge, EventPhase::Active) &&
                                   std::any_of(celestials_.Crystals().begin(), celestials_.Crystals().end(),
                                               [&](const Crystal& c) { return c.bossUnit == d.id && c.cluster == event.cluster; });
                const int level = celestials_.OnBossDeath(d.id);
                RewardCelestial(d, *def, level > 0 ? level : def->levelMin);
                if (surge) {  // the Celestial's own reward is the reward
                    events_.Now().progress = 1.0f;
                    CompleteEvent("");
                    events_.Finish();
                }
            } else if (def != nullptr) {
                RewardBoss(d, *def);
            }
            continue;
        }
        wildlife_.OnDeath(d, units_);
        if (staffKill) AddStaffStacks(StaffStacksFor(d, wildlife_.Species(d.species), nullptr), d.position);
        RewardKill(d);
    }
}

void GameSession::RewardKill(const UnitSystem::Death& death) {
    const WildSpecies* s = wildlife_.Species(death.species);
    if (s == nullptr) return;
    QuestKill(s->id);
    NoteKill(*s);
    const Vector2 p = death.position;
    Inventory& items = player_.Items();
    PlaySfx("wild/die", p, SoundPriority::Impact, 0.8f, 0.0f, s->pitch);
    // Gold and the rare Elemental Shard.
    if (s->gold > 0) {
        items.gold += s->gold;
        effects_.Text({p.x, p.y - 8.0f}, "+" + std::to_string(s->gold) + " Gold", kGoldText, 22.0f, 1.3f);
        PlaySfx("ui/coin", p, SoundPriority::Ui, 0.6f, 0.08f);
    }
    if (s->shardChance > 0.0f && std::uniform_real_distribution<float>(0.0f, 1.0f)(rng_) < s->shardChance) {
        GiveItem(ItemId::ElementalShard, 1, p, false);
        effects_.Text({p.x, p.y - 58.0f}, "+1 Elemental Shard", Color{170, 220, 255, 255}, 22.0f, 1.6f);
    }
    // Player Equipment: Elite beasts rarely carry a Guardian Emblem (Sub-Bosses always do).
    if (s->elite && std::uniform_real_distribution<float>(0.0f, 1.0f)(rng_) < kEliteEmblemChance) {
        GiveItem(ItemId::GuardianEmblem, 1, p, false);
        effects_.Text({p.x, p.y - 108.0f}, "+1 Guardian Emblem", Color{255, 214, 120, 255}, 22.0f, 1.8f);
    }
    // Phase 4C-1: animal drops (meat, hide, fangs, silk...).
    float dropY = p.y - 82.0f;
    for (const WildDrop& drop : s->drops) {
        if (std::uniform_real_distribution<float>(0.0f, 1.0f)(rng_) >= drop.chance) continue;
        const int n = std::uniform_int_distribution<int>(drop.min, drop.max)(rng_);
        if (n <= 0) continue;
        GiveItem(drop.item, n, p, false);
        effects_.Text({p.x, dropY}, "+" + std::to_string(n) + " " + GetItemInfo(drop.item).name, Color{236, 214, 176, 255}, 20.0f, 1.5f);
        dropY -= 22.0f;
    }
    // Player EXP for every animal the team defeats.
    const WildlifeRules rules = wildlife_.Database() != nullptr ? wildlife_.Database()->Rules() : WildlifeRules{};
    const int playerExp = static_cast<int>(std::lround(static_cast<float>(s->exp) * rules.playerKillExp));
    effects_.Text({p.x, p.y - 34.0f}, "+" + std::to_string(playerExp) + " EXP", kExpText, 22.0f, 1.3f);
    const int previousTier = CurrentTier();
    const int gained = player_.AddExperience(playerExp);
    if (gained > 0) OnLevelsGained(gained, previousTier);
    GrantPetKillExp(death, static_cast<int>(std::lround(static_cast<float>(s->exp) * rules.petKillExp)),
                    static_cast<int>(std::lround(static_cast<float>(s->exp) * rules.petAssistExp)));
}

bool GameSession::SupportPet() const {
    if (!pet_.Valid() || pet_.Data() == nullptr) return false;
    const Element e = pet_.Data()->element;
    return e == Element::Water || e == Element::Earth || e == Element::Tidal || e == Element::Quake;
}

void GameSession::GrantPetKillExp(const UnitSystem::Death& death, int killExp, int assistExp) {
    // Pet EXP: rules.petKillExp for its own kill, rules.petAssistExp as an assist (damage, crowd control or support within the
    // assist window). Never both for one animal.
    if (!pet_.Valid() || pet_.IsKnockedOut()) return;
    const float window = wildlife_.Database() != nullptr ? wildlife_.Database()->Rules().assistWindow : 10.0f;
    // Phase 4F: a burn, pool or projectile of a recalled pet still kills, but neither pet earns that kill
    // (a pet in reserve gets no combat EXP); the active pet can still earn the assist it worked for.
    const bool petKill = death.killer == DamageSource::Pet && !death.reservePetKill;
    const bool assist = !petKill && (death.petHelped || units_.Clock() - lastPetSupport_ <= window);
    if (!petKill && !assist) return;
    // Support pets (Water: Otter, Earth: Pangolin, and their Mythical forms) rarely land the last hit, so an
    // assist pays them as much as a kill (owner, 2026-12-05).
    GivePetExp(petKill || SupportPet() ? killExp : assistExp, petKill ? " EXP" : " ASSIST EXP");
}

void GameSession::GivePetExp(int amount, const char* label) {
    const Vector2 q = pet_.position;
    effects_.Text({q.x, q.y - 70.0f}, "+" + std::to_string(amount) + label, kExpText, 20.0f, 1.3f);
    const int points = pet_.AvailableSkillPoints();
    const int petGained = pet_.AddExperience(amount);
    if (petGained > 0) OnPetLevelsGained(petGained, points);
}

void GameSession::Die() {
    mounted_ = false;
    mountGallop_ = false;
    // The penalty is applied exactly once, here (PHASE_4_PLAN 14.1): Level 1 / EXP 0, the whole
    // inventory and hotbar, crafted tools, Gold 0. Pets, the world and the rotation timer stay.
    dead_ = true;
    ++deaths_;
    music_ = MusicTrack::Exploration;  // the Death Screen is quiet; the world's theme returns with the respawn
    musicHold_ = 0.0f;
    death_ = DeathReport{};
    death_.level = player_.Level();
    death_.experience = player_.Experience();
    death_.items = player_.Items();
    for (ToolKind kind : {ToolKind::Sword, ToolKind::Axe, ToolKind::Pickaxe}) {
        if (equipment_.Owns(kind)) death_.tools.push_back(equipment_.ToolName(kind, player_.Level()));
    }
    const WildSpecies* killer = wildlife_.Species(lastKiller_);
    death_.killer = !bossKiller_.empty() ? bossKiller_ : killer != nullptr ? killer->name : "the wild";
    bosses_.OnPlayerDied(BossContext(nullptr));
    if (pet_.Valid()) {
        death_.petName = pet_.Data()->name;
        death_.petLevel = pet_.Level();
        death_.petKnockedOut = pet_.IsKnockedOut();
    }
    for (int b = 0; b < static_cast<int>(Biome::Count); ++b) death_.discoveredBiomes += Discovered(static_cast<Biome>(b)) ? 1 : 0;

    player_.SetLevel(1);
    player_.TakeDamage(1.0e6f, true);  // SetLevel keeps at least 1 HP: the HUD behind the Death Screen shows 0
    player_.Items() = Inventory{};
    equipment_.Reset();
    GiveStarterItems();  // the Apple Crossbow is a starter item (kept, PHASE_4_PLAN 14.1)
    arrows_.clear();
    ResetWeapons();
    bowDraw_ = 0.0f;
    aimingSlot_ = -1;
    appleCooldown_ = feederCooldown_ = 0.0f;
    wildlife_.ForgetPlayer(units_);
    const Vector2 p = player_.Position();
    BurstStyle wisp;
    wisp.colorA = Color{236, 232, 255, 255};
    wisp.colorB = Color{170, 160, 210, 255};
    wisp.speedMin = 30.0f;
    wisp.speedMax = 110.0f;
    wisp.sizeMin = 4.0f;
    wisp.sizeMax = 9.0f;
    wisp.life = 1.2f;
    effects_.Burst(p, 22, wisp);
}

MusicTrack GameSession::MusicFor(const BossSystem& bosses) {
    bool ancient = false;
    for (const Boss& b : bosses.Bosses()) {
        const BossDef* d = bosses.DefOf(b);
        if (!b.engaged || d == nullptr) continue;
        if (d->tier != BossTier::Celestial) return MusicTrack::Boss;
        ancient = ancient || d->Elite();
    }
    return ancient ? MusicTrack::Celestial : MusicTrack::Exploration;
}

void GameSession::StartProtection() {
    protection_ = wildlife_.Database() != nullptr ? wildlife_.Database()->Rules().respawnProtection : 5.0f;
}

void GameSession::Respawn(World& world) {
    if (!dead_) return;
    dead_ = false;
    player_.Revive();
    breath_ = kBreathMax;
    deepPlayer_ = false;
    Vector2 at = world.SpawnPoint();
    collision_.ResolveCircle(world, at, player_.Radius(), 8, CollisionSystem::Mode::Walker);
    player_.SetPosition(at);
    // The pet comes along with the HP and knock-out timer it had (no free heal).
    if (pet_.Valid()) petController_.PlaceNear(pet_, player_, world);
    StartProtection();
    wildlife_.ForgetPlayer(units_);
    effects_.Ring(at, 110.0f, Color{255, 240, 200, 255}, 0.8f);
    BurstStyle glow;
    glow.colorA = Color{255, 244, 210, 255};
    glow.colorB = Color{255, 214, 120, 255};
    glow.speedMin = 40.0f;
    glow.speedMax = 140.0f;
    glow.life = 0.9f;
    effects_.Burst(at, 18, glow);
    notifications_.Push("You wake up at the camp.", kGoodText, 3.5f);
}

void GameSession::OnLevelsGained(int gained, int previousTier) {
    (void)gained;
    const Vector2 p = player_.Position();
    effects_.Ring(p, 130.0f, Color{255, 214, 92, 255}, 0.7f);
    effects_.Ring(p, 90.0f, Color{255, 246, 200, 255}, 0.5f);
    BurstStyle sparkle;
    sparkle.colorA = Color{255, 214, 92, 255};
    sparkle.colorB = Color{255, 250, 220, 255};
    sparkle.speedMin = 80.0f;
    sparkle.speedMax = 240.0f;
    sparkle.sizeMin = 2.5f;
    sparkle.sizeMax = 5.0f;
    sparkle.life = 0.9f;
    effects_.Burst(p, 28, sparkle);
    effects_.Text({p.x, p.y - 60.0f}, "LEVEL UP!", kGoldText, 34.0f, 1.6f);
    notifications_.Push("Level Up! You reached Level " + std::to_string(player_.Level()) + ".", kGoldText, 3.5f);
    Play(SoundId::LevelUp, 0.9f);

    const int tier = CurrentTier();
    if (tier != previousTier && equipment_.HasAnyCraftedTool()) {
        notifications_.Push("Your tools were upgraded to " + equipment_.Tier(tier).name + "!", kExpText, 4.0f);
        effects_.Ring(p, 170.0f, equipment_.Tier(tier).color, 0.9f);
        Play(SoundId::TierUp, 0.8f);
    }
}

CraftResult GameSession::Craft(ToolKind kind) {
    const CraftResult result = equipment_.Craft(kind, player_.Items());
    const std::string name = equipment_.ToolName(kind, player_.Level());
    switch (result) {
        case CraftResult::Crafted:
            SelectTool(kind);
            notifications_.Push("Crafted " + Article(name) + " " + name + "!", kGoodText, 3.0f);
            effects_.Ring(player_.Position(), 90.0f, equipment_.Tier(CurrentTier()).color, 0.5f);
            Play(SoundId::Craft);
            break;
        case CraftResult::NotEnoughWood:
            notifications_.Push("Not enough Wood: " + name + " needs " +
                                    std::to_string(equipment_.Config().Tool(kind).recipeWood) + ".",
                                kWarnText, 2.5f);
            Play(SoundId::Deny, 0.6f);
            break;
        case CraftResult::AlreadyOwned:
            notifications_.Push("You already have " + Article(name) + " " + name + ".", kWarnText, 2.0f);
            break;
        case CraftResult::NoSpace:
            Deny("Inventory full.");
            break;
        default: break;
    }
    return result;
}

// ---------------------------------------------------------------------------------------------
// Phase 4C-1: hotbar, inventory, loot bags, food, Bow and Arrows
// ---------------------------------------------------------------------------------------------
void GameSession::GiveStarterItems() {
    player_.Items().Add(ItemId::AppleCrossbow, 1);  // home slot 6 (key 6), as before
    selectedSlot_ = 3;                              // empty slot = bare hands
    equipment_.SyncOwnership(player_.Items());
    RefreshHeld();
}

TradeResult GameSession::TradeAtShop(const ShopOffer& offer, TradeSide side) {
    if (side == TradeSide::Buy && offer.item == ItemId::ElemenStaff && staffStacks_ < kStaffEvolution) return TradeResult::LevelTooLow;
    // The ElemenStaff replaces the Arcane Staff it is made from: it goes into the same slot.
    int staffSlot = -1;
    for (int i = 0; i < Inventory::kSlots && offer.item == ItemId::ElemenStaff; ++i) {
        if (player_.Items().Slot(i).id == ItemId::ArcaneStaff) staffSlot = i;
    }
    const auto result = Trade(player_.Items(), offer, side, player_.Level());
    if (result == TradeResult::Success && staffSlot >= 0 && player_.Items().Slot(staffSlot).Empty()) {
        for (int i = 0; i < Inventory::kSlots; ++i) {
            if (i != staffSlot && player_.Items().Slot(i).id == ItemId::ElemenStaff) player_.Items().Move(i, staffSlot);
        }
    }
    if (result == TradeResult::Success && offer.item == ItemId::ElemenStaff) {
        staffElement_ = 0;  // Nature first
        weaponvfx::ElemenSwitch(effects_, 0, player_.Position());
    }
    if (result == TradeResult::Success) RefreshHeld();
    return result;
}

void GameSession::RefreshHeld() {
    const ItemStack& s = player_.Items().Slot(selectedSlot_);
    equipment_.SyncOwnership(player_.Items());
    // An empty Apple home slot still means "Apple in hand" (eating says there are none), like before.
    HeldItem held = s.Empty() ? HeldItem::Hands : HeldOf(s.id);
    if (s.Empty() && selectedSlot_ == GetItemInfo(ItemId::Apple).homeSlot) held = HeldItem::Apple;
    equipment_.SetHeld(held);
    if (held != HeldItem::Bow) bowDraw_ = 0.0f;
}

bool GameSession::SelectSlot(int slot) {
    if (slot < 0 || slot >= kHotbarSlotCount) return false;
    const ItemStack& s = player_.Items().Slot(slot);
    // Locked hints (Q7): the home slot of a tool that was never crafted.
    if (s.Empty()) {
        for (ToolKind kind : {ToolKind::Sword, ToolKind::Axe, ToolKind::Pickaxe}) {
            if (GetItemInfo(ToolItem(kind)).homeSlot == slot && !equipment_.Owns(kind)) {
                const std::string tool = equipment_.Config().Tool(kind).name;
                Deny("You don't have " + Article(tool) + " " + tool + " yet. Press C to craft one.");
                return false;
            }
        }
    }
    selectedSlot_ = slot;
    RefreshHeld();
    const HeldItem held = equipment_.SelectedItem();
    if ((held == HeldItem::Apple || held == HeldItem::Feeder) && !player_.Items().Has(ItemId::Apple)) {
        notifications_.Push(held == HeldItem::Apple ? "No Apples yet. Chop trees to find some."
                                                    : "Apple Crossbow: needs Apples to feed your pet.",
                            kWarnText, 2.0f);
    }
    if (held == HeldItem::Bow && !player_.Items().Has(ItemId::Arrow)) {
        notifications_.Push("No Arrows. Craft them with Wood and Stone (C).", kWarnText, 2.0f);
    }
    return true;
}

bool GameSession::SelectTool(ToolKind kind) {
    const ItemId id = ToolItem(kind);
    for (int i = 0; i < kHotbarSlotCount; ++i) {
        if (player_.Items().Slot(i).id == id) return SelectSlot(i);
    }
    return SelectSlot(GetItemInfo(id).homeSlot);
}

void GameSession::InventoryMove(int from, int to) {
    player_.Items().Move(from, to);
    RefreshHeld();
}

void GameSession::InventoryDrop(int slot) {
    Inventory& inv = player_.Items();
    if (slot < 0 || slot >= Inventory::kSlots || inv.Slot(slot).Empty()) return;
    const ItemStack st = inv.Slot(slot);
    inv.Slot(slot) = ItemStack{};
    // Just out of pickup reach in front of the player, so it stays down until they walk back over it.
    LootBag bag;
    bag.position = Add(player_.Position(), Scale(FromAngle(player_.Facing()), player_.Radius() + 80.0f));
    bag.life = config_.items.bagLifetime;
    bag.pickupDelay = 2.0f;
    bag.items.push_back(st);
    bags_.push_back(std::move(bag));
    RefreshHeld();
    notifications_.Push("Dropped " + GetItemInfo(st.id).name + (st.count > 1 ? " x" + std::to_string(st.count) : std::string()) + ".",
                        kGoodText, 1.6f);
    Play(SoundId::Craft, 0.3f);
}

void GameSession::InventoryQuickMove(int from) {
    player_.Items().QuickMove(from);
    RefreshHeld();
}

void GameSession::InventorySplit(int from) {
    player_.Items().Split(from);
    RefreshHeld();
}

ToolStats GameSession::SelectedToolStats() const {
    ToolStats stats = equipment_.Stats(equipment_.Selected(), player_.Level());
    if (HoldingSerpentFang()) stats.damage = std::max(stats.damage, kSerpentFangDamage);
    if (HoldingCleaver()) {
        stats.damage = std::max(stats.damage, kCleaverDamage);
        stats.swingsPerSecond = kCleaverSwings;
        stats.reach += 10.0f;
        stats.hitRadius += 10.0f;
        stats.impactTime = 0.5f;
    }
    return stats;
}

bool GameSession::HoldingCleaver() const {
    const ItemStack& s = player_.Items().Slot(selectedSlot_);
    return !s.Empty() && s.id == ItemId::ExecutionCleaver;
}

void GameSession::CrushArmor(Unit& t, bool shieldBroke, Vector2 dir) {
    if (!t.alive) return;
    const int before = t.crush;
    t.crush = std::min(Unit::kCrushMax, t.crush + 1);
    t.crushTimer = Unit::kCrushSeconds;
    const Vector2 head{t.position.x, t.position.y - t.radius - 34.0f};
    const Vector2 at = Add(t.position, Scale(dir, -t.radius * 0.6f));  // where the blade bit in
    bossvfx::ArmorCrush(effects_, at, std::min(60.0f, t.radius * 0.5f), t.crush, dir);
    if (shieldBroke) {
        // The shield gives way under the cleaver: it shatters.
        bossvfx::ArmorShatter(effects_, t.position, t.radius);
        effects_.Text(head, "SHIELD SHATTERED!", Color{255, 120, 96, 255}, 26.0f, 1.2f);
        effects_.Sound("item/armor_shatter", t.position, 5, 1.0f);
        effects_.Shake(0.3f);
    } else if (t.crush == Unit::kCrushMax && before < Unit::kCrushMax) {
        bossvfx::ArmorShatter(effects_, t.position, t.radius * 0.8f);
        effects_.Text(head, "ARMOR CRUSHED!", Color{255, 120, 96, 255}, 26.0f, 1.2f);
        effects_.Sound("item/armor_shatter", t.position, 5, 0.9f);
        effects_.Shake(0.2f);
    } else if (t.crush > before) {
        effects_.Text(head, "Armor -" + std::to_string(t.crush * 10) + "%", Color{230, 150, 130, 255}, 20.0f, 0.9f);
        // Each stack grinds a little higher: the player hears the crush building up.
        effects_.SoundPitched("item/crush_stack", t.position, 0.82f + 0.07f * static_cast<float>(t.crush), 4, 0.9f);
    } else {
        effects_.SoundPitched("item/crush_stack", t.position, 1.3f, 3, 0.5f, 0.15f);  // already crushed: kept fresh
    }
}

bool GameSession::HoldingSerpentFang() const {
    const ItemStack& s = player_.Items().Slot(selectedSlot_);
    return !s.Empty() && s.id == ItemId::SerpentFang;
}

void GameSession::SyncGear() {
    player_.SetWaterWalker(player_.Items().Worn(GearSlot::Boots) == ItemId::DuckFeedBoots);
    if (pet_.Valid()) pet_.waterWalk = PetWorn(PetGearSlot::Accessory) == ItemId::PetFloat;
    // Armour: recomputed from what is worn, never added on top of the player's stats.
    gearStats_ = GearStatsOf(player_.Items().gear);
    player_.SetGearStats(static_cast<float>(gearStats_.armor), static_cast<float>(gearStats_.hp),
                         gearStats_.fullSet == ArmorSet::Elemental ? kElementalSetResist : 0.0f);
}

void GameSession::UpdateCelestialWard(float dt) {
    wardCooldown_ = std::max(0.0f, wardCooldown_ - dt);
    if (gearStats_.fullSet != ArmorSet::Celestial || wardCooldown_ > 0.0f || player_.IsDead()) return;
    if (player_.Hp() >= player_.MaxHp() * kCelestialWardThreshold) return;
    if (player_.Status().ShieldAmount() > 0.0f) return;  // one layer at a time: never stacks on another shield
    const float amount = player_.MaxHp() * kCelestialWardShare;
    player_.Status().Apply(StatusType::Shield, kCelestialWardSeconds, amount);
    wardCooldown_ = kCelestialWardCooldown;
    const Vector2 p = player_.Position();
    celestialvfx::Ward(effects_, p, player_.Radius() * 1.6f, Biome::FrozenTundra);
    effects_.Text({p.x, p.y - 64.0f}, "Celestial Ward +" + std::to_string(static_cast<int>(amount)), Color{200, 236, 255, 255}, 24.0f, 1.4f);
}

void GameSession::DevShopSample() {
    player_.SetLevel(40);
    Inventory& inv = player_.Items();
    inv.gold += 7900;
    inv.Add(ItemId::Feather, 40);
    inv.Add(ItemId::ElementalShard, 6);
    inv.Add(ItemId::GuardianEmblem, 1);
    inv.Add(ItemId::CelestialShard, 24);
    inv.Add(ItemId::ElementalCore, 4);
    inv.Add(ItemId::CrystalEssence, 1);
    inv.gear[static_cast<std::size_t>(GearSlot::Helmet)] = ItemId::KnightHelmet;
    inv.gear[static_cast<std::size_t>(GearSlot::Chestplate)] = ItemId::KnightChestplate;
    inv.Add(ItemId::KnightPants, 1);
    SyncGear();
    player_.Heal(player_.MaxHp());
}

void GameSession::DevWearArmor(ArmorSet set) {
    for (GearSlot slot : kArmorSlots) player_.Items().gear[static_cast<std::size_t>(slot)] = ArmorItem(set, slot);
    SyncGear();
    player_.Heal(player_.MaxHp());
}

bool GameSession::EquipFromSlot(int slot) {
    if (slot < 0 || slot >= Inventory::kSlots) return false;
    Inventory& inv = player_.Items();
    ItemStack& st = inv.Slot(slot);
    if (st.Empty()) return false;
    const ItemInfo& info = GetItemInfo(st.id);
    if (info.category != ItemCategory::Equipment || info.gearSlot < 0) {
        Deny(info.name + " is not something to wear.", 1.5f);
        return false;
    }
    if (info.petGear && !pet_.Valid()) {
        Deny("You have no pet to equip.", 1.5f);
        return false;
    }
    if (st.id == ItemId::Saddle && !pet_.Data()->IsMythicalForm()) {
        Deny("Only a Mythical pet can wear the Saddle.", 1.8f);
        return false;
    }
    ItemId& worn = info.petGear ? petGear_[static_cast<std::size_t>(info.gearSlot)] : inv.gear[static_cast<std::size_t>(info.gearSlot)];
    const ItemId put = st.id;
    const ItemId old = worn;
    worn = put;
    if (--st.count <= 0) st = ItemStack{};
    if (old != ItemId::None) {  // the old one comes back to the inventory (the slot just freed, if it is empty)
        if (inv.Slot(slot).Empty()) inv.Slot(slot) = ItemStack{old, 1};
        else GiveItem(old, 1, player_.Position(), false);
    }
    SyncGear();
    RefreshHeld();
    const std::string who = info.petGear ? pet_.Data()->name : std::string("You");
    notifications_.Push(info.petGear ? who + " wears the " + info.name + "." : "Equipped " + info.name + ".", kGoodText, 2.0f);
    PlaySfx("ui/equip", player_.Position(), SoundPriority::Ui, 0.8f);
    return true;
}

bool GameSession::UnequipGear(bool pet, int gearSlot) {
    if (gearSlot < 0 || gearSlot >= (pet ? kPetGearSlots : kGearSlots)) return false;
    Inventory& inv = player_.Items();
    ItemId& worn = pet ? petGear_[static_cast<std::size_t>(gearSlot)] : inv.gear[static_cast<std::size_t>(gearSlot)];
    if (worn == ItemId::None) return false;
    if (inv.SpaceFor(worn) <= 0) {
        Deny("No room in the inventory.", 1.5f);
        return false;
    }
    inv.Add(worn, 1);
    worn = ItemId::None;
    SyncGear();
    RefreshHeld();
    PlaySfx("ui/equip", player_.Position(), SoundPriority::Ui, 0.6f);
    return true;
}

void GameSession::InventorySort() {
    player_.Items().SortBackpack();
    RefreshHeld();
}

void GameSession::GiveItem(ItemId item, int amount, Vector2 where, bool showText) {
    if (item == ItemId::None || amount <= 0) return;
    const int left = player_.Items().Add(item, amount);
    if (showText && amount - left > 0) {
        effects_.Text({where.x, where.y - 30.0f}, "+" + std::to_string(amount - left) + " " + GetItemInfo(item).name, kGoodText);
    }
    RefreshHeld();
    if (left <= 0) return;
    // Q6: nothing is lost silently. What does not fit drops as a bag (joins a bag lying close by).
    LootBag* bag = nullptr;
    for (LootBag& b : bags_) {
        if (Distance(b.position, where) < 90.0f) bag = &b;
    }
    if (bag == nullptr) {
        bags_.push_back(LootBag{});
        bag = &bags_.back();
        bag->position = where;
    }
    bag->life = config_.items.bagLifetime;
    bag->pickupDelay = 1.0f;
    bool merged = false;
    for (ItemStack& st : bag->items) {
        if (st.id == item) {
            st.count += left;
            merged = true;
            break;
        }
    }
    if (!merged) bag->items.push_back(ItemStack{item, left});
    if (fullDenyTimer_ <= 0.0f) {
        notifications_.Push("Inventory full: dropped a bag on the ground.", kWarnText, 2.5f);
        Play(SoundId::Deny, 0.5f);
        fullDenyTimer_ = 3.0f;
    }
}

void GameSession::UpdateBags(float dt) {
    fullDenyTimer_ = std::max(0.0f, fullDenyTimer_ - dt);
    for (LootBag& b : bags_) {
        b.life -= dt;
        b.bob += dt;
        b.pickupDelay -= dt;
        if (b.pickupDelay > 0.0f || Distance(b.position, player_.Position()) > player_.Radius() + 46.0f) continue;
        bool took = false;
        for (ItemStack& st : b.items) {
            const int left = player_.Items().Add(st.id, st.count);
            took = took || left < st.count;
            st.count = left;
        }
        b.items.erase(std::remove_if(b.items.begin(), b.items.end(), [](const ItemStack& st) { return st.count <= 0; }), b.items.end());
        if (took) {
            Play(SoundId::Craft, 0.4f);
            RefreshHeld();
        }
        if (!b.items.empty()) b.pickupDelay = 2.0f;  // still full: try again later, without spam
    }
    bags_.erase(std::remove_if(bags_.begin(), bags_.end(), [](const LootBag& b) { return b.life <= 0.0f || b.items.empty(); }),
                bags_.end());
}

void GameSession::EatFood(ItemId food, int heal) {
    if (appleCooldown_ > 0.0f) return;
    Inventory& items = player_.Items();
    if (!items.Has(food)) return Deny("You have no " + GetItemInfo(food).name + ".");
    if (player_.IsFullHealth()) return Deny("You are already at full health.");
    items.Remove(food, 1, selectedSlot_);
    appleCooldown_ = config_.items.appleCooldown;
    eatAnim_ = 1.0f;
    const float healed = player_.Heal(static_cast<float>(heal));
    const Vector2 p = player_.Position();
    effects_.Text({p.x, p.y - 46.0f}, "+" + std::to_string(static_cast<int>(healed + 0.5f)) + " HP", Color{120, 240, 130, 255}, 24.0f, 1.0f);
    BurstStyle crumbs;
    crumbs.colorA = Color{196, 92, 70, 255};
    crumbs.colorB = Color{255, 214, 170, 255};
    crumbs.speedMin = 30.0f;
    crumbs.speedMax = 110.0f;
    crumbs.life = 0.5f;
    effects_.Burst(Add(p, Scale(FromAngle(player_.Facing()), player_.Radius())), 8, crumbs);
    Play(SoundId::Craft, 0.5f);
    RefreshHeld();
}

void GameSession::UpdateBow(float dt, const FrameInput& input) {
    bowCooldown_ = std::max(0.0f, bowCooldown_ - dt);
    const bool holding = equipment_.SelectedItem() == HeldItem::Bow;
    const ItemsConfig& cfg = config_.items;
    if (!holding) {
        bowDraw_ = 0.0f;
        wasDrawing_ = false;
        return;
    }
    // Hold to draw (a creak at the start), release to shoot. No Arrows: a hint instead.
    if (input.useHeld && bowCooldown_ <= 0.0f) {
        if (!player_.Items().Has(ItemId::Arrow)) {
            if (input.usePressed) Deny("No Arrows. Craft them with Wood and Stone (C).");
            return;
        }
        if (!wasDrawing_) PlaySfx("bow/draw", player_.Position(), SoundPriority::Basic, 0.6f, 0.2f);
        wasDrawing_ = true;
        bowDraw_ = std::min(1.0f, bowDraw_ + dt / std::max(0.05f, cfg.bowDrawTime));
        return;
    }
    if (!wasDrawing_) return;
    wasDrawing_ = false;
    const float power = bowDraw_;
    bowDraw_ = 0.0f;
    if (power < 0.08f || player_.Items().Remove(ItemId::Arrow, 1, selectedSlot_) <= 0) return;
    ArrowShot a;
    const Vector2 dir = Normalize(Sub(input.aimWorld, player_.Position()));
    a.position = Add(player_.Position(), Scale(dir, player_.Radius() + 18.0f));
    a.velocity = Scale(dir, cfg.arrowSpeed * (0.7f + 0.3f * power));
    a.range = cfg.bowRange * (0.6f + 0.4f * power);
    a.damage = Lerp(cfg.bowMinDamage, cfg.bowMaxDamage, power) + player_.AttackBonus();
    arrows_.push_back(a);
    bowCooldown_ = cfg.bowCooldown;
    feederAnim_ = 1.0f;  // the same recoil pose drives the bow release
    PlaySfx("bow/shoot", player_.Position(), SoundPriority::Basic, 0.7f + 0.3f * power);
    RefreshHeld();
}

void GameSession::UpdateArrows(float dt, World& world) {
    for (ArrowShot& a : arrows_) {
        if (a.stuck >= 0.0f) {
            a.stuck += dt;
            continue;
        }
        const Vector2 step = Scale(a.velocity, dt);
        a.position = Add(a.position, step);
        a.travelled += Length(step);
        // Animals and training targets.
        int hit = -1;
        for (const Unit& u : units_.Units()) {
            if (!u.alive || (u.kind == UnitKind::Wild && (u.dormant || u.wildState == WildState::Leaving))) continue;
            if (Distance(u.position, a.position) < u.radius + 8.0f) {
                hit = u.id;
                break;
            }
        }
        if (hit >= 0) {
            hit = units_.WeakPoint(hit, a.position);
            Unit* u = units_.Get(hit);
            units_.Damage(hit, a.damage, Color{255, 236, 200, 255}, effects_, false, DamageSource::Player);
            if (u != nullptr && u->alive && u->kind != UnitKind::Boss && u->kind != UnitKind::BossPart) u->knockVelocity = Add(u->knockVelocity, Scale(Normalize(a.velocity), 120.0f));
            PlaySfx("bow/hit", a.position, SoundPriority::Impact, 0.8f, 0.04f);
            a.stuck = 10.0f;  // gone at once
            continue;
        }
        // Trees, rocks and the world border stop it (it stays stuck for a moment).
        const bool blocked = world.GetTerrain().Edge(a.position) < 0.0f || ShotStopped(world, a.position, 4.0f);
        if (blocked || a.travelled >= a.range) {
            a.stuck = 0.0f;
            if (blocked) PlaySfx("bow/hit", a.position, SoundPriority::Basic, 0.5f, 0.04f);
        }
    }
    arrows_.erase(std::remove_if(arrows_.begin(), arrows_.end(), [](const ArrowShot& a) { return a.stuck > 1.5f; }), arrows_.end());
}

bool GameSession::CanCraftItem(ItemId item) const {
    const Inventory& inv = player_.Items();
    const ItemsConfig& cfg = config_.items;
    if (item == ItemId::Bow) {
        return player_.Level() >= cfg.bowMinLevel && !inv.Has(ItemId::Bow) && inv.Count(ItemId::Wood) >= cfg.bowWood &&
               inv.Count(ItemId::Stone) >= cfg.bowStone;
    }
    if (item == ItemId::Arrow) return inv.Count(ItemId::Wood) >= cfg.arrowWood && inv.Count(ItemId::Stone) >= cfg.arrowStone;
    return false;
}

CraftResult GameSession::CraftItem(ItemId item) {
    Inventory& inv = player_.Items();
    const ItemsConfig& cfg = config_.items;
    const bool bow = item == ItemId::Bow;
    if (!bow && item != ItemId::Arrow) return CraftResult::NotCraftable;
    const int wood = bow ? cfg.bowWood : cfg.arrowWood;
    const int stone = bow ? cfg.bowStone : cfg.arrowStone;
    const int yield = bow ? 1 : cfg.arrowYield;
    CraftResult result = CraftResult::Crafted;
    if (bow && inv.Has(ItemId::Bow)) result = CraftResult::AlreadyOwned;
    else if (bow && player_.Level() < cfg.bowMinLevel) result = CraftResult::LevelTooLow;
    else if (inv.Count(ItemId::Wood) < wood) result = CraftResult::NotEnoughWood;
    else if (inv.Count(ItemId::Stone) < stone) result = CraftResult::NotEnoughStone;
    else if (inv.SpaceFor(item) < yield) result = CraftResult::NoSpace;
    const std::string name = GetItemInfo(item).name;
    switch (result) {
        case CraftResult::Crafted:
            inv.Remove(ItemId::Wood, wood);
            inv.Remove(ItemId::Stone, stone);
            inv.Add(item, yield);
            notifications_.Push(bow ? "Crafted a Bow!" : "Crafted " + std::to_string(yield) + " Arrows!", kGoodText, 3.0f);
            effects_.Ring(player_.Position(), 90.0f, Color{214, 170, 110, 255}, 0.5f);
            Play(SoundId::Craft);
            RefreshHeld();
            break;
        case CraftResult::AlreadyOwned: Deny("You already have a Bow."); break;
        case CraftResult::LevelTooLow: Deny("The Bow unlocks at Level " + std::to_string(cfg.bowMinLevel) + "."); break;
        case CraftResult::NotEnoughWood: Deny("Not enough Wood: " + name + " needs " + std::to_string(wood) + "."); break;
        case CraftResult::NotEnoughStone: Deny("Not enough Stone: " + name + " needs " + std::to_string(stone) + "."); break;
        case CraftResult::NoSpace: Deny("Inventory full."); break;
        default: break;
    }
    return result;
}

void GameSession::DevGrantResources(int amount) {
    Inventory& items = player_.Items();
    items.Add(ItemId::Wood, amount);
    items.Add(ItemId::Stone, amount);
    items.gold += amount * 5;
    items.Add(ItemId::Apple, std::min(config_.items.appleMaxStack - items.Count(ItemId::Apple), amount / 4));
    RefreshHeld();
    notifications_.Push("[Dev] +" + std::to_string(amount) + " Wood and Stone, +" + std::to_string(amount / 4) + " Apples",
                        kExpText, 2.0f);
}

void GameSession::DevAddPetLevels(int levels) {
    if (!pet_.Valid()) return;
    const int points = pet_.AvailableSkillPoints();
    const int before = pet_.Level();
    pet_.SetLevel(before + levels);
    if (pet_.Level() > before) OnPetLevelsGained(pet_.Level() - before, points);
}

void GameSession::DevAddLevels(int levels, World& world) {
    (void)world;
    const int previousTier = CurrentTier();
    const int before = player_.Level();
    player_.SetLevel(before + levels);
    if (player_.Level() > before) OnLevelsGained(player_.Level() - before, previousTier);
}

namespace {
bool IsTamingFoodItem(ItemId id) {
    return id == ItemId::Meat || id == ItemId::Berries || id == ItemId::Fish ||
           id == ItemId::FrostBerry || id == ItemId::GlowGrub || id == ItemId::DesertEgg ||
           id == ItemId::CactusFruit;
}

std::string AcceptedFoodList(const WildSpecies& s) {
    std::string out;
    for (std::size_t i = 0; i < s.tameFoods.size(); ++i) {
        if (i > 0) out += " or ";
        out += GetItemInfo(s.tameFoods[i]).name;
    }
    return out;
}

Color ElementBondColor(Element e) {
    switch (e) {
        case Element::Fire: return Color{255, 130, 56, 255};
        case Element::Ice: return Color{130, 224, 255, 255};
        case Element::Water: return Color{90, 188, 255, 255};
        case Element::Earth: return Color{176, 212, 92, 255};
        case Element::Lightning: return Color{255, 224, 92, 255};
        case Element::Poison: return Color{186, 108, 255, 255};
        default: return Color{255, 236, 150, 255};
    }
}
}  // namespace

bool GameSession::OwnsPetSpecies(const std::string& petId) const {
    if (petId.empty()) return false;
    if (IsActivePetSpecies(petId)) return true;
    return FindRecord(petId) != nullptr;
}

const Unit* GameSession::NearbyTameable(float maxRange) const {
    const Unit* best = nullptr;
    float bestDistSq = maxRange * maxRange;
    const Vector2 p = player_.Position();
    for (const Unit& u : units_.Units()) {
        if (!u.alive || u.kind != UnitKind::Wild || u.dormant || u.slotFree) continue;
        const WildSpecies* s = wildlife_.SpeciesOf(u);
        if (s == nullptr || !s->IsTameable()) continue;
        const float d2 = DistanceSq(p, u.position);
        if (d2 <= bestDistSq) {
            bestDistSq = d2;
            best = &u;
        }
    }
    return best;
}

void GameSession::CompleteElementalBond(Unit& unit, const WildSpecies& species, World& world) {
    const PetData* petData = petDb_ != nullptr ? petDb_->Pet(species.tame) : nullptr;
    if (petData == nullptr || OwnsPetSpecies(petData->id)) return;

    Pet temp;
    temp.Init(petData, config_.pets, 1);
    OwnedPetRecord rec;
    rec.id = petData->id;
    rec.level = 1;
    rec.experience = 0;
    rec.hp = temp.MaxHp();
    rec.ranks = {};
    rec.knockedOutFor = 0.0f;
    petCollection_.push_back(rec);

    if (!pet_.Valid()) {
        pet_.Init(petData, config_.pets, 1);
        pet_.position = unit.position;
        pet_.facing = unit.facing;
        pet_.state = PetState::Follow;
        petController_.PlaceNear(pet_, player_, world);
        pet_.position = unit.position;
        units_.SetActivePet(pet_.Tag());
    }
    notifications_.Push("You've just tamed " + petData->name + "!, press P to see the collection", kGoodText, 6.0f);

    const Color ec = ElementBondColor(petData->element);
    {
        VfxShockwave w1;
        w1.position = unit.position;
        w1.radiusStart = 24.0f;
        w1.radiusEnd = 160.0f;
        w1.thickness = 12.0f;
        w1.color = ec;
        w1.life = w1.maxLife = 0.7f;
        effects_.Shockwave(w1);

        VfxShockwave w2;
        w2.position = unit.position;
        w2.radiusStart = 14.0f;
        w2.radiusEnd = 110.0f;
        w2.thickness = 8.0f;
        w2.color = Color{255, 250, 210, 255};
        w2.life = w2.maxLife = 0.5f;
        effects_.Shockwave(w2);
    }
    VfxSpec burst;
    burst.sprite = VfxSprite::Star4;
    burst.color0 = ec;
    burst.color1 = Color{255, 250, 220, 255};
    burst.speedMin = 60.0f;
    burst.speedMax = 210.0f;
    burst.sizeMin = 4.0f;
    burst.sizeMax = 8.0f;
    burst.lifeMax = 1.4f;
    effects_.Emit(burst, unit.position, 22);
    effects_.Text({unit.position.x, unit.position.y - 54.0f}, "ELEMENTAL BOND!", ec, 24.0f, 1.4f);

    BondVisual bv;
    bv.position = unit.position;
    bv.petId = petData->id;
    bv.element = petData->element;
    bv.facing = unit.facing;
    bv.timer = 0.0f;
    bv.duration = 2.7f;
    bondVisuals_.push_back(bv);

    PlaySfx("tame/bond", unit.position, SoundPriority::Ultimate, 0.9f, 0.2f);
    wildlife_.OnTamed(unit.id, units_);
}

bool GameSession::HandleTaming(float dt, const FrameInput& input, World& world) {
    for (FoodToss& toss : foodTosses_) toss.progress += dt / 0.24f;
    foodTosses_.erase(std::remove_if(foodTosses_.begin(), foodTosses_.end(),
                                    [](const FoodToss& toss) { return toss.progress >= 1.0f; }),
                      foodTosses_.end());
    for (BondVisual& bv : bondVisuals_) bv.timer += dt;
    bondVisuals_.erase(std::remove_if(bondVisuals_.begin(), bondVisuals_.end(),
                                      [](const BondVisual& bv) { return bv.timer >= bv.duration; }),
                       bondVisuals_.end());

    const ItemId heldItem = (selectedSlot_ >= 0 && selectedSlot_ < Inventory::kSlots)
                                ? player_.Items().Slot(selectedSlot_).id
                                : ItemId::None;

    // Subtle chime when a Bond indicator first appears for a nearby calm tameable animal.
    const Vector2 playerPos = player_.Position();
    for (Unit& u : units_.MutableUnits()) {
        if (!u.alive || u.kind != UnitKind::Wild || u.dormant || u.slotFree) continue;
        const WildSpecies* s = wildlife_.SpeciesOf(u);
        if (s == nullptr || !s->IsTameable() || OwnsPetSpecies(s->tame)) {
            u.tameIndicatorChimed = false;
            continue;
        }
        if (u.bondGoal > 0 && u.bondMeals >= u.bondGoal && u.tameTrust > 0.f && u.timeSinceFeed >= 0.45f &&
            std::max(u.lastPlayerHit, u.lastPetTouch) <= u.seenHit) {
            if (u.bondSuccess) {
                CompleteElementalBond(u, *s, world);
            } else {
                u.brokenHeart = 1.4f;
                u.bondMeals = u.bondGoal = 0;
                u.tameTrust = u.tameChewTimer = u.tired = 0.f;
                u.wildState = WildState::Flee;
                u.threat = 1;
                u.stateTimer = 3.5f;
                PlaySfx("tame/wrong", u.position, SoundPriority::Skill, 0.7f, 0.1f);
                effects_.Text({u.position.x, u.position.y - 48.0f}, "BOND FAILED", Color{230, 120, 110, 255}, 20.0f, 1.2f);
                notifications_.Push(s->name + " refused the bond and ran off. Try again with more food.", Color{240, 170, 150, 255}, 4.0f);
            }
            continue;
        }
        const bool calm = u.wildState == WildState::Idle || u.wildState == WildState::Wander || u.wildState == WildState::Rest;
        const bool eligible = calm && u.status.CanAct() && s->AcceptsFood(heldItem) &&
                              DistanceSq(playerPos, u.position) <= kTameIndicatorRange * kTameIndicatorRange;
        if (eligible && !u.tameIndicatorChimed) {
            u.tameIndicatorChimed = true;
            PlaySfx("tame/indicator", u.position, SoundPriority::Ui, 0.4f, 0.6f, s->pitch);
        } else if (!eligible) {
            u.tameIndicatorChimed = false;
        }
    }

    if (!input.usePressed || !input.allowTaming || IsAiming() || !IsTamingFoodItem(heldItem)) return false;

    // A click on the animal offers food. A click elsewhere still uses the item normally.
    Unit* target = nullptr;
    const WildSpecies* targetSpecies = nullptr;
    float bestDistSq = kTameIndicatorRange * kTameIndicatorRange;
    for (Unit& u : units_.MutableUnits()) {
        if (!u.alive || u.kind != UnitKind::Wild || u.dormant || u.slotFree) continue;
        const WildSpecies* s = wildlife_.SpeciesOf(u);
        if (s == nullptr || !s->IsTameable()) continue;
        const float pickRadius = u.radius * 1.3f + 8.0f;
        const float d2 = DistanceSq(input.aimWorld, u.position);
        if (d2 <= bestDistSq && d2 <= pickRadius * pickRadius &&
            DistanceSq(playerPos, u.position) <= kTameIndicatorRange * kTameIndicatorRange) {
            bestDistSq = d2;
            target = &u;
            targetSpecies = s;
        }
    }
    if (target == nullptr || targetSpecies == nullptr) return false;
    FeedTarget(*target, *targetSpecies, heldItem);
    return true;
}

void GameSession::FeedTarget(Unit& target, const WildSpecies& species, ItemId heldItem) {
    const Vector2 playerPos = player_.Position();
    const float dist = Distance(playerPos, target.position);
    if (OwnsPetSpecies(species.tame)) {
        const PetData* pd = petDb_ != nullptr ? petDb_->Pet(species.tame) : nullptr;
        Deny("You already own " + (pd != nullptr ? pd->name : species.name) + ". Press P to view.");
        return;
    }

    const bool calm = target.wildState == WildState::Idle || target.wildState == WildState::Wander ||
                      target.wildState == WildState::Rest;
    if (!calm || !target.status.CanAct() || std::max(target.lastPlayerHit, target.lastPetTouch) > target.seenHit ||
        target.windup > 0.0f || target.dash > 0.0f) {
        Deny(species.name + " is startled or busy!");
        return;
    }

    if (!species.AcceptsFood(heldItem)) {
        BurstStyle nope;
        nope.colorA = Color{210, 96, 86, 255};
        nope.colorB = Color{160, 140, 130, 255};
        nope.speedMin = 20.0f;
        nope.speedMax = 70.0f;
        nope.life = 0.45f;
        effects_.Burst(target.position, 6, nope);
        PlaySfx("tame/wrong", target.position, SoundPriority::Ui, 0.55f, 0.25f);
        Deny("Wrong food! " + species.name + " wants " + AcceptedFoodList(species) + ".");
        return;
    }

    if (dist > kTameInteractRange) {
        Deny("Too far away! Move closer to feed " + species.name + ".");
        return;
    }

    if (target.tameChewTimer > 0.0f) {
        Deny(species.name + " is still chewing.");
        return;
    }

    // Consume 1 food item from the selected slot.
    ItemStack& stack = player_.Items().Slot(selectedSlot_);
    if (stack.Empty() || stack.id != heldItem) return;
    stack.count -= 1;
    if (stack.count <= 0) stack = ItemStack{};
    RefreshHeld();

    const float prevTrust = target.tameTrust;
    foodTosses_.push_back({playerPos, target.position, heldItem});
    if (target.bondGoal == 0) {
        target.bondGoal = std::uniform_int_distribution<int>(1, 5)(tameRng_);
        target.bondSuccess = std::bernoulli_distribution(std::clamp(species.tameChance, 0.0f, 1.0f))(tameRng_);
    }
    ++target.bondMeals;
    target.tameTrust = static_cast<float>(target.bondMeals) / target.bondGoal;
    target.tameChewTimer = kTameChewSeconds;
    target.timeSinceFeed = 0.0f;
    target.tameFeedAnim = 1.0f;
    target.wildState = WildState::Idle;
    target.stateTimer = kTameChewSeconds;
    target.velocity = {0.0f, 0.0f};
    target.facing = std::atan2(playerPos.y - target.position.y, playerPos.x - target.position.x);

    FeedHearts(effects_, target.position);
    PlaySfx("tame/feed", target.position, SoundPriority::Skill, 0.7f, 0.1f, species.pitch);

    const bool milestone = (prevTrust < 0.5f && target.tameTrust >= 0.5f && target.tameTrust < 1.0f) ||
                           (prevTrust < 0.75f && target.tameTrust >= 0.75f && target.tameTrust < 1.0f);
    if (milestone) {
        VfxShockwave wm;
        wm.position = target.position;
        wm.radiusStart = 16.0f;
        wm.radiusEnd = 75.0f;
        wm.thickness = 6.0f;
        wm.color = Color{255, 224, 128, 255};
        wm.life = wm.maxLife = 0.45f;
        effects_.Shockwave(wm);
        PlaySfx("tame/milestone", target.position, SoundPriority::Skill, 0.75f, 0.15f);
    }


}

}  // namespace elymon
