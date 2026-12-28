// Phase 4G: the session's side of the biome bosses - offerings, events, rewards (docs/BOSS_DESIGN.md).
#include <algorithm>
#include <cmath>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "systems/BossVfx.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

namespace {
constexpr Color kBossGold{255, 214, 92, 255};
constexpr Color kBossGreen{170, 255, 140, 255};
constexpr Color kBossWarn{255, 150, 110, 255};
}  // namespace

BossSystem::Context GameSession::BossContext(World* world) {
    BossSystem::Context c;
    c.world = world;
    c.collision = &collision_;
    c.units = &units_;
    c.effects = &effects_;
    c.player = &player_;
    c.pet = pet_.Valid() ? &pet_ : nullptr;
    c.playerProtected = protection_ > 0.0f;
    c.shifting = shiftPhase_ == ShiftPhase::Shifting;
    return c;
}

void GameSession::UpdateBosses(float dt, World& world) {
    if (!bosses_.Enabled()) return;
    const bool petUp = pet_.Valid() && !pet_.IsKnockedOut();
    const BossSystem::Report report = bosses_.Update(dt, BossContext(&world));
    if (!report.killer.empty()) bossKiller_ = report.killer;
    if (petUp && pet_.IsKnockedOut()) {
        notifications_.Push(pet_.Data()->name + " was knocked out!", kBossWarn, 3.0f);
    }
    for (const BossSystem::Event& e : report.events) {
        const BossDef* d = bosses_.Def(e.def);
        if (d == nullptr) continue;
        switch (e.kind) {
            case BossSystem::Event::Kind::Engaged:
                NoteBoss(e.def);
                if (d->tier == BossTier::Celestial) break;  // the crystal's own message says it woke
                notifications_.Push(d->tier == BossTier::Main ? "The " + d->name + " awakens!" : d->name + " has noticed you!",
                                    kBossWarn, 4.0f);
                break;
            case BossSystem::Event::Kind::Phase:
                notifications_.Push(d->name + (d->tier == BossTier::Main ? " grows furious!" : " is enraged!"), kBossWarn, 3.5f);
                break;
            case BossSystem::Event::Kind::NodeBroken:
                if (e.value > 0) notifications_.Push(d->nodeMessage + "   " + std::to_string(e.value) + " left", kBossGold, 2.5f);
                break;
            case BossSystem::Event::Kind::Exposed:
                if (!d->exposedMessage.empty()) notifications_.Push(d->exposedMessage, kBossGreen, 4.0f);
                break;
            case BossSystem::Event::Kind::Withdrew:
                notifications_.Push(d->tier == BossTier::Main ? "The " + d->name + " sleeps again."
                                    : d->tier == BossTier::Celestial ? d->name + " went back to its crystal."
                                                                     : d->name + " went back to its lair.",
                                    Color{220, 226, 206, 255}, 4.0f);
                break;
        }
    }
    // Celestial crystals: the player near one makes it glow; the roll decides if a guardian wakes.
    if (celestials_.Enabled()) {
        for (const CelestialSystem::Event& e : celestials_.Update(dt, BossContext(&world))) {
            const BossDef* d = bosses_.Def(e.def);
            if (e.kind == CelestialSystem::Event::Kind::Awakened && d != nullptr) {
                notifications_.Push(d->name + " (Lv " + std::to_string(e.level) + ") awakens from the crystal!",
                                    d->Elite() ? kBossWarn : Color{200, 230, 255, 255}, 4.0f);
                NoteBoss(e.def);
            } else if (e.kind == CelestialSystem::Event::Kind::Fizzled) {
                notifications_.Push("The crystal's light fades. Nothing stirs.", Color{200, 206, 220, 255}, 2.5f);
            }
        }
    }
}

int GameSession::NearbyShrine(const World& world) const {
    if (dead_ || !bosses_.Enabled() || bosses_.MainActive() || shiftPhase_ == ShiftPhase::Shifting) return -1;
    return bosses_.ShrineNear(world, player_.Position());
}

