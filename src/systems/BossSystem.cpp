// Phase 4G: the shared half of the boss system - spawning, telegraphed strikes, shots, ground patches,
// damage to the player / pet / buildings, weak points, helper units. Brains: src/systems/*Bosses.cpp.
#include "systems/BossSystem.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "entities/Pet.h"
#include "entities/Player.h"
#include "systems/BossBrain.h"
#include "systems/CelestialVfx.h"
#include "systems/BossVfx.h"
#include "systems/EffectsSystem.h"
#include "world/CollisionSystem.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

namespace {
constexpr Color kHurtText{255, 110, 100, 255};
constexpr Color kSporeGlow{196, 120, 255, 255};
constexpr Color kFrostText{170, 228, 255, 255};
constexpr Color kStunText{255, 214, 120, 255};
constexpr Color kRegenText{110, 236, 214, 255};

float AngleDiff(float a, float b) {
    float d = std::fmod(a - b + kPi, kTau);
    if (d < 0.0f) d += kTau;
    return d - kPi;
}

// Generous to the player: only part of the target's body has to be outside.
bool Inside(const BossStrike& s, Vector2 p, float targetRadius) {
    const float soft = targetRadius * 0.6f;
    const Vector2 d = Sub(p, s.position);
    const float dist = Length(d);
    switch (s.shape) {
        case StrikeShape::Circle: return dist < s.radius + soft;
        case StrikeShape::Ring: return dist < s.radius + soft && dist > s.inner - soft;
        case StrikeShape::Cone: {
            if (dist > s.radius + soft || dist < s.inner - soft) return false;
            const float slack = dist > 1.0f ? std::atan2(soft, dist) : kPi;
            return std::fabs(AngleDiff(std::atan2(d.y, d.x), s.angle)) < s.spread * 0.5f + slack;
        }
        case StrikeShape::Lane: {
            const Vector2 f = FromAngle(s.angle);
            const float along = Dot(d, f);
            const float side = std::fabs(d.x * -f.y + d.y * f.x);
            return along > -soft && along < s.length + soft && side < s.half + soft;
        }
    }
    return false;
}
}  // namespace

const char* BossStateName(BossState state) {
    switch (state) {
        case BossState::Idle: return "Idle";
        case BossState::Emerge: return "Emerge";
        case BossState::Hunt: return "Hunt";
        case BossState::Windup: return "Windup";
        case BossState::Act: return "Act";
        case BossState::Recover: return "Recover";
        case BossState::Stagger: return "Stagger";
        case BossState::Return: return "Return";
        case BossState::Dying: return "Dying";
    }
    return "?";
}

const BossDef* BossSystem::Def(int index) const {
    if (db_ == nullptr || index < 0 || index >= static_cast<int>(db_->Bosses().size())) return nullptr;
    return &db_->Bosses()[static_cast<std::size_t>(index)];
}

Boss* BossSystem::Find(int def) {
    for (Boss& b : bosses_) {
        if (b.def == def) return &b;
    }
    return nullptr;
}

const Boss* BossSystem::ActiveBoss() const {
    const Boss* best = nullptr;
    for (const Boss& b : bosses_) {
        const BossDef* d = DefOf(b);
        if (d == nullptr || (!b.engaged && b.state != BossState::Dying)) continue;
        if (d->tier == BossTier::Celestial && !d->Elite()) continue;  // ordinary Celestials carry their own bar
        const BossDef* bd = best != nullptr ? DefOf(*best) : nullptr;
        if (best == nullptr || d->tier == BossTier::Main || (bd->tier == BossTier::Celestial && d->tier == BossTier::Sub)) best = &b;
    }
    return best;
}

int BossSystem::OwnerOf(int unit) const {
    if (unit < 0) return -1;
    for (const Boss& b : bosses_) {
        if (b.def < 0) continue;
        if (b.unit == unit || std::find(b.nodes.begin(), b.nodes.end(), unit) != b.nodes.end()) return b.unit;
        for (const BossMinion& m : b.minions)
            if (m.unit == unit) return b.unit;
    }
    return -1;
}

bool BossSystem::Engaged() const {
    // Ordinary Celestials never hold the biome rotation; an Ancient one in a fight does, like a Sub Boss.
    return std::any_of(bosses_.begin(), bosses_.end(), [this](const Boss& b) {
        const BossDef* d = DefOf(b);
        return b.engaged && d != nullptr && (d->tier != BossTier::Celestial || d->Elite());
    });
}

bool BossSystem::MainActive() const {
    for (const Boss& b : bosses_) {
        const BossDef* d = DefOf(b);
        if (d != nullptr && d->tier == BossTier::Main) return true;
    }
    return false;
}

ItemId BossSystem::SummonItem(const BossDef& def) { return def.summonItem; }

void BossSystem::Reset(UnitSystem* units) {
    if (units != nullptr) {
        for (Boss& b : bosses_) Remove(b, *units);
    }
    bosses_.clear();
    strikes_.clear();
    shots_.clear();
    patches_.clear();
    pending_.clear();
    pushPlayer_ = pushPet_ = {0.0f, 0.0f};
    const std::size_t n = db_ != nullptr ? db_->Bosses().size() : 0;
    respawn_.assign(n, 0.0f);
    defeats_.assign(n, 0);
}

void BossSystem::Restore(int def, float respawn, int defeats) {
    if (def < 0 || def >= static_cast<int>(respawn_.size())) return;
    respawn_[static_cast<std::size_t>(def)] = std::max(0.0f, respawn);
    defeats_[static_cast<std::size_t>(def)] = std::max(0, defeats);
}

// ---------------------------------------------------------------------------------------------
// Spawning
// ---------------------------------------------------------------------------------------------
bool BossSystem::Shrine(const World& world, Biome biome, Vector2& out) const {
    const Terrain& t = world.GetTerrain();
    for (int r = 0; r < kRegionCount; ++r) {
        if (t.Assignment()[static_cast<std::size_t>(r)] != biome || !t.HasBossSite(r)) continue;
        out = t.BossSite(r);
        return true;
    }
    return false;
}

int BossSystem::ShrineNear(const World& world, Vector2 at) const {
    if (!Enabled()) return -1;
    for (std::size_t i = 0; i < db_->Bosses().size(); ++i) {
        const BossDef& d = db_->Bosses()[i];
        Vector2 p;
        if (d.tier != BossTier::Main || !Shrine(world, d.biome, p)) continue;
        if (Distance(p, at) < db_->Rules().offerRange) return static_cast<int>(i);
    }
    return -1;
}

bool BossSystem::Lair(const World& world, int def, Vector2& out) const {
    const BossDef* d = Def(def);
    if (d == nullptr) return false;
    const Terrain& t = world.GetTerrain();
    int region = -1;
    for (int r = 0; r < kRegionCount; ++r) {
        if (t.Assignment()[static_cast<std::size_t>(r)] == d->biome) region = r;
    }
    if (region < 0) return false;
    if (d->aquatic) {  // a sea creature: its lair is out in the open water (Terrain::BuildSeaSites)
        if (!t.HasSeaLair()) return false;
        out = t.SeaLair();
        return true;
    }
    const Rectangle b = t.RegionBounds(region);
    // A different but reproducible place after every defeat.
    std::mt19937 rng(t.Seed() * 31u + static_cast<std::uint32_t>(region * 97 + def * 13) +
                     static_cast<std::uint32_t>(Defeats(def)) * 7919u);
    std::uniform_real_distribution<float> ux(b.x, b.x + b.width), uy(b.y, b.y + b.height);
    for (int attempt = 0; attempt < 600; ++attempt) {
        const float relax = attempt < 300 ? 1.0f : 0.6f;
        const Vector2 p{ux(rng), uy(rng)};
        if (t.RegionWeight(p, region) < 0.85f || t.Edge(p) < 500.0f * relax) continue;
        if (t.Free(p) < 300.0f * relax) continue;
        if (Distance(p, world.SpawnPoint()) < db_->Rules().subCampDistance * relax) continue;
        if (world.HasTrainingGround() && Distance(p, world.TrainingCenter()) < 1200.0f) continue;
        if (t.HasBossSite(region) && Distance(p, t.BossSite(region)) < 1300.0f * relax) continue;
        if (Distance(p, t.RegionLandmark(region)) < 800.0f * relax) continue;
        if (std::any_of(lairAvoid_.begin(), lairAvoid_.end(), [&](Vector2 n) { return Distance(p, n) < lairAvoidRadius_; })) continue;
        out = p;
        return true;
    }
    return false;
}

Vector2 BossSystem::NodeOffset(int node) {
    // Treant: left shoulder, right shoulder, back.
    static constexpr Vector2 kNodes[3] = {{-0.30f, -0.62f}, {-0.30f, 0.62f}, {-0.62f, 0.0f}};
    return kNodes[static_cast<std::size_t>(std::clamp(node, 0, 2))];
}

int BossSystem::Spawn(int def, Vector2 at, UnitSystem& units, bool engaged) {
    const BossDef* d = Def(def);
    if (d == nullptr) return -1;
    if (d->tier != BossTier::Celestial) {
        if (Boss* old = Find(def)) Remove(*old, units);
    }
    Unit u;
    u.kind = UnitKind::Boss;
    u.species = def;
    u.isBoss = true;
    u.position = u.home = at;
    u.radius = d->radius;
    u.aquatic = d->aquatic;
    u.hp = u.maxHp = d->hp;
    u.defense = d->defense;
    u.moveSpeed = d->speed;
    u.facing = kPi * 0.5f;
    Boss b;
    b.def = def;
    b.unit = units.AddUnit(u);
    b.home = at;
    b.cooldowns.assign(d->moves.size(), 0.0f);
    b.engaged = engaged;
    b.state = engaged ? BossState::Hunt : BossState::Idle;
    int slot = -1;
    for (std::size_t i = 0; i < bosses_.size() && slot < 0; ++i) {
        if (bosses_[i].def < 0) slot = static_cast<int>(i);
    }
    if (slot < 0) {
        slot = static_cast<int>(bosses_.size());
        bosses_.push_back(b);
    } else {
        bosses_[static_cast<std::size_t>(slot)] = b;
    }
    PlaceNodes(bosses_[static_cast<std::size_t>(slot)], units, d->nodes > 0);
    return slot;
}

