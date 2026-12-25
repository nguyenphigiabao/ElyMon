#include "systems/UnitSystem.h"

#include "systems/MythicVfx.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>

#include "core/MathUtils.h"
#include "entities/Player.h"
#include "systems/EffectsSystem.h"
#include "systems/VfxLibrary.h"
#include "world/CollisionSystem.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

const char* UnitKindName(UnitKind kind) {
    switch (kind) {
        case UnitKind::TrainingDummy: return "Training Dummy";
        case UnitKind::MovingTarget: return "Moving Target";
        case UnitKind::SparringDummy: return "Sparring Dummy";
        case UnitKind::Wild: return "Wild Animal";
        case UnitKind::Boss: return "Boss";
        case UnitKind::BossPart: return "Weak Point";
    }
    return "Target";
}

void UnitSystem::SpawnTrainingGround(const World& world, const TrainingGroundConfig& config) {
    config_ = config;
    units_.clear();
    if (!config.enabled) return;
    const Vector2 c = world.TrainingCenter();
    const float r = config.radius;
    int nextId = 0;

    auto add = [&](UnitKind kind, Vector2 pos, float hp, float radius) -> Unit& {
        Unit u;
        u.id = nextId++;
        u.kind = kind;
        u.position = pos;
        u.home = pos;
        u.maxHp = hp;
        u.hp = hp;
        u.radius = radius;
        u.defense = config.dummyDefense;
        u.facing = kPi;  // face the spawn (west)
        units_.push_back(u);
        return units_.back();
    };

    for (int i = 0; i < config.dummies; ++i) {
        const float t = config.dummies > 1 ? static_cast<float>(i) / static_cast<float>(config.dummies - 1) : 0.5f;
        add(UnitKind::TrainingDummy, {c.x - r * 0.15f, c.y + Lerp(-r * 0.55f, r * 0.55f, t)}, config.dummyHp, 30.0f);
    }
    for (int i = 0; i < config.movingTargets; ++i) {
        const float y = c.y + (i % 2 == 0 ? -r * 0.35f : r * 0.35f) + static_cast<float>(i / 2) * 50.0f;
        Unit& u = add(UnitKind::MovingTarget, {c.x + r * 0.3f, y}, config.movingTargetHp, 28.0f);
        u.moveSpeed = config.movingTargetSpeed;
        u.patrolA = {c.x + r * 0.05f, y};
        u.patrolB = {c.x + r * 0.7f, y};
        u.patrolForward = i % 2 == 0;
    }
    for (int i = 0; i < config.sparringDummies; ++i) {
        add(UnitKind::SparringDummy, {c.x + r * 0.62f, c.y + static_cast<float>(i) * 90.0f}, config.dummyHp, 32.0f);
    }
}

int UnitSystem::AddUnit(const Unit& unit) {
    for (std::size_t i = 0; i < units_.size(); ++i) {
        if (IsDriven(units_[i].kind) && units_[i].slotFree) {
            const int generation = units_[i].generation + 1;
            units_[i] = unit;
            units_[i].id = static_cast<int>(i);
            units_[i].generation = generation;
            return static_cast<int>(i);
        }
    }
    Unit u = unit;
    u.id = static_cast<int>(units_.size());
    units_.push_back(u);
    return u.id;
}

void UnitSystem::SetActivePet(int tag) {
    if (tag == activePet_) return;
    activePet_ = tag;
    for (Unit& u : units_) u.activePetTouch = -1000.0f;
}

std::vector<UnitSystem::Death> UnitSystem::TakeDeaths() {
    std::vector<Death> out;
    out.swap(deaths_);
    return out;
}

