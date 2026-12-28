// Celestial Crystal System (2026-12-13): crystals per region and cycle, the 70 % roll, clusters and caps, the
// cleanup on a Biome Shift and the save. Design: docs/CELESTIAL_DESIGN.md.
#include "systems/CelestialSystem.h"

#include <algorithm>
#include <cmath>

#include <nlohmann/json.hpp>

#include "core/GameFiles.h"
#include "core/MathUtils.h"
#include "entities/Pet.h"
#include "entities/Player.h"
#include "systems/CelestialVfx.h"
#include "systems/EffectsSystem.h"
#include "world/Noise.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;
using json = nlohmann::json;

namespace {
const char* kBiomeKeys[6] = {"verdant", "glacial", "shadow", "solar", "tidal", "magma"};
const char* kTierKeys[3] = {"small", "large", "ancient"};

// Where a crystal may stand: the region shows `biome` fully, firm open land with room to fight round it, no solid
// prop, away from the camp, the training ground, landmarks, buildings, boss clearings and the sea lair.
bool Usable(const World& world, const std::vector<ClearCircle>& keepOut, Vector2 p, int region, float room) {
    const Terrain& t = world.GetTerrain();
    const Rectangle bounds = world.Bounds();
    if (p.x < bounds.x + room || p.y < bounds.y + room || p.x > bounds.x + bounds.width - room || p.y > bounds.y + bounds.height - room) return false;
    if (t.RegionWeight(p, region) < 0.92f) return false;
    if (t.Edge(p) < room + 120.0f || t.Water(p) > -room * 0.6f || t.MoveFree(p) < room * 0.6f) return false;
    for (const ClearCircle& c : keepOut) {
        if (Distance(p, c.center) < c.radius) return false;
    }
    // Room to fight: open ground all round.
    for (int i = 0; i < 8; ++i) {
        if (t.MoveFree(Add(p, Scale(FromAngle(kTau * static_cast<float>(i) / 8.0f), room))) < 40.0f) return false;
    }
    std::vector<int> near;
    world.QueryColliders(p, 130.0f, near);
    for (int id : near) {
        const WorldProp& prop = world.Props()[static_cast<std::size_t>(id)];
        if (prop.active && Distance(prop.position, p) < prop.colliderRadius + 90.0f) return false;
    }
    return true;
}

std::vector<ClearCircle> KeepOut(const World& world, const CrystalRules& rules) {
    const Terrain& terrain = world.GetTerrain();
    std::vector<ClearCircle> keepOut = world.ProtectedAreas();
    keepOut.push_back({world.SpawnPoint(), rules.campDistance});
    for (auto& k : keepOut) k.radius += rules.fightRoom;
    for (int r = 0; r < static_cast<int>(Biome::Count); ++r) {
        if (terrain.HasBossSite(r)) keepOut.push_back({terrain.BossSite(r), Terrain::kBossArenaClear + 500.0f});
    }
    if (terrain.HasSeaLair()) keepOut.push_back({terrain.SeaLair(), Terrain::kBossArenaClear + 500.0f});
    return keepOut;
}
}  // namespace