bool BossSystem::Summon(int def, const Context& ctx) {
    const BossDef* d = Def(def);
    Vector2 at;
    if (d == nullptr || MainActive() || !Shrine(*ctx.world, d->biome, at)) return false;
    const int slot = Spawn(def, at, *ctx.units, true);
    if (slot < 0) return false;
    Boss& b = bosses_[static_cast<std::size_t>(slot)];
    SetState(b, BossState::Emerge, 3.4f);
    Unit* u = ctx.units->Get(b.unit);
    const Vector2 to = Sub(ctx.player->Position(), at);
    u->facing = std::atan2(to.y, to.x);
    u->damageTaken = 0.0f;
    ctx.effects->Sound(d->biome == Biome::GoldenDunes ? "boss/solar_horn" : d->biome == Biome::FrozenTundra ? "boss/frost_awaken" : d->biome == Biome::ShadowWoods ? "boss/fungal_awaken" : d->biome == Biome::AzureCoast ? "boss/tide_awaken" : d->biome == Biome::InfernoHighlands ? "boss/inferno_awaken" : "boss/awaken",
                       at, 5, 1.0f);
    pending_.push_back({Event::Kind::Engaged, def, 0});
    return true;
}

void BossSystem::PlaceNodes(Boss& b, UnitSystem& units, bool create) {
    const BossDef* d = DefOf(b);
    const Unit* body = units.Get(b.unit);
    if (d == nullptr || body == nullptr) return;
    const Vector2 center = body->position;
    const float facing = body->facing;
    const bool ring = d->nodeRing > 0.0f;  // nests round the arena: they stay where they grew
    if (create) {
        const float base = Rand(0.0f, kTau);
        for (int id : b.nodes) {
            if (Unit* old = units.Get(id)) {
                old->alive = false;
                old->slotFree = true;
            }
        }
        b.nodes.clear();
        b.nodesBroken = 0;
        for (int i = 0; i < d->nodes; ++i) {
            Unit n;
            n.kind = UnitKind::BossPart;
            n.species = b.def;
            n.ownerUnit = b.unit;
            n.isBoss = true;
            n.radius = d->artRadius * 0.24f;
            n.hp = n.maxHp = d->nodeHp;
            n.defense = d->defense * 0.5f;
            n.position = n.home = center;
            if (ring) {
                // Evenly round the arena from a random start (the brain nudges them off water).
                const float a = base + kTau * static_cast<float>(i) / static_cast<float>(d->nodes);
                n.position = n.home = Add(b.home, Scale(FromAngle(a), ArenaRadius() * d->nodeRing));
                n.radius = 58.0f;
            }
            b.nodes.push_back(units.AddUnit(n));
        }
        b.regrow = 0.0f;
    }
    if (ring) {
        for (int id : b.nodes) {
            if (Unit* n = units.Get(id)) n->damageTaken = b.state == BossState::Emerge ? 0.0f : 1.0f;
        }
        return;
    }
    for (std::size_t i = 0; i < b.nodes.size(); ++i) {
        Unit* n = units.Get(b.nodes[i]);
        if (n == nullptr || !n->alive) continue;
        n->position = Add(center, Scale(Rotate(NodeOffset(static_cast<int>(i)), facing + b.pose.lean), d->artRadius));
        n->home = n->position;
        n->facing = facing;
        n->damageTaken = b.state == BossState::Emerge ? 0.0f : b.airborne ? d->airborneTaken : 1.0f;
    }
}

void BossSystem::Remove(Boss& b, UnitSystem& units) {
    if (b.def < 0) return;
    auto drop = [&](int id) {
        Unit* u = units.Get(id);
        if (u == nullptr || (u->kind != UnitKind::Boss && u->kind != UnitKind::BossPart)) return;
        u->alive = false;
        u->slotFree = true;
    };
    drop(b.unit);
    for (int id : b.nodes) drop(id);
    for (const BossMinion& m : b.minions) drop(m.unit);
    const int slot = static_cast<int>(&b - bosses_.data());
    CancelStrikes(slot);
    b = Boss{};
}

void BossSystem::UpdateSpawns(float dt, const Context& ctx) {
    for (std::size_t i = 0; i < db_->Bosses().size(); ++i) {
        const BossDef& d = db_->Bosses()[i];
        if (d.tier != BossTier::Sub || Find(static_cast<int>(i)) != nullptr) continue;
        respawn_[i] = std::max(0.0f, respawn_[i] - dt);
        if (respawn_[i] > 0.0f) continue;
        Vector2 at;
        if (ctx.world->GetTerrain().Shifting() || !Lair(*ctx.world, static_cast<int>(i), at) ||
            Distance(at, ctx.player->Position()) < db_->Rules().subSpawnDistance) {
            respawn_[i] = 5.0f;  // try again in a moment
            continue;
        }
        Spawn(static_cast<int>(i), at, *ctx.units);
    }
}

// ---------------------------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------------------------
void BossSystem::SetState(Boss& b, BossState state, float length) {
    b.state = state;
    b.stateTime = 0.0f;
    b.stateLength = length;
}

BossSystem::Report BossSystem::Update(float dt, const Context& ctx) {
    Report report;
    if (!Enabled() || dt <= 0.0f) return report;
    UpdateSpawns(dt, ctx);
    for (std::size_t i = 0; i < bosses_.size(); ++i) {
        if (bosses_[i].def >= 0) UpdateBoss(bosses_[i], static_cast<int>(i), dt, ctx, report);
    }
    UpdateStrikes(dt, ctx, report);
    UpdateShots(dt, ctx, report);
    UpdatePatches(dt, ctx, report);
    UpdateAfflictions(dt, ctx);
    // Knockback on the player and pet (they have no velocity of their own to push).
    auto slide = [&](Vector2& push, auto&& apply) {
        if (LengthSq(push) < 4.0f) return;
        apply(Scale(push, dt));
        push = Scale(push, std::exp(-6.5f * dt));
    };
    slide(pushPlayer_, [&](Vector2 d) {
        Vector2 p = Add(ctx.player->Position(), d);
        ctx.collision->ResolveCircle(*ctx.world, p, ctx.player->Radius(), 4, CollisionSystem::Mode::Walker);
        ctx.player->SetPosition(p);
    });
    if (ctx.pet != nullptr) {
        slide(pushPet_, [&](Vector2 d) {
            ctx.pet->position = Add(ctx.pet->position, d);
            ctx.collision->ResolveCircle(*ctx.world, ctx.pet->position, ctx.pet->Radius(), 4, CollisionSystem::Mode::Walker);
        });
    }
    report.events.insert(report.events.end(), pending_.begin(), pending_.end());
    pending_.clear();
    return report;
}

