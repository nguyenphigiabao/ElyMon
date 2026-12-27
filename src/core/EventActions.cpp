// Dynamic World Events, the session's side (2026-12-27): where an event may happen, what it does each frame, what it pays.
// No event hurts anyone or blocks the way. Design: docs/BESTIARY_WORLD_EVENTS_PLAN.md.
#include <algorithm>
#include <cmath>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "systems/CelestialVfx.h"
#include "systems/EventVfx.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

namespace {
constexpr Color kEventText{255, 226, 150, 255};
constexpr Color kEventQuiet{214, 218, 226, 255};
constexpr float kPickRange = 46.0f;

const char* Direction(Vector2 d) {
    static constexpr const char* kNames[8] = {"east", "south-east", "south", "south-west", "west", "north-west", "north", "north-east"};
    return kNames[(static_cast<int>(std::lround(std::atan2(d.y, d.x) / (kPi / 4.0f))) + 8) % 8];
}

int RegionOf(const World& world, Biome biome) {
    const BiomeAssignment& a = world.GetTerrain().Assignment();
    return static_cast<int>(std::find(a.begin(), a.end(), biome) - a.begin());
}

// Open dry land of the biome, for anything small that comes down or drifts there.
bool Open(const World& world, Biome biome, Vector2 p, float room) {
    const Terrain& t = world.GetTerrain();
    return t.Edge(p) > 300.0f && t.Water(p) < -20.0f && t.MoveFree(p) > room && t.BiomeWeight(p, biome) > 0.5f;
}
bool Kept(const std::vector<ClearCircle>& areas, Vector2 p) {  // the camp, landmarks, buildings
    return std::any_of(areas.begin(), areas.end(), [&](const ClearCircle& c) { return Distance(c.center, p) < c.radius; });
}
}  // namespace

Weather GameSession::EventSky() const {
    const WorldEvent& e = events_.Now();
    if (e.kind != WorldEventKind::ElementalStorm || (e.phase != EventPhase::Warning && e.phase != EventPhase::Active)) return Weather::Count;
    switch (e.biome) {
        case Biome::FrozenTundra: return Weather::Blizzard;
        case Biome::ShadowWoods: return Weather::Fog;
        case Biome::GoldenDunes: return Weather::HeatHaze;
        case Biome::AzureCoast: return Weather::HeavyRain;
        case Biome::InfernoHighlands: return Weather::Ashfall;
        default: return Weather::Thunderstorm;
    }
}

bool GameSession::FindEventSpot(const World& world, WorldEventKind kind, int tries, WorldEvent& out, float distance) {
    const WorldEventRules& rules = events_.Rules();
    const Vector2 me = player_.Position();
    out = WorldEvent{};
    out.kind = kind;
    out.biome = world.BiomeAt(me);
    if (kind == WorldEventKind::ElementalStorm) {  // the whole biome: it starts over the player's head
        out.at = me;
        return !world.GetTerrain().DeepSea(me);
    }
    const std::vector<ClearCircle> kept = world.ProtectedAreas();
    for (int i = 0; i < tries; ++i) {
        const float a = events_.Roll(0.0f, kTau);
        const Vector2 p = Add(me, Scale(FromAngle(a), distance > 0.0f ? events_.Roll(distance, distance * 1.7f) : events_.Roll(rules.nearest, rules.farthest)));
        if (!NpcSpotOk(world, out.biome, p, true, false)) continue;  // dry open land clear of camp, landmarks, buildings, lairs
        bool npc = false;
        for (int n = 0; n < kNpcCount; ++n) npc = npc || (quests_.Npc(n).placed && Distance(quests_.Npc(n).position, p) < 600.0f);
        if (npc) continue;
        out.at = p;
        if (kind == WorldEventKind::BeastMigration) {
            // Towards the player, but past them rather than over them.
            out.heading = a + kPi + (events_.Roll(0.0f, 1.0f) < 0.5f ? -1.0f : 1.0f) * events_.Roll(0.25f, 0.5f);
            return true;
        }
        if (kind == WorldEventKind::CrystalSurge) {
            for (const Vector2 q : celestials_.ClusterSpots(world, p, out.biome, rules.crystals)) out.pieces.push_back({q, EventPiece::State::Waiting, 0.0f, 0.0f});
            if (out.pieces.size() >= 3) return true;
            out.pieces.clear();
            continue;
        }
        // Meteors: spread over the area, never two on one spot.
        const float radius = events_.Def(kind).radius;
        float when = 2.0f;
        for (int k = 0; k < 40 * rules.meteors && static_cast<int>(out.pieces.size()) < rules.meteors; ++k) {
            const Vector2 q = Add(p, Scale(FromAngle(events_.Roll(0.0f, kTau)), radius * std::sqrt(events_.Roll(0.0f, 1.0f))));
            if (!Open(world, out.biome, q, 70.0f) || Kept(kept, q) ||
                std::any_of(out.pieces.begin(), out.pieces.end(), [&](const EventPiece& o) { return Distance(o.at, q) < 210.0f; })) continue;
            out.pieces.push_back({q, EventPiece::State::Waiting, when, events_.Roll(0.0f, 100.0f)});
            when = events_.Roll(rules.gapMin, rules.gapMax);
        }
        if (static_cast<int>(out.pieces.size()) == rules.meteors) return true;
        out.pieces.clear();
    }
    return false;
}