bool CelestialSystem::Load(const std::string& path) {
    enabled_ = false;
    std::string text;
    if (!files::ReadText(path, text)) return false;
    json root = json::parse(text, nullptr, false);
    if (root.is_discarded() || !root.contains("crystals")) return false;
    const json& c = root["crystals"];
    CrystalRules r;
    r.summonChance = c.value("summonChance", r.summonChance);
    if (c.contains("activateRange") && c["activateRange"].is_array()) {
        for (std::size_t i = 0; i < 3 && i < c["activateRange"].size(); ++i) r.activateRange[i] = c["activateRange"][i].get<float>();
    }
    r.chargeSeconds = c.value("chargeSeconds", r.chargeSeconds);
    if (c.contains("perRegion")) {
        const json& p = c["perRegion"];
        r.singles = p.value("singles", r.singles);
        r.clusters = p.value("clusters", r.clusters);
        r.large = p.value("large", r.large);
        r.ancientChance = p.value("ancientChance", r.ancientChance);
        r.ancientClusterChance = p.value("ancientClusterChance", r.ancientClusterChance);
    }
    if (c.contains("biomeScale")) {
        for (int i = 0; i < 6; ++i) r.biomeScale[static_cast<std::size_t>(i)] = c["biomeScale"].value(kBiomeKeys[i], 1.0f);
    }
    r.spacing = c.value("spacing", r.spacing);
    r.clusterSpread = c.value("clusterSpread", r.clusterSpread);
    r.campDistance = c.value("campDistance", r.campDistance);
    r.fightRoom = c.value("fightRoom", r.fightRoom);
    r.clusterCap = c.value("clusterCap", r.clusterCap);
    r.globalCap = c.value("globalCap", r.globalCap);
    if (c.contains("drops")) {
        for (int t = 0; t < 3; ++t) {
            if (!c["drops"].contains(kTierKeys[t])) continue;
            for (const auto& [key, v] : c["drops"][kTierKeys[t]].items()) {
                CrystalDrop d;
                d.item = ItemFromKey(key);
                if (d.item == ItemId::None || !v.is_array() || v.size() < 2) continue;
                d.min = v[0].get<int>();
                d.max = v[1].get<int>();
                d.chance = v.size() > 2 ? v[2].get<float>() : 1.0f;
                r.drops[static_cast<std::size_t>(t)].push_back(d);
            }
        }
    }
    rules_ = r;
    enabled_ = true;
    return true;
}

int CelestialSystem::DefFor(Biome biome, int tier) const {
    if (bosses_ == nullptr || bosses_->Database() == nullptr) return -1;
    const int b = std::clamp(static_cast<int>(biome), 0, 5);
    return bosses_->Database()->IndexOf(std::string("celestial_") + kBiomeKeys[b] + "_" + kTierKeys[std::clamp(tier, 0, 2)]);
}

int CelestialSystem::ExpFor(const BossDef& def, int level) {
    if (def.levelMax <= def.levelMin || def.expMax <= 0) return def.exp;
    const float t = Clamp(static_cast<float>(level - def.levelMin) / static_cast<float>(def.levelMax - def.levelMin), 0.0f, 1.0f);
    return static_cast<int>(std::lround(Lerp(static_cast<float>(def.expMin), static_cast<float>(def.expMax), t)));
}