void BossSystem::UpdateBoss(Boss& b, int slot, float dt, const Context& ctx, Report& report) {
    const BossDef& d = *DefOf(b);
    Unit* u = ctx.units->Get(b.unit);
    if (u == nullptr) {
        b = Boss{};
        return;
    }
    u->animTime += dt;
    b.stateTime += dt;
    b.regrow += dt;
    for (BossMinion& m : b.minions) m.age += dt;
    if (b.state == BossState::Dying) {
        BossBrain::Pose(*this, b, dt, ctx);
        BossBrain::Dying(*this, b, dt, ctx);
        if (b.stateTime >= b.stateLength) Remove(b, *ctx.units);
        return;
    }
    if (!u->alive) return;  // OnDeath follows this frame
    for (float& c : b.cooldowns) c = std::max(0.0f, c - dt);
    b.moveLag = std::max(0.0f, b.moveLag - dt);
    Regenerate(b, dt, ctx);
    u = ctx.units->Get(b.unit);
    // Enrage shield (Thorn Colossus): every new phase hardens an amber armour that soaks damage until broken.
    if (d.enrageShield > 0.0f && b.phase > b.shieldPhase) {
        b.shieldPhase = b.phase;
        u->status.Apply(StatusType::Shield, StatusEffects::Rules().maxDuration, u->maxHp * d.enrageShield);
        b.shielded = true;
        bossvfx::AmberFlash(*ctx.effects, u->position, u->radius * 1.3f, 26);
        ctx.effects->Text({u->position.x, u->position.y - u->radius - 40.0f}, "AMBER ARMOR!", Color{255, 200, 90, 255}, 30.0f, 1.6f);
        ctx.effects->Sound("boss/amber_resonance", u->position, 5, 1.0f);
    }
    if (b.shielded) {
        const float left = u->status.ShieldAmount();
        if (left > 0.5f) {
            u->status.Apply(StatusType::Shield, StatusEffects::Rules().maxDuration, left);  // holds until broken
        } else {
            // Broken: the amber shatters and the giant reels for a moment.
            b.shielded = false;
            bossvfx::AmberFlash(*ctx.effects, u->position, u->radius * 1.5f, 34);
            bossvfx::Splinters(*ctx.effects, u->position, 22, 420.0f);
            ctx.effects->Text({u->position.x, u->position.y - u->radius - 40.0f}, "ARMOR BROKEN!", Color{255, 236, 170, 255}, 32.0f, 1.6f);
            ctx.effects->Sound("boss/amber_shatter", u->position, 5, 1.0f);
            ctx.effects->Shake(0.35f);
            if (b.state != BossState::Dying && b.state != BossState::Stagger) {
                CancelStrikes(slot);
                b.burrowed = b.airborne = false;
                SetState(b, BossState::Stagger, 2.0f);
            }
        }
    }
    if (b.exposed > 0.0f) {
        b.exposed = std::max(0.0f, b.exposed - dt);
        if (b.exposed <= 0.0f && d.nodes > 0) {
            // The bark closes over the heart and the resin swells again.
            PlaceNodes(b, *ctx.units, true);
            SetState(b, BossState::Recover, 0.8f);
            ctx.effects->Sound(d.roarSound.c_str(), u->position, 5, 0.8f);
        } else if (b.exposed <= 0.0f && b.state == BossState::Stagger) {
            b.stateLength = std::min(b.stateLength, b.stateTime);  // the opening ends with the timer
        }
        u = ctx.units->Get(b.unit);  // new nodes may move the unit array
    }
    const bool nodesUp = !b.nodes.empty() && b.nodesBroken < static_cast<int>(b.nodes.size());
    u->damageTaken = b.state == BossState::Emerge    ? 0.0f
                     : b.airborne || b.burrowed      ? d.airborneTaken
                     : b.state == BossState::Return  ? 0.25f
                     : b.exposed > 0.0f              ? d.exposedBonus
                     : b.state == BossState::Stagger ? 1.3f
                     : nodesUp || d.severs > 0       ? 1.0f - d.armor   // Kraken: under water until it surfaces
                     : d.scaleArmor > 0.0f           ? 1.0f - d.scaleArmor  // Infernal Dragon: scales while the core is shut
                                                     : 1.0f;
    // Hard crowd control holds the boss still and its wind-up with it (StatusRules cut it by 70 %).
    if (!u->status.CanAct()) {
        b.stateTime -= dt;
        for (BossStrike& s : strikes_) {
            if (s.boss == slot && s.bound && !s.fired) s.delay += dt;
        }
    } else {
        BossBrain::Think(*this, b, slot, dt, ctx, report);
        if (b.def < 0) return;
    }
    u = ctx.units->Get(b.unit);
    BossBrain::Pose(*this, b, dt, ctx);
    PlaceNodes(b, *ctx.units, false);

    // Nobody stands inside a giant: the body gently pushes the player and the pet aside.
    if ((b.state == BossState::Emerge && b.stateTime < 1.2f) || b.airborne || b.burrowed) return;
    const float core = u->radius * 0.86f;
    const Vector2 center = u->position;
    const float facing = u->facing;
    auto shove = [&](Vector2 p, float r) {
        const Vector2 away = Sub(p, center);
        const float dist = Length(away);
        const float want = core + r;
        if (dist >= want) return p;
        const Vector2 n = dist > 1.0f ? Scale(away, 1.0f / dist) : FromAngle(facing);
        return Add(p, Scale(n, std::min(want - dist, 520.0f * dt)));
    };
    Vector2 p = shove(ctx.player->Position(), ctx.player->Radius());
    if (p.x != ctx.player->Position().x || p.y != ctx.player->Position().y) {
        ctx.collision->ResolveCircle(*ctx.world, p, ctx.player->Radius(), 4, CollisionSystem::Mode::Walker);
        ctx.player->SetPosition(p);
    }
    if (ctx.pet != nullptr && !ctx.pet->IsKnockedOut() && !ctx.pet->dashing) {
        ctx.pet->position = shove(ctx.pet->position, ctx.pet->Radius() * 0.6f);
    }
}

// ---------------------------------------------------------------------------------------------
// Attacks
// ---------------------------------------------------------------------------------------------
bool BossSystem::HitPlayer(const BossDef& def, Vector2 from, float damage, float push, float root, const Context& ctx,
                           Report& report) {
    Player& player = *ctx.player;
    if (ctx.playerProtected || player.IsDead() || damage <= 0.0f) return false;
    EffectsSystem& fx = *ctx.effects;
    const float shieldBefore = player.Status().ShieldAmount();
    const float taken = player.TakeDamage(damage, true, true);  // boss and Celestial blows are elemental
    const float absorbed = shieldBefore - player.Status().ShieldAmount();
    const Vector2 p{player.Position().x, player.Position().y - 44.0f};
    if (absorbed > 0.5f) fx.Text(p, "-" + std::to_string(static_cast<int>(absorbed + 0.5f)) + " Shield", StatusColor(StatusType::Shield), 18.0f, 0.8f);
    if (taken > 0.0f) {
        fx.Text(p, "-" + std::to_string(static_cast<int>(taken + 0.5f)), kHurtText, 28.0f, 1.0f);
        fx.Shake(Clamp(damage / 160.0f, 0.1f, 0.45f));
        report.killer = def.name;
    }
    if (push > 0.0f) pushPlayer_ = Add(pushPlayer_, Scale(Normalize(Sub(player.Position(), from)), push));
    if (root > 0.0f) player.Status().Apply(StatusType::Root, root, 1.0f);
    bossvfx::Splinters(fx, player.Position(), 5, 220.0f);
    fx.Sound("boss/hit", player.Position(), 4, 0.9f, 0.05f);
    return true;
}

bool BossSystem::HitPet(Vector2 from, float damage, float push, float root, const Context& ctx) {
    if (ctx.pet == nullptr || ctx.pet->IsKnockedOut() || damage <= 0.0f) return false;
    EffectsSystem& fx = *ctx.effects;
    Pet& pet = *ctx.pet;
    const float shieldBefore = pet.status.ShieldAmount();
    const float taken = pet.TakeDamage(damage);
    const float absorbed = shieldBefore - pet.status.ShieldAmount();
    const Vector2 p{pet.position.x, pet.position.y - 40.0f};
    if (absorbed > 0.5f) fx.Text(p, "-" + std::to_string(static_cast<int>(absorbed + 0.5f)) + " Shield", StatusColor(StatusType::Shield), 18.0f, 0.8f);
    if (taken > 0.0f) fx.Text(p, "-" + std::to_string(static_cast<int>(taken + 0.5f)), kHurtText, 22.0f, 0.8f);
    if (push > 0.0f) pushPet_ = Add(pushPet_, Scale(Normalize(Sub(pet.position, from)), push));
    if (root > 0.0f && !pet.IsKnockedOut()) pet.status.Apply(StatusType::Root, root, 1.0f);
    fx.Sound("wild/hit", pet.position, 3, 0.8f, 0.05f);
    return true;
}

void BossSystem::HitBuildings(Vector2 at, float radius, float damage, const Context& ctx) {
    for (Building& b : ctx.world->Buildings()) {
        if (b.hp <= 0 || Distance(b.position, at) > radius + ctx.world->BuildingSpecOf(b.kind).radius) continue;
        b.hp -= damage;
        ctx.effects->Text(b.position, "-" + std::to_string(static_cast<int>(damage)), ORANGE);
        bossvfx::Splinters(*ctx.effects, b.position, 6, 240.0f);
    }
}

void BossSystem::CancelStrikes(int slot) {
    for (BossStrike& s : strikes_) {
        if (s.boss == slot && s.bound && !s.fired) s.live = false;
    }
}

void BossSystem::AddPatch(int slot, Vector2 at, float radius, const char* kind) {
    const BossDef* d = slot >= 0 && slot < static_cast<int>(bosses_.size()) ? DefOf(bosses_[static_cast<std::size_t>(slot)]) : nullptr;
    if (d == nullptr) return;
    BossPatch::Look look = BossPatch::Look::Bramble;
    const BossMove* m = nullptr;
    if (kind != nullptr) {  // Shadow Woods: "gloom" (Duskweaver's dark spots) or "cloud" (spores); Coast: "ink_pool"
        m = d->Move(kind);
        const std::string k = kind;
        look = k == "gloom" ? BossPatch::Look::Gloom : k == "ink_pool" ? BossPatch::Look::Ink : k == "lava" ? BossPatch::Look::Lava : BossPatch::Look::Spores;
    } else if ((m = d->Move("bramble")) == nullptr && (m = d->Move("frost")) != nullptr) {
        look = BossPatch::Look::Frost;
    }
    if (m == nullptr) return;
    // Ice, gloom and spores do not stack into one deadly carpet: a new one close to an old one refreshes it.
    for (BossPatch& old : patches_) {
        if (look != BossPatch::Look::Bramble && old.look == look && old.boss == slot && Distance(old.position, at) < radius * 0.7f) {
            old.age = std::min(old.age, 0.3f);
            return;
        }
    }
    BossPatch p;
    p.look = look;
    p.position = at;
    p.radius = radius;
    p.life = m->duration;
    p.damage = m->damage;
    p.slow = m->slow;
    p.poison = m->poison;
    p.frost = m->frost;
    p.burn = m->burn;
    p.rotation = Rand(0.0f, kTau);
    p.boss = slot;
    patches_.push_back(p);
}

