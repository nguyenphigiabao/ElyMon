#include "systems/CombatSystem.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "entities/Pet.h"
#include "systems/EffectsSystem.h"
#include "systems/UnitSystem.h"
#include "systems/VfxLibrary.h"
#include "systems/ElementVfx.h"
#include "systems/BeastVfx.h"
#include "systems/MythicVfx.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

namespace {
Color MixColor(Color a, Color b, float t) {
    auto lerp = [t](unsigned char x, unsigned char y) {
        return static_cast<unsigned char>(std::lround(static_cast<float>(x) + (static_cast<float>(y) - x) * t));
    };
    return Color{lerp(a.r, b.r), lerp(a.g, b.g), lerp(a.b, b.b), 255};
}

bool HitsWorld(const World& world, Vector2 p, float radius, std::vector<int>& scratch) {
    world.QueryColliders(p, radius, scratch);
    for (int id : scratch) {
        const WorldProp& prop = world.Props()[static_cast<std::size_t>(id)];
        if (!prop.active) continue;
        const float r = prop.colliderRadius + radius;
        if (DistanceSq(p, prop.position) < r * r) return true;
    }
    return false;
}

float AngleDiff(float a, float b) {
    float d = std::fmod(a - b + kPi, kTau);
    if (d < 0.0f) d += kTau;
    return std::fabs(d - kPi);
}

// First contact of a moving circle against a stationary circle (normalized step).
// Used by the large Inferno orb so it cannot tunnel through a trunk at low FPS.
float SweepCircle(Vector2 from, Vector2 step, Vector2 center, float radius) {
    const Vector2 rel = Sub(from, center);
    const float c = LengthSq(rel) - radius * radius;
    if (c <= 0.0f) return 0.0f;
    const float a = LengthSq(step);
    if (a < 0.0001f) return 2.0f;
    const float b = rel.x * step.x + rel.y * step.y;
    const float disc = b * b - a * c;
    if (disc < 0.0f) return 2.0f;
    const float t = (-b - std::sqrt(disc)) / a;
    return t >= 0.0f && t <= 1.0f ? t : 2.0f;
}
}  // namespace

Color CombatSystem::ElementColor(Element e) {
    switch (e) {
        case Element::Fire: return Color{255, 122, 48, 255};
        case Element::Ice: return Color{132, 224, 255, 255};
        case Element::Water: return Color{70, 150, 255, 255};
        case Element::Earth: return Color{176, 128, 78, 255};
        case Element::Lightning: return Color{255, 214, 58, 255};
        case Element::Poison: return Color{166, 96, 224, 255};
        case Element::Magma: return Color{255, 90, 30, 255};
        case Element::Glacial: return Color{150, 220, 255, 255};
        case Element::Tidal: return Color{40, 160, 230, 255};
        case Element::Quake: return Color{206, 150, 76, 255};  // seismic amber (Mythical Quake, 2026-12-11)
        case Element::Thunder: return Color{150, 140, 255, 255};  // storm blue (Mythical Thunder, 2026-12-10)
        case Element::Venom: return Color{132, 214, 64, 255};  // acid toxin green (Mythical Venom, 2026-12-13)
        default: return Color{235, 235, 235, 255};
    }
}

Color CombatSystem::ElementAccent(Element e) {
    switch (e) {
        case Element::Fire: return Color{255, 224, 96, 255};
        case Element::Ice: return Color{245, 252, 255, 255};
        case Element::Water: return Color{160, 240, 235, 255};
        case Element::Earth: return Color{130, 176, 84, 255};
        case Element::Lightning: return Color{255, 255, 235, 255};
        case Element::Poison: return Color{156, 226, 64, 255};
        case Element::Venom: return Color{176, 96, 236, 255};  // venom violet
        default: return Color{255, 255, 255, 255};
    }
}

void CombatSystem::Clear() {
    projectiles_.clear();
    zones_.clear();
    lifesteal_.clear();
}

float CombatSystem::TakeLifesteal(int petTag) {
    float total = 0.0f;
    for (auto& [tag, amount] : lifesteal_) {
        if (tag == petTag) total += amount;
    }
    lifesteal_.clear();
    return total;
}

namespace {
int StatusMask(const Unit& u) {
    int mask = 0;
    if (u.status.Has(StatusType::Burn) || u.status.Has(StatusType::Inferno)) mask |= HitPayload::kStatusBurn;
    if (u.status.Has(StatusType::Chill)) mask |= HitPayload::kStatusChill;
    if (u.status.Has(StatusType::Shock)) mask |= HitPayload::kStatusShock;
    if (u.status.Has(StatusType::Poison)) mask |= HitPayload::kStatusPoison;
    if (u.status.Has(StatusType::Freeze)) mask |= HitPayload::kStatusFreeze;
    if (u.status.Has(StatusType::Petrify)) mask |= HitPayload::kStatusPetrify;
    if (u.status.Has(StatusType::Decay)) mask |= HitPayload::kStatusDecay;
    return mask;
}
}  // namespace

int CombatSystem::CancelPetApples() {
    int count = 0;
    for (Projectile& p : projectiles_) {
        if (!p.alive || !p.homingPet) continue;
        p.alive = false;
        ++count;
    }
    return count;
}