void GameSession::UpdateEvents(float dt, World& world) {
    if (!events_.Enabled()) return;
    if (shiftPhase_ == ShiftPhase::Shifting) events_.Finish();  // only a dev flag moves the land under an event
    WorldEventSystem::Gate gate;
    gate.free = !dead_ && !bosses_.Engaged() && shiftPhase_ != ShiftPhase::Shifting;
    gate.hold = bosses_.Engaged();
    if (events_.Now().Is(WorldEventKind::CrystalSurge, EventPhase::Active)) {  // nobody loses the event in the middle of its fight
        for (const Crystal& c : celestials_.Crystals()) {
            if (c.cluster != events_.Now().cluster || c.state != Crystal::State::Awakened || c.boss < 0) continue;
            gate.hold = gate.hold || bosses_.Bosses()[static_cast<std::size_t>(c.boss)].engaged;
        }
    }
    const bool still = quests_.HoldsShift() || rotationPaused_ || !config_.world.rotation.enabled;
    if (!still) gate.calm = shiftPhase_ == ShiftPhase::Calm ? shiftTimer_ - config_.world.rotation.warningSeconds : 0.0f;
    gate.level = player_.Level();
    const WorldEventSystem::Step step = events_.Update(dt, gate);
    if (step == WorldEventSystem::Step::None && !events_.Now().On()) return;

    const WorldEvent& now = events_.Now();
    const std::string name = now.On() ? events_.NowDef().name : "";
    switch (step) {
        case WorldEventSystem::Step::Choose: {
            // A few spots a frame: looking for room is slow work.
            WorldEvent found;
            if (FindEventSpot(world, events_.Due(), 3, found)) {
                eventSearch_ = 0;
                const Vector2 to = Sub(found.at, player_.Position());
                std::string text = events_.Def(found.kind).name + ": ";
                if (found.kind == WorldEventKind::ElementalStorm) text += std::string("it gathers over the ") + BiomeDisplayName(found.biome);
                else text += std::string(Direction(to)) + ", " + std::to_string(static_cast<int>(std::lround(Length(to) / 50.0f))) + " m";
                events_.Announce(std::move(found));
                notifications_.Push(text, kEventText, 6.0f);
                PlaySfx("event/start", player_.Position(), SoundPriority::Ui, 0.8f);
            } else if ((eventSearch_ += 3) >= 240) {
                eventSearch_ = 0;
                events_.Postpone();
            }
            return;
        }
        case WorldEventSystem::Step::Start: StartEvent(world); break;
        case WorldEventSystem::Step::End:
            if (!now.done) notifications_.Push(name + (now.kind == WorldEventKind::BeastMigration ? ": the herd has moved on." : " is over."), kEventQuiet, 3.5f);
            break;
        default: break;
    }
    if (now.phase == EventPhase::Warning) eventvfx::Omen(effects_, now, dt);
    if (now.phase == EventPhase::Active) {
        switch (now.kind) {
            case WorldEventKind::MeteorShower: UpdateMeteors(dt); break;
            case WorldEventKind::BeastMigration: UpdateHerd(dt, world); break;
            case WorldEventKind::ElementalStorm: UpdateStorm(dt, world); break;
            default: eventvfx::Pillar(effects_, now, dt); break;  // the crystals are the CelestialSystem's; RewardCelestial completes it
        }
    } else if (now.phase == EventPhase::Ending) {
        if (now.kind == WorldEventKind::CrystalSurge) celestials_.SpendCluster(now.cluster);
        if (now.kind == WorldEventKind::BeastMigration) wildlife_.EndHerd();
    }
}