bool GameSession::OfferSummonItem(World& world) {
    const int def = NearbyShrine(world);
    const BossDef* d = bosses_.Def(def);
    if (d == nullptr) return false;
    const ItemId item = BossSystem::SummonItem(*d);
    const std::string name = GetItemInfo(item).name;
    if (player_.Level() < d->summonLevel) {
        Deny("Reach player level " + std::to_string(d->summonLevel) + " to awaken " + d->name + ".", 2.5f);
        return false;
    }
    if (!player_.Items().Has(item)) {
        Deny("The " + d->shrineName + " asks for a " + name + ".", 2.0f);
        return false;
    }
    if (!bosses_.Summon(def, BossContext(&world))) return false;
    player_.Items().Remove(item, 1);
    RefreshHeld();
    return true;
}

void GameSession::RewardBoss(const UnitSystem::Death& death, const BossDef& def) {
    QuestKill(def.id);
    const Vector2 p = death.position;
    float y = p.y - 90.0f;
    auto line = [&](const std::string& text, Color color, float size) {
        effects_.Text({p.x, y}, text, color, size, 2.6f);
        y -= size + 6.0f;
    };
    Inventory& items = player_.Items();
    items.gold += def.gold;
    line("+" + std::to_string(def.gold) + " Gold", kBossGold, 28.0f);
    PlaySfx("ui/coin", p, SoundPriority::Ui, 0.8f);
    auto give = [&](ItemId item, int n, Color color) {
        if (item == ItemId::None || n <= 0) return;
        GiveItem(item, n, p, false);
        line("+" + std::to_string(n) + " " + GetItemInfo(item).name, color, 24.0f);
    };
    give(ItemId::BossCore, def.bossCores, kBossGreen);
    give(ItemId::ElementalShard, def.shards, Color{170, 220, 255, 255});
    for (const BossDrop& drop : def.drops) give(drop.item, drop.count, Color{236, 214, 176, 255});
    if (def.tier == BossTier::Sub) give(ItemId::GuardianEmblem, 1, Color{255, 214, 120, 255});  // always (Guardian Chestplate)
    // A share of what the level needs, so a boss is worth as much at Lv 45 as at Lv 25. The fixed EXP of bosses.json
    // is the floor: in the first levels it is more. The active pet always gets its share, knocked out or not.
    const BossRules& rules = bosses_.Database()->Rules();
    const int pct = def.tier == BossTier::Main ? rules.mainExpPct : rules.subExpPct;
    const int exp = std::max(def.exp, player_.ExperienceToNextLevel() * pct / 100);
    line("+" + std::to_string(exp) + " EXP", Color{150, 220, 255, 255}, 24.0f);
    const int previousTier = CurrentTier();
    const int gained = player_.AddExperience(exp);
    if (gained > 0) OnLevelsGained(gained, previousTier);
    if (pet_.Valid()) GivePetExp(std::max(def.petExp, pet_.ExperienceToNextLevel() * pct / 100), " EXP");
    notifications_.Push(def.name + " defeated!", kBossGold, 5.0f);
}

// Celestial Crystal System: EXP by the rolled level inside the tier's band (Small 300-500, Large 800-1200,
// Ancient 2000-3000), gold, and the crystal drops of the tier.
void GameSession::RewardCelestial(const UnitSystem::Death& death, const BossDef& def, int level) {
    const Vector2 p = death.position;
    float y = p.y - 90.0f;
    auto line = [&](const std::string& text, Color color, float size) {
        effects_.Text({p.x, y}, text, color, size, 2.6f);
        y -= size + 6.0f;
    };
    Inventory& items = player_.Items();
    const int gold = def.gold + def.gold * std::max(0, level - def.levelMin) / 10;
    items.gold += gold;
    line("+" + std::to_string(gold) + " Gold", kBossGold, 26.0f);
    PlaySfx("ui/coin", p, SoundPriority::Ui, 0.8f);
    const CrystalRules& rules = celestials_.Rules();
    for (const CrystalDrop& drop : rules.drops[static_cast<std::size_t>(std::clamp(def.crystalTier, 0, 2))]) {
        if (std::uniform_real_distribution<float>(0.0f, 1.0f)(rng_) >= drop.chance) continue;
        const int n = std::uniform_int_distribution<int>(drop.min, std::max(drop.min, drop.max))(rng_);
        if (n <= 0) continue;
        GiveItem(drop.item, n, p, false);
        line("+" + std::to_string(n) + " " + GetItemInfo(drop.item).name, Color{200, 232, 255, 255}, 22.0f);
    }
    const int exp = CelestialSystem::ExpFor(def, level);
    line("+" + std::to_string(exp) + " EXP", Color{150, 220, 255, 255}, 24.0f);
    const int previousTier = CurrentTier();
    const int gained = player_.AddExperience(exp);
    if (gained > 0) OnLevelsGained(gained, previousTier);
    GrantPetKillExp(death, exp, exp * 6 / 10);
    notifications_.Push(def.name + " shattered!", kBossGold, 4.0f);
}