void CelestialSystem::Generate(const World& world, int cycle) {
    crystals_.clear();
    cycle_ = cycle;
    if (!enabled_) return;
    const Terrain& terrain = world.GetTerrain();
    const BiomeAssignment& layout = terrain.Assignment();
    // A new scatter every cycle: the world seed mixed with the cycle number.
    const std::uint32_t seed = terrain.Seed() ^ (0x9E3779B1u * static_cast<std::uint32_t>(cycle + 1)) ^ 0xC3E57A11u;
    std::mt19937 rng(seed);
    auto roll = [&](float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng); };
    const std::vector<ClearCircle> keepOut = KeepOut(world, rules_);
    int clusterId = 0;
    for (int region = 0; region < static_cast<int>(Biome::Count); ++region) {
        const Biome biome = layout[static_cast<std::size_t>(region)];
        const float scale = rules_.biomeScale[static_cast<std::size_t>(biome)];
        const Rectangle box = terrain.RegionBounds(region);
        if (box.width <= 0.0f || box.height <= 0.0f) continue;
        std::vector<Vector2> taken;
        // Sparse stretches and richer ones: a low-frequency field decides how welcome a spot is.
        auto pick = [&](float spacing) -> bool {
            for (int attempt = 0; attempt < 400; ++attempt) {
                const Vector2 p{roll(box.x, box.x + box.width), roll(box.y, box.y + box.height)};
                const float field = noise::Value(seed + static_cast<std::uint32_t>(region) * 7919u, p.x / 6000.0f, p.y / 6000.0f);
                if (roll(0.0f, 1.0f) > 0.2f + 0.8f * field) continue;
                bool clear = true;
                for (const Vector2 q : taken) clear = clear && Distance(p, q) >= spacing;
                if (!clear || !Usable(world, keepOut, p, region, rules_.fightRoom)) continue;
                taken.push_back(p);
                return true;
            }
            return false;
        };
        auto place = [&](Vector2 p, int tier, int cluster) {
            Crystal c;
            c.position = p;
            c.biome = biome;
            c.tier = tier;
            c.cluster = cluster;
            c.region = region;
            c.seed = roll(0.0f, 100.0f);
            crystals_.push_back(c);
        };
        const int singles = std::max(1, static_cast<int>(std::lround(static_cast<float>(rules_.singles) * scale)));
        const int large = std::max(1, static_cast<int>(std::lround(static_cast<float>(rules_.large) * scale)));
        const int clusters = std::max(1, static_cast<int>(std::lround(static_cast<float>(rules_.clusters) * scale)));
        if (roll(0.0f, 1.0f) < rules_.ancientChance && pick(rules_.spacing * 1.5f)) place(taken.back(), 2, -1);
        for (int i = 0; i < large; ++i) {
            if (pick(rules_.spacing)) place(taken.back(), 1, -1);
        }
        for (int i = 0; i < singles; ++i) {
            if (pick(rules_.spacing)) place(taken.back(), 0, -1);
        }
        // Clusters: 3-4 crystals round a centre. Normal ones are mostly Small; an Ancient Cluster (very rare)
        // gathers Large crystals round an Ancient one.
        const int ancientCluster = roll(0.0f, 1.0f) < rules_.ancientClusterChance ? 0 : -1;
        for (int i = 0; i < clusters; ++i) {
            // The centre keeps spacing + spread from the rest, so the members keep the spacing too.
            if (!pick(std::max(rules_.spacing * 1.2f, rules_.spacing + rules_.clusterSpread))) continue;
            const Vector2 center = taken.back();
            const bool ancient = i == ancientCluster;
            const int count = ancient ? 4 : (roll(0.0f, 1.0f) < 0.5f ? 3 : 4);
            std::vector<Vector2> members;
            std::vector<int> tiers;
            for (int k = 0; k < count; ++k) {
                for (int attempt = 0; attempt < 30; ++attempt) {
                    const Vector2 p = k == 0 ? center
                                             : Add(center, Scale(FromAngle(roll(0.0f, kTau)), roll(rules_.clusterSpread * 0.45f, rules_.clusterSpread)));
                    bool clear = true;
                    for (const Vector2 q : members) clear = clear && Distance(p, q) >= 120.0f;
                    if (!clear || (k > 0 && !Usable(world, keepOut, p, region, 80.0f))) continue;
                    members.push_back(p);
                    tiers.push_back(ancient ? (k == 0 ? 2 : 1) : (k == 0 && roll(0.0f, 1.0f) < 0.3f ? 1 : 0));
                    break;
                }
            }
            if (members.size() < 3) continue;  // cramped spot (water, edge): no cluster here
            for (std::size_t k = 0; k < members.size(); ++k) place(members[k], tiers[k], clusterId);
            ++clusterId;
        }
    }
}

int CelestialSystem::AwakeIn(int cluster) const {
    if (cluster < 0) return 0;
    int n = 0;
    for (const Crystal& c : crystals_) {
        if (c.cluster == cluster && (c.state == Crystal::State::Awakened || (c.state == Crystal::State::Charging && c.summon))) ++n;
    }
    return n;
}

int CelestialSystem::Awake() const {
    int n = 0;
    for (const Crystal& c : crystals_) {
        if (c.state == Crystal::State::Awakened || (c.state == Crystal::State::Charging && c.summon)) ++n;
    }
    return n;
}