void CombatSystem::RemapProps(const std::vector<int>& remap) {
    if (remap.empty()) return;
    for (GroundZone& z : zones_) {
        std::vector<int> kept;
        for (int id : z.burningProps) {
            if (id >= 0 && id < static_cast<int>(remap.size()) && remap[static_cast<std::size_t>(id)] >= 0) {
                kept.push_back(remap[static_cast<std::size_t>(id)]);
            }
        }
        z.burningProps = std::move(kept);
    }
}

void CombatSystem::ApplyHit(int unitId, const HitPayload& h, Vector2 from, UnitSystem& units, EffectsSystem& effects) {
    const Unit* u = units.Get(unitId);
    if (u == nullptr || !u->alive) return;
    const Vector2 target = u->position;
    if (h.damage > 0.0f) {
        float damage = h.damage;
        bool empowered = false;
        if (h.bonusVsMask != 0 && (StatusMask(*u) & h.bonusVsMask) != 0) {
            damage *= 1.0f + h.bonusPct;
            empowered = true;
        }
        if (h.executeBelow > 0.0f && u->maxHp > 0.0f && u->hp / u->maxHp < h.executeBelow) {
            damage *= 1.0f + h.executeBonus;
            empowered = true;
        }
        bool crit = false;
        if (h.critChance > 0.0f) {
            critRng_ ^= critRng_ << 13;
            critRng_ ^= critRng_ >> 17;
            critRng_ ^= critRng_ << 5;
            if (static_cast<float>(critRng_ & 0xFFFFu) / 65536.0f < h.critChance) {
                damage *= h.critMultiplier;
                crit = true;
            }
        }
        Color number = empowered ? Color{255, 214, 90, 255} : MixColor(Color{255, 255, 255, 255}, ElementColor(h.element), 0.35f);
        if (crit) {
            number = Color{255, 96, 64, 255};
            effects.Text({target.x, target.y - u->radius - 34.0f}, "CRIT!", Color{255, 120, 80, 255}, 26.0f, 0.9f);
            effects.Sound("beast/impact_heavy", target, 4, 0.75f, 0.05f);
        }
        const DamageResult dealt = units.Damage(unitId, damage, number, effects, false, DamageSource::Pet, h.petTag);
        if (h.lifestealPct > 0.0f && dealt.dealt > 0.0f) lifesteal_.push_back({h.petTag, dealt.dealt * h.lifestealPct});
        if (!units.IsAlive(unitId)) return;
    }
    if (h.burnDps > 0.0f && h.burnDuration > 0.0f) units.ApplyStatus(unitId, StatusType::Burn, h.burnDuration, h.burnDps, 0.0f, h.burnStacks, h.petTag);
    if (h.infernoDps > 0.0f && h.infernoDuration > 0.0f) {
        units.ApplyStatus(unitId, StatusType::Inferno, h.infernoDuration, h.infernoDps, 0.0f, 1, h.petTag);
    }
    if (h.poisonDps > 0.0f && h.poisonDuration > 0.0f) {
        // Mythical Venom (2026-12-13): strength2 marks the poison of a Venom pet (its ticks play the corrosive hits).
        units.ApplyStatus(unitId, StatusType::Poison, h.poisonDuration, h.poisonDps, h.element == Element::Venom ? 1.0f : 0.0f,
                          h.poisonStacks, h.petTag);
    }
    if (h.slowPct > 0.0f && h.slowDuration > 0.0f) {
        const bool chilled = u->status.Has(StatusType::Chill);
        units.ApplyStatus(unitId, StatusType::Chill, h.slowDuration, h.slowPct, 0.0f, 1, h.petTag);
        if (h.element == Element::Ice || h.element == Element::Glacial) {
            Unit* iced = units.Get(unitId);
            iced->iceChillVisual = std::max(iced->iceChillVisual, h.slowDuration);
            if (!chilled) vfx::ChillOn(effects, target, u->radius, h.brittleIceSound);
        }
    }
    if (h.stunDuration > 0.0f) units.ApplyStatus(unitId, StatusType::Shock, h.stunDuration, 1.0f, 0.0f, 1, h.petTag);
    if (h.freezeDuration > 0.0f && h.glacial) {  // Mythical Glacial: 3 s, bosses 2.5 s, an ice tomb
        const bool frozen = u->status.Has(StatusType::Freeze);
        if (units.ApplyGlacialFreeze(unitId, h.petTag) && !frozen) {
            vfx::GlacialFreezeOn(effects, target, u->radius, u->isBoss);
        }
    } else if (h.freezeDuration > 0.0f) {
        const bool frozen = u->status.Has(StatusType::Freeze);
        units.ApplyStatus(unitId, StatusType::Freeze, h.freezeDuration, 1.0f, 0.0f, 1, h.petTag);
        if (!frozen && u->status.Has(StatusType::Freeze)) {
            units.Get(unitId)->brittleFreezeSound = h.brittleIceSound;
            vfx::FreezeOn(effects, target, u->radius, h.brittleIceSound);
        }
    }
    if (h.petrifyDuration > 0.0f) {
        const bool petrified = u->status.Has(StatusType::Petrify);  // a refresh does not re-form the stone
        units.ApplyStatus(unitId, StatusType::Petrify, h.petrifyDuration, 1.0f, 0.0f, 1, h.petTag);
        const Unit* stone = units.Get(unitId);
        if (!petrified && stone != nullptr && stone->status.Has(StatusType::Petrify)) {
            vfx::PetrifyOn(effects, stone->position, stone->radius);
        }
    }
    if (h.decayDuration > 0.0f) units.ApplyStatus(unitId, StatusType::Decay, h.decayDuration, h.decayHealPct, h.decayDefPct, 1, h.petTag);
    if (h.knockback > 0.0f) units.Knockback(unitId, Sub(target, from), h.knockback);
    // Pull: never past the origin (strength scales with the distance left).
    if (h.pull > 0.0f && DistanceSq(target, from) > 900.0f) {
        units.Knockback(unitId, Sub(from, target), std::min(h.pull, Distance(target, from) * 0.6f));
    }
}