namespace {
// Golden Dunes impacts (presentation only): each attack throws its own kind of sand, stone or light.
void FireDunesStrike(const BossStrike& s, EffectsSystem& fx) {
    const Vector2 f = FromAngle(s.angle);
    const Vector2 n{-f.y, f.x};
    const char* sound = "boss/plate_chip";
    float shake = 0.18f;
    switch (s.look) {
        case StrikeLook::SandBreak:
            if (s.shape == StrikeShape::Cone) {  // Pincer: the claws meet, sand is shoved out to both sides
                const Vector2 bite = Add(s.position, Scale(f, s.radius * 0.62f));
                for (float side : {-1.0f, 1.0f}) {
                    const Vector2 edge = Add(bite, Scale(n, side * s.radius * 0.22f));
                    bossvfx::SandSpray(fx, edge, s.angle + side * 1.25f, 0.7f, 16, 430.0f);
                }
                bossvfx::SandSpray(fx, bite, s.angle, 0.5f, 10, 360.0f);
                bossvfx::RockChips(fx, bite, 5, 300.0f, s.angle, 1.4f);
                bossvfx::Dust(fx, bite, 40.0f, 6);
            } else if (s.part == 60) {  // Thorn Colossus rush: the ploughed sand under its feet
                bossvfx::SandSpray(fx, s.position, s.angle + kPi * 0.5f, 0.7f, 6, 340.0f);
                bossvfx::SandSpray(fx, s.position, s.angle - kPi * 0.5f, 0.7f, 6, 340.0f);
                bossvfx::RockChips(fx, s.position, 4, 280.0f, s.angle, 1.6f);
                bossvfx::Dust(fx, s.position, s.radius * 0.5f, 3);
                sound = "boss/sand_rattle";
                shake = 0.1f;
            } else if (s.part >= 50 && s.part < 60) {  // Sandscar sting: a jab punches into the sand
                bossvfx::SandBurst(fx, s.position, s.radius * 0.4f, 20, 380.0f);
                bossvfx::AmberFlash(fx, s.position, s.radius * 0.6f, 6);
                bossvfx::SandRing(fx, s.position, s.radius * 0.2f, s.radius * 1.1f, 14.0f, Color{240, 206, 148, 255}, 0.3f);
                bossvfx::RockChips(fx, s.position, 6, 300.0f);
                shake = 0.2f;
            } else {  // Burrow: the scorpion bursts out, throwing sand and stone all round
                bossvfx::SandBurst(fx, s.position, s.radius * 0.6f, 44, 470.0f);
                bossvfx::Dust(fx, s.position, s.radius * 0.6f, 14);
                bossvfx::DustSettle(fx, s.position, s.radius * 0.8f, 8);
                bossvfx::SandRing(fx, s.position, s.radius * 0.3f, s.radius * 1.15f, 22.0f, Color{240, 206, 148, 255}, 0.42f);
                VfxDecal crater;
                crater.sprite = VfxSprite::EarthCracks;
                crater.position = s.position;
                crater.size = s.radius * 0.9f;
                crater.rotation = s.seed;
                crater.color = Color{112, 76, 46, 255};
                crater.alpha = 0.65f;
                crater.life = crater.maxLife = 2.2f;
                fx.Decal(crater);
                shake = 0.35f;
            }
            break;
        case StrikeLook::SandLane:  // Surge: the travelling ridge breaks along the whole lane at once
            for (int i = 0; i < 9; ++i) {
                const float t = (static_cast<float>(i) + 0.5f) / 9.0f;
                const Vector2 at = Add(s.position, Scale(f, s.length * t));
                bossvfx::SandSpray(fx, at, s.angle - kPi * 0.5f, 0.6f, 4, 300.0f);
                bossvfx::SandSpray(fx, at, s.angle + kPi * 0.5f, 0.6f, 4, 300.0f);
                bossvfx::SandSpray(fx, at, s.angle, 0.3f, 3, 380.0f);
            }
            bossvfx::RockChips(fx, Add(s.position, Scale(f, s.length)), 6, 320.0f, s.angle, 1.2f);
            bossvfx::DustSettle(fx, Add(s.position, Scale(f, s.length * 0.5f)), s.half, 5);
            sound = "boss/dune_gust";
            shake = 0.2f;
            break;
        case StrikeLook::Sandstorm: {  // Sandstorm: long streams racing down the lane, a near and a far layer
            VfxSpec far;
            far.sprite = VfxSprite::Dust;
            far.layer = VfxLayer::Under;
            far.color0 = Color{246, 214, 156, 255};
            far.color1 = Color{226, 186, 124, 255};
            far.color2 = Color{200, 160, 110, 255};
            far.alpha0 = 0.55f;
            far.alpha1 = 0.4f;
            far.sizeMin = 18.0f;
            far.sizeMax = 30.0f;
            far.sizeEnd = 1.8f;
            far.speedMin = 380.0f;
            far.speedMax = 620.0f;
            far.direction = s.angle;
            far.spread = 0.08f;
            far.lifeMin = 0.45f;
            far.lifeMax = 0.75f;
            far.drag = 1.4f;
            far.spawnRadius = s.half * 0.7f;
            VfxSpec near = far;
            near.sprite = VfxSprite::Spark;
            near.layer = VfxLayer::Over;
            near.color0 = Color{255, 240, 196, 255};
            near.alpha0 = 0.9f;
            near.alpha1 = 0.75f;
            near.sizeMin = 3.0f;
            near.sizeMax = 6.0f;
            near.sizeEnd = 1.0f;
            near.speedMin = 700.0f;
            near.speedMax = 1000.0f;
            near.alignToVelocity = true;
            near.stretch = 0.03f;
            near.lifeMin = 0.25f;
            near.lifeMax = 0.45f;
            for (int i = 0; i < 8; ++i) {
                const Vector2 at = Add(s.position, Scale(f, s.length * static_cast<float>(i) / 8.0f));
                fx.Emit(far, at, 2);
                fx.Emit(near, at, 3);
            }
            sound = "boss/dune_gust";
            shake = 0.15f;
            break;
        }
        case StrikeLook::AmberRing:
        case StrikeLook::Awakening: {  // the band lights up: a wave of amber, crystals cracking out of the sand
            const bool big = s.look == StrikeLook::Awakening;
            const float mid = (s.radius + s.inner) * 0.5f;
            const int n = std::max(8, static_cast<int>(mid * kTau / (big ? 150.0f : 110.0f)));
            for (int i = 0; i < n; ++i) {
                const float a = s.seed + kTau * static_cast<float>(i) / static_cast<float>(n);
                const Vector2 at = Add(s.position, Scale(FromAngle(a), mid));
                if (i % 2 == 0) bossvfx::AmberFlash(fx, at, big ? 34.0f : 26.0f, 3);
                bossvfx::SandSpray(fx, at, a, 0.7f, 3, 260.0f);
                if (big && i % 3 == 0) bossvfx::RockChips(fx, at, 2, 260.0f, a, 1.0f);
            }
            bossvfx::SandRing(fx, s.position, s.inner, s.radius, big ? 26.0f : 20.0f, Color{255, 214, 140, 255}, 0.36f);
            VfxShockwave glow;
            glow.position = s.position;
            glow.radiusStart = s.inner;
            glow.radiusEnd = s.radius;
            glow.thickness = big ? 18.0f : 14.0f;
            glow.color = Color{255, 176, 64, 255};
            glow.alpha = big ? 0.3f : 0.38f;
            glow.blend = VfxBlend::Additive;
            glow.life = glow.maxLife = 0.34f;
            fx.Shockwave(glow);
            sound = "boss/amber_resonance";
            shake = big ? 0.32f : 0.2f;
            break;
        }
        case StrikeLook::ThornBloom:  // spines punch up and needles fly
            bossvfx::Thorns(fx, s.position, s.radius, 10);
            bossvfx::RockChips(fx, s.position, 5, 260.0f);
            bossvfx::Dust(fx, s.position, s.radius * 0.5f, 7);
            sound = "boss/thorn_snap";
            break;
        case StrikeLook::SolarHammer:
            if (s.shape == StrikeShape::Cone) {  // Sun Hammer: one centred blow, a shock ring and flying rock
                const Vector2 at = Add(s.position, Scale(f, s.radius * 0.6f));
                bossvfx::SandRing(fx, at, 30.0f, s.radius * 0.75f, 30.0f, Color{246, 214, 160, 255}, 0.45f);
                bossvfx::AmberFlash(fx, at, 60.0f, 8);
                bossvfx::RockChips(fx, at, 18, 520.0f);
                bossvfx::SandSpray(fx, at, s.angle, s.spread, 22, 520.0f);
                bossvfx::Dust(fx, at, 90.0f, 16);
                bossvfx::DustSettle(fx, at, 110.0f, 10);
                VfxDecal crack;
                crack.sprite = VfxSprite::EarthCracks;
                crack.position = at;
                crack.size = s.radius * 0.6f;
                crack.rotation = s.seed;
                crack.color = Color{96, 62, 38, 255};
                crack.alpha = 0.8f;
                crack.life = crack.maxLife = 2.8f;
                fx.Decal(crack);
                shake = 0.55f;
            } else {  // Ancient Quake: a sandstone slab heaves up
                bossvfx::RockChips(fx, s.position, 9, 340.0f, -kPi * 0.5f, 2.6f);
                bossvfx::Dust(fx, s.position, s.radius * 0.6f, 9);
                bossvfx::DustSettle(fx, s.position, s.radius * 0.6f, 4);
                bossvfx::SandRing(fx, s.position, s.radius * 0.3f, s.radius * 1.05f, 18.0f, Color{232, 196, 140, 255}, 0.32f);
                shake = 0.28f;
            }
            sound = "boss/solar_impact";
            break;
        default: break;
    }
    const Vector2 at = s.shape == StrikeShape::Lane ? Add(s.position, Scale(f, s.length * 0.5f)) : s.position;
    fx.Sound(sound, at, 4, 0.92f, 0.18f);
    fx.Shake(shake);
}
}  // namespace