Vector2 CelestialSystem::RisePoint(const Crystal& c, const BossSystem::Context& ctx) const {
    // It steps out in front of its crystal, towards the player, never on top of anyone and never in water.
    const BossDef* d = bosses_->Def(DefFor(c.biome, c.tier));
    const float radius = d != nullptr ? d->radius : 40.0f;
    const Vector2 player = ctx.player->Position();
    const float base = std::atan2(player.y - c.position.y, player.x - c.position.x);
    const Terrain& t = ctx.world->GetTerrain();
    for (int i = 0; i < 12; ++i) {
        const float a = base + (i % 2 == 0 ? 1.0f : -1.0f) * 0.45f * static_cast<float>((i + 1) / 2);
        const Vector2 p = Add(c.position, Scale(FromAngle(a), radius + 70.0f));
        if (t.MoveFree(p) < radius) continue;
        if (Distance(p, player) < radius + ctx.player->Radius() + 90.0f) continue;
        if (ctx.pet != nullptr && Distance(p, ctx.pet->position) < radius + ctx.pet->Radius() + 40.0f) continue;
        return p;
    }
    return Add(c.position, Scale(FromAngle(base + kPi), radius + 70.0f));  // behind the crystal
}

void CelestialSystem::Wake(Crystal& c, int index, const BossSystem::Context& ctx, std::vector<Event>& events) {
    const int def = DefFor(c.biome, c.tier);
    const BossDef* d = bosses_->Def(def);
    if (d == nullptr) {
        c.state = Crystal::State::Spent;
        return;
    }
    const int level = forceLevel_ > 0 ? forceLevel_ : std::uniform_int_distribution<int>(d->levelMin, std::max(d->levelMin, d->levelMax))(rng_);
    const Vector2 at = RisePoint(c, ctx);
    const int slot = bosses_->SpawnCelestial(def, level, index, at, ctx.player->Position(), *ctx.units);
    if (slot < 0) {
        c.state = Crystal::State::Spent;
        return;
    }
    c.state = Crystal::State::Awakened;
    c.timer = 0.0f;
    c.rise = at;
    c.level = level;
    c.boss = slot;
    c.bossUnit = bosses_->Bosses()[static_cast<std::size_t>(slot)].unit;
    celestialvfx::Awaken(*ctx.effects, c.position, 40.0f + 25.0f * static_cast<float>(c.tier), c.biome);
    events.push_back({Event::Kind::Awakened, index, def, level});
}

std::vector<CelestialSystem::Event> CelestialSystem::Update(float dt, const BossSystem::Context& ctx) {
    std::vector<Event> events;
    if (!Enabled() || ctx.player == nullptr) return events;
    const Vector2 player = ctx.player->Position();
    for (std::size_t i = 0; i < crystals_.size(); ++i) {
        Crystal& c = crystals_[i];
        c.timer += dt;
        c.glint += dt;
        switch (c.state) {
            case Crystal::State::Dormant: {
                if (ctx.playerProtected || ctx.player->IsDead() || (c.fresh && c.timer < kGrowSeconds)) break;
                if (Distance(player, c.position) > rules_.activateRange[static_cast<std::size_t>(c.tier)]) break;
                // Caps: a cluster or the world already full of awake Celestials keeps this one asleep for now.
                if (bosses_->CelestialCount() >= rules_.globalCap || Awake() >= rules_.globalCap) break;
                if (c.cluster >= 0 && AwakeIn(c.cluster) >= rules_.clusterCap) break;
                c.summon = forceRoll_ >= 0 ? forceRoll_ == 1 : std::uniform_real_distribution<float>(0.0f, 1.0f)(rng_) < rules_.summonChance;
                c.state = Crystal::State::Charging;
                c.timer = 0.0f;
                ctx.effects->Sound(celestialvfx::Sfx(c.biome).charge, c.position, 4, 0.9f * celestialvfx::Sfx(c.biome).level);
                ctx.effects->Shake(0.05f + 0.05f * static_cast<float>(c.tier));
                break;
            }
            case Crystal::State::Charging:
                if (std::fmod(c.timer, 0.1f) < dt) celestialvfx::Charge(*ctx.effects, c.position, 30.0f + 20.0f * static_cast<float>(c.tier), c.biome);
                if (c.timer < rules_.chargeSeconds) break;
                if (c.summon) {
                    Wake(c, static_cast<int>(i), ctx, events);
                } else {
                    c.state = Crystal::State::Spent;
                    c.timer = 0.0f;
                    celestialvfx::Fizzle(*ctx.effects, c.position, 30.0f + 20.0f * static_cast<float>(c.tier), c.biome);
                    events.push_back({Event::Kind::Fizzled, static_cast<int>(i), -1, 0});
                }
                break;
            case Crystal::State::Awakened: {
                // Its Celestial left without dying here (dissolved, removed): the crystal stays broken.
                const auto& list = bosses_->Bosses();
                const bool alive = c.boss >= 0 && c.boss < static_cast<int>(list.size()) && list[static_cast<std::size_t>(c.boss)].unit == c.bossUnit &&
                                   list[static_cast<std::size_t>(c.boss)].def >= 0;
                if (!alive) {
                    c.state = Crystal::State::Defeated;
                    c.boss = c.bossUnit = -1;
                }
                break;
            }
            default: break;
        }
    }
    return events;
}