int CombatSystem::HitCircle(Vector2 center, float radius, const HitPayload& payload, UnitSystem& units,
                            EffectsSystem& effects) {
    int count = 0;
    for (const Unit& u : units.Units()) {
        if (!u.alive) continue;
        const float r = radius + u.radius;
        if (DistanceSq(center, u.position) <= r * r) {
            ApplyHit(u.id, payload, center, units, effects);
            ++count;
        }
    }
    return count;
}

int CombatSystem::LashFromCyclone(const GroundZone& z, UnitSystem& units, EffectsSystem& effects) {
    // The Storm Pegasus' cyclone throws bolts out of its funnel at up to kMaxLashes enemies within kReach x its
    // radius (inside or just outside it), nearest first: 60 % of a tick and a short jolt (Shock).
    constexpr int kMaxLashes = 4;
    constexpr float kReach = 1.9f;
    std::vector<std::pair<float, int>> near;
    for (const Unit& u : units.Units()) {
        if (!u.alive) continue;
        const float r = z.radius * kReach + u.radius;
        const float d2 = DistanceSq(z.position, u.position);
        if (d2 <= r * r) near.emplace_back(d2, u.id);
    }
    std::sort(near.begin(), near.end());
    HitPayload jolt = z.tick;
    jolt.damage = z.tick.damage * 0.6f;
    jolt.pull = 0.0f;
    jolt.knockback = 0.0f;
    jolt.stunDuration = std::max(jolt.stunDuration, 0.25f);
    int count = 0;
    for (const auto& [d2, id] : near) {
        if (count >= kMaxLashes) break;
        const Unit* u = units.Get(id);
        if (u == nullptr || !u->alive) continue;
        const Vector2 at = u->position;
        vfx::ThunderCycloneLash(effects, z.position, z.radius, at, count);
        ApplyHit(id, jolt, z.position, units, effects);
        ++count;
    }
    return count;
}

int CombatSystem::HitCone(Vector2 origin, float angle, float spread, float range, const HitPayload& payload,
                          UnitSystem& units, EffectsSystem& effects) {
    int count = 0;
    for (const Unit& u : units.Units()) {
        if (!u.alive) continue;
        const Vector2 to = Sub(u.position, origin);
        const float dist = Length(to);
        if (dist > range + u.radius) continue;
        const float slack = dist > 1.0f ? std::atan(u.radius / dist) : kPi;
        if (AngleDiff(std::atan2(to.y, to.x), angle) <= spread * 0.5f + slack) {
            ApplyHit(u.id, payload, origin, units, effects);
            ++count;
        }
    }
    return count;
}

void CombatSystem::AddZone(const GroundZone& zone) {
    zones_.push_back(zone);
    zones_.back().signature = vfx::CurrentBeastSignature();
}

namespace {
// A Base Pet's shot lands: its personal mark (2026-12-07 review 2), on top of the projectile's own hit look.
void SignatureMark(const Projectile& p, EffectsSystem& effects, float power) {
    if (p.signature.empty()) return;
    const vfx::BeastSignature sig(p.signature);
    vfx::BeastSignatureHit(effects, p.element, p.position, std::atan2(p.velocity.y, p.velocity.x), 22.0f, power);
}
}  // namespace

