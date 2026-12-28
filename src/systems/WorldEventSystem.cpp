// Dynamic World Events: the clock, the one event that is on, its save. Design: docs/BESTIARY_WORLD_EVENTS_PLAN.md.
#include "systems/WorldEventSystem.h"

#include <algorithm>
#include <cmath>

#include <nlohmann/json.hpp>

#include "core/GameFiles.h"

namespace elymon {

using json = nlohmann::json;
using namespace elymon::math;

namespace {
constexpr const char* kIds[kWorldEventCount] = {"meteor_shower", "crystal_surge", "beast_migration", "elemental_storm"};
constexpr const char* kBiomeKeys[] = {"verdant", "tundra", "shadow", "dunes", "coast", "inferno"};

int KindOf(const std::string& id) {
    for (int i = 0; i < kWorldEventCount; ++i) {
        if (id == kIds[i]) return i;
    }
    return -1;
}
}  // namespace

bool WorldEventSystem::Load(const std::string& path) {
    rules_ = WorldEventRules{};
    std::string text;
    if (!files::ReadText(path, text)) {
        TraceLog(LOG_WARNING, "EVENTS: cannot open %s, no world events", path.c_str());
        return false;
    }
    try {
        const json d = json::parse(text);
        WorldEventRules r;
        r.enabled = d.value("enabled", true);
        r.minLevel = d.value("minLevel", r.minLevel);
        r.first = d.value("first", r.first);
        r.restMin = d.value("restMin", r.restMin);
        r.restMax = std::max(r.restMin, d.value("restMax", r.restMax));
        r.kindRest = d.value("kindRest", r.kindRest);
        r.retry = d.value("retry", r.retry);
        r.warning = d.value("warning", r.warning);
        r.ending = d.value("ending", r.ending);
        r.nearest = d.value("nearest", r.nearest);
        r.farthest = std::max(r.nearest, d.value("farthest", r.farthest));
        for (int i = 0; i < kWorldEventCount; ++i) {
            const json& e = d.at("events").at(kIds[i]);
            WorldEventDef& def = r.defs[static_cast<std::size_t>(i)];
            def.id = kIds[i];
            def.name = e.at("name").get<std::string>();
            def.description = e.at("description").get<std::string>();
            def.goalText = e.at("goalText").get<std::string>();
            def.seconds = std::max(10.0f, e.at("seconds").get<float>());
            def.radius = e.at("radius").get<float>();
            def.goal = std::max(1.0f, e.at("goal").get<float>());
            const json& c = e.at("color");
            def.color = Color{c.at(0).get<unsigned char>(), c.at(1).get<unsigned char>(), c.at(2).get<unsigned char>(), 255};
        }
        const json &m = d.at("meteor"), &s = d.at("surge"), &h = d.at("migration"), &t = d.at("storm");
        r.meteors = std::clamp(m.value("count", r.meteors), 1, 30);
        r.gapMin = std::max(1.0f, m.value("gapMin", r.gapMin));
        r.gapMax = std::max(r.gapMin, m.value("gapMax", r.gapMax));
        r.meteorClear = m.value("clear", r.meteorClear);
        r.stone = m.value("stone", r.stone);
        r.shardChance = m.value("shardChance", r.shardChance);
        r.starShards = m.value("starShards", r.starShards);
        r.starGold = m.value("starGold", r.starGold);
        r.crystals = std::clamp(s.value("count", r.crystals), 3, 8);
        r.largeLevel = s.value("largeLevel", r.largeLevel);
        r.pace = h.value("pace", r.pace);
        r.leaderChance = h.value("leaderChance", r.leaderChance);
        r.herdGold = h.value("gold", r.herdGold);
        r.herdExp = h.value("exp", r.herdExp);
        for (std::size_t b = 0; b < r.herds.size(); ++b) {
            for (const json& e : h.at("herds").at(kBiomeKeys[b])) {
                r.herds[b].push_back({e.at(0).get<std::string>(), e.at(1).get<int>(), e.at(2).get<int>()});
            }
        }
        r.motes = std::clamp(t.value("count", r.motes), 1, 30);
        r.stormShards = t.value("shards", r.stormShards);
        r.stormGold = t.value("gold", r.stormGold);
        rules_ = std::move(r);
    } catch (const json::exception& e) {
        TraceLog(LOG_WARNING, "EVENTS: %s: %s", path.c_str(), e.what());
        return false;
    }
    return true;
}

void WorldEventSystem::Reset(std::uint32_t seed) {
    rng_.seed(seed);
    now_ = WorldEvent{};
    rest_ = rules_.first;
    cool_.fill(0.0f);
    done_.fill(-1);
    last_ = -1;
    due_ = WorldEventKind::Count;
}

WorldEventSystem::Step WorldEventSystem::Update(float dt, const Gate& gate) {
    if (!rules_.enabled) return Step::None;
    if (now_.On()) {
        now_.time += dt;
        if (gate.hold && now_.phase != EventPhase::Ending) return Step::None;  // it waits for the fight
        now_.left -= dt;
        if (now_.left > 0.0f) return Step::None;
        now_.time = 0.0f;
        if (now_.phase == EventPhase::Warning) {
            now_.phase = EventPhase::Active;
            now_.left = NowDef().seconds;
            return Step::Start;
        }
        if (now_.phase == EventPhase::Active) {
            now_.phase = EventPhase::Ending;
            now_.left = rules_.ending;
            for (EventPiece& p : now_.pieces) {  // nothing hangs half way down the sky
                if (p.state == EventPiece::State::Coming) p.state = EventPiece::State::Waiting;
            }
            return Step::End;
        }
        last_ = static_cast<int>(now_.kind);
        cool_[static_cast<std::size_t>(last_)] = rules_.kindRest;
        rest_ = Roll(rules_.restMin, rules_.restMax);
        now_ = WorldEvent{};
        return Step::Over;
    }
    rest_ = std::max(0.0f, rest_ - dt);
    for (float& c : cool_) c = std::max(0.0f, c - dt);
    if (rest_ > 0.0f || !gate.free || gate.level < rules_.minLevel) return Step::None;
    if (due_ == WorldEventKind::Count) {
        std::vector<int> ready;
        for (int i = 0; i < kWorldEventCount; ++i) {
            if (i != last_ && cool_[static_cast<std::size_t>(i)] <= 0.0f) ready.push_back(i);
        }
        if (ready.empty()) return Step::None;
        due_ = static_cast<WorldEventKind>(ready[std::uniform_int_distribution<std::size_t>(0, ready.size() - 1)(rng_)]);
    }
    // It has to be over before the land moves again.
    if (gate.calm <= rules_.warning + Def(due_).seconds + rules_.ending) return Step::None;
    return Step::Choose;
}

void WorldEventSystem::Announce(WorldEvent event) {
    now_ = std::move(event);
    now_.phase = EventPhase::Warning;
    now_.left = rules_.warning;
    now_.time = 0.0f;
    int& done = done_[static_cast<std::size_t>(now_.kind)];
    done = std::max(0, done);
    due_ = WorldEventKind::Count;
}

void WorldEventSystem::Postpone() {
    due_ = WorldEventKind::Count;
    rest_ = rules_.retry;
}

void WorldEventSystem::Finish() {
    if (now_.phase != EventPhase::Warning && now_.phase != EventPhase::Active) return;
    now_.phase = EventPhase::Ending;
    now_.left = rules_.ending;
    now_.time = 0.0f;
}

bool WorldEventSystem::Complete() {
    if (now_.phase != EventPhase::Active || now_.done) return false;
    now_.done = true;
    ++done_[static_cast<std::size_t>(now_.kind)];
    return true;
}

json WorldEventSystem::Save() const {
    json d = {{"next", rest_}, {"cool", json::object()}, {"done", json::object()}};
    if (last_ >= 0) d["last"] = kIds[last_];
    for (int i = 0; i < kWorldEventCount; ++i) {
        const std::size_t k = static_cast<std::size_t>(i);
        if (cool_[k] > 0.0f) d["cool"][kIds[i]] = cool_[k];
        if (done_[k] >= 0) d["done"][kIds[i]] = done_[k];
    }
    if (now_.On()) {
        json pieces = json::array();
        for (const EventPiece& p : now_.pieces) pieces.push_back({p.at.x, p.at.y, static_cast<int>(p.state), p.timer});
        d["active"] = {{"kind", kIds[static_cast<int>(now_.kind)]}, {"phase", static_cast<int>(now_.phase)}, {"left", now_.left},
                       {"x", now_.at.x}, {"y", now_.at.y}, {"heading", now_.heading}, {"biome", static_cast<int>(now_.biome)},
                       {"progress", now_.progress}, {"done", now_.done}, {"cluster", now_.cluster}, {"species", now_.species},
                       {"herd", now_.herd}, {"leader", now_.leader}, {"pieces", std::move(pieces)}};
    }
    return d;
}

bool WorldEventSystem::Load(const json& data, Vector2 moved) {
    // Everything is read into copies first. json::exception = wrong shape; the checks catch the rest.
    WorldEvent now;
    std::array<float, kWorldEventCount> cool{};
    std::array<int, kWorldEventCount> done{-1, -1, -1, -1};
    float rest = 0.0f;
    int last = -1;
    try {
        if (!data.at("cool").is_object() || !data.at("done").is_object()) return false;
        rest = Clamp(data.at("next").get<float>(), 0.0f, rules_.restMax);
        if (data.contains("last")) last = KindOf(data["last"].get<std::string>());
        for (const auto& [id, v] : data.at("cool").items()) {
            if (const int k = KindOf(id); k >= 0) cool[static_cast<std::size_t>(k)] = Clamp(v.get<float>(), 0.0f, rules_.kindRest);
        }
        for (const auto& [id, v] : data.at("done").items()) {
            if (const int k = KindOf(id); k >= 0) done[static_cast<std::size_t>(k)] = std::max(0, v.get<int>());
        }
        if (data.contains("active")) {
            const json& a = data["active"];
            const int kind = KindOf(a.at("kind").get<std::string>()), phase = a.at("phase").get<int>(), biome = a.at("biome").get<int>();
            if (kind < 0 || phase < 1 || phase > 3 || biome < 0 || biome >= static_cast<int>(Biome::Count)) return false;
            now.kind = static_cast<WorldEventKind>(kind);
            now.phase = static_cast<EventPhase>(phase);
            now.biome = static_cast<Biome>(biome);
            now.left = Clamp(a.at("left").get<float>(), 0.0f, std::max(rules_.warning, Def(now.kind).seconds));
            now.at = Add({a.at("x").get<float>(), a.at("y").get<float>()}, moved);
            now.heading = a.at("heading").get<float>();
            if (!std::isfinite(now.at.x + now.at.y + now.heading)) return false;
            now.progress = std::max(0.0f, a.at("progress").get<float>());
            now.done = a.at("done").get<bool>();
            now.cluster = a.at("cluster").get<int>();
            now.species = a.at("species").get<std::string>();
            now.herd = std::clamp(a.at("herd").get<int>(), 0, 12);
            now.leader = a.at("leader").get<bool>();
            if (a.at("pieces").size() > 30) return false;
            for (const json& p : a.at("pieces")) {
                EventPiece e;
                e.at = Add({p.at(0).get<float>(), p.at(1).get<float>()}, moved);
                const int state = p.at(2).get<int>();
                if (state < 0 || state > 3) return false;
                e.state = static_cast<EventPiece::State>(state);
                e.timer = std::max(0.0f, p.at(3).get<float>());
                e.seed = static_cast<float>(now.pieces.size()) * 2.4f;
                now.pieces.push_back(e);
            }
        }
    } catch (const json::exception&) {
        return false;
    }
    now_ = rules_.enabled ? std::move(now) : WorldEvent{};  // switched off: only the record is kept
    rest_ = rest;
    cool_ = cool;
    done_ = done;
    last_ = last;
    due_ = WorldEventKind::Count;
    return true;
}

}  // namespace elymon
