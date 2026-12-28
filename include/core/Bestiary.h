#pragma once

#include <map>
#include <set>
#include <string>

#include <nlohmann/json_fwd.hpp>

namespace elymon {

struct PetData;
struct WildSpecies;
struct BossDef;

enum class BestiaryGroup { BasePets, MythicalPets, Wild, Bosses, Celestials };
// Hinted: a Mythical whose element the player has a pet of (how it is unlocked may be told, its name not yet).
// Mastered: owned, tamed or defeated.
enum class BestiaryState { Unknown, Hinted, Discovered, Mastered };

// One creature of the data files and what the player knows of it (GameSession::BestiaryEntries).
struct BestiaryEntry {
    BestiaryGroup group = BestiaryGroup::BasePets;
    BestiaryState state = BestiaryState::Unknown;
    int defeats = 0;                    // animals, bosses, Celestials
    const PetData* pet = nullptr;       // exactly one of the three is set
    const WildSpecies* wild = nullptr;
    const BossDef* boss = nullptr;
    bool Found() const { return state >= BestiaryState::Discovered; }
    const std::string& Id() const;
    std::string Name() const;           // "???" until found
    const std::string& Description() const;
    bool Matches(const std::string& query) const;  // search by name; an entry not found yet never matches
};

// Bestiary (2026-12-27, docs/BESTIARY_WORLD_EVENTS_PLAN.md): only what nothing else remembers. Owned pets, evolutions
// and boss defeats are already in the pet collection and the BossSystem.
class Bestiary {
public:
    bool Seen(const std::string& species) const { return wild_.count(species) > 0; }
    int Kills(const std::string& species) const;
    bool Met(const std::string& boss) const { return met_.count(boss) > 0; }
    void See(const std::string& species) { wild_.try_emplace(species, 0); }
    void AddKill(const std::string& species) { ++wild_[species]; }
    void Meet(const std::string& boss) { met_.insert(boss); }
    nlohmann::json Save() const;
    // False (nothing changed) when the data is damaged. Ids this version does not know are kept for the next save.
    bool Load(const nlohmann::json& data, std::string* error);

private:
    std::map<std::string, int> wild_;  // species seen -> defeated
    std::set<std::string> met_;        // bosses and Celestials
};

}  // namespace elymon