int CelestialSystem::OnBossDeath(int unit) {
    for (Crystal& c : crystals_) {
        if (c.state != Crystal::State::Awakened || c.bossUnit != unit) continue;
        int level = 0;
        if (c.boss >= 0 && c.boss < static_cast<int>(bosses_->Bosses().size())) level = bosses_->Bosses()[static_cast<std::size_t>(c.boss)].level;
        c.state = Crystal::State::Defeated;
        c.timer = 0.0f;
        c.boss = c.bossUnit = -1;
        return std::max(1, level);
    }
    return 0;
}

void CelestialSystem::OnShiftEnd(const World& world, int cycle, const BossSystem::Context& ctx) {
    if (bosses_ != nullptr) {
        for (int slot = 0; slot < static_cast<int>(bosses_->Bosses().size()); ++slot) {
            const Boss& b = bosses_->Bosses()[static_cast<std::size_t>(slot)];
            const BossDef* d = bosses_->DefOf(b);
            if (d == nullptr || d->tier != BossTier::Celestial || b.state == BossState::Dying) continue;
            bosses_->DissolveCelestial(slot, ctx);
        }
    }
    for (const Crystal& c : crystals_) {
        if (ctx.effects != nullptr && ctx.player != nullptr && Distance(c.position, ctx.player->Position()) < 2400.0f) {
            celestialvfx::Dissolve(*ctx.effects, c.position, 30.0f + 20.0f * static_cast<float>(c.tier), c.biome);
        }
    }
    Generate(world, cycle);
}

int CelestialSystem::DevPlace(Vector2 at, Biome biome, int tier, int cluster) {
    Crystal c;
    c.position = at;
    c.biome = biome;
    c.tier = std::clamp(tier, 0, 2);
    c.cluster = cluster;
    c.seed = static_cast<float>(crystals_.size()) * 13.7f;
    crystals_.push_back(c);
    return static_cast<int>(crystals_.size()) - 1;
}

std::vector<Vector2> CelestialSystem::ClusterSpots(const World& world, Vector2 at, Biome biome, int count) {
    std::vector<Vector2> spots;
    const BiomeAssignment& layout = world.GetTerrain().Assignment();
    const auto shows = std::find(layout.begin(), layout.end(), biome);
    if (!enabled_ || shows == layout.end()) return spots;
    const int region = static_cast<int>(shows - layout.begin());
    const std::vector<ClearCircle> keepOut = KeepOut(world, rules_);
    if (!Usable(world, keepOut, at, region, rules_.fightRoom)) return spots;
    for (const Crystal& c : crystals_) {
        if (Distance(c.position, at) < rules_.spacing * 0.6f) return spots;  // a cluster of its own
    }
    auto roll = [&](float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng_); };
    spots.push_back(at);
    for (int attempt = 0; attempt < 60 && static_cast<int>(spots.size()) < count; ++attempt) {
        const Vector2 p = Add(at, Scale(FromAngle(roll(0.0f, kTau)), roll(rules_.clusterSpread * 0.45f, rules_.clusterSpread)));
        if (std::any_of(spots.begin(), spots.end(), [&](Vector2 q) { return Distance(p, q) < 150.0f; })) continue;
        if (Usable(world, keepOut, p, region, 80.0f)) spots.push_back(p);
    }
    return spots;
}