void GameSession::StartEvent(World& world) {
    WorldEvent& e = events_.Now();
    const WorldEventRules& rules = events_.Rules();
    switch (e.kind) {
        case WorldEventKind::CrystalSurge: {
            std::vector<Vector2> spots;
            for (const EventPiece& p : e.pieces) {
                if (!Kept(world.ProtectedAreas(), p.at)) spots.push_back(p.at);  // built on since the warning
            }
            e.pieces.clear();
            if (spots.empty()) {
                events_.Finish();
                break;
            }
            e.cluster = celestials_.AddCluster(spots, e.biome, RegionOf(world, e.biome), player_.Level() >= rules.largeLevel);
            eventvfx::Rise(effects_, spots, e.biome);
            break;
        }
        case WorldEventKind::BeastMigration: {
            const auto& herds = rules.herds[static_cast<std::size_t>(e.biome)];
            if (herds.empty()) {
                events_.Finish();
                break;
            }
            const auto& h = herds[static_cast<std::size_t>(events_.Roll(0.0f, static_cast<float>(herds.size()) - 0.001f))];
            e.species = h.species;
            e.leader = events_.Roll(0.0f, 1.0f) < rules.leaderChance;
            wildlife_.StartHerd(world, h.species, static_cast<int>(events_.Roll(static_cast<float>(h.min), static_cast<float>(h.max) + 0.999f)), e.leader,
                                e.at, RegionOf(world, e.biome), units_);
            e.herd = wildlife_.HerdLeft(units_);
            break;
        }
        case WorldEventKind::ElementalStorm:
            for (int i = 0; i < rules.motes; ++i) {
                e.pieces.push_back({e.at, EventPiece::State::Waiting, 2.0f + 6.0f * static_cast<float>(i), 2.4f * static_cast<float>(i)});
            }
            break;
        default: break;
    }
}

void GameSession::RestoreEvent(World& world) {
    const WorldEvent& e = events_.Now();
    if (e.On() && !CheckCollisionPointRec(e.at, world.Bounds())) {  // another map: it does not fit any more
        events_.Finish();
        return;
    }
    if (e.Is(WorldEventKind::CrystalSurge, EventPhase::Active) &&
        std::none_of(celestials_.Crystals().begin(), celestials_.Crystals().end(),
                     [&](const Crystal& c) { return c.cluster == e.cluster && Distance(c.position, e.at) < 700.0f; })) {
        events_.Now().cluster = -1;  // the crystals of another cycle: its own are gone
        events_.Finish();
        return;
    }
    if (e.Is(WorldEventKind::BeastMigration, EventPhase::Active) && wildlife_.Enabled()) {
        wildlife_.StartHerd(world, e.species, e.herd, e.leader, e.at, RegionOf(world, e.biome), units_);
    }
}

void GameSession::EventReward(Vector2 at, int gold, int shards, int stone) {
    float y = at.y - 44.0f;
    auto line = [&](const std::string& text, Color color) {
        effects_.Text({at.x, y}, text, color, 22.0f, 1.8f);
        y -= 26.0f;
    };
    if (stone > 0) {
        GiveItem(ItemId::Stone, stone, at, false);
        line("+" + std::to_string(stone) + " Stone", Color{214, 214, 222, 255});
    }
    if (shards > 0) {
        GiveItem(ItemId::ElementalShard, shards, at, false);
        line("+" + std::to_string(shards) + " Elemental Shard" + (shards > 1 ? "s" : ""), Color{170, 220, 255, 255});
    }
    if (gold > 0) {
        player_.Items().gold += gold;
        line("+" + std::to_string(gold) + " Gold", Color{255, 214, 92, 255});
        PlaySfx("ui/coin", at, SoundPriority::Ui, 0.6f, 0.08f);
    }
}