void BossSystem::FireStrike(BossStrike& s, const Context& ctx, Report& report) {
    s.fired = true;
    EffectsSystem& fx = *ctx.effects;
    switch (s.look) {
        case StrikeLook::SandBreak:
        case StrikeLook::SandLane:
        case StrikeLook::Sandstorm:
        case StrikeLook::AmberRing:
        case StrikeLook::Awakening:
        case StrikeLook::ThornBloom:
        case StrikeLook::SolarHammer:
            FireDunesStrike(s, fx);
            break;
        case StrikeLook::TideWing:
        case StrikeLook::TideWave:
        case StrikeLook::Undertow:
        case StrikeLook::Breach:
        case StrikeLook::Ripple:
        case StrikeLook::TentacleSlam:
        case StrikeLook::TentacleSweep:
        case StrikeLook::InkSplash:
        case StrikeLook::Whirlpool:
        case StrikeLook::Geyser:
        case StrikeLook::Tsunami:
            bossvfx::CoastImpact(fx, s);
            break;
        case StrikeLook::MoltenBite:
        case StrikeLook::CoalImpact:
        case StrikeLook::MagmaLane:
        case StrikeLook::LavaErupt:
        case StrikeLook::HeatWave:
        case StrikeLook::DragonClaw:
        case StrikeLook::FireBreath:
        case StrikeLook::TailSweep:
        case StrikeLook::WingGust:
        case StrikeLook::Meteor:
        case StrikeLook::LavaFlood:
        case StrikeLook::SkyCrash:
            bossvfx::InfernoImpact(fx, s);
            break;
        case StrikeLook::Slam:
            bossvfx::Slam(fx, s.position, s.radius);
            fx.Sound("boss/slam", s.position, 5, 1.0f, 0.08f);
            break;
        case StrikeLook::Log:
            bossvfx::Slam(fx, s.position, s.radius * 0.8f);
            bossvfx::Splinters(fx, s.position, 22, 420.0f);
            fx.Sound("boss/log", s.position, 4, 1.0f, 0.05f);
            break;
        case StrikeLook::RootSpike: bossvfx::SpikesRise(fx, s.position, s.radius, true); break;
        case StrikeLook::Grasp:
            bossvfx::SpikesRise(fx, s.position, s.radius, true);
            bossvfx::Leaves(fx, s.position, s.radius * 0.6f, 10);
            break;
        case StrikeLook::RootRing: {
            const float mid = (s.radius + s.inner) * 0.5f;
            const int n = static_cast<int>(mid * kTau / 130.0f);
            for (int i = 0; i < n; ++i) {
                bossvfx::Soil(fx, Add(s.position, Scale(FromAngle(kTau * static_cast<float>(i) / static_cast<float>(n)), mid)), 2, 220.0f);
            }
            fx.Sound("boss/roots", s.position, 5, 1.0f, 0.05f);
            fx.Shake(0.3f);
            break;
        }
        case StrikeLook::Gore: {
            const Vector2 tip = Add(s.position, Scale(FromAngle(s.angle), s.radius * 0.6f));
            bossvfx::Dust(fx, tip, s.radius * 0.4f, 10);
            bossvfx::Leaves(fx, tip, 30.0f, 8, s.angle, 1.6f);
            fx.Sound("boss/gore", s.position, 4, 1.0f, 0.05f);
            fx.Shake(0.2f);
            break;
        }
        case StrikeLook::IcePillar:
            bossvfx::IceBurst(fx, s.position, s.radius, 14);
            fx.Sound("boss/ice_crack", s.position, 4, 1.0f, 0.06f);
            break;
        case StrikeLook::Hail:
            bossvfx::IceBurst(fx, s.position, s.radius, 12);
            bossvfx::Snow(fx, s.position, s.radius * 0.8f, 10);
            fx.Sound("boss/ice_shatter", s.position, 4, 0.9f, 0.08f);
            break;
        case StrikeLook::Snowball:
            bossvfx::Snow(fx, s.position, s.radius, 22);
            bossvfx::IceBurst(fx, s.position, s.radius * 0.6f, 5);
            fx.Sound("boss/snow_thud", s.position, 4, 1.0f, 0.06f);
            break;
        case StrikeLook::FrostCone: {
            const Vector2 tip = Add(s.position, Scale(FromAngle(s.angle), s.radius * 0.55f));
            bossvfx::Snow(fx, tip, s.radius * 0.35f, 16);
            fx.Shake(0.15f);
            break;
        }
        case StrikeLook::Bite: {
            const Vector2 tip = Add(s.position, Scale(FromAngle(s.angle), s.radius * 0.6f));
            bossvfx::Snow(fx, tip, s.radius * 0.3f, 10);
            bossvfx::IceBurst(fx, tip, 40.0f, 5);
            fx.Sound("boss/bite", s.position, 4, 1.0f, 0.05f);
            fx.Shake(0.2f);
            break;
        }
        case StrikeLook::Erupt:  // Rimefang bursts out of the snow
            bossvfx::Frost(fx, s.position, s.radius * 1.05f);
            bossvfx::Snow(fx, s.position, s.radius * 0.9f, 26);
            bossvfx::IceBurst(fx, s.position, s.radius * 0.8f, 8);
            fx.Sound("boss/wolf_erupt", s.position, 5, 1.0f);
            fx.Shake(0.4f);
            break;
        case StrikeLook::Crash:
            bossvfx::IceSlam(fx, s.position, s.radius);
            fx.Sound("boss/dragon_crash", s.position, 5, 1.0f);
            break;
        case StrikeLook::Claw:
        case StrikeLook::Tail: {
            const Vector2 tip = Add(s.position, Scale(FromAngle(s.angle), s.radius * 0.6f));
            bossvfx::Snow(fx, tip, s.radius * 0.35f, 14, s.angle, 1.8f);
            bossvfx::IceBurst(fx, tip, 50.0f, 6);
            fx.Sound(s.look == StrikeLook::Claw ? "boss/claw" : "boss/tail", s.position, 4, 1.0f, 0.05f);
            fx.Shake(0.25f);
            break;
        }
        case StrikeLook::FrostRing: {
            const float mid = (s.radius + s.inner) * 0.5f;
            const int n = static_cast<int>(mid * kTau / 150.0f);
            for (int i = 0; i < n; ++i) {
                const Vector2 at = Add(s.position, Scale(FromAngle(kTau * static_cast<float>(i) / static_cast<float>(n)), mid));
                bossvfx::IceBurst(fx, at, 30.0f, 2);
                bossvfx::Snow(fx, at, 30.0f, 2);
            }
            fx.Sound("boss/ice_shatter", s.position, 5, 1.0f, 0.05f);
            fx.Shake(0.3f);
            break;
        }
        case StrikeLook::Rend:
        case StrikeLook::Lash: {
            const Vector2 tip = Add(s.position, Scale(FromAngle(s.angle), s.radius * 0.62f));
            bossvfx::Shadow(fx, tip, s.radius * 0.3f, 8, s.angle, 1.6f);
            if (s.look == StrikeLook::Lash) bossvfx::Spores(fx, tip, s.radius * 0.3f, 10, kSporeGlow);
            fx.Sound(s.look == StrikeLook::Rend ? "boss/rend" : "boss/lash", s.position, 4, 1.0f, 0.05f);
            fx.Shake(0.22f);
            break;
        }
        case StrikeLook::ShadowRise:
        case StrikeLook::Pounce:
            bossvfx::Shadow(fx, s.position, s.radius * 0.9f, s.look == StrikeLook::ShadowRise ? 26 : 14);
            bossvfx::Gloomwave(fx, s.position, s.radius);
            fx.Sound(s.look == StrikeLook::ShadowRise ? "boss/shadow_rise" : "boss/rend", s.position, 5, 1.0f, 0.05f);
            fx.Shake(s.look == StrikeLook::ShadowRise ? 0.4f : 0.25f);
            break;
        case StrikeLook::SporePop:
            if (s.part >= 300) {  // Duskweaver's venom glob splashing down
                bossvfx::Venom(fx, s.position, s.radius * 0.35f, 16);
                bossvfx::Shadow(fx, s.position, s.radius * 0.5f, 4);
                fx.Sound("boss/spore_burst", s.position, 4, 0.8f, 0.1f);
                fx.Shake(0.12f);
                break;
            }
            if (s.part >= 200) {  // Mycelium King's rot bloom
                bossvfx::RotBloom(fx, s.position, s.radius);
                if (s.part == 200) fx.Sound("boss/sprout", s.position, 4, 0.8f, 0.1f);
                if (s.part == 200) fx.Shake(0.18f);
                break;
            }
            bossvfx::Spores(fx, s.position, s.radius, 26, kSporeGlow);
            bossvfx::Gloomwave(fx, s.position, s.radius * 0.9f);
            fx.Sound("boss/spore_burst", s.position, 4, 1.0f, 0.08f);
            fx.Shake(0.2f);
            break;
        case StrikeLook::FungalRing:
            bossvfx::Spores(fx, s.position, s.radius, 60, kSporeGlow);
            bossvfx::Gloomwave(fx, s.position, s.radius);
            fx.Sound("boss/spore_burst", s.position, 5, 1.0f);
            fx.Shake(0.35f);
            break;
        case StrikeLook::Sprout:
            bossvfx::Spores(fx, s.position, s.radius, 40, kSporeGlow);
            bossvfx::Soil(fx, s.position, 18, s.radius * 3.0f);
            bossvfx::Gloomwave(fx, s.position, s.radius);
            fx.Sound("boss/sprout", s.position, 5, 1.0f);
            fx.Shake(0.45f);
            break;
        case StrikeLook::CrystalSlash:
        case StrikeLook::CrystalBurst:
        case StrikeLook::CrystalSpire:
        case StrikeLook::CrystalLane:
        case StrikeLook::CrystalRing:
        case StrikeLook::CrystalStar: {
            const Boss* owner = s.boss >= 0 && s.boss < static_cast<int>(bosses_.size()) ? &bosses_[static_cast<std::size_t>(s.boss)] : nullptr;
            const BossDef* od = owner != nullptr ? DefOf(*owner) : nullptr;
            celestialvfx::Impact(fx, s, od != nullptr ? od->biome : Biome::VerdantForest, od != nullptr && od->build == 'h');
            break;
        }
        case StrikeLook::WebLine:
        case StrikeLook::Vein:
        case StrikeLook::Charge:
        case StrikeLook::RootLine:
        case StrikeLook::Dive: break;  // telegraph only
    }
    if (s.patch > 0.0f) {
        const bool spores = s.look == StrikeLook::SporePop || s.look == StrikeLook::FungalRing || s.look == StrikeLook::Sprout;
        const bool lava = s.look == StrikeLook::LavaErupt || s.look == StrikeLook::LavaFlood || s.look == StrikeLook::Meteor ||
                          s.look == StrikeLook::CoalImpact || s.look == StrikeLook::SkyCrash;
        const std::size_t before = patches_.size();
        const char* kind = s.look == StrikeLook::InkSplash ? "ink_pool" : spores ? "cloud" : lava ? "lava" : nullptr;
        if (IsCelestialLook(s.look) && s.boss >= 0 && s.boss < static_cast<int>(bosses_.size())) {
            // A Celestial leaves its biome's ground (its "patch" move): brambles / frost (default lookup), gloom, lava.
            if (const BossDef* od = DefOf(bosses_[static_cast<std::size_t>(s.boss)]); od != nullptr) {
                for (const BossMove& m : od->moves) {
                    if (m.kind == "patch" && (m.id == "gloom" || m.id == "lava")) kind = m.id.c_str();
                }
            }
        }
        AddPatch(s.boss, s.position, s.patch, kind);
        if (IsCelestialLook(s.look) && patches_.size() > before) patches_.back().damage *= bosses_[static_cast<std::size_t>(s.boss)].power;
        // Inferno: a circle strike may give its lava its own lifetime in `length` (a short trail, a long flood).
        if (lava && patches_.size() > before && s.length > 0.0f && s.shape == StrikeShape::Circle) patches_.back().life = s.length;
    }
    const BossDef* d = s.boss >= 0 && s.boss < static_cast<int>(bosses_.size()) ? DefOf(bosses_[static_cast<std::size_t>(s.boss)]) : nullptr;
    if (s.damage <= 0.0f || d == nullptr) return;
    // The element rides on the blow: extra particles wherever an afflicting strike lands.
    {
        const Vector2 mid = s.shape == StrikeShape::Lane ? Add(s.position, Scale(FromAngle(s.angle), s.length * 0.5f)) : s.position;
        const float r = std::min(s.radius, 160.0f);
        if (s.poison > 0.0f) bossvfx::Venom(fx, mid, r * 0.35f, 8);
        if (s.stun > 0.0f) {
            bossvfx::RockChips(fx, mid, 8, 320.0f);
            bossvfx::DustSettle(fx, mid, r * 0.6f, 3);
        }
        if (s.frost > 0) bossvfx::FrostMotes(fx, mid, r * 0.5f, 8);
        if (s.burn > 0.0f) bossvfx::Cinders(fx, mid, r * 0.4f, 6);
        if (s.root > 0.0f && d->biome == Biome::VerdantForest) bossvfx::Leaves(fx, mid, r * 0.5f, 6);
    }
    if ((s.group == 0 || s.group != groupHitPlayer_) && Inside(s, ctx.player->Position(), ctx.player->Radius()) &&
        HitPlayer(*d, s.position, s.damage, s.push, s.root, ctx, report)) {
        groupHitPlayer_ = s.group;
        s.hitPlayer = true;
        if (s.chill > 0.0f) ctx.player->Status().Apply(StatusType::Chill, 2.0f, s.chill);
        Afflict(true, s.poison, s.stun, s.frost, ctx, s.burn);
    }
    if ((s.group == 0 || s.group != groupHitPet_) && ctx.pet != nullptr && Inside(s, ctx.pet->position, ctx.pet->Radius()) &&
        HitPet(s.position, s.damage, s.push, s.root, ctx)) {
        groupHitPet_ = s.group;
        if (s.chill > 0.0f && !ctx.pet->IsKnockedOut()) ctx.pet->status.Apply(StatusType::Chill, 2.0f, s.chill);
        Afflict(false, s.poison, s.stun, s.frost, ctx, s.burn);
    }
    if (s.shape == StrikeShape::Circle) HitBuildings(s.position, s.radius, s.damage, ctx);
    if (s.shape == StrikeShape::Cone) HitBuildings(Add(s.position, Scale(FromAngle(s.angle), s.radius * 0.6f)), s.radius * 0.45f, s.damage, ctx);
}