void CombatSystem::Explode(const Projectile& p, const World& world, UnitSystem& units, EffectsSystem& effects) {
    SignatureMark(p, effects, 1.6f);
    HitCircle(p.position, p.explodeRadius, p.payload, units, effects);
    if (p.poolDuration > 0.0f) {
        GroundZone z;
        z.element = p.element;
        z.position = p.position;
        z.radius = p.poolRadius > 0.0f ? p.poolRadius : p.explodeRadius;
        z.duration = z.remaining = p.poolDuration;
        z.tickInterval = 0.5f;
        z.tickTimer = z.tickInterval;  // the explosion already hit this frame
        z.tick.element = p.element;
        z.tick.petTag = p.payload.petTag;
        z.tick.damage = p.poolDps * z.tickInterval;
        if (p.poolSlowPct > 0.0f) {
            z.tick.slowPct = p.poolSlowPct;
            z.tick.slowDuration = 0.8f;
        }
        z.visual = 6;  // beast pool (BeastVfx look)
        if (p.element == Element::Venom) {  // Mythical Venom: the corrosive pools keep piling poison on whoever stands in them
            z.tick.poisonDps = p.payload.poisonDps;
            z.tick.poisonDuration = std::min(2.0f, p.payload.poisonDuration);
            z.tick.poisonStacks = p.payload.poisonStacks;
            z.small = true;
        }
        AddZone(z);
        vfx::BeastPool(effects, p.element, z.position, z.radius, z.duration);
    }
    if (p.look == ProjectileLook::InfernoOrb) {
        GroundZone z;
        z.element = Element::Fire; z.position = p.position; z.radius = p.explodeRadius;
        z.duration = z.remaining = p.groundDuration;
        z.tickInterval = z.tickTimer = p.groundTickInterval;
        z.tick.element = Element::Fire;
        z.tick.petTag = p.payload.petTag;
        z.tick.damage = p.groundDps * z.tickInterval;
        z.tick.infernoDps = p.payload.infernoDps;
        z.tick.infernoDuration = 0.6f; // entrants ignite; initial hits keep their full 7s
        z.visual = 4;
        std::vector<int> candidates;
        world.QueryVisible({z.position.x - z.radius, z.position.y - z.radius, z.radius * 2.0f, z.radius * 2.0f}, candidates);
        for (int id : candidates) {
            const auto& prop = world.Props()[static_cast<std::size_t>(id)];
            if (!prop.active || (prop.kind != PropKind::Tree && prop.kind != PropKind::Log &&
                                prop.kind != PropKind::Rock && prop.kind != PropKind::Bush)) continue;
            const float reach = z.radius + std::max(prop.colliderRadius, prop.radius * 0.35f);
            if (DistanceSq(z.position, prop.position) <= reach * reach) z.burningProps.push_back(id);
        }
        AddZone(z);
        vfx::InfernoImpact(effects, p.position, p.explodeRadius, p.groundDuration);
        return;
    }
    if (p.look == ProjectileLook::Fireball) {
        vfx::FireballExplode(effects, p.position, p.explodeRadius);
        return;
    }
    if (p.look == ProjectileLook::PoisonOrb) {
        vfx::PoisonOrbBurst(effects, p.position, p.explodeRadius);
        return;
    }
    effects.Ring(p.position, p.explodeRadius, ElementColor(p.element), 0.35f);
    BurstStyle burst;
    burst.colorA = ElementColor(p.element);
    burst.colorB = ElementAccent(p.element);
    burst.speedMin = 60.0f;
    burst.speedMax = p.explodeRadius * 3.5f;
    burst.sizeMin = 3.0f;
    burst.sizeMax = 7.0f;
    burst.life = 0.5f;
    effects.Burst(p.position, 18, burst);
}

void CombatSystem::SpawnTrail(const Projectile& p, EffectsSystem& effects) {
    BurstStyle trail;
    trail.colorA = ElementColor(p.element);
    trail.colorB = ElementAccent(p.element);
    trail.speedMin = 5.0f;
    trail.speedMax = 40.0f;
    trail.sizeMin = p.radius * 0.25f;
    trail.sizeMax = p.radius * 0.5f;
    trail.life = 0.35f;
    trail.squares = p.look == ProjectileLook::Stone || p.look == ProjectileLook::Boulder;
    effects.Burst(p.position, 1, trail);
}