bool GameSession::DevSpawnBoss(const std::string& id, World& world) {
    if (!bosses_.Enabled()) return false;
    const int def = bosses_.Database()->IndexOf(id);
    const BossDef* d = bosses_.Def(def);
    if (d == nullptr) return false;
    // Play-tests and screenshots (the owner's choice, for every boss): a Lv 50 player with the usual gear and a
    // Lv 40 pet with every skill ranked.
    DevSampleItems();
    player_.SetLevel(50);  // clamped to the level cap
    player_.Items().Add(BossSystem::SummonItem(*d), 3);
    DevPrepareLab(std::min(40, config_.pets.maxLevel), player_.Position(), world);
    if (d->aquatic) DevWaterGear();  // the sea bosses are fought out on the water
    if (d->enrageShield > 0.0f && !player_.Items().Has(ItemId::ExecutionCleaver)) {
        player_.Items().Add(ItemId::ExecutionCleaver, 1);  // its Amber Armor calls for the cleaver
        for (int i = 0; i < Inventory::kHotbar; ++i)
            if (player_.Items().Slot(i).id == ItemId::ExecutionCleaver) SelectSlot(i);  // starts with it in hand
        RefreshHeld();
    }
    if (d->tier == BossTier::Main) {
        Vector2 at;
        if (!bosses_.Shrine(world, d->biome, at)) return false;
        if (d->biome == Biome::GoldenDunes) DevTeleport({at.x - 315, at.y + 210}, world);
        else if (d->biome == Biome::AzureCoast) DevTeleport({at.x - 120.0f, at.y + 470.0f}, world);
        else DevTeleport({at.x, at.y + 420.0f}, world);
        return bosses_.Summon(def, BossContext(&world));
    }
    Vector2 at;
    if ((d->biome == Biome::GoldenDunes || d->biome == Biome::AzureCoast || d->biome == Biome::InfernoHighlands) && bosses_.Lair(world, def, at)) {
        DevTeleport({at.x - 370.0f, at.y + 80.0f}, world);
        // It starts asleep in its lair so the test shows its entrance: it bursts out of the sand at once.
        return bosses_.Spawn(def, at, units_, false) >= 0;
    }
    at = player_.Position();
    at.x += 460.0f;
    return bosses_.Spawn(def, at, units_, true) >= 0;
}

void GameSession::DevCelestialTest(Biome biome, int tier, int level, bool prepare, World& world) {
    if (prepare) {
        DevCelestialKit();
        DevPrepareLab(std::min(40, config_.pets.maxLevel), player_.Position(), world);
        DevOwnAllPets();
        notifications_.Push("Celestial Test: N = another crystal, P = swap to any pet (all 48)", kBossWarn, 7.0f);
    }
    celestials_.DevForceRoll(1);
    celestials_.DevForceLevel(level);
    tier = std::clamp(tier, 0, 2);
    const Vector2 p = player_.Position();
    const float reach = celestials_.Rules().activateRange[static_cast<std::size_t>(tier)] - 30.0f;
    DevPlaceCrystal({p.x, p.y - reach}, biome, tier);
}

