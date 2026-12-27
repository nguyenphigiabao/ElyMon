#pragma once

#include <array>
#include <cstdint>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json_fwd.hpp>

#include "core/MathUtils.h"
#include "raylib.h"
#include "world/Biome.h"

namespace elymon {

// Dynamic World Events (2026-12-27, docs/BESTIARY_WORLD_EVENTS_PLAN.md): the clock, which event is on and how far the
// player got, and the save. It knows nothing of the map: GameSession finds the place and moves the pieces
// (src/core/EventActions.cpp), render/EventRenderer draws them.
enum class WorldEventKind : int { MeteorShower, CrystalSurge, BeastMigration, ElementalStorm, Count };
constexpr int kWorldEventCount = static_cast<int>(WorldEventKind::Count);
enum class EventPhase : int { Idle, Warning, Active, Ending };

// A meteor and the core it leaves, a planned crystal, a Storm Mote.
struct EventPiece {
    enum class State : int { Waiting, Coming, Here, Taken };
    Vector2 at{0.0f, 0.0f};
    State state = State::Waiting;
    float timer = 0.0f;  // Waiting: seconds left; otherwise seconds in this state
    float seed = 0.0f;
    Vector2 Drift() const {  // a mote wanders round its spot
        return {at.x + 34.0f * std::cos(timer * 0.8f + seed), at.y + 22.0f * std::sin(timer * 1.1f + seed * 1.7f)};
    }
};

struct WorldEvent {
    WorldEventKind kind = WorldEventKind::MeteorShower;
    EventPhase phase = EventPhase::Idle;
    float left = 0.0f;            // seconds left of this phase
    float time = 0.0f;            // seconds in this phase (drawing)
    Vector2 at{0.0f, 0.0f};       // the middle: meteors, crystals, the herd now; where a storm began
    float heading = 0.0f;         // the herd's way (radians)
    Biome biome = Biome::VerdantForest;
    float progress = 0.0f;        // cores, motes, Celestials, or seconds beside the herd
    bool done = false;            // completed and paid (once)
    int cluster = -1;             // Surge: its crystals in the CelestialSystem
    std::string species;          // Migration
    int herd = 0;                 // animals still walking
    bool leader = false;          // one of them is the rare golden one
    std::vector<EventPiece> pieces;
    bool On() const { return phase != EventPhase::Idle; }
    bool Is(WorldEventKind k, EventPhase p) const { return kind == k && phase == p; }
};

struct WorldEventDef {
    std::string id, name, description, goalText;  // goalText: "cores", "motes"...
    float seconds = 150.0f;
    float radius = 700.0f;
    float goal = 1.0f;
    Color color{255, 255, 255, 255};
};

struct WorldEventRules {
    bool enabled = false;  // until data/world_events.json is loaded
    int minLevel = 5;
    float first = 360.0f, restMin = 480.0f, restMax = 840.0f, kindRest = 1500.0f, retry = 60.0f;
    float warning = 30.0f, ending = 4.0f;
    float nearest = 900.0f, farthest = 1800.0f;  // how far from the player it happens
    std::array<WorldEventDef, kWorldEventCount> defs;
    // Meteor Shower
    int meteors = 8, stone = 4, starShards = 1, starGold = 25;
    float gapMin = 3.0f, gapMax = 6.0f, meteorClear = 260.0f, shardChance = 0.2f;
    // Crystal Surge
    int crystals = 4, largeLevel = 25;
    // Migration
    float pace = 45.0f, leaderChance = 0.25f, herdExp = 0.05f;
    int herdGold = 40;
    struct Herd { std::string species; int min = 6, max = 8; };
    std::array<std::vector<Herd>, static_cast<std::size_t>(Biome::Count)> herds;
    // Elemental Storm
    int motes = 8, stormShards = 2, stormGold = 25;
};

class WorldEventSystem {
public:
    enum class Step { None, Choose, Start, End, Over };
    struct Gate {
        bool free = true;      // the player is alive, in no boss fight, the land is still
        bool hold = false;     // a boss fight: a running event waits for it
        float calm = 1.0e9f;   // seconds until the land shifts
        int level = 1;
    };

    bool Load(const std::string& path);  // data/world_events.json; false = off
    bool Enabled() const { return rules_.enabled; }
    void SetEnabled(bool on) { rules_.enabled = on; }  // tests
    const WorldEventRules& Rules() const { return rules_; }
    const WorldEventDef& Def(WorldEventKind kind) const { return rules_.defs[static_cast<std::size_t>(kind)]; }

    void Reset(std::uint32_t seed);
    // Choose is answered every update until Announce or Postpone; the others once.
    Step Update(float dt, const Gate& gate);
    WorldEventKind Due() const { return due_; }  // what Choose asks for
    void Announce(WorldEvent event);             // Idle -> Warning
    void Postpone();                             // no place for it: later
    void Finish();                               // over before its time (everything taken, the land moved)
    bool Complete();                             // true the first time only: the caller pays then

    const WorldEvent& Now() const { return now_; }
    WorldEvent& Now() { return now_; }
    const WorldEventDef& NowDef() const { return Def(now_.kind); }
    bool Seen(WorldEventKind kind) const { return done_[static_cast<std::size_t>(kind)] >= 0; }
    int Done(WorldEventKind kind) const { return std::max(0, done_[static_cast<std::size_t>(kind)]); }
    float Rest() const { return rest_; }
    void DevRest(float seconds) { rest_ = seconds; }
    float Roll(float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng_); }

    nlohmann::json Save() const;
    // False (nothing changed) when the data is damaged. Positions move by `moved` (a save from another map size).
    bool Load(const nlohmann::json& data, Vector2 moved);

private:
    WorldEventRules rules_;
    WorldEvent now_;
    float rest_ = 360.0f;
    std::array<float, kWorldEventCount> cool_{};
    std::array<int, kWorldEventCount> done_{-1, -1, -1, -1};  // -1 never seen, else times completed
    int last_ = -1;
    WorldEventKind due_ = WorldEventKind::Count;  // Count = nothing picked yet
    std::mt19937 rng_{20261227u};
};

}  // namespace elymon