void GameSession::CompleteEvent(const std::string& reward) {
    if (!events_.Complete()) return;
    notifications_.Push(events_.NowDef().name + " complete!" + (reward.empty() ? "" : "   " + reward), kEventText, 5.0f);
    PlaySfx("event/complete", player_.Position(), SoundPriority::Ui, 0.8f);
}

void GameSession::UpdateMeteors(float dt) {
    WorldEvent& e = events_.Now();
    const WorldEventRules& rules = events_.Rules();
    const Vector2 me = player_.Position();
    int coming = 0, taken = 0;
    for (const EventPiece& p : e.pieces) coming += p.state == EventPiece::State::Coming ? 1 : 0;
    bool earlier = false;  // each waits for the one before it
    for (std::size_t i = 0; i < e.pieces.size(); ++i) {
        EventPiece& p = e.pieces[i];
        const bool clear = Distance(p.at, me) > rules.meteorClear;
        switch (p.state) {
            case EventPiece::State::Waiting:
                if (!earlier) p.timer = std::max(0.0f, p.timer - dt);
                if (!earlier && coming == 0 && p.timer <= 0.0f && clear) {
                    p.state = EventPiece::State::Coming;
                    ++coming;
                }
                earlier = true;
                break;
            case EventPiece::State::Coming: {
                const float before = p.timer;
                if (!clear && p.timer < eventvfx::kGlowSeconds) break;  // nobody is ever under it
                p.timer += dt;
                if (before < eventvfx::kGlowSeconds && p.timer >= eventvfx::kGlowSeconds) effects_.Sound("event/meteor_fall", p.at, 5, 0.9f);
                if (p.timer < eventvfx::kGlowSeconds + eventvfx::kFallSeconds) {
                    eventvfx::Falling(effects_, p, dt);
                    break;
                }
                p.state = EventPiece::State::Here;
                p.timer = 0.0f;
                eventvfx::Impact(effects_, p.at, i + 1 == e.pieces.size(), Distance(p.at, me));
                break;
            }
            case EventPiece::State::Here:
                p.timer += dt;
                eventvfx::Smoulder(effects_, p.at, i + 1 == e.pieces.size(), dt);
                if (p.timer > 0.5f && Distance(p.at, me) < player_.Radius() + kPickRange) {
                    p.state = EventPiece::State::Taken;
                    const bool star = i + 1 == e.pieces.size();
                    eventvfx::Taken(effects_, p.at, star ? VfxRamp::Sunlight : VfxRamp::FoxFire);
                    if (star) EventReward(p.at, rules.starGold, rules.starShards, 0);
                    else EventReward(p.at, 0, events_.Roll(0.0f, 1.0f) < rules.shardChance ? 1 : 0, rules.stone);
                }
                break;
            case EventPiece::State::Taken: break;
        }
        taken += p.state == EventPiece::State::Taken ? 1 : 0;
    }
    e.progress = static_cast<float>(taken);
    if (e.progress >= events_.NowDef().goal) CompleteEvent("");
    if (taken == static_cast<int>(e.pieces.size())) events_.Finish();
}

void GameSession::UpdateHerd(float dt, const World& world) {
    WorldEvent& e = events_.Now();
    const WorldEventRules& rules = events_.Rules();
    const WildSpecies* s = wildlife_.Species(wildlife_.SpeciesIndex(e.species));
    e.herd = wildlife_.HerdLeft(units_, &e.leader);
    if (s == nullptr || e.herd == 0) {
        events_.Finish();
        return;
    }
    // Where to: straight on, bending away from water, the edge of its biome and the places people keep.
    auto open = [&](Vector2 p) { return Open(world, e.biome, p, 40.0f) && Distance(p, world.SpawnPoint()) > 1100.0f; };
    if ((herdTurn_ -= dt) <= 0.0f) {
        herdTurn_ = 0.5f;
        const std::vector<ClearCircle> kept = world.ProtectedAreas();
        auto clear = [&](Vector2 p) { return open(p) && !Kept(kept, p); };
        for (const float turn : {0.0f, 0.3f, -0.3f, 0.65f, -0.65f, 1.1f, -1.1f, 1.7f, -1.7f, 2.4f, -2.4f, kPi}) {
            const Vector2 way = FromAngle(e.heading + turn);
            if (!clear(Add(e.at, Scale(way, 160.0f))) || !clear(Add(e.at, Scale(way, 380.0f)))) continue;
            e.heading += Clamp(turn, -0.35f, 0.35f);
            if (std::fabs(turn) > 1.0f) e.heading += turn * 0.5f;  // a wall ahead: turn for good
            break;
        }
    }
    const Vector2 next = Add(e.at, Scale(FromAngle(e.heading), std::min(rules.pace, s->speed * 0.6f) * dt));
    if (open(next)) e.at = next;
    wildlife_.MoveHerd(e.at, units_);
    eventvfx::HerdDust(effects_, e, dt);
    if (e.done || Distance(player_.Position(), e.at) > events_.NowDef().radius) return;
    e.progress = std::min(e.progress + dt, events_.NowDef().goal);
    if (e.progress < events_.NowDef().goal) return;
    const int exp = std::max(1, static_cast<int>(std::lround(static_cast<float>(player_.ExperienceToNextLevel()) * rules.herdExp)));
    CompleteEvent("+" + std::to_string(rules.herdGold) + " Gold, +" + std::to_string(exp) + " EXP");
    EventReward(player_.Position(), rules.herdGold, 0, 0);
    const int tier = CurrentTier();
    if (const int gained = player_.AddExperience(exp); gained > 0) OnLevelsGained(gained, tier);
}