void BossSystem::UpdateStrikes(float dt, const Context& ctx, Report& report) {
    for (BossStrike& s : strikes_) {
        if (!s.live) continue;
        s.delay -= dt;
        if (!s.fired && s.delay <= 0.0f) FireStrike(s, ctx, report);
        if (s.fired && s.delay < -s.linger) s.live = false;
    }
    strikes_.erase(std::remove_if(strikes_.begin(), strikes_.end(), [](const BossStrike& s) { return !s.live; }), strikes_.end());
}

void BossSystem::UpdateShots(float dt, const Context& ctx, Report& report) {
    for (BossShot& s : shots_) {
        if (s.age <= 0.0f) StampMove(s.boss, s);
        s.age += dt;
        if (s.look == BossShot::Look::Log || s.look == BossShot::Look::Snowball || s.look == BossShot::Look::Icicle ||
            s.look == BossShot::Look::SporePod || s.look == BossShot::Look::Ink || s.look == BossShot::Look::Venom ||
            s.look == BossShot::Look::Coal || s.look == BossShot::Look::Meteor) {
            s.position = Lerp(s.from, s.to, Clamp(s.age / s.life, 0.0f, 1.0f));
            continue;  // the strike at its landing spot does the damage
        }
        s.position = Add(s.position, Scale(s.velocity, dt));
        const BossDef* d = s.boss >= 0 && s.boss < static_cast<int>(bosses_.size()) ? DefOf(bosses_[static_cast<std::size_t>(s.boss)]) : nullptr;
        bool gone = d == nullptr || ctx.world->GetTerrain().Edge(s.position) < 0.0f;
        const Vector2 from = Sub(s.position, Scale(Normalize(s.velocity), 60.0f));
        if (d != nullptr && Distance(s.position, ctx.player->Position()) < s.radius + ctx.player->Radius() * 0.75f) {
            const bool hit = HitPlayer(*d, from, s.damage, s.root > 0.0f ? 40.0f : 120.0f, s.root, ctx, report);
            if (hit) Afflict(true, s.poison, s.stun, s.frost, ctx, s.burn);
            if (hit && s.chill > 0.0f) ctx.player->Status().Apply(StatusType::Chill, 2.0f, s.chill);
            if (hit && s.look == BossShot::Look::Web) {
                bossvfx::WebSnare(*ctx.effects, ctx.player->Position());
                ctx.effects->Sound("boss/web_snare", ctx.player->Position(), 4, 1.0f, 0.05f);
            }
            gone = hit || gone;
        } else if (ctx.pet != nullptr && Distance(s.position, ctx.pet->position) < s.radius + ctx.pet->Radius() * 0.7f) {
            const bool hit = HitPet(from, s.damage, 80.0f, s.root, ctx);
            if (hit) Afflict(false, s.poison, s.stun, s.frost, ctx, s.burn);
            if (hit && s.chill > 0.0f && !ctx.pet->IsKnockedOut()) ctx.pet->status.Apply(StatusType::Chill, 2.0f, s.chill);
            gone = hit || gone;
        }
        if (gone && s.look == BossShot::Look::Spore) bossvfx::Spores(*ctx.effects, s.position, 24.0f, 5, kSporeGlow);
        if (gone && s.look == BossShot::Look::Crystal) celestialvfx::ShardBreak(*ctx.effects, s.position, d != nullptr ? d->biome : Biome::VerdantForest);
        if (gone) s.age = s.life;
    }
    shots_.erase(std::remove_if(shots_.begin(), shots_.end(), [](const BossShot& s) { return s.age >= s.life; }), shots_.end());
}

void BossSystem::UpdatePatches(float dt, const Context& ctx, Report& report) {
    for (BossPatch& p : patches_) {
        p.age += dt;
        p.tick = std::max(0.0f, p.tick - dt);
        if (p.age < 0.25f || p.age > p.life) continue;
        const BossDef* d = p.boss >= 0 && p.boss < static_cast<int>(bosses_.size()) ? DefOf(bosses_[static_cast<std::size_t>(p.boss)]) : nullptr;
        if (d == nullptr) continue;
        const bool onPlayer = !ctx.playerProtected && Distance(p.position, ctx.player->Position()) < p.radius;
        const bool onPet = ctx.pet != nullptr && !ctx.pet->IsKnockedOut() && Distance(p.position, ctx.pet->position) < p.radius;
        // Chill is the game's slow; a short refresh so it ends right after stepping out.
        if (onPlayer && p.slow > 0.0f) ctx.player->Status().Apply(StatusType::Chill, 0.3f, p.slow);
        if (onPet && p.slow > 0.0f) ctx.pet->status.Apply(StatusType::Chill, 0.3f, p.slow);
        if ((onPlayer || onPet) && p.tick <= 0.0f) {
            p.tick = 0.6f;
            if (onPlayer && HitPlayer(*d, p.position, p.damage, 0.0f, 0.0f, ctx, report)) Afflict(true, p.poison, 0.0f, p.frost, ctx, p.burn);
            if (onPet && HitPet(p.position, p.damage, 0.0f, 0.0f, ctx)) Afflict(false, p.poison, 0.0f, p.frost, ctx, p.burn);
        }
    }
    patches_.erase(std::remove_if(patches_.begin(), patches_.end(), [](const BossPatch& p) { return p.age >= p.life; }), patches_.end());
}

