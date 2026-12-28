// Demo Save System (Phase 4C-3 Save Foundation): GameSession <-> JSON.
// File handling (versioning, checksum, atomic write, backup) lives in core/SaveManager.
// See docs/SAVE_SYSTEM.md for the format and the rules.
#include <algorithm>
#include <array>
#include <cmath>
#include <set>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "world/World.h"

namespace elymon {

using json = nlohmann::json;

namespace {

// Any problem while reading a save throws this; RestoreSave turns it into an error message.
struct BadSave : std::runtime_error {
    using std::runtime_error::runtime_error;
};

void Require(bool ok, const std::string& what) {
    if (!ok) throw BadSave(what);
}

const json& Field(const json& j, const char* key) {
    const auto it = j.find(key);
    Require(it != j.end(), std::string("missing '") + key + "'");
    return *it;
}

int Int(const json& j, const char* key) {
    const json& v = Field(j, key);
    Require(v.is_number_integer(), std::string("'") + key + "' is not a whole number");
    return v.get<int>();
}

float Num(const json& j, const char* key) {
    const json& v = Field(j, key);
    Require(v.is_number(), std::string("'") + key + "' is not a number");
    const double d = v.get<double>();
    Require(std::isfinite(d), std::string("'") + key + "' is not finite");
    return static_cast<float>(d);
}

bool Bool(const json& j, const char* key) {
    const json& v = Field(j, key);
    Require(v.is_boolean(), std::string("'") + key + "' is not true/false");
    return v.get<bool>();
}

std::string Str(const json& j, const char* key) {
    const json& v = Field(j, key);
    Require(v.is_string(), std::string("'") + key + "' is not text");
    return v.get<std::string>();
}

// [slot, "item", count] entries; only non-empty stacks are written.
json SlotsToJson(const ItemStack* slots, int count) {
    json out = json::array();
    for (int i = 0; i < count; ++i) {
        if (slots[i].Empty()) continue;
        out.push_back(json::array({i, GetItemInfo(slots[i].id).key, slots[i].count}));
    }
    return out;
}

ItemStack ReadStack(const json& key, const json& count) {
    Require(key.is_string() && count.is_number_integer(), "item entry has the wrong shape");
    const ItemId id = ItemFromKey(key.get<std::string>());
    Require(id != ItemId::None, "unknown item '" + key.get<std::string>() + "'");
    const int n = count.get<int>();
    Require(n >= 1 && n <= GetItemInfo(id).stack, "item stack out of range: " + key.get<std::string>());
    return {id, n};
}

void SlotsFromJson(const json& j, ItemStack* slots, int count, const char* what) {
    Require(j.is_array(), std::string(what) + " is not a list");
    std::set<int> used;
    for (const json& e : j) {
        Require(e.is_array() && e.size() == 3 && e[0].is_number_integer(), std::string(what) + " entry has the wrong shape");
        const int slot = e[0].get<int>();
        Require(slot >= 0 && slot < count, std::string(what) + " slot out of range");
        Require(used.insert(slot).second, std::string(what) + " slot used twice");  // never two stacks in one slot
        slots[slot] = ReadStack(e[1], e[2]);
    }
}

const char* PhaseName(GameSession::ShiftPhase phase) {
    switch (phase) {
        case GameSession::ShiftPhase::Calm: return "calm";
        case GameSession::ShiftPhase::Warning: return "warning";
        case GameSession::ShiftPhase::Shifting: return "shifting";
    }
    return "calm";
}

json RecordToJson(const GameSession::OwnedPetRecord& r) {
    json e;
    e["id"] = r.id;
    e["level"] = r.level;
    e["experience"] = r.experience;
    e["hp"] = r.hp;
    e["ranks"] = r.ranks;
    e["knockedOutFor"] = r.knockedOutFor;
    // Phase 4F (v4)
    e["cooldowns"] = r.cooldowns;
    e["cooldownTotals"] = r.cooldownTotals;
    e["origin"] = r.origin == PetOrigin::Starter ? "starter" : r.origin == PetOrigin::Purchased ? "purchased" : "tamed";
    e["evolution"] = r.evolution == EvolutionStage::Mythical ? "mythical" : r.evolution == EvolutionStage::Basic ? "basic" : "awakened";
    return e;
}

// One pet of any save version: v1-v3 have no cooldowns / origin / evolution.
GameSession::OwnedPetRecord RecordFromJson(const json& e, const PetDatabase* db, const PetRulesConfig& rules, PetOrigin defaultOrigin) {
    GameSession::OwnedPetRecord rec;
    rec.id = Str(e, "id");
    if (rec.id == "gray_wolf") rec.id = "jaguar";  // 2026-12-07: the owner replaced the Gray Wolf with the Jaguar
    Require(db != nullptr && db->Pet(rec.id) != nullptr, "unknown pet '" + rec.id + "'");
    rec.level = Int(e, "level");
    Require(rec.level >= 1 && rec.level <= rules.maxLevel, "pet level out of range");
    rec.experience = std::max(0, Int(e, "experience"));
    rec.hp = std::max(0.0f, Num(e, "hp"));
    rec.knockedOutFor = std::max(0.0f, Num(e, "knockedOutFor"));
    const json& r = Field(e, "ranks");
    Require(r.is_array() && r.size() == static_cast<std::size_t>(kSkillSlotCount), "pet ranks have the wrong shape");
    for (std::size_t i = 0; i < static_cast<std::size_t>(kSkillSlotCount); ++i) {
        Require(r[i].is_number_integer(), "pet rank is not a number");
        rec.ranks[i] = std::clamp(r[i].get<int>(), 0, 10);
    }
    const auto seconds = [&e](const char* key, std::array<float, kSkillSlotCount>& out) {
        const auto it = e.find(key);
        if (it == e.end()) return;
        Require(it->is_array() && it->size() == out.size(), std::string("pet ") + key + " have the wrong shape");
        for (std::size_t i = 0; i < out.size(); ++i) {
            Require((*it)[i].is_number() && std::isfinite((*it)[i].get<double>()), std::string("pet ") + key + " are not numbers");
            out[i] = std::clamp((*it)[i].get<float>(), 0.0f, 600.0f);
        }
    };
    seconds("cooldowns", rec.cooldowns);
    seconds("cooldownTotals", rec.cooldownTotals);
    rec.origin = defaultOrigin;
    if (e.find("origin") != e.end()) {
        const std::string o = Str(e, "origin");
        Require(o == "starter" || o == "tamed" || o == "purchased", "unknown pet origin '" + o + "'");
        rec.origin = o == "starter" ? PetOrigin::Starter : o == "purchased" ? PetOrigin::Purchased : PetOrigin::Tamed;
    }
    if (e.find("evolution") != e.end()) {
        const std::string v = Str(e, "evolution");
        Require(v == "basic" || v == "awakened" || v == "mythical", "unknown pet evolution '" + v + "'");
        rec.evolution = v == "basic" ? EvolutionStage::Basic : v == "mythical" ? EvolutionStage::Mythical : EvolutionStage::Awakened;
    }
    if (db->Pet(rec.id)->IsMythicalForm()) rec.evolution = EvolutionStage::Mythical;
    // 2026-12-22: shop pets used to join at Lv 1; ones bought back then catch up, healed. Spent ranks stay.
    if (rec.origin == PetOrigin::Purchased && rec.level < GameSession::kShopPetLevel) {
        rec.level = GameSession::kShopPetLevel;
        rec.experience = 0;
        rec.knockedOutFor = 0.0f;
        Pet grown;
        grown.Init(db->Pet(rec.id), rules, rec.level);
        rec.hp = grown.MaxHp();
    }
    return rec;
}

// Up to 1.0.2 a Mythical was its Base Pet's record marked "mythical" (it had evolved out of it). Now both are pets:
// the Mythical with that record's level, EXP and ranks, and the Base Pet back beside it, rested. Empty = not such a record.
std::string OldMythicalId(const GameSession::OwnedPetRecord& rec, const PetDatabase& db) {
    const PetData* base = db.Pet(rec.id);
    if (rec.evolution != EvolutionStage::Mythical || base == nullptr || base->IsMythicalForm()) return {};
    return db.Pet(base->mythicalId) != nullptr ? base->mythicalId : std::string();
}

bool InBounds(const World& world, Vector2 p) {
    const Rectangle b = world.Bounds();
    return std::isfinite(p.x) && std::isfinite(p.y) && p.x >= b.x && p.y >= b.y && p.x <= b.x + b.width && p.y <= b.y + b.height;
}

// Phase 4H: saves written before the map grew (no width/height in them) were made on the 20 400^2 world.
using namespace math;
constexpr float kLegacyWorldSize = 20400.0f;

// Phase 4H: a building carried over from a smaller map lands where the new layout may have a lake, a landmark
// or a boss clearing: the nearest spot that would pass the build rules (terrain only: the biome layout is
// rebuilt around the buildings afterwards).
bool BuildingSiteOk(const World& world, const Building& b, const std::vector<Building>& placed) {
    const BuildingSpec& s = world.BuildingSpecOf(b.kind);
    const Terrain& t = world.GetTerrain();
    const Vector2 p = b.position;
    const Rectangle r = world.Bounds();
    if (p.x < r.x + s.radius || p.y < r.y + s.radius || p.x > r.x + r.width - s.radius || p.y > r.y + r.height - s.radius) return false;
    if (t.Water(p) > -s.radius || t.Free(p) < s.radius) return false;
    if (Distance(p, world.SpawnPoint()) < s.radius + 60.0f + world.BuildingRules().placement.spawnClearPadding) return false;
    for (int i = 1; i < kRegionCount; ++i)
        if (Distance(p, t.RegionLandmark(i)) < s.radius + world.BuildingRules().placement.landmarkClearance) return false;
    for (int i = 0; i < kRegionCount; ++i)
        if (t.HasBossSite(i) && Distance(p, t.BossSite(i)) < s.radius + Terrain::kBossArenaClear) return false;
    for (const Building& o : placed)
        if (Distance(p, o.position) < s.radius + world.BuildingSpecOf(o.kind).radius) return false;
    return true;
}

bool BuildingWet(const World& world, const Building& b) {
    const float r = world.BuildingSpecOf(b.kind).radius;
    return world.GetTerrain().Water(b.position) > -r || world.GetTerrain().Free(b.position) < r;
}

// wetOnly: only buildings standing in water / blocked ground move (the save is from this map size).
void SettleMovedBuildings(const World& world, std::vector<Building>& buildings, bool wetOnly = false) {
    std::vector<Building> placed;
    for (Building b : buildings) {
        if (wetOnly ? BuildingWet(world, b) : !BuildingSiteOk(world, b, placed)) {
            const Vector2 from = b.position;
            bool found = false;
            for (float ring = 40.0f; ring <= 2400.0f && !found; ring += 40.0f) {
                const int steps = std::max(8, static_cast<int>(ring / 20.0f));
                for (int k = 0; k < steps && !found; ++k) {
                    b.position = Add(from, Scale(FromAngle(kTau * static_cast<float>(k) / static_cast<float>(steps)), ring));
                    found = BuildingSiteOk(world, b, placed);
                }
            }
            if (!found) b.position = from;  // nowhere better: it stays (still inside the world)
        }
        placed.push_back(b);
    }
    buildings = std::move(placed);
}

}  // namespace

std::uint32_t GameSession::SavedWorldSeed(const json& data) {
    const auto w = data.find("world");
    if (w == data.end() || !w->is_object()) return 0;
    const auto s = w->find("seed");
    return (s != w->end() && s->is_number_unsigned()) ? s->get<std::uint32_t>() : 0u;
}

json GameSession::CaptureSave(const World& world) const {
    json d;
    d["game"] = "ELYMON";

    // World: seed, rotation and exploration. A save made mid-shift stores the target layout (the
    // index is already advanced) and resumes calm on it.
    json& w = d["world"];
    w["seed"] = world.Config().seed;
    w["width"] = world.Bounds().width;  // Phase 4H: lets a later map size move old positions with the camp
    w["height"] = world.Bounds().height;
    w["rotationIndex"] = rotationIndex_;
    w["phase"] = PhaseName(shiftPhase_);
    w["secondsToShift"] = shiftTimer_;
    w["discovered"] = discovered_;
    // Fog of the World Map as run lengths of 0/1 cells, starting with unexplored.
    json runs = json::array();
    std::uint8_t current = 0;
    int run = 0;
    for (std::uint8_t v : explored_) {
        const std::uint8_t bit = v != 0 ? 1 : 0;
        if (bit != current) {
            runs.push_back(run);
            run = 0;
            current = bit;
        }
        ++run;
    }
    runs.push_back(run);
    w["explored"] = {{"cols", exploreCols_}, {"rows", exploreRows_}, {"runs", std::move(runs)}};

    d["petSwitchCooldown"] = switchCooldown_;  // Phase 4F (v4)
    {  // Base Pet Expansion: opened Advanced Pet Shop pages (optional key, still save v5)
        json shop = json::array();
        for (int e = 0; e < 6; ++e) {
            if ((petShopUnlocked_ >> e) & 1u) shop.push_back(ElementName(static_cast<Element>(e)));
        }
        d["petShop"] = std::move(shop);
    }

    // Phase 4G (v5): when each Sub Boss returns, how often a boss fell, and an offering still being fought for.
    if (bosses_.Enabled()) {
        json& bs = d["bosses"];
        bs = json::object();
        const auto& defs = bosses_.Database()->Bosses();
        for (std::size_t i = 0; i < defs.size(); ++i) {
            const int def = static_cast<int>(i);
            bool summoned = false;
            for (const Boss& b : bosses_.Bosses()) {
                if (b.def == def && b.state != BossState::Dying && defs[i].tier == BossTier::Main) summoned = true;
            }
            bs[defs[i].id] = {{"respawn", bosses_.RespawnTimer(def)}, {"defeats", bosses_.Defeats(def)}, {"summoned", summoned}};
        }
    }

    // Celestial Crystal System (2026-12-13, optional key, still v5): this cycle's crystals and what became of them.
    if (celestials_.Enabled()) {
        json list = json::array();
        for (const CelestialSystem::Saved& c : celestials_.Save()) {
            list.push_back({{"x", c.position.x}, {"y", c.position.y}, {"biome", c.biome}, {"tier", c.tier}, {"cluster", c.cluster},
                            {"region", c.region}, {"state", c.state}, {"summon", c.summon}, {"level", c.level}});
        }
        d["celestials"] = {{"cycle", celestials_.Cycle()}, {"crystals", std::move(list)}};
    }
    if (hasWaypoint_) d["waypoint"] = {{"x", waypoint_.x}, {"y", waypoint_.y}};  // minimap waypoint (optional)
    d["staff"] = {{"stacks", staffStacks_}, {"element", staffElement_}};  // Arcane Staff evolution / ElemenStaff (2026-12-21)
    d["glaive"] = {{"energy", glaiveEnergy_}, {"nova", novaCooldown_}};  // Starfall Glaive (2026-12-22, optional key)
    d["bestiary"] = bestiary_.Save();  // animals seen / defeated, bosses met (2026-12-27, optional key)
    d["events"] = events_.Save();  // Dynamic World Events (2026-12-27, optional key); also while switched off, so the record is not lost
    d["quests"] = quests_.Save();  // NPCs & Quests (2026-12-16, optional key; the shift hold follows from active quests)

    json& p = d["player"];
    p["name"] = player_.Name();
    p["level"] = player_.Level();
    p["experience"] = player_.Experience();
    p["hp"] = player_.Hp();
    p["x"] = player_.Position().x;
    p["y"] = player_.Position().y;
    p["gold"] = player_.Items().gold;
    p["selectedSlot"] = selectedSlot_;
    p["deaths"] = deaths_;
    p["dead"] = dead_;
    // Hotbar (0-8) and backpack (9-32) are one container; tools there are the equipment.
    d["inventory"] = SlotsToJson(&player_.Items().Slot(0), Inventory::kSlots);
    // Equipment (optional keys, still save v5): what the player and the pet wear, by item key.
    {
        json gear = json::array(), petGear = json::array();
        for (ItemId id : player_.Items().gear) gear.push_back(id == ItemId::None ? "" : GetItemInfo(id).key);
        for (ItemId id : petGear_) petGear.push_back(id == ItemId::None ? "" : GetItemInfo(id).key);
        d["gear"] = gear;
        d["petGear"] = petGear;
    }

    if (pet_.Valid()) {
        json& q = d["pet"];
        q = RecordToJson(*PetRecord(pet_.Data()->id));
    } else {
        d["pet"] = nullptr;
    }

    // Phase 4E: owned pets (active + tamed collection). Always unique by species id.
    SyncActivePetToCollection();
    json collection = json::array();
    for (const OwnedPetRecord& r : petCollection_) collection.push_back(RecordToJson(r));
    d["collection"] = std::move(collection);

    json buildings = json::array();
    for (const Building& b : world.Buildings()) {
        json e{{"id", b.id}, {"kind", world.BuildingSpecOf(b.kind).id}, {"x", b.position.x}, {"y", b.position.y}, {"hp", b.hp}};
        if (b.kind == BuildingKind::Windmill) e["millSeconds"] = b.millSeconds;  // production progress (game time only)
        if (b.kind == BuildingKind::Chest) e["contents"] = SlotsToJson(b.contents.data(), kMaxChestSlots);
        buildings.push_back(std::move(e));
    }
    d["buildings"] = std::move(buildings);

    // Loot bags on the ground hold real items (a full inventory, a broken chest): they are kept.
    json bags = json::array();
    for (const LootBag& bag : bags_) {
        json items = json::array();
        for (const ItemStack& s : bag.items) {
            if (!s.Empty()) items.push_back(json::array({GetItemInfo(s.id).key, s.count}));
        }
        if (items.empty()) continue;
        bags.push_back({{"x", bag.position.x}, {"y", bag.position.y}, {"life", bag.life}, {"items", std::move(items)}});
    }
    d["bags"] = std::move(bags);

    if (dead_) {
        // Saved after the penalty: the player already has Level 1 and the starter items.
        json& r = d["death"];
        r["level"] = death_.level;
        r["experience"] = death_.experience;
        r["killer"] = death_.killer;
        r["petName"] = death_.petName;
        r["petLevel"] = death_.petLevel;
        r["petKnockedOut"] = death_.petKnockedOut;
        r["discoveredBiomes"] = death_.discoveredBiomes;
        r["tools"] = death_.tools;
        r["gold"] = death_.items.gold;
        r["items"] = SlotsToJson(&death_.items.Slot(0), Inventory::kSlots);
    }
    return d;
}

bool GameSession::RestoreSave(const json& data, World& world, std::string* error) {
    // 1) Read and check everything into local values. Nothing in the session changes until the
    //    whole save has passed, so a damaged save never leaves a half-loaded run.
    std::string name;
    int level = 1, experience = 0, gold = 0, selected = 3, deaths = 0;
    float hp = 1.0f;
    Vector2 position{0.0f, 0.0f};
    bool dead = false;
    Inventory items;
    std::array<ItemId, kPetGearSlots> savedPetGear{};
    std::string petId;
    OwnedPetRecord active;
    float switchCooldown = 0.0f;
    struct SavedBoss {
        int def;
        float respawn;
        int defeats;
        bool summoned;
    };
    std::vector<SavedBoss> savedBosses;
    std::vector<CelestialSystem::Saved> savedCrystals;
    int crystalCycle = -1;
    Bestiary savedBestiary;  // stays empty for a save from before it
    QuestBook savedQuests;
    bool hasQuests = false;
    std::uint32_t petShop = 0;
    std::vector<OwnedPetRecord> collection;
    bool hasCollection = false;
    std::vector<Building> buildings;
    std::vector<LootBag> bags;
    int rotation = 0;
    float toShift = config_.world.rotation.intervalSeconds;
    std::string phase;
    std::uint32_t discovered = 1u;
    std::vector<std::uint8_t> explored;
    DeathReport report;
    Vector2 moved{0.0f, 0.0f};  // Phase 4H: offset of a save made on a map of another size
    try {
        Require(data.is_object(), "the save has no data");
        const json& w = Field(data, "world");
        Require(SavedWorldSeed(data) == world.Config().seed, "the save belongs to another world seed");
        // Phase 4H: a save from a map of another size keeps everything where it was around the camp
        // (the camp is the centre of every map).
        float savedW = kLegacyWorldSize, savedH = kLegacyWorldSize;
        if (const auto sw = w.find("width"); sw != w.end() && sw->is_number()) savedW = sw->get<float>();
        if (const auto sh = w.find("height"); sh != w.end() && sh->is_number()) savedH = sh->get<float>();
        Require(std::isfinite(savedW) && std::isfinite(savedH) && savedW > 0.0f && savedH > 0.0f, "bad world size");
        moved = {world.Bounds().width * 0.5f - savedW * 0.5f, world.Bounds().height * 0.5f - savedH * 0.5f};
        rotation = Int(w, "rotationIndex");
        Require(rotation >= 0 && rotation < 1000000, "rotation index out of range");
        phase = Str(w, "phase");
        Require(phase == "calm" || phase == "warning" || phase == "shifting", "unknown rotation phase");
        toShift = Num(w, "secondsToShift");
        const json& disc = Field(w, "discovered");
        Require(disc.is_number_unsigned(), "'discovered' is not a mask");
        discovered = disc.get<std::uint32_t>() & ((1u << static_cast<int>(Biome::Count)) - 1u);
        if (const auto ex = w.find("explored"); ex != w.end()) {
            const int cols = Int(*ex, "cols"), rows = Int(*ex, "rows");
            const json& runs = Field(*ex, "runs");
            Require(runs.is_array(), "exploration runs are not a list");
            // A different map size (balance.json changed) just starts the fog over.
            if (cols == exploreCols_ && rows == exploreRows_ && cols > 0 && rows > 0) {
                const std::size_t total = static_cast<std::size_t>(cols) * static_cast<std::size_t>(rows);
                std::uint8_t bit = 0;
                for (const json& r : runs) {
                    Require(r.is_number_integer() && r.get<long long>() >= 0, "bad exploration run");
                    const std::size_t n = static_cast<std::size_t>(r.get<long long>());
                    Require(explored.size() + n <= total, "exploration runs too long");
                    explored.insert(explored.end(), n, bit);
                    bit ^= 1u;
                }
                Require(explored.size() == total, "exploration runs too short");
            }
        }

        const json& p = Field(data, "player");
        name = Str(p, "name");
        Require(!name.empty() && name.size() <= 64, "bad player name");
        level = Int(p, "level");
        Require(level >= 1 && level <= config_.progression.maxLevel, "player level out of range");
        experience = Int(p, "experience");
        Require(experience >= 0, "negative EXP");
        hp = Num(p, "hp");
        position = Add({Num(p, "x"), Num(p, "y")}, moved);
        gold = Int(p, "gold");
        Require(gold >= 0, "negative Gold");
        selected = Int(p, "selectedSlot");
        Require(selected >= 0 && selected < kHotbarSlotCount, "selected slot out of range");
        deaths = std::max(0, Int(p, "deaths"));
        dead = Bool(p, "dead");
        SlotsFromJson(Field(data, "inventory"), &items.Slot(0), Inventory::kSlots, "inventory");
        items.gold = gold;
        auto readGear = [&](const char* key, ItemId* out, int count, bool pet) {
            const auto it = data.find(key);
            if (it == data.end()) return;
            Require(it->is_array(), std::string(key) + " is not a list");
            for (int i = 0; i < count && i < static_cast<int>(it->size()); ++i) {
                const json& e = (*it)[static_cast<std::size_t>(i)];
                Require(e.is_string(), std::string(key) + " has a bad entry");
                const std::string k = e.get<std::string>();
                if (k.empty()) continue;
                const ItemId id = ItemFromKey(k);
                const ItemInfo& info = GetItemInfo(id);
                Require(id != ItemId::None && info.category == ItemCategory::Equipment && info.petGear == pet && info.gearSlot == i,
                        std::string(key) + ": '" + k + "' does not go there");
                out[i] = id;
            }
        };
        readGear("gear", items.gear.data(), kGearSlots, false);
        readGear("petGear", savedPetGear.data(), kPetGearSlots, true);

        const json& q = Field(data, "pet");
        if (!q.is_null()) {
            active = RecordFromJson(q, petDb_, config_.pets, PetOrigin::Starter);
            if (const std::string form = OldMythicalId(active, *petDb_); !form.empty()) active.id = form;
            petId = active.id;
        }

        if (const auto col = data.find("collection"); col != data.end()) {
            hasCollection = true;
            Require(col->is_array(), "pet collection is not a list");
            std::set<std::string> seenPets;
            for (const json& e : *col) {
                // Before v4 the first entry is the starter (4E always listed it first), the rest were tamed.
                OwnedPetRecord rec = RecordFromJson(e, petDb_, config_.pets,
                                                    collection.empty() ? PetOrigin::Starter : PetOrigin::Tamed);
                if (const std::string form = OldMythicalId(rec, *petDb_); !form.empty()) {
                    Require(seenPets.insert(form).second, "duplicate pet in collection: " + form);
                    collection.push_back(rec);
                    collection.back().id = form;
                    rec.knockedOutFor = 0.0f;
                    rec.cooldowns = rec.cooldownTotals = {};
                    rec.evolution = EvolutionStage::Awakened;
                    Pet rested;
                    rested.Init(petDb_->Pet(rec.id), config_.pets, rec.level);
                    rec.hp = rested.MaxHp();
                }
                Require(seenPets.insert(rec.id).second, "duplicate pet in collection: " + rec.id);
                collection.push_back(std::move(rec));
            }
        }

        if (data.find("petSwitchCooldown") != data.end()) {
            switchCooldown = std::clamp(Num(data, "petSwitchCooldown"), 0.0f, kPetSwitchCooldown);
        }

        if (const auto list = data.find("petShop"); list != data.end()) {  // Base Pet Expansion (optional)
            Require(list->is_array(), "petShop is not a list");
            for (const json& e : *list) {
                Require(e.is_string(), "petShop entry is not a name");
                int found = -1;
                for (int k = 0; k < 6; ++k) {
                    if (e.get<std::string>() == ElementName(static_cast<Element>(k))) found = k;
                }
                Require(found >= 0, "unknown petShop element '" + e.get<std::string>() + "'");
                petShop |= 1u << found;
            }
        }

        if (const auto list = data.find("bosses"); list != data.end() && bosses_.Enabled()) {  // v5
            Require(list->is_object(), "bosses have the wrong shape");
            for (const auto& [id, e] : list->items()) {
                const int def = bosses_.Database()->IndexOf(id);
                Require(def >= 0, "unknown boss '" + id + "'");
                const int defeats = Int(e, "defeats");
                Require(defeats >= 0, "negative boss defeats");
                savedBosses.push_back({def, std::clamp(Num(e, "respawn"), 0.0f, 36000.0f), defeats, Bool(e, "summoned")});
            }
        }

        if (const auto cel = data.find("celestials"); cel != data.end() && celestials_.Enabled()) {
            Require(cel->is_object(), "celestials have the wrong shape");
            crystalCycle = Int(*cel, "cycle");
            const json& list = Field(*cel, "crystals");
            Require(list.is_array() && list.size() <= 4000, "crystals are not a list");
            for (const json& e : list) {
                CelestialSystem::Saved c;
                c.position = {Num(e, "x") + moved.x, Num(e, "y") + moved.y};
                c.biome = Int(e, "biome");
                c.tier = Int(e, "tier");
                c.cluster = Int(e, "cluster");
                c.region = Int(e, "region");
                c.state = Int(e, "state");
                c.summon = Bool(e, "summon");
                c.level = e.contains("level") ? Int(e, "level") : 0;
                Require(c.biome >= 0 && c.biome < 6 && c.tier >= 0 && c.tier < 3 && c.state >= 0 && c.state <= 4, "bad crystal");
                Require(std::isfinite(c.position.x) && std::isfinite(c.position.y), "bad crystal position");
                savedCrystals.push_back(c);
            }
        }

        if (const auto be = data.find("bestiary"); be != data.end()) {
            std::string why;
            Require(savedBestiary.Load(*be, &why), why);
        }

        if (const auto qs = data.find("quests"); qs != data.end()) {  // NPCs & Quests (2026-12-16)
            std::string why;
            Require(savedQuests.Load(*qs, &why), why);
            hasQuests = true;
        }

        const json& bs = Field(data, "buildings");
        Require(bs.is_array(), "buildings are not a list");
        std::set<int> ids;
        std::array<int, kBuildingKindCount> perKind{};
        for (const json& e : bs) {
            Building b;
            b.id = Int(e, "id");
            Require(b.id > 0 && ids.insert(b.id).second, "building id repeated");  // never two copies of one building
            const std::string kind = Str(e, "kind");
            int k = -1;
            for (int i = 0; i < kBuildingKindCount; ++i) {
                if (world.BuildingSpecOf(static_cast<BuildingKind>(i)).id == kind) k = i;
            }
            Require(k >= 0, "unknown building '" + kind + "'");
            b.kind = static_cast<BuildingKind>(k);
            const BuildingSpec& spec = world.BuildingSpecOf(b.kind);
            Require(++perKind[static_cast<std::size_t>(k)] <= spec.limit, "more " + spec.name + "s than the limit");
            b.position = Add({Num(e, "x"), Num(e, "y")}, moved);
            Require(InBounds(world, b.position), "building outside the world");
            b.hp = Num(e, "hp");
            Require(b.hp > 0.0f, "destroyed building in the save");
            b.hp = std::min(b.hp, static_cast<float>(spec.hp));
            if (b.kind == BuildingKind::Windmill) {
                // Only game time counts: the saved progress resumes as it was (no income while closed).
                b.millSeconds = std::clamp(Num(e, "millSeconds"), 0.0f, std::max(0.0f, spec.productionInterval - 0.001f));
            }
            if (b.kind == BuildingKind::Chest) {
                SlotsFromJson(Field(e, "contents"), b.contents.data(), std::min(kMaxChestSlots, spec.storageSlots), "chest");
            } else {
                Require(e.find("contents") == e.end(), "a " + spec.name + " cannot hold items");
            }
            buildings.push_back(b);
        }

        const json& gs = Field(data, "bags");
        Require(gs.is_array(), "loot bags are not a list");
        for (const json& e : gs) {
            LootBag bag;
            bag.position = Add({Num(e, "x"), Num(e, "y")}, moved);
            Require(InBounds(world, bag.position), "loot bag outside the world");
            bag.life = std::clamp(Num(e, "life"), 1.0f, std::max(1.0f, config_.items.bagLifetime));
            const json& list = Field(e, "items");
            Require(list.is_array() && !list.empty(), "empty loot bag");
            for (const json& s : list) {
                Require(s.is_array() && s.size() == 2, "loot bag entry has the wrong shape");
                bag.items.push_back(ReadStack(s[0], s[1]));
            }
            bags.push_back(std::move(bag));
        }

        if (dead) {
            const json& r = Field(data, "death");
            report.level = Int(r, "level");
            report.experience = Int(r, "experience");
            report.killer = Str(r, "killer");
            report.petName = Str(r, "petName");
            report.petLevel = Int(r, "petLevel");
            report.petKnockedOut = Bool(r, "petKnockedOut");
            report.discoveredBiomes = Int(r, "discoveredBiomes");
            const json& tools = Field(r, "tools");
            Require(tools.is_array(), "lost tools are not a list");
            for (const json& t : tools) {
                Require(t.is_string(), "lost tool is not text");
                report.tools.push_back(t.get<std::string>());
            }
            // The report only describes what was lost: it never gives anything back.
            SlotsFromJson(Field(r, "items"), &report.items.Slot(0), Inventory::kSlots, "lost items");
            report.items.gold = std::max(0, Int(r, "gold"));
        }
    } catch (const BadSave& e) {
        if (error != nullptr) *error = e.what();
        return false;
    } catch (const json::exception& e) {
        if (error != nullptr) *error = e.what();
        return false;
    }

    // 2) Apply. A clean run first (units, wildlife, effects, timers), then the saved state on top.
    StartNewRun(world, petId, name);
    player_.Items() = items;
    petGear_ = savedPetGear;
    selectedSlot_ = selected;
    RefreshHeld();  // tools in the inventory are the equipment
    SyncGear();     // armour Max HP first, so the saved HP above the base Max HP is kept
    player_.RestoreProgress(level, experience, hp, dead);
    if (!InBounds(world, position)) position = world.SpawnPoint();
    collision_.ResolveCircle(world, position, player_.Radius(), 8, CollisionSystem::Mode::Walker);
    player_.SetPosition(position);

    // A save from another map size, or one whose building now stands in water (terrain generation changed, e.g.
    // the 2026-12-18 biome border fix): misplaced buildings move to the nearest valid spot.
    if (moved.x != 0.0f || moved.y != 0.0f) SettleMovedBuildings(world, buildings);
    else SettleMovedBuildings(world, buildings, true);
    world.Buildings() = std::move(buildings);
    nextBuildingId_ = 1;
    for (const Building& b : world.Buildings()) nextBuildingId_ = std::max(nextBuildingId_, b.id + 1);
    bags_ = std::move(bags);

    // Biome layout: rebuilt for the saved index with the buildings already in place, so no prop
    // grows on top of them. The timer resumes exactly (it never ran while the game was closed).
    if (rotation != 0 || !world.Buildings().empty()) DevJumpRotation(world, rotation);
    rotationIndex_ = rotation;
    const BiomeRotationConfig& rc = config_.world.rotation;
    shiftTimer_ = phase == "shifting" ? rc.intervalSeconds : std::clamp(toShift, 0.0f, rc.intervalSeconds);
    shiftPhase_ = ShiftPhase::Calm;  // a warning starts again on the next update (layout prepared anew)
    shiftProgress_ = 0.0f;

    if (!explored.empty()) explored_ = std::move(explored);
    discovered_ = discovered | (1u << static_cast<int>(Biome::VerdantForest));
    lastExploreCell_ = -1;
    ++exploreRevision_;
    UpdateExploration(world);

    if (pet_.Valid()) {
        // Ranks above what the level allows are dropped, not given back as points.
        pet_ = BuildPet(active);
        petController_.PlaceNear(pet_, player_, world);
    }
    if (hasCollection) petCollection_ = std::move(collection);
    // The active pet is always listed (v1/v2 and the first pet of a run have no collection yet).
    SyncActivePetToCollection();
    if (pet_.Valid() && !hasCollection) FindRecord(petId)->origin = active.origin;
    for (OwnedPetRecord& r : petCollection_) {
        if (r.evolution != EvolutionStage::Mythical && r.level >= config_.pets.awakenedLevel) r.evolution = EvolutionStage::Awakened;
    }
    units_.SetActivePet(pet_.Tag());
    switchCooldown_ = switchCooldown;
    petShopUnlocked_ = petShop;
    CheckPetShopUnlocks(false);  // saves from before the shop: pets already at Lv 25 open their page

    for (const SavedBoss& b : savedBosses) {
        bosses_.Restore(b.def, b.respawn, b.defeats);
        // A fight cut short by quitting gives the offering back (the boss does not resume half-way).
        const BossDef* def = bosses_.Def(b.def);
        if (b.summoned && !dead && def != nullptr) GiveItem(BossSystem::SummonItem(*def), 1, player_.Position(), false);
    }

    // Crystals: the saved cycle comes back as it was (a Celestial that was awake stands again by its crystal);
    // a save without them, or from another cycle, gets this cycle's fresh scatter.
    if (crystalCycle == rotation) celestials_.Restore(rotation, savedCrystals, BossContext(&world));
    else celestials_.Generate(world, rotation);

    bestiary_ = std::move(savedBestiary);

    // World events are a bonus: a damaged entry only starts their clock over, it never costs the player the save.
    if (const auto ev = data.find("events"); ev != data.end()) {
        if (events_.Load(*ev, moved)) RestoreEvent(world);
        else TraceLog(LOG_WARNING, "SAVE: the world events entry is damaged, their clock starts over");
    }

    // NPCs & Quests: progress as saved. NPCs keep their spot; one without a quest whose spot is no longer valid
    // (another map size, a building, a Sub-Boss lair) gets a new one, and so does one without a spot at all.
    // Aggressive nests do not count here: they settle in after a shift, so one may have grown near an NPC.
    if (hasQuests) {
        quests_ = savedQuests;
        std::vector<Vector2> spots;
        for (int i = 0; i < kNpcCount; ++i) {
            NpcRecord& n = quests_.MutableNpc(i);
            n.position = Add(n.position, moved);
            if (n.active) n.target = Add(n.target, moved);
            if (n.placed) spots.push_back(n.position);
        }
        bosses_.SetLairAvoid(spots, kNpcSubBossClear);  // lairs as they were when the save was made
        for (int i = 0; i < kNpcCount; ++i) {
            NpcRecord& n = quests_.MutableNpc(i);
            if (n.placed && !n.active && !NpcSpotOk(world, NpcTable()[static_cast<std::size_t>(i)].biome, n.position, true, false)) n.placed = false;
            if (n.placed && n.active && !InBounds(world, n.position)) n.placed = false;
        }
        PlaceNpcs(world, NpcPlace::Missing);
    }
    for (int i = 0; i < kNpcCount; ++i) npcSeen_[static_cast<std::size_t>(i)] = NpcState(i);

    // Animals are not in the save: every nest is full again, also the ones round the player (bug M2, 2026-12-28).
    wildlife_.HideHunters(player_.Position(), units_);
    StartProtection();

    deaths_ = deaths;
    dead_ = dead;
    death_ = dead ? report : DeathReport{};
    notifications_.Clear();
    SyncGear();  // after the pet is rebuilt: the boots and the float apply at once
    hasWaypoint_ = false;
    if (const auto wp = data.find("waypoint"); wp != data.end() && wp->is_object() && wp->contains("x") && wp->contains("y") &&
                                                (*wp)["x"].is_number() && (*wp)["y"].is_number()) {
        const Rectangle b = world.Bounds();
        const float x = (*wp)["x"].get<float>(), y = (*wp)["y"].get<float>();
        if (std::isfinite(x) && std::isfinite(y)) SetWaypoint({std::clamp(x, b.x, b.x + b.width), std::clamp(y, b.y, b.y + b.height)});
    }
    staffStacks_ = 0;
    staffElement_ = 0;
    if (const auto st = data.find("staff"); st != data.end() && st->is_object()) {
        if (st->contains("stacks") && (*st)["stacks"].is_number_integer()) staffStacks_ = std::clamp((*st)["stacks"].get<int>(), 0, kStaffEvolution);
        if (st->contains("element") && (*st)["element"].is_number_integer()) staffElement_ = std::clamp((*st)["element"].get<int>(), 0, kStaffElements - 1);
    }
    glaiveEnergy_ = 0;
    novaCooldown_ = 0.0f;
    if (const auto gl = data.find("glaive"); gl != data.end() && gl->is_object()) {
        if (gl->contains("energy") && (*gl)["energy"].is_number_integer()) glaiveEnergy_ = std::clamp((*gl)["energy"].get<int>(), 0, kGlaiveEnergyMax);
        if (gl->contains("nova") && (*gl)["nova"].is_number()) novaCooldown_ = std::clamp((*gl)["nova"].get<float>(), 0.0f, kNovaCooldown);
    }
    return true;
}

}  // namespace elymon