void GameSession::UpdateStorm(float dt, const World& world) {
    WorldEvent& e = events_.Now();
    const Vector2 me = player_.Position();
    const bool inside = world.GetTerrain().BiomeWeight(me, e.biome) > 0.5f;
    if (inside) {
        eventvfx::StormAir(effects_, e.biome, me, dt, eventAir_);
        if ((eventBolt_ -= dt) <= 0.0f) {
            eventBolt_ = events_.Roll(1.6f, 3.6f);
            const Vector2 p = Add(me, Scale(FromAngle(events_.Roll(0.0f, kTau)), events_.Roll(340.0f, 720.0f)));  // never on anyone
            if (Open(world, e.biome, p, 30.0f)) eventvfx::StormStrike(effects_, e.biome, p);
        }
    }
    int here = 0, taken = 0;
    for (const EventPiece& p : e.pieces) here += p.state == EventPiece::State::Here ? 1 : 0;
    for (EventPiece& p : e.pieces) {
        if (p.state == EventPiece::State::Waiting) {
            p.timer = std::max(0.0f, p.timer - dt);
            if (!inside || p.timer > 0.0f || here >= 3) continue;
            const Vector2 q = Add(me, Scale(FromAngle(events_.Roll(0.0f, kTau)), events_.Roll(300.0f, 560.0f)));
            if (!Open(world, e.biome, q, 40.0f)) continue;  // another spot next frame
            p.at = q;
            p.state = EventPiece::State::Here;
            p.timer = 0.0f;
            ++here;
        } else if (p.state == EventPiece::State::Here) {
            p.timer += dt;
            eventvfx::MoteTrail(effects_, p, e.biome, dt);
            if (Distance(p.Drift(), me) < player_.Radius() + kPickRange) {
                p.state = EventPiece::State::Taken;
                eventvfx::Taken(effects_, p.Drift(), celestialvfx::Ramp(e.biome));
            } else if (Distance(p.at, me) > 1300.0f) {  // left behind: it finds the player again
                p.state = EventPiece::State::Waiting;
                p.timer = 1.5f;
            }
        }
        taken += p.state == EventPiece::State::Taken ? 1 : 0;
    }
    e.progress = static_cast<float>(taken);
    if (e.progress < events_.NowDef().goal || e.done) return;
    const WorldEventRules& rules = events_.Rules();
    CompleteEvent("");
    EventReward(me, rules.stormGold, rules.stormShards, 0);
    events_.Finish();
}

void GameSession::DevStartEvent(WorldEventKind kind, bool warn, float distance, World& world) {
    events_.SetEnabled(true);
    WorldEvent found;
    for (int i = 0; i < 40; ++i) {
        if (!FindEventSpot(world, kind, 40, found, distance)) continue;
        events_.Announce(std::move(found));
        if (!warn) events_.Now().left = 0.01f;
        return;
    }
    TraceLog(LOG_WARNING, "EVENTS: no room for %s here", events_.Def(kind).id.c_str());
}

}  // namespace elymon