// ---------------------------------------------------------------------------------------------
// Elements: poison (Shadow Woods), stun (Golden Dunes), frost -> freeze (Frozen Tundra), regeneration (Azure Coast)
// ---------------------------------------------------------------------------------------------
void BossSystem::StampMove(int slot, BossShot& shot) const {
    if (slot < 0 || slot >= static_cast<int>(bosses_.size())) return;
    const Boss& b = bosses_[static_cast<std::size_t>(slot)];
    const BossDef* d = DefOf(b);
    const BossMove* m = d != nullptr ? d->Move(b.move) : nullptr;
    if (m == nullptr) return;
    if (shot.poison <= 0.0f) shot.poison = m->poison;
    if (shot.frost <= 0) shot.frost = m->frost;
    if (shot.burn <= 0.0f) shot.burn = m->burn;
}

void BossSystem::Afflict(bool player, float poison, float stun, int frost, const Context& ctx, float burn) {
    if (poison <= 0.0f && stun <= 0.0f && frost <= 0 && burn <= 0.0f) return;
    StatusEffects* st = nullptr;
    Vector2 at{0.0f, 0.0f};
    if (player) {
        if (ctx.player->IsDead()) return;
        st = &ctx.player->Status();
        at = ctx.player->Position();
    } else {
        if (ctx.pet == nullptr || ctx.pet->IsKnockedOut()) return;
        st = &ctx.pet->status;
        at = ctx.pet->position;
    }
    const std::size_t i = player ? 0 : 1;
    EffectsSystem& fx = *ctx.effects;
    const float lift = player ? 70.0f : 62.0f;
    if (burn > 0.0f) {  // Inferno Highlands: stacking burn (StatusType::Burn ticks through Defense and shields)
        const int stacks = std::max(1, static_cast<int>(std::lround(burn)));
        for (int k = 0; k < stacks; ++k) st->Apply(StatusType::Burn, kBurnSeconds, kBurnDps, 0.0f, kBurnMaxStacks);
        bossvfx::BurnFlare(fx, at, 24.0f, 6 + 2 * stacks);
        const StatusEffect* e = st->Find(StatusType::Burn);
        fx.Text({at.x, at.y - lift - (poison > 0.0f ? 20.0f : 0.0f)}, "Burn x" + std::to_string(e != nullptr ? e->stacks : stacks),
                StatusColor(StatusType::Burn), 18.0f, 0.8f);
        fx.Sound("boss/burn_hit", at, 3, 0.7f, 0.08f);
    }
    if (poison > 0.0f) {
        const int stacks = std::max(1, static_cast<int>(std::lround(poison)));
        for (int k = 0; k < stacks; ++k) st->Apply(StatusType::Poison, kPoisonSeconds, kPoisonDps, 0.0f, kPoisonMaxStacks);
        bossvfx::Venom(fx, at, 26.0f, 8 + 3 * stacks);
        const StatusEffect* e = st->Find(StatusType::Poison);
        fx.Text({at.x, at.y - lift}, "Poison x" + std::to_string(e != nullptr ? e->stacks : stacks), StatusColor(StatusType::Poison), 18.0f, 0.8f);
        fx.Sound("boss/poison_hit", at, 3, 0.7f, 0.06f);
    }
    if (stun > 0.0f && stunGuard_[i] <= 0.0f && !st->Has(StatusType::Shock) && !st->Has(StatusType::Freeze)) {
        const float seconds = std::min(stun, kStunMax);
        st->Apply(StatusType::Shock, seconds, 1.0f);
        stunGuard_[i] = seconds + kStunGuard;
        bossvfx::StunDust(fx, at, 30.0f);
        fx.Text({at.x, at.y - lift - 22.0f}, "STUNNED!", kStunText, 24.0f, 1.0f);
        fx.Sound("boss/stun_hit", at, 4, 0.9f, 0.05f);
    }
    if (frost > 0 && !st->Has(StatusType::Freeze)) {
        frost_[i] += frost;
        frostTimer_[i] = kFrostWindow;
        if (frost_[i] >= kFrostToFreeze) {
            frost_[i] = 0;
            st->Apply(StatusType::Freeze, kFreezeSeconds, 1.0f);
            bossvfx::FreezeBurst(fx, at, player ? 36.0f : 30.0f);
            fx.Text({at.x, at.y - lift - 22.0f}, "FROZEN!", kFrostText, 26.0f, 1.2f);
            fx.Sound("boss/freeze_lock", at, 4, 1.0f, 0.04f);
        } else {
            // Each stack slows a little more: the warning before the freeze.
            st->Apply(StatusType::Chill, kFrostWindow * 0.5f, 0.12f + 0.12f * static_cast<float>(frost_[i]));
            bossvfx::FrostMotes(fx, at, 22.0f, 6 + 2 * frost_[i]);
            fx.Text({at.x, at.y - lift}, "Frost " + std::to_string(frost_[i]) + "/" + std::to_string(kFrostToFreeze), kFrostText, 18.0f, 0.8f);
        }
    }
}

void BossSystem::UpdateAfflictions(float dt, const Context& ctx) {
    for (std::size_t i = 0; i < 2; ++i) {
        stunGuard_[i] = std::max(0.0f, stunGuard_[i] - dt);
        if (frost_[i] > 0) {
            frostTimer_[i] -= dt;
            if (frostTimer_[i] <= 0.0f) frost_[i] = 0;
        }
    }
    if (ctx.player->IsDead()) frost_[0] = 0;
    if (ctx.pet == nullptr || ctx.pet->IsKnockedOut()) frost_[1] = 0;
}

void BossSystem::Regenerate(Boss& b, float dt, const Context& ctx) {
    const BossDef& d = *DefOf(b);
    Unit* u = ctx.units->Get(b.unit);
    if (d.regen <= 0.0f || u == nullptr || !u->alive || b.state == BossState::Emerge) return;
    const float before = u->hp;
    u->hp = std::min(u->maxHp, u->hp + u->maxHp * d.regen * dt * u->status.HealingMultiplier());
    b.regenShown += u->hp - before;
    b.regenTimer += dt;
    if (b.regenTimer < 1.5f) return;
    b.regenTimer = 0.0f;
    if (b.regenShown >= 1.0f) {
        const bool cut = u->status.HealingMultiplier() < 0.99f;
        ctx.effects->Text({u->position.x + Rand(-40.0f, 40.0f), u->position.y - u->radius * 0.6f},
                          "+" + std::to_string(static_cast<int>(b.regenShown + 0.5f)), cut ? Color{150, 170, 160, 255} : kRegenText, cut ? 18.0f : 22.0f, 1.0f);
        bossvfx::TideHeal(*ctx.effects, u->position, u->radius, cut);
    }
    b.regenShown = 0.0f;
}

// ---------------------------------------------------------------------------------------------
// Ends
// ---------------------------------------------------------------------------------------------
void BossSystem::BreakNode(Boss& b, int nodeUnit, const Context& ctx) {
    const BossDef& d = *DefOf(b);
    const Unit* n = ctx.units->Get(nodeUnit);
    const Vector2 at = n != nullptr ? n->position : b.home;
    if (d.biome == Biome::ShadowWoods) {  // a spore nest bursts and withers
        bossvfx::Spores(*ctx.effects, at, 90.0f, 40, kSporeGlow);
        bossvfx::Gloomwave(*ctx.effects, at, 120.0f);
        ctx.effects->Sound("boss/nest_break", at, 5, 1.0f);
    } else {
        bossvfx::Amber(*ctx.effects, at, true);
        ctx.effects->Sound("boss/crack", at, 5, 1.0f);
    }
    ++b.nodesBroken;
    pending_.push_back({Event::Kind::NodeBroken, b.def, static_cast<int>(b.nodes.size()) - b.nodesBroken});
    (void)d;
    if (b.nodesBroken < static_cast<int>(b.nodes.size())) return;
    // Every node is open: the bark splits, the giant slumps and its heart lies bare.
    CancelStrikes(static_cast<int>(&b - bosses_.data()));
    if (b.burrowed || b.airborne) {  // caught mid-move (the King's Shift under the mycelium): it is thrown up where it is
        b.burrowed = b.airborne = false;
        if (const Unit* u = ctx.units->Get(b.unit)) {
            bossvfx::Soil(*ctx.effects, u->position, 18, u->radius * 2.2f);
            if (d.biome == Biome::ShadowWoods) bossvfx::Spores(*ctx.effects, u->position, u->radius * 1.2f, 40, kSporeGlow);
        }
    }
    b.exposed = b.exposedTotal = d.exposedSeconds;
    SetState(b, BossState::Stagger, d.exposedSeconds);
    b.move.clear();
    if (const Unit* u = ctx.units->Get(b.unit)) {
        const bool shadow = d.biome == Biome::ShadowWoods;
        bossvfx::Roar(*ctx.effects, u->position, u->radius, shadow ? kSporeGlow : Color{150, 255, 120, 255});
        if (shadow) bossvfx::Spores(*ctx.effects, u->position, u->radius, 50, kSporeGlow);
        else bossvfx::Leaves(*ctx.effects, u->position, u->radius, 40);
        ctx.effects->Sound(d.hurtSound.c_str(), u->position, 5, 1.0f);
    }
    pending_.push_back({Event::Kind::Exposed, b.def, 0});
}

// ---------------------------------------------------------------------------------------------
// Helper units (Shadow Woods): Duskweaver's shades, the Mycelium King's sporelings
// ---------------------------------------------------------------------------------------------
int BossSystem::AddMinion(Boss& b, BossMinion::Kind kind, Vector2 at, float hp, float radius, UnitSystem& units) {
    const BossDef* d = DefOf(b);
    if (d == nullptr) return -1;
    Unit n;
    n.kind = UnitKind::BossPart;
    n.species = b.def;
    n.ownerUnit = -1;  // not a weak point: a hit on a shade is not a hit on Duskweaver
    n.isBoss = true;
    n.radius = radius;
    n.hp = n.maxHp = hp;
    n.defense = 0.0f;
    n.position = n.home = at;
    BossMinion m;
    m.kind = kind;
    m.unit = units.AddUnit(n);
    b.minions.push_back(m);
    return m.unit;
}

