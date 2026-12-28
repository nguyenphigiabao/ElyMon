// Bestiary (2026-12-27): the record of creatures met, and the session's side of it: when an animal, a boss or a
// Celestial counts as met, and the full list with its states. Design: docs/BESTIARY_WORLD_EVENTS_PLAN.md.
#include "core/Bestiary.h"

#include <algorithm>
#include <cctype>
#include <cmath>

#include <nlohmann/json.hpp>

#include "core/GameSession.h"

namespace elymon {

using json = nlohmann::json;

namespace {
constexpr float kScanSeconds = 0.25f;
// Half of the area that counts as "on screen": a little inside the view at the default zoom, the same for every window.
constexpr Vector2 kSight{800.0f, 440.0f};

std::string Lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// "Hide, Fang, Meat"
void Append(std::string& list, const std::string& name) { list += (list.empty() ? "" : ", ") + name; }
}  // namespace

const std::string& BestiaryEntry::Id() const { return pet != nullptr ? pet->id : wild != nullptr ? wild->id : boss->id; }

std::string BestiaryEntry::Name() const {
    if (!Found()) return "???";
    return pet != nullptr ? pet->name : wild != nullptr ? wild->name : boss->name;
}

const std::string& BestiaryEntry::Description() const {
    return pet != nullptr ? pet->description : wild != nullptr ? wild->description : boss->description;
}

bool BestiaryEntry::Matches(const std::string& query) const { return Found() && Lower(Name()).find(Lower(query)) != std::string::npos; }

int Bestiary::Kills(const std::string& species) const {
    const auto it = wild_.find(species);
    return it != wild_.end() ? it->second : 0;
}

json Bestiary::Save() const {
    return {{"wild", json(wild_)}, {"met", json(met_)}};
}

bool Bestiary::Load(const json& data, std::string* error) {
    auto fail = [&](const std::string& what) {
        if (error != nullptr) *error = "bestiary: " + what;
        return false;
    };
    if (!data.is_object() || !data.contains("wild") || !data["wild"].is_object() || !data.contains("met") || !data["met"].is_array()) {
        return fail("wrong shape");
    }
    Bestiary loaded;
    for (const auto& [id, kills] : data["wild"].items()) {
        if (!kills.is_number_integer() || kills.get<int>() < 0) return fail("bad count for " + id);
        loaded.wild_[id] = kills.get<int>();
    }
    for (const json& id : data["met"]) {
        if (!id.is_string()) return fail("boss without a name");
        loaded.met_.insert(id.get<std::string>());
    }
    *this = std::move(loaded);
    return true;
}

bool GameSession::Tamed(const WildSpecies& species) const {
    const OwnedPetRecord* pet = FindRecord(species.tame);
    return pet != nullptr && pet->origin == PetOrigin::Tamed;
}

void GameSession::AnnounceEntries(const std::vector<std::string>& names) {
    if (names.empty()) return;
    std::string text = std::to_string(names.size()) + " new Bestiary entries";
    if (names.size() <= 3) {
        text = names.size() == 1 ? "New Bestiary entry: " : "New Bestiary entries: ";
        for (std::size_t i = 0; i < names.size(); ++i) text += (i > 0 ? ", " : "") + names[i];
    }
    notifications_.Push(text, Color{255, 226, 140, 255}, 3.5f);
    PlaySfx("ui/discover", player_.Position(), SoundPriority::Ui, 0.6f);
}

void GameSession::NoteKill(const WildSpecies& species) {
    // Tamed = already known, also in a save from before the Bestiary.
    const bool known = bestiary_.Seen(species.id) || Tamed(species);
    bestiary_.AddKill(species.id);
    if (!known) AnnounceEntries({species.name});
}

void GameSession::NoteBoss(int def) {
    const BossDef* d = bosses_.Def(def);
    if (d == nullptr) return;
    const bool known = bestiary_.Met(d->id) || bosses_.Defeats(def) > 0;
    bestiary_.Meet(d->id);
    if (!known) AnnounceEntries({d->name});
}

void GameSession::ScanWildlife(float dt) {
    if ((bestiaryScan_ -= dt) > 0.0f) return;
    bestiaryScan_ = kScanSeconds;
    const Vector2 p = player_.Position();
    std::vector<std::string> names;
    for (const Unit& u : units_.Units()) {
        if (u.kind != UnitKind::Wild || !u.alive || u.dormant || u.wildState == WildState::Leaving) continue;
        if (std::fabs(u.position.x - p.x) > kSight.x || std::fabs(u.position.y - p.y) > kSight.y) continue;
        const WildSpecies* s = wildlife_.Species(u.species);
        if (s == nullptr || bestiary_.Seen(s->id)) continue;
        if (!Tamed(*s)) names.push_back(s->name);
        bestiary_.See(s->id);
    }
    AnnounceEntries(names);
}

std::vector<BestiaryEntry> GameSession::BestiaryEntries() const {
    using G = BestiaryGroup;
    using S = BestiaryState;
    SyncActivePetToCollection();
    std::vector<BestiaryEntry> base, mythical, wild, bosses;
    if (wildlife_.Database() != nullptr) {
        for (const WildSpecies& s : wildlife_.Database()->Species()) {
            BestiaryEntry e;
            e.group = G::Wild;
            e.wild = &s;
            e.defeats = bestiary_.Kills(s.id);
            e.state = e.defeats > 0 || Tamed(s) ? S::Mastered : bestiary_.Seen(s.id) ? S::Discovered : S::Unknown;
            wild.push_back(e);
        }
    }
    if (petDb_ != nullptr) {
        for (const PetData& p : petDb_->Pets()) {
            BestiaryEntry e;
            e.pet = &p;
            const OwnedPetRecord* owned = FindRecord(p.id);
            if (p.IsMythicalForm()) {
                e.group = G::MythicalPets;
                const MythicPicks picks = MythicalPicks(petDb_->BaseElement(p));  // hinted at once a pet of its element is owned
                e.state = owned != nullptr ? S::Mastered : picks.owned > 0 || !picks.nextPet.empty() ? S::Hinted : S::Unknown;
                mythical.push_back(e);
                continue;
            }
            e.group = G::BasePets;
            for (const BestiaryEntry& w : wild) {  // meeting its wild form is meeting the pet
                if (w.wild->tame == p.id && w.Found()) e.state = S::Discovered;
            }
            if (owned != nullptr) e.state = S::Mastered;
            base.push_back(e);
        }
    }
    if (bosses_.Enabled()) {
        const std::vector<BossDef>& defs = bosses_.Database()->Bosses();
        for (std::size_t i = 0; i < defs.size(); ++i) {
            BestiaryEntry e;
            e.group = defs[i].tier == BossTier::Celestial ? G::Celestials : G::Bosses;
            e.boss = &defs[i];
            e.defeats = bosses_.Defeats(static_cast<int>(i));
            e.state = e.defeats > 0 ? S::Mastered : bestiary_.Met(defs[i].id) ? S::Discovered : S::Unknown;
            bosses.push_back(e);
        }
    }
    std::vector<BestiaryEntry> all;
    for (const auto* part : {&base, &mythical, &wild, &bosses}) all.insert(all.end(), part->begin(), part->end());
    return all;
}

std::vector<std::pair<std::string, std::string>> GameSession::BestiaryFacts(const BestiaryEntry& e) const {
    std::vector<std::pair<std::string, std::string>> facts;
    auto add = [&](const char* label, const std::string& text) {
        if (!text.empty()) facts.push_back({label, text});
    };
    auto places = [](const WildSpecies& s) {
        std::string list;
        for (Biome b : s.biomes) Append(list, BiomeDisplayName(b));
        return list;
    };
    const bool complete = e.state == BestiaryState::Mastered;
    if (e.state == BestiaryState::Unknown) {
        add("Status", "Not yet encountered");
        return facts;
    }
    if (e.pet != nullptr) {
        const PetData& p = *e.pet;
        const bool mythical = p.IsMythicalForm();
        if (e.state == BestiaryState::Hinted) {
            add("Status", "Not yet awakened");
            add("Unlocked by", std::string("Any ") + ElementName(petDb_->BaseElement(p)) + " pet at Lv " + std::to_string(MythicalLevel()));
            return facts;
        }
        const OwnedPetRecord* owned = PetRecord(p.id);
        std::string status = "Discovered";
        if (owned != nullptr) {
            status = mythical                                   ? "Awakened"
                     : owned->origin == PetOrigin::Starter      ? "Starter"
                     : owned->origin == PetOrigin::Purchased    ? "Purchased"
                                                                : "Tamed";
            status += ", Lv " + std::to_string(owned->level);
        }
        add("Status", status);
        add("Element", ElementName(p.element));
        add("Role", p.role);
        if (!mythical && wildlife_.Database() != nullptr) {
            for (const WildSpecies& s : wildlife_.Database()->Species()) {
                if (s.tame == p.id) add("Biome", places(s));
            }
        }
        return facts;
    }
    std::string status = e.defeats == 1 ? "Defeated once" : e.defeats > 1 ? "Defeated " + std::to_string(e.defeats) + " times" : "Discovered";
    std::string drops;
    if (e.wild != nullptr) {
        const WildSpecies& s = *e.wild;
        if (Tamed(s)) status = e.defeats > 0 ? "Tamed, " + Lower(status) : "Tamed";
        add("Status", status);
        add("Biome", places(s));
        const std::string nature = s.behavior == WildBehavior::Aggressive ? "Hostile" : s.behavior == WildBehavior::Neutral ? "Fights back" : "Peaceful";
        add("Nature", s.elite ? nature + ", elite" : nature);
        if (!complete) return facts;
        for (const WildDrop& d : s.drops) Append(drops, GetItemInfo(d.item).name);
        if (s.shardChance > 0.0f) Append(drops, GetItemInfo(ItemId::ElementalShard).name);
        add("Drops", drops);
        std::string food;
        if (s.IsTameable()) {
            for (ItemId item : s.tameFoods) Append(food, GetItemInfo(item).name);
        }
        add("Tamed with", food);
        return facts;
    }
    const BossDef& d = *e.boss;
    static const char* kTier[3] = {"Small Celestial", "Large Celestial", "Ancient Celestial"};
    const int tier = std::clamp(d.crystalTier, 0, 2);
    add("Status", status);
    add("Rank", d.tier == BossTier::Celestial ? kTier[tier] : d.tier == BossTier::Main ? "Main Boss" : "Sub-Boss");
    add("Biome", BiomeDisplayName(d.biome));
    if (!complete) return facts;
    if (d.tier == BossTier::Celestial) {  // the same lists RewardCelestial and RewardBoss give from
        add("Level", std::to_string(d.levelMin) + " - " + std::to_string(d.levelMax));
        for (const CrystalDrop& drop : celestials_.Rules().drops[static_cast<std::size_t>(tier)]) Append(drops, GetItemInfo(drop.item).name);
    } else {
        add("Level", std::to_string(d.level));
        if (d.summonItem != ItemId::None) add("Called with", GetItemInfo(d.summonItem).name + " at the " + d.shrineName);
        for (const BossDrop& drop : d.drops) Append(drops, GetItemInfo(drop.item).name);
        if (d.bossCores > 0) Append(drops, GetItemInfo(ItemId::BossCore).name);
        if (d.shards > 0) Append(drops, GetItemInfo(ItemId::ElementalShard).name);
        if (d.tier == BossTier::Sub) Append(drops, GetItemInfo(ItemId::GuardianEmblem).name);
    }
    add("Drops", drops);
    return facts;
}

}  // namespace elymon