void UnitSystem::Update(float dt, World& world, CollisionSystem& collision, Player& player, EffectsSystem& effects) {
    clock_ += dt;
    for (Unit& u : units_) {
        if (IsDriven(u.kind) && (u.dormant || !u.alive)) continue;  // WildlifeSystem / BossSystem own them
        if (u.kind == UnitKind::Wild) u.alert = std::max(0.0f, u.alert - dt * 0.8f);
        u.hitFlash = std::max(0.0f, u.hitFlash - dt * 5.0f);
        u.wobble = std::max(0.0f, u.wobble - dt * 3.0f);
        u.iceChillVisual = std::max(0.0f, u.iceChillVisual - dt);
        u.attackAnim = std::max(0.0f, u.attackAnim - dt * 3.0f);
        if (u.crush > 0) {
            u.crushTimer -= dt;
            if (u.crushTimer <= 0.0f || !u.alive) u.crush = 0;
        }
        u.dpsTimer += dt;
        if (u.dpsTimer >= 3.0f) {
            u.lastDps = u.damageWindow / u.dpsTimer;
            u.damageWindow = 0.0f;
            u.dpsTimer = 0.0f;
        }

        if (!u.alive) {
            u.wasPetrified = false;
            u.iceChillVisual = 0.0f;
            u.brittleFreezeSound = false;
            u.glacialGuard = 0.0f;
            u.respawnTimer -= dt;
            if (u.respawnTimer <= 0.0f) {
                u.alive = true;
                u.hp = u.maxHp;
                u.position = u.home;
                u.knockVelocity = {0.0f, 0.0f};
                u.status.Clear();
                effects.Ring(u.position, 60.0f, Color{255, 240, 200, 255}, 0.4f);
            }
            continue;
        }

        // Damage / healing over time from statuses.
        const StatusEffect* ice = u.status.Find(StatusType::Freeze);
        const bool wasFrozen = ice != nullptr;
        const bool glacialIce = ice != nullptr && ice->strength2 > 0.5f;  // a Mythical Glacial freeze
        u.glacialGuard = std::max(0.0f, u.glacialGuard - dt);
        const StatusTick tick = u.status.Update(dt);
        if (wasFrozen && !u.status.Has(StatusType::Freeze)) {
            if (glacialIce) {  // the ice tomb shatters off the body (owner 2026-12-10)
                vfx::GlacialShatter(effects, u.position, u.radius, u.isBoss);
                if (u.isBoss) u.glacialGuard = StatusEffects::Rules().glacialBossGuard;
            } else {
                vfx::FreezeBreak(effects, u.position, u.radius, u.brittleFreezeSound);
            }
            u.brittleFreezeSound = false;
        }
        if (tick.ready && tick.damage > 0.0f) {
            Damage(u.id, tick.damage, StatusColor(tick.mainSource), effects, true, DamageSource::Pet, tick.owner);
            if (tick.mainSource == StatusType::Burn || tick.mainSource == StatusType::Inferno) vfx::BurnTick(effects, u.position);
            if (tick.mainSource == StatusType::Poison) {
                const StatusEffect* poison = u.status.Find(StatusType::Poison);
                if (poison != nullptr && poison->strength2 > 0.5f) {  // a Venom pet's poison eats into it (2026-12-13)
                    vfx::VenomPoisonTick(effects, u.position, u.radius, poison->stacks);
                } else {
                    vfx::PoisonTick(effects, u.position, poison != nullptr ? poison->stacks : 1);
                }
            }
            if (!u.alive) continue;
        }
        // Petrify wearing off: the stone shell cracks and falls apart (visual + sound only).
        const bool petrified = u.status.Has(StatusType::Petrify);
        if (u.wasPetrified && !petrified) vfx::PetrifyBreak(effects, u.position, u.radius);
        u.wasPetrified = petrified;

        // Knockback slides the unit; dummies spring back to their post.
        if (LengthSq(u.knockVelocity) > 1.0f) {
            u.position = Add(u.position, Scale(u.knockVelocity, dt));
            u.knockVelocity = Scale(u.knockVelocity, std::exp(-7.0f * dt));
        }
        if (IsDriven(u.kind)) {
            // moved by WildlifeSystem / BossSystem; only knockback and collision here
        } else if (u.kind != UnitKind::MovingTarget) {
            u.position = Lerp(u.position, u.home, ExpSmoothing(2.5f, dt));
        } else if (u.status.CanMove()) {
            const Vector2 goal = u.patrolForward ? u.patrolB : u.patrolA;
            const Vector2 to = Sub(goal, u.position);
            const float dist = Length(to);
            const float step = u.moveSpeed * u.status.MoveMultiplier() * dt;
            if (dist <= step + 1.0f) {
                u.patrolForward = !u.patrolForward;
            } else {
                u.position = Add(u.position, Scale(to, step / dist));
                u.facing = std::atan2(to.y, to.x);
            }
        }
        if (u.kind == UnitKind::Boss) {
            // Giants walk through bushes and trees; sea bosses keep to the open water.
            CollisionSystem::PushOutOfTerrain(world, u.position, u.aquatic ? u.radius * 0.5f : u.radius,
                                              u.aquatic ? CollisionSystem::Mode::Sea : CollisionSystem::Mode::Ground);
        } else if (u.kind != UnitKind::BossPart) {
            // Wild animals swim lakes and rivers (2026-12-17): only lava and the border block them, like the player.
            collision.ResolveCircle(world, u.position, u.radius, 2,
                                    u.kind == UnitKind::Wild ? CollisionSystem::Mode::Walker : CollisionSystem::Mode::Ground);
        }

        // The sparring dummy taps the player so healing and shields can be tested.
        if (u.kind == UnitKind::SparringDummy) {
            u.attackTimer -= dt;
            const float reach = config_.sparringRange + player.Radius() + u.radius;
            if (u.attackTimer <= 0.0f && u.status.CanAct() &&
                DistanceSq(u.position, player.Position()) < reach * reach) {
                u.attackTimer = config_.sparringInterval;
                u.attackAnim = 1.0f;
                u.facing = std::atan2(player.Position().y - u.position.y, player.Position().x - u.position.x);
                const float shieldBefore = player.Status().ShieldAmount();
                const float taken = player.TakeDamage(config_.sparringDamage);
                const float absorbed = shieldBefore - player.Status().ShieldAmount();
                const Vector2 p{player.Position().x, player.Position().y - 40.0f};
                if (absorbed > 0.5f) effects.Text(p, "-" + std::to_string(static_cast<int>(absorbed + 0.5f)) + " Shield",
                                                  StatusColor(StatusType::Shield), 18.0f, 0.8f);
                if (taken > 0.0f) effects.Text(p, "-" + std::to_string(static_cast<int>(taken + 0.5f)),
                                               Color{255, 110, 100, 255}, 22.0f, 0.8f);
            }
        }
    }
}