int CelestialSystem::AddCluster(const std::vector<Vector2>& spots, Biome biome, int region, bool large) {
    int id = 0;
    for (const Crystal& c : crystals_) id = std::max(id, c.cluster + 1);
    for (std::size_t i = 0; i < spots.size(); ++i) {
        Crystal& c = crystals_[static_cast<std::size_t>(DevPlace(spots[i], biome, large && i == 0 ? 1 : 0, id))];
        c.region = region;
        c.fresh = true;
        c.timer = -0.35f * static_cast<float>(i);
    }
    return id;
}

void CelestialSystem::SpendCluster(int cluster) {
    for (Crystal& c : crystals_) {
        if (cluster < 0 || c.cluster != cluster || c.state != Crystal::State::Dormant) continue;
        c.state = Crystal::State::Spent;
        c.timer = 0.0f;
    }
}

std::vector<CelestialSystem::Saved> CelestialSystem::Save() const {
    std::vector<Saved> out;
    out.reserve(crystals_.size());
    for (const Crystal& c : crystals_) {
        Saved s;
        s.position = c.position;
        s.biome = static_cast<int>(c.biome);
        s.tier = c.tier;
        s.cluster = c.cluster;
        s.region = c.region;
        s.state = static_cast<int>(c.state);
        s.summon = c.summon;
        s.level = c.level;
        out.push_back(s);
    }
    return out;
}

void CelestialSystem::Restore(int cycle, const std::vector<Saved>& saved, const BossSystem::Context& ctx) {
    crystals_.clear();
    cycle_ = cycle;
    if (bosses_ != nullptr && ctx.units != nullptr && ctx.effects != nullptr) {
        for (int slot = 0; slot < static_cast<int>(bosses_->Bosses().size()); ++slot) {
            const BossDef* d = bosses_->DefOf(bosses_->Bosses()[static_cast<std::size_t>(slot)]);
            if (d != nullptr && d->tier == BossTier::Celestial) bosses_->DissolveCelestial(slot, ctx);
        }
    }
    for (const Saved& s : saved) {
        Crystal c;
        c.position = s.position;
        c.biome = static_cast<Biome>(std::clamp(s.biome, 0, 5));
        c.tier = std::clamp(s.tier, 0, 2);
        c.cluster = s.cluster;
        c.region = s.region;
        c.state = static_cast<Crystal::State>(std::clamp(s.state, 0, static_cast<int>(Crystal::State::Defeated)));
        c.summon = s.summon;
        c.level = s.level;
        c.seed = static_cast<float>(crystals_.size()) * 13.7f;
        crystals_.push_back(c);
    }
    // Rolls already made stay made: a glowing crystal resolves now, an awake Celestial stands again by its crystal.
    for (std::size_t i = 0; i < crystals_.size(); ++i) {
        Crystal& c = crystals_[i];
        if (c.state == Crystal::State::Charging) c.state = c.summon ? Crystal::State::Awakened : Crystal::State::Spent;
        if (c.state != Crystal::State::Awakened) continue;
        if (bosses_ == nullptr || ctx.units == nullptr || ctx.player == nullptr || ctx.world == nullptr) {
            c.state = Crystal::State::Defeated;
            continue;
        }
        const int def = DefFor(c.biome, c.tier);
        const BossDef* d = bosses_->Def(def);
        const int slot = d != nullptr ? bosses_->SpawnCelestial(def, std::clamp(c.level, d->levelMin, std::max(d->levelMin, d->levelMax)), static_cast<int>(i), RisePoint(c, ctx), c.position, *ctx.units) : -1;
        if (slot < 0) {
            c.state = Crystal::State::Defeated;
            continue;
        }
        c.boss = slot;
        c.bossUnit = bosses_->Bosses()[static_cast<std::size_t>(slot)].unit;
        c.timer = 99.0f;  // it broke long ago: no burst on loading
    }
}

}  // namespace elymon