void BossSystem::DropMinion(Boss& b, std::size_t index, UnitSystem& units, EffectsSystem& fx, bool pop) {
    if (index >= b.minions.size()) return;
    const BossMinion m = b.minions[index];
    b.minions.erase(b.minions.begin() + static_cast<std::ptrdiff_t>(index));
    for (BossStrike& s : strikes_) {
        if (s.minion == m.unit && !s.fired) s.live = false;
    }
    Unit* u = units.Get(m.unit);
    if (u == nullptr) return;
    if (pop) {
        if (m.kind == BossMinion::Kind::Shade) {
            bossvfx::Shadow(fx, u->position, 60.0f, 16);
            fx.Sound("boss/shade_pop", u->position, 4, 1.0f, 0.08f);
        } else if (m.kind == BossMinion::Kind::Tentacle) {
            bossvfx::Splash(fx, u->position, 70.0f, 26);
            bossvfx::InkCloud(fx, u->position, 60.0f, 10);
        } else {
            bossvfx::Spores(fx, u->position, 40.0f, 12, kSporeGlow);
            fx.Sound("boss/sporeling_pop", u->position, 4, 0.9f, 0.1f);
        }
    }
    u->alive = false;
    u->slotFree = true;
}

int BossSystem::OnDeath(const UnitSystem::Death& death, const Context& ctx) {
    if (death.kind != UnitKind::Boss && death.kind != UnitKind::BossPart) return -1;
    for (std::size_t i = 0; i < bosses_.size(); ++i) {
        Boss& b = bosses_[i];
        if (b.def < 0 || b.state == BossState::Dying) continue;
        if (death.kind == UnitKind::BossPart) {
            for (std::size_t m = 0; m < b.minions.size(); ++m) {
                if (b.minions[m].unit != death.id) continue;
                const bool tentacle = b.minions[m].kind == BossMinion::Kind::Tentacle;
                DropMinion(b, m, *ctx.units, *ctx.effects, true);  // a shade or sporeling cut down: it puffs away harmlessly
                if (tentacle) SeverTentacle(b, death.position, ctx);  // a Kraken tentacle cut off: one step to surfacing it
                return -1;
            }
            if (std::find(b.nodes.begin(), b.nodes.end(), death.id) == b.nodes.end()) continue;
            const Unit* body = ctx.units->Get(b.unit);
            if (body != nullptr && body->alive) BreakNode(b, death.id, ctx);
            return -1;
        }
        if (b.unit != death.id) continue;
        const int def = b.def;
        const BossDef& d = *DefOf(b);
        CancelStrikes(static_cast<int>(i));
        for (int id : b.nodes) {
            if (Unit* n = ctx.units->Get(id)) {
                n->alive = false;
                n->slotFree = true;
            }
        }
        b.nodes.clear();
        while (!b.minions.empty()) DropMinion(b, b.minions.size() - 1, *ctx.units, *ctx.effects, true);
        b.engaged = false;
        b.exposed = 0.0f;
        SetState(b, BossState::Dying, d.tier == BossTier::Main ? 4.2f : d.tier == BossTier::Celestial ? (d.Elite() ? 2.6f : 1.6f) : 2.4f);
        patches_.erase(std::remove_if(patches_.begin(), patches_.end(), [&](const BossPatch& p) { return p.boss == static_cast<int>(i); }),
                       patches_.end());
        respawn_[static_cast<std::size_t>(def)] = d.tier == BossTier::Sub ? db_->Rules().subRespawn : 0.0f;
        ++defeats_[static_cast<std::size_t>(def)];
        ctx.effects->Sound(d.dieSound.c_str(), death.position, 5, 1.0f);
        b.airborne = b.burrowed = false;
        ctx.effects->Shake(0.6f);
        return def;
    }
    return -1;
}

void BossSystem::Withdraw(Boss& b, const Context& ctx, Report& report) {
    const BossDef* d = DefOf(b);
    if (const Unit* u = ctx.units->Get(b.unit)) {
        if (d != nullptr && d->biome == Biome::GoldenDunes) {
            bossvfx::Soil(*ctx.effects, u->position, 24, 200);
            bossvfx::Dust(*ctx.effects, u->position, u->radius, 42);
            ctx.effects->Sound("boss/dune_gust", u->position, 5, 0.95f);
        } else if (d != nullptr && d->biome == Biome::ShadowWoods) {
            bossvfx::Shadow(*ctx.effects, u->position, u->radius, 40);
            bossvfx::Spores(*ctx.effects, u->position, u->radius, 40, kSporeGlow);
            ctx.effects->Sound("boss/shadow_sink", u->position, 5, 1.0f);
        } else if (d != nullptr && d->biome == Biome::AzureCoast) {
            bossvfx::Splash(*ctx.effects, u->position, u->radius, 50);
            bossvfx::WaterRing(*ctx.effects, u->position, u->radius * 0.5f, u->radius * 2.4f, 0.8f);
            ctx.effects->Sound("boss/undertow", u->position, 5, 1.0f);
        } else if (d != nullptr && d->biome == Biome::InfernoHighlands) {  // sinks back into the magma in a gout of smoke
            bossvfx::LavaBurst(*ctx.effects, u->position, u->radius, 40);
            bossvfx::AshSmoke(*ctx.effects, u->position, u->radius, 24);
            ctx.effects->Sound("boss/lava_erupt", u->position, 5, 1.0f);
        } else if (d != nullptr && d->biome == Biome::FrozenTundra) {
            bossvfx::Snow(*ctx.effects, u->position, u->radius, 50);
            bossvfx::Motes(*ctx.effects, u->position, u->radius, 30, Color{140, 230, 255, 255});
            ctx.effects->Sound("boss/frost_wind", u->position, 5, 1.0f);
        } else {
            bossvfx::Dust(*ctx.effects, u->position, u->radius, 40);
            bossvfx::Leaves(*ctx.effects, u->position, u->radius, 50);
            ctx.effects->Sound("boss/roots", u->position, 5, 1.0f);
        }
    }
    b.airborne = b.burrowed = false;
    report.events.push_back({Event::Kind::Withdrew, b.def, 0});
    Remove(b, *ctx.units);
}

void BossSystem::OnPlayerDied(const Context& ctx) {
    strikes_.clear();
    shots_.clear();
    patches_.clear();
    pushPlayer_ = pushPet_ = {0.0f, 0.0f};
    Report ignored;
    for (Boss& b : bosses_) {
        const BossDef* d = DefOf(b);
        if (d == nullptr || b.state == BossState::Dying) continue;
        if (d->tier == BossTier::Main) {
            Withdraw(b, ctx, ignored);
        } else {
            b.engaged = false;
            SetState(b, BossState::Return, 0.0f);
        }
    }
}

int BossSystem::SpawnCelestial(int def, int level, int crystal, Vector2 at, Vector2 face, UnitSystem& units) {
    const BossDef* d = Def(def);
    if (d == nullptr || d->tier != BossTier::Celestial) return -1;
    const int slot = Spawn(def, at, units, true);
    if (slot < 0) return -1;
    Boss& b = bosses_[static_cast<std::size_t>(slot)];
    // Numbers are given at the bottom of the level band: +5 % health and +4 % damage for each level above it.
    const float above = static_cast<float>(std::max(0, level - d->levelMin));
    b.level = level;
    b.power = 1.0f + 0.04f * above;
    b.crystal = crystal;
    SetState(b, BossState::Emerge, celestialvfx::kRiseSeconds[d->Elite() ? 2 : d->build == 'h' ? 1 : 0]);  // it claws its way up
    if (Unit* u = units.Get(b.unit)) {
        u->hp = u->maxHp = d->hp * (1.0f + 0.05f * above);
        u->defense = d->defense + above;
        u->facing = std::atan2(face.y - at.y, face.x - at.x);
        u->damageTaken = 0.0f;
    }
    return slot;
}

void BossSystem::DissolveCelestial(int slot, const Context& ctx) {
    if (slot < 0 || slot >= static_cast<int>(bosses_.size())) return;
    Boss& b = bosses_[static_cast<std::size_t>(slot)];
    const BossDef* d = DefOf(b);
    if (d == nullptr || d->tier != BossTier::Celestial) return;
    if (const Unit* u = ctx.units->Get(b.unit)) celestialvfx::Dissolve(*ctx.effects, u->position, u->radius, d->biome);
    patches_.erase(std::remove_if(patches_.begin(), patches_.end(), [&](const BossPatch& p) { return p.boss == slot; }), patches_.end());
    shots_.erase(std::remove_if(shots_.begin(), shots_.end(), [&](const BossShot& s) { return s.boss == slot; }), shots_.end());
    Remove(b, *ctx.units);
}

int BossSystem::CelestialCount() const {
    int n = 0;
    for (const Boss& b : bosses_) {
        const BossDef* d = DefOf(b);
        if (d != nullptr && d->tier == BossTier::Celestial) ++n;
    }
    return n;
}

void BossSystem::OnShiftEnd(const Context& ctx) {
    // Encounters hold the rotation, so only idle Sub Bosses can be caught by a shift: they follow their biome.
    for (Boss& b : bosses_) {
        const BossDef* d = DefOf(b);
        if (d == nullptr || b.state == BossState::Dying || d->tier == BossTier::Celestial) continue;  // CelestialSystem
        const Unit* u = ctx.units->Get(b.unit);
        if (u == nullptr || ctx.world->GetTerrain().BiomeWeight(u->position, d->biome) > 0.5f) continue;
        const int def = b.def;
        const bool sub = d->tier == BossTier::Sub;
        Remove(b, *ctx.units);
        if (sub) respawn_[static_cast<std::size_t>(def)] = 3.0f;
    }
}

}  // namespace elymon