void GameSession::DevCelestialKit() {
    DevSampleItems();
    player_.SetLevel(50);  // clamped to the level cap
    // Owner 2026-12-15: the hotbar holds the seven Shop weapons (melee then ranged) and Meat only - no tools,
    // no bow, no apples. The armour is put on by the caller (Game::WearTestArmor).
    // Owner 2026-12-26: the ElemenStaff takes the place of the Arcane Staff it evolved from, and starts in hand; the Starfall Glaive is on key 9.
    Inventory& inv = player_.Items();
    const int gold = inv.gold;
    inv = Inventory{};
    inv.gold = gold;
    const WeaponKind order[] = {WeaponKind::Greatsword, WeaponKind::DualDaggers, WeaponKind::Warhammer, WeaponKind::Spear,
                                WeaponKind::HeavyCrossbow, WeaponKind::ElemenStaff, WeaponKind::CrystalLauncher};
    int slot = 0;
    for (WeaponKind w : order) inv.Slot(slot++) = ItemStack{WeaponItem(w), 1};
    inv.Slot(slot++) = ItemStack{ItemId::Meat, GetItemInfo(ItemId::Meat).stack};
    inv.Slot(slot) = ItemStack{ItemId::StarfallGlaive, 1};
    ResetWeapons();
    SelectSlot(5);
    RefreshHeld();
    SyncGear();
    player_.Heal(player_.MaxHp());
}

void GameSession::DevBossKit(const std::string& id) {
    const BossDef* d = bosses_.Enabled() ? bosses_.Def(bosses_.Database()->IndexOf(id)) : nullptr;
    if (d == nullptr) return;
    DevArsenal();
    DevOwnAllPets();
    Inventory& inv = player_.Items();
    inv.gold = 10000;
    inv.Add(ItemId::Meat, 50);
    inv.Add(ItemId::HealingSalve, 10);
    inv.Add(ItemId::Feather, 80);
    inv.Add(ItemId::ElementalShard, 12);
    inv.Add(ItemId::GuardianEmblem, 1);
    inv.Add(ItemId::CelestialShard, 32);
    inv.Add(ItemId::ElementalCore, 5);
    inv.Add(ItemId::CrystalEssence, 1);
    if (const ItemId call = BossSystem::SummonItem(*d); call != ItemId::None) inv.Add(call, 3);
    if (d->aquatic) DevWaterGear();  // the sea bosses are fought out on the water
    if (d->enrageShield > 0.0f) {    // its Amber Armor calls for the Execution Cleaver: in hand from the start
        DevSwapHotbar();
        SelectSlot(1);
    }
    notifications_.Push("1-9: weapons, K: the other seven.  P: swap to any of the 48 pets", Color{150, 220, 255, 255}, 10.0f);
}

void GameSession::DevWaterGear() {
    player_.Items().gear[static_cast<std::size_t>(GearSlot::Boots)] = ItemId::DuckFeedBoots;
    petGear_[static_cast<std::size_t>(PetGearSlot::Accessory)] = ItemId::PetFloat;
    if (!player_.Items().Has(ItemId::SerpentFang)) player_.Items().Add(ItemId::SerpentFang, 1);
    SyncGear();
    RefreshHeld();
}

void GameSession::DevDamageBoss(const std::string& id, float damage, bool weakPoints) {
    const int def = bosses_.Enabled() ? bosses_.Database()->IndexOf(id) : -1;
    for (const Boss& b : bosses_.Bosses()) {
        if (b.def != def || def < 0) continue;
        std::vector<int> targets = weakPoints ? b.nodes : std::vector<int>{b.unit};
        if (weakPoints)  // the Kraken's weak points are the tentacles out on the sand
            for (const BossMinion& m : b.minions)
                if (m.kind == BossMinion::Kind::Tentacle && m.step < 2) targets.push_back(m.unit);
        for (int unit : targets) units_.Damage(unit, damage, WHITE, effects_, false, DamageSource::Player);
        break;
    }
    HandleWildDeaths();
}

}  // namespace elymon