CombatEvents CombatSystem::Update(float dt, const World& world, UnitSystem& units, const Pet* pet,
                                  EffectsSystem& effects) {
    CombatEvents events;
    std::vector<int> scratch;

    for (Projectile& p : projectiles_) {
        if (!p.alive) continue;
        p.age += dt;
        p.spin += dt * 8.0f;

        if (p.homingPet) {
            if (pet == nullptr || pet->IsKnockedOut()) {
                p.alive = false;
                continue;
            }
            const Vector2 to = Sub(pet->position, p.position);
            const float dist = Length(to);
            if (dist <= pet->Radius() + p.radius) {
                p.alive = false;
                ++events.applesDelivered;
                continue;
            }
            p.velocity = Scale(to, p.speed / std::max(1.0f, dist));
        } else if (p.homingUnit >= 0) {
            const Unit* u = units.Get(p.homingUnit);
            if (u != nullptr && u->alive) {
                const Vector2 to = Sub(u->position, p.position);
                p.velocity = Scale(Normalize(to), p.speed);
            }
        }

        const Vector2 previous = p.position;
        const vfx::BeastSignature signature(p.signature);  // whose shot it is (visual only)
        const bool inferno = p.look == ProjectileLook::InfernoOrb;
        const bool tidal=p.look==ProjectileLook::TidalWave;
        Vector2 step = Scale(p.velocity, dt);
        if(tidal && Length(step)>p.range-p.traveled)step=Scale(Normalize(step),std::max(0.0f,p.range-p.traveled));
        if (inferno && Length(step) > p.range - p.traveled) step = Scale(Normalize(step), std::max(0.0f, p.range - p.traveled));
        p.position = Add(p.position, step);
        p.traveled += Length(step);
        const bool fireLook = p.look == ProjectileLook::FlameBolt || p.look == ProjectileLook::Fireball || inferno;
        const bool venomLook = p.look == ProjectileLook::Venom || p.look == ProjectileLook::PoisonOrb;
        const bool iceLook = p.look == ProjectileLook::Feather || p.look == ProjectileLook::Shard;
        const bool newLook=p.element==Element::Water || p.element==Element::Earth;
        // Base Pet signatures (2026-12-07): storm feathers, the eel's plasma, the tarantula's silk ball.
        const bool stormLook = p.look == ProjectileLook::StormFeather || p.look == ProjectileLook::Plasma;
        const bool plasmaLook = p.look == ProjectileLook::Plasma;
        const bool webLook = p.look == ProjectileLook::WebBall;
        const bool magmaLook = p.look == ProjectileLook::MagmaFeather || p.look == ProjectileLook::MagmaOrb || p.look == ProjectileLook::MagmaBolt;
        const bool glacialLook = p.look == ProjectileLook::GlacialShard || p.look == ProjectileLook::GlacialOrb || p.look == ProjectileLook::GlacialLance;
        const bool tidalLook = p.look == ProjectileLook::AbyssOrb || p.look == ProjectileLook::TideSpear;
        const bool thunderLook = p.look == ProjectileLook::ThunderQuill;
        const bool venomMythLook = p.look == ProjectileLook::VenomGlob || p.look == ProjectileLook::VenomSpike;
        if (venomMythLook || fireLook || venomLook || iceLook || newLook || stormLook || webLook || magmaLook || glacialLook || tidalLook || thunderLook) {
            // Visual-only comet tail history (60 Hz) and the travel emitter.
            p.trailTimer += dt;
            if (p.trailTimer >= 1.0f / 60.0f) {
                p.trailTimer = 0.0f;
                for (int i = static_cast<int>(p.trail.size()) - 1; i > 0; --i) p.trail[static_cast<std::size_t>(i)] = p.trail[static_cast<std::size_t>(i - 1)];
                p.trail[0] = p.position;
                p.trailCount = std::min(p.trailCount + 1, static_cast<int>(p.trail.size()));
            }
            if (venomMythLook) {
                vfx::VenomMythTravel(effects, p.position, p.velocity, p.radius, p.look == ProjectileLook::VenomSpike ? 1 : 0, dt, p.fxAccum);
            } else if (thunderLook) {
                vfx::ThunderTravel(effects, p.position, p.velocity, p.radius, 0, dt, p.fxAccum);
            } else if (tidalLook) {
                vfx::TidalTravel(effects, p.position, p.velocity, p.radius, p.look == ProjectileLook::TideSpear ? 1 : 0, dt, p.fxAccum);
            } else if (glacialLook) {
                vfx::GlacialTravel(effects, p.position, p.velocity, p.radius, static_cast<int>(p.look) - static_cast<int>(ProjectileLook::GlacialShard), dt, p.fxAccum);
            } else if (magmaLook) {
                vfx::MagmaTravel(effects, p.position, p.velocity, p.radius, p.look == ProjectileLook::MagmaFeather, dt, p.fxAccum);
            } else if (stormLook) {
                vfx::StormTravel(effects, p.position, p.velocity, plasmaLook, dt, p.fxAccum);
            } else if (webLook) {
                vfx::WebTravel(effects, p.position, p.velocity, dt, p.fxAccum);
            } else if (!p.signature.empty() && vfx::BeastTravel(effects, p.position, p.velocity, p.radius, dt)) {
                // the Base Pet's own trail
            } else if (tidal) {
                vfx::TidalSurgeTravel(effects, p.position, p.velocity, p.radius, dt);
            } else if(newLook) {
                vfx::ElementTravel(effects,p.element,p.position,p.velocity,p.homingUnit>=0,dt,p.fxAccum);
            } else if (fireLook) {
                vfx::FireTravel(effects, p.position, p.velocity, p.radius, p.look == ProjectileLook::Fireball || inferno, dt, p.fxAccum);
            } else if (iceLook) {
                vfx::IceTravel(effects, p.position, p.velocity, p.look == ProjectileLook::Shard, dt, p.fxAccum);
            } else {
                vfx::VenomTravel(effects, p.position, p.velocity, p.radius, p.look == ProjectileLook::PoisonOrb, dt, p.fxAccum);
            }
        } else if (static_cast<int>(p.age * 60.0f) % 2 == 0) {
            SpawnTrail(p, effects);
        }
        if (p.homingPet) continue;
        if(tidal){
            // Sweep a flat wave front: rectangular strip of width150, no spherical end-cap.
            const Vector2 axis=Normalize(p.velocity),side{-axis.y,axis.x};
            for(const auto& u:units.Units()){
                if(!u.alive || std::find(p.hits.begin(),p.hits.end(),u.id)!=p.hits.end())continue;
                const Vector2 rel=Sub(u.position,previous);
                const float along=rel.x*axis.x+rel.y*axis.y,across=std::fabs(rel.x*side.x+rel.y*side.y);
                if(along>=-u.radius && along<=Length(step)+u.radius && across<=p.radius+u.radius){
                    ApplyHit(u.id,p.payload,Sub(u.position,axis),units,effects);p.hits.push_back(u.id);
                    vfx::ElementHit(effects,Element::Water,u.position,false);
                }
            }
            if(p.traveled>=p.range-.001f){p.alive=false;effects.Sound("water/tidal_end",p.position,4,.7f);}
            continue;
        }

        if (inferno) {
            float contact = 2.0f;
            for (const Unit& u : units.Units()) {
                if (u.alive) contact = std::min(contact, SweepCircle(previous, step, u.position, p.radius + u.radius));
            }
            world.QueryColliders(Add(previous, Scale(step, 0.5f)), Length(step) * 0.5f + p.radius, scratch);
            for (int id : scratch) {
                const auto& prop = world.Props()[static_cast<std::size_t>(id)];
                if (prop.active) contact = std::min(contact, SweepCircle(previous, step, prop.position, p.radius + prop.colliderRadius));
            }
            if (contact <= 1.0f || p.traveled >= p.range - 0.001f) {
                if (contact <= 1.0f) p.position = Add(previous, Scale(step, contact));
                Explode(p, world, units, effects);
                p.alive = false;
            }
            continue;
        }

        // Units
        for (const Unit& u : units.Units()) {
            if (!u.alive || std::find(p.hits.begin(), p.hits.end(), u.id) != p.hits.end()) continue;
            if (p.homingUnit >= 0 && u.id != p.homingUnit) continue;
            const float r = p.radius + u.radius;
            if (DistanceSq(p.position, u.position) > r * r) continue;
            if (p.explodeRadius > 0.0f) {
                Explode(p, world, units, effects);
                p.alive = false;
                break;
            }
            ApplyHit(p.homingUnit >= 0 ? u.id : units.WeakPoint(u.id, p.position), p.payload, Sub(p.position, p.velocity), units, effects);
            SignatureMark(p, effects, p.homingUnit >= 0 ? 0.8f : 1.0f);
            if (!p.signature.empty() && !stormLook && !webLook) {
                // A Base Pet borrowing a starter's bolt (salamander ember, tarantula hairs, frog dart, octopus
                // ink): its own mark above replaces the starter's hit look.
                p.hits.push_back(u.id);
                if (!p.pierce) { p.alive = false; break; }
                continue;
            }
            if (stormLook || webLook) {
                if (stormLook) vfx::StormHit(effects, p.position, plasmaLook);
                else vfx::WebHit(effects, p.position);
                p.hits.push_back(u.id);
                if (!p.pierce) { p.alive = false; break; }
                continue;
            }
            if(newLook){vfx::ElementHit(effects,p.element,p.position,p.homingUnit>=0);p.hits.push_back(u.id);if(!p.pierce){p.alive=false;break;}continue;}
            if (p.look == ProjectileLook::FlameBolt || p.look == ProjectileLook::Venom || iceLook) {
                if (p.look == ProjectileLook::FlameBolt) vfx::FlameShotHit(effects, p.position);
                else if (iceLook) vfx::IceHit(effects, p.position, p.look == ProjectileLook::Shard);
                else vfx::VenomShotHit(effects, p.position);
                p.hits.push_back(u.id);
                if (!p.pierce) {
                    p.alive = false;
                    break;
                }
                continue;
            }
            BurstStyle hit;
            hit.colorA = ElementColor(p.element);
            hit.colorB = ElementAccent(p.element);
            hit.speedMin = 40.0f;
            hit.speedMax = 160.0f;
            hit.life = 0.35f;
            effects.Burst(p.position, 7, hit);
            p.hits.push_back(u.id);
            if (!p.pierce) {
                p.alive = false;
                break;
            }
        }
        if (!p.alive) continue;

        // Trees and rocks stop skill shots (homing basic attacks fly over them).
        const bool blocked = p.homingUnit < 0 && HitsWorld(world, p.position, p.radius * 0.6f, scratch);
        if (blocked || p.traveled >= p.range) {
            if(newLook)vfx::ElementHit(effects,p.element,p.position,p.homingUnit>=0);
            if (stormLook) vfx::StormHit(effects, p.position, plasmaLook);
            if (webLook) vfx::WebHit(effects, p.position);
            if (iceLook) vfx::IceHit(effects, p.position, p.look == ProjectileLook::Shard);
            // A basic attack that lost its target fizzles visibly instead of vanishing.
            if (p.look == ProjectileLook::FlameBolt) vfx::FlameShotHit(effects, p.position);
            if (p.look == ProjectileLook::Venom) vfx::VenomShotHit(effects, p.position);
            if (p.explodeRadius > 0.0f) Explode(p, world, units, effects);
            p.alive = false;
        }
    }
    projectiles_.erase(std::remove_if(projectiles_.begin(), projectiles_.end(), [](const Projectile& p) { return !p.alive; }),
                       projectiles_.end());

    for (GroundZone& z : zones_) {
        const vfx::BeastSignature signature(z.signature);  // whose ground it is (visual only)
        if (z.followPet) {  // Mythical Quake: Stone Fortress / Fortress Shell ride with their pet
            if (pet != nullptr && pet->Valid() && !pet->IsKnockedOut() && pet->Tag() == z.tick.petTag) z.position = pet->position;
            else z.remaining = std::min(z.remaining, 0.0f);
        }
        if(z.strikes>0){
            z.age+=dt;z.remaining-=dt;
            while(z.strikesDone<z.strikes && z.age+0.0001f>=z.strikesDone*z.tickInterval){
                // Each storm pulse strikes all currently living targets in the area.
                const bool magma = z.element == Element::Magma;  // Volcanic Eruption: burning rock rains down
                const bool glacial = z.element == Element::Glacial;  // Eternal Winter spears / Absolute Zero pillars
                const bool tidal = z.element == Element::Tidal;      // Kraken's Wrath: giant arms pound the field
                const bool thunder = z.element == Element::Thunder;  // Lightning Barrage / Wrath of the Storm: bolts
                const bool quake = z.element == Element::Quake;      // Worldbreaker boulders / Colossus pillars burst up
                const bool venom = z.element == Element::Venom;      // Eternal Venom torrents / Death Stare / venom spikes
                for (const auto& u : units.Units()) {
                    if (!u.alive || DistanceSq(u.position,z.position) > (z.radius+u.radius)*(z.radius+u.radius)) continue;
                    const Vector2 at = u.position;
                    ApplyHit(u.id,z.tick,z.position,units,effects);
                    if (magma) vfx::MagmaBomb(effects, at, 1.0f);
                    else if (glacial) vfx::GlacialStrikeFall(effects, at, 1.0f, z.style == 2);
                    else if (tidal) vfx::TidalStrikeFall(effects, at, 1.0f);
                    else if (thunder) vfx::ThunderStrikeFall(effects, at, 1.0f, z.style);
                    else if (quake) vfx::QuakeStrikeFall(effects, at, 1.0f, z.style);
                    else if (venom) vfx::VenomStrikeFall(effects, at, 1.0f, z.style);
                    else vfx::ElectricStrike(effects,{at.x-30,at.y-210},at,true);
                }
                if (magma || glacial || tidal || thunder || quake || venom) {  // and a few on empty ground, so the whole area erupts
                    for (int k = 0; k < (tidal ? 1 : 2); ++k) {
                        const float a = effects.RandomUnit() * kTau;
                        const float d = std::sqrt(effects.RandomUnit()) * z.radius * 0.9f;
                        const Vector2 p = Add(z.position, Scale(FromAngle(a), d));
                        if (magma) vfx::MagmaBomb(effects, p, 0.8f);
                        else if (glacial) vfx::GlacialStrikeFall(effects, p, 0.8f, z.style == 2);
                        else if (thunder) vfx::ThunderStrikeFall(effects, p, 0.8f, z.style);
                        else if (quake) vfx::QuakeStrikeFall(effects, p, 0.8f, z.style);
                        else if (venom) vfx::VenomStrikeFall(effects, p, 0.8f, z.style);
                        else vfx::TidalStrikeFall(effects, p, 0.8f);
                    }
                }
                ++z.strikesDone;
            }
            if (z.element == Element::Magma) {
                vfx::MagmaFieldTick(effects, z.position, z.radius, std::min({1.0f, z.age / 0.3f, z.remaining / 0.6f}), false, dt, z.fxAccum);
            } else if (z.element == Element::Glacial) {
                vfx::GlacialFieldTick(effects, z.position, z.radius, std::min({1.0f, z.age / 0.3f, z.remaining / 0.6f}), false, dt, z.fxAccum);
            } else if (z.element == Element::Tidal) {
                vfx::TidalFieldTick(effects, z.position, z.radius, std::min({1.0f, z.age / 0.3f, z.remaining / 0.6f}), 0, false, dt, z.fxAccum);
            } else if (z.element == Element::Thunder) {
                vfx::ThunderFieldTick(effects, z.position, z.radius, std::min({1.0f, z.age / 0.3f, z.remaining / 0.6f}), z.style == 2 ? 4 : 0,
                                      false, dt, z.fxAccum);
            } else if (z.element == Element::Quake) {
                vfx::QuakeFieldTick(effects, z.position, z.radius, std::min({1.0f, z.age / 0.3f, z.remaining / 0.6f}), z.style, false, dt, z.fxAccum);
            } else if (z.element == Element::Venom) {
                vfx::VenomFieldTick(effects, z.position, z.radius, std::min({1.0f, z.age / 0.3f, z.remaining / 0.6f}), z.style, false, dt, z.fxAccum);
            }
            if (z.remaining <= 0.0f && z.endBurst) {  // Wrath of the Storm: the final thunderclap; Worldbreaker: the collapse
                HitCircle(z.position, z.radius, z.endHit, units, effects);
                if (z.element == Element::Quake) vfx::QuakeCollapse(effects, z.position, z.radius, z.style);
                else if (z.element == Element::Venom) vfx::VenomBurst(effects, z.position, z.radius, z.style);
                else vfx::ThunderClap(effects, z.position, z.radius);
            }
            continue;
        }
        z.remaining -= dt;
        z.age += dt;
        z.tickTimer -= dt;
        if (!z.inert && z.tickTimer <= 0.0f) {
            z.tickTimer += z.tickInterval;
            if (z.wall) {
                // Earth Guardian: the walls shove anyone inside back out through the ring and keep them out.
                for (const Unit& u : units.Units()) {
                    if (!u.alive) continue;
                    const float d = Distance(u.position, z.position);
                    if (d >= z.radius + u.radius * 0.4f) continue;
                    const Vector2 out = d > 1.0f ? Sub(u.position, z.position) : Vector2{1.0f, 0.0f};
                    // strength 1.2 x the distance to clear: knockback travels ~6/7 of its strength
                    units.Knockback(u.id, out, std::clamp((z.radius + u.radius - d) * 1.2f, 40.0f, 240.0f));
                }
            } else {
                HitCircle(z.position, z.radius, z.tick, units, effects);
            }
            if (z.element == Element::Thunder && z.style == 1 && !z.small) LashFromCyclone(z, units, effects);
        }
        // Element particles rising from the zone.
        if (z.element == Element::Magma) {  // Mythical Magma: lava pools, fissures, the Cerberus lava trail
            vfx::MagmaFieldTick(effects, z.position, z.radius, std::min({1.0f, z.age / 0.3f, z.remaining / 0.6f}), z.small, dt, z.fxAccum);
        } else if (z.element == Element::Tidal) {  // Mythical Tidal: whirlpools, churned water, the flood
            vfx::TidalFieldTick(effects, z.position, z.radius, std::min({1.0f, z.age / 0.3f, z.remaining / 0.6f}), z.style, z.small, dt, z.fxAccum);
        } else if (z.element == Element::Thunder) {  // Mythical Thunder: the cyclone, charged ground, the trails
            vfx::ThunderFieldTick(effects, z.position, z.radius, std::min({1.0f, z.age / 0.3f, z.remaining / 0.6f}), z.style, z.small, dt, z.fxAccum);
        } else if (z.element == Element::Quake) {  // Mythical Quake: fortress aura, shell, walls, broken ground, dust whirl
            vfx::QuakeFieldTick(effects, z.position, z.radius, std::min({1.0f, z.age / 0.3f, z.remaining / 0.6f}), z.style, z.small, dt, z.fxAccum);
        } else if (z.element == Element::Venom) {  // Mythical Venom: corrosive pools, toxic clouds, the plague
            vfx::VenomFieldTick(effects, z.position, z.radius, std::min({1.0f, z.age / 0.3f, z.remaining / 0.6f}), z.style, z.small, dt, z.fxAccum);
        } else if (z.element == Element::Glacial) {  // Mythical Glacial: frozen ground, blizzard, the Qilin ice trail
            vfx::GlacialFieldTick(effects, z.position, z.radius, std::min({1.0f, z.age / 0.3f, z.remaining / 0.6f}), z.small, dt, z.fxAccum);
        } else if (z.style == 1) {
            vfx::WebZoneTick(effects, z.position, z.radius, std::min({1.0f, z.age / 0.5f, z.remaining / 0.6f}), dt, z.fxAccum);
        } else if (z.style == 2) {
            vfx::FrogRainTick(effects, z.position, z.radius, z.age, dt, z.duration);
        } else if (z.style >= 3) {
            vfx::BeastStyleZoneTick(effects, z.style, z.position, z.radius, std::min({1.0f, z.age / 0.3f, z.remaining / 0.6f}), dt);
        } else if (z.visual == 2 || z.visual == 4) {
            vfx::InfernoBurning(effects, z.position, z.radius, std::min(1.0f, z.remaining / 0.6f), dt, z.fxAccum);
            if (z.visual == 4 && z.remaining <= 0.0f) effects.Sound("fire/fizzle", z.position, 2, 0.4f);
        } else if (z.element == Element::Fire && z.small) {
            vfx::FireTrailPatch(effects, z.position, z.radius, dt, z.fxAccum);
        } else if (z.element == Element::Poison && !z.small) {
            vfx::ToxicPoolTick(effects, z.position, z.radius, std::min({1.0f, z.age / 0.3f, z.remaining / 0.6f}), dt, z.fxAccum);
            if (z.remaining <= 0.0f) vfx::ToxicPoolEnd(effects, z.position, z.radius);
        } else if (z.element == Element::Ice) {
            vfx::FrozenFieldTick(effects, z.position, z.radius, dt, z.fxAccum);
            if (z.remaining <= 0.0f) {
                if (z.visual == 3) effects.Sound("ice/fracture_thaw", z.position, 3, 0.55f);
                else vfx::FrozenFieldEnd(effects, z.position, z.radius);
            }
        } else if (z.visual == 6) {
            vfx::BeastZoneTick(effects, z.element, z.position, z.radius, std::min({1.0f, z.age / 0.3f, z.remaining / 0.6f}), dt, z.fxAccum);
        } else if (static_cast<int>(z.age * 30.0f) % (z.small ? 4 : 2) == 0) {
            BurstStyle mote;
            mote.colorA = ElementColor(z.element);
            mote.colorB = ElementAccent(z.element);
            mote.speedMin = 10.0f;
            mote.speedMax = 50.0f;
            mote.sizeMin = 2.0f;
            mote.sizeMax = z.small ? 4.0f : 5.0f;
            mote.life = 0.6f;
            const float a = z.age * 7.3f;
            const float d = z.radius * 0.8f * std::fabs(std::sin(z.age * 3.1f));
            effects.Burst(Add(z.position, Scale(FromAngle(a), d)), 1, mote);
        }
        if (z.remaining <= 0.0f && z.endBurst) {  // Maelstrom: the whirlpool collapses in a burst of water pressure
            HitCircle(z.position, z.radius, z.endHit, units, effects);
            if (z.element == Element::Thunder) vfx::ThunderClap(effects, z.position, z.radius);
            else if (z.element == Element::Quake) vfx::QuakeCollapse(effects, z.position, z.radius, z.style);  // Fortress Shell
            else if (z.element == Element::Venom) vfx::VenomBurst(effects, z.position, z.radius, z.style);
            else vfx::TidalCollapse(effects, z.position, z.radius);
        }
        if (z.remaining <= 0.0f && z.endFreeze > 0.0f) {
            HitPayload freeze;
            freeze.petTag = z.tick.petTag;
            freeze.element = z.element;
            freeze.freezeDuration = z.endFreeze;
            freeze.glacial = z.element == Element::Glacial;
            const int frozen = HitCircle(z.position, z.radius, freeze, units, effects);
            if (frozen > 0 && z.element != Element::Ice) effects.Ring(z.position, z.radius, Color{220, 248, 255, 255}, 0.5f);
        }
    }
    zones_.erase(std::remove_if(zones_.begin(), zones_.end(), [](const GroundZone& z) { return z.remaining <= 0.0f; }),
                 zones_.end());
    return events;
}

}  // namespace elymon