DamageResult UnitSystem::Damage(int id, float rawDamage, Color numberColor, EffectsSystem& effects, bool smallNumber,
                                DamageSource source, int petTag) {
    DamageResult result;
    Unit* u = Get(id);
    if (u == nullptr || !u->alive || rawDamage <= 0.0f || u->damageTaken <= 0.0f) return result;
    const bool activePet = petTag == 0 || petTag == activePet_;
    if (IsDriven(u->kind)) {
        if (Unit* owner = u->kind == UnitKind::BossPart ? Get(u->ownerUnit) : nullptr) {
            // Breaking a weak point is work on the boss: it counts for the kill credit.
            if (source == DamageSource::Pet) {
                owner->lastPetTouch = clock_;
                if (activePet) owner->activePetTouch = clock_;
            } else {
                owner->lastPlayerHit = clock_;
            }
        }
        u->lastHit = source;
        if (source == DamageSource::Pet) {
            u->lastPetTouch = clock_;
            if (activePet) u->activePetTouch = clock_;
        } else {
            u->lastPlayerHit = clock_;
        }
        u->dormant = false;
    }
    const float reduced = u->damageTaken * rawDamage * 100.0f / (100.0f + std::max(0.0f, u->EffectiveDefense()));
    const float dealt = std::min(u->hp, u->status.AbsorbDamage(reduced));
    u->hp -= dealt;
    u->hitFlash = 1.0f;
    u->wobble = std::min(1.0f, u->wobble + 0.6f);
    u->damageWindow += dealt;
    result.dealt = dealt;

    const int shown = std::max(1, static_cast<int>(std::lround(dealt)));
    effects.Text({u->position.x, u->position.y - u->radius - 14.0f}, std::to_string(shown), numberColor,
                 smallNumber ? 18.0f : 26.0f, smallNumber ? 0.7f : 0.9f);

    if (u->hp <= 0.0f && IsDriven(u->kind)) {
        // A wild animal falls: a soft puff and a few motes; WildlifeSystem respawns it elsewhere later.
        u->hp = 0.0f;
        u->alive = false;
        result.defeated = true;
        Death d;
        d.id = u->id;
        d.kind = u->kind;
        d.species = u->species;
        d.position = u->position;
        d.killer = source;
        d.petHelped = clock_ - u->activePetTouch <= assistWindow_;
        d.reservePetKill = source == DamageSource::Pet && !activePet;
        d.playerHelped = clock_ - u->lastPlayerHit <= assistWindow_;
        deaths_.push_back(d);
        if (u->kind != UnitKind::Wild) return result;  // BossSystem plays a boss's own end
        BurstStyle puff;
        puff.colorA = Color{236, 226, 206, 255};
        puff.colorB = Color{196, 182, 160, 255};
        puff.speedMin = 40.0f;
        puff.speedMax = 150.0f;
        puff.sizeMin = 5.0f;
        puff.sizeMax = 11.0f;
        puff.life = 0.9f;
        effects.Burst(u->position, 16, puff);
        effects.Ring(u->position, u->radius * 1.6f, Color{255, 246, 220, 255}, 0.45f);
        return result;
    }
    if (u->hp <= 0.0f) {
        u->hp = 0.0f;
        u->alive = false;
        u->respawnTimer = config_.respawnSeconds;
        result.defeated = true;
        BurstStyle pieces;
        pieces.colorA = Color{214, 180, 110, 255};
        pieces.colorB = Color{150, 110, 60, 255};
        pieces.squares = true;
        pieces.speedMin = 80.0f;
        pieces.speedMax = 240.0f;
        pieces.life = 0.8f;
        effects.Burst(u->position, 20, pieces);
        effects.Text({u->position.x, u->position.y - 50.0f}, "Defeated!", Color{255, 236, 160, 255}, 24.0f, 1.2f);
    }
    return result;
}

void UnitSystem::Knockback(int id, Vector2 direction, float strength) {
    Unit* u = Get(id);
    if (u == nullptr || !u->alive || strength <= 0.0f || u->kind == UnitKind::BossPart) return;
    const float scale = u->isBoss ? 0.3f : 1.0f;
    u->knockVelocity = Add(u->knockVelocity, Scale(Normalize(direction), strength * 6.0f * scale));
    u->status.Apply(StatusType::Knockback, 0.25f, 1.0f);
    u->wobble = 1.0f;
}

void UnitSystem::ApplyStatus(int id, StatusType type, float duration, float strength, float strength2, int maxStacks,
                             int petTag) {
    Unit* u = Get(id);
    if (u == nullptr || !u->alive) return;
    if (u->kind == UnitKind::BossPart || u->hiddenSince >= 0.0f) return;  // wood does not burn or freeze; the boss itself does
    if (IsDriven(u->kind)) {
        u->lastPetTouch = clock_;  // crowd control by the pet counts as an assist
        if (petTag == 0 || petTag == activePet_) u->activePetTouch = clock_;
        u->dormant = false;
    }
    u->status.Apply(type, duration, strength, strength2, maxStacks, u->isBoss, petTag != 0 ? petTag : activePet_);
}

bool UnitSystem::ApplyGlacialFreeze(int id, int petTag) {
    Unit* u = Get(id);
    if (u == nullptr || !u->alive || u->kind == UnitKind::BossPart || u->hiddenSince >= 0.0f) return false;
    if (u->isBoss && u->glacialGuard > 0.0f && !u->status.Has(StatusType::Freeze)) return false;
    if (IsDriven(u->kind)) {
        u->lastPetTouch = clock_;
        if (petTag == 0 || petTag == activePet_) u->activePetTouch = clock_;
        u->dormant = false;
    }
    const StatusRules& rules = StatusEffects::Rules();
    const float seconds = u->isBoss ? rules.glacialBossFreeze : rules.glacialFreeze;
    // isBoss = false: the Glacial freeze sets its own boss length instead of the 70% hard-CC cut.
    // strength2 = 1 marks it Glacial (ice tomb look, shatter when it ends).
    u->status.Apply(StatusType::Freeze, seconds, 1.0f, 1.0f, 1, false, petTag != 0 ? petTag : activePet_);
    return true;
}

int UnitSystem::WeakPoint(int id, Vector2 at) const {
    const Unit* boss = Get(id);
    if (boss == nullptr || boss->kind != UnitKind::Boss) return id;
    int best = id;
    float bestDist = 46.0f;
    for (const Unit& u : units_) {
        if (!u.alive || u.kind != UnitKind::BossPart || u.ownerUnit != id) continue;
        const float d = Distance(at, u.position) - u.radius;
        if (d < bestDist) {
            bestDist = d;
            best = u.id;
        }
    }
    return best;
}

int UnitSystem::UnitAt(Vector2 point, float extraRadius) const {
    int best = -1;
    float bestDist = std::numeric_limits<float>::max();
    for (const Unit& u : units_) {
        if (!u.alive) continue;
        const float d = Distance(point, u.position);
        if (d <= u.radius + extraRadius && d < bestDist) {
            bestDist = d;
            best = u.id;
        }
    }
    return best;
}

int UnitSystem::NearestTo(Vector2 point, float maxDistance, const std::vector<int>& exclude) const {
    int best = -1;
    float bestDist = maxDistance;
    for (const Unit& u : units_) {
        if (!u.alive || std::find(exclude.begin(), exclude.end(), u.id) != exclude.end()) continue;
        const float d = Distance(point, u.position) - u.radius;
        if (d <= bestDist) {
            bestDist = d;
            best = u.id;
        }
    }
    return best;
}

bool UnitSystem::IsAlive(int id) const {
    const Unit* u = Get(id);
    return u != nullptr && u->alive;
}

Unit* UnitSystem::Get(int id) {
    if (id < 0 || id >= static_cast<int>(units_.size())) return nullptr;
    return &units_[static_cast<std::size_t>(id)];
}

const Unit* UnitSystem::Get(int id) const {
    if (id < 0 || id >= static_cast<int>(units_.size())) return nullptr;
    return &units_[static_cast<std::size_t>(id)];
}

}  // namespace elymon
