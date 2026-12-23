#include "systems/SkillSystem.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "core/Config.h"
#include "core/MathUtils.h"
#include "entities/Pet.h"
#include "entities/Player.h"
#include "systems/CombatSystem.h"
#include "systems/EffectsSystem.h"
#include "systems/UnitSystem.h"
#include "systems/VfxLibrary.h"
#include "systems/ElementVfx.h"
#include "systems/BeastVfx.h"
#include "systems/MythicVfx.h"

namespace elymon {

using namespace elymon::math;

namespace {
ProjectileLook LookFor(Element e, bool basic) {
    switch (e) {
        case Element::Fire: return basic ? ProjectileLook::FlameBolt : ProjectileLook::Fireball;
        case Element::Ice: return basic ? ProjectileLook::Feather : ProjectileLook::Shard;
        case Element::Water: return basic ? ProjectileLook::Bubble : ProjectileLook::WaterJet;
        case Element::Earth: return basic ? ProjectileLook::Stone : ProjectileLook::Boulder;
        case Element::Poison: return basic ? ProjectileLook::Venom : ProjectileLook::PoisonOrb;
        default: return ProjectileLook::Orb;
    }
}

// skills.json "look": projectile art by name (Base Pet Expansion), empty = element default.
ProjectileLook LookByName(const std::string& look, Element e, bool basic) {
    if (look == "feather") return ProjectileLook::Feather;
    if (look == "shard") return ProjectileLook::Shard;
    if (look == "bubble") return ProjectileLook::Bubble;
    if (look == "stone") return ProjectileLook::Stone;
    if (look == "boulder") return ProjectileLook::Boulder;
    if (look == "venom") return ProjectileLook::Venom;
    if (look == "poisonOrb") return ProjectileLook::PoisonOrb;
    if (look == "flameBolt") return ProjectileLook::FlameBolt;
    if (look == "fireball") return ProjectileLook::Fireball;
    if (look == "waterJet") return ProjectileLook::WaterJet;
    if (look == "orb") return ProjectileLook::Orb;
    if (look == "stormFeather") return ProjectileLook::StormFeather;
    if (look == "plasma") return ProjectileLook::Plasma;
    if (look == "webBall") return ProjectileLook::WebBall;
    if (look == "magmaFeather") return ProjectileLook::MagmaFeather;
    if (look == "magmaOrb") return ProjectileLook::MagmaOrb;
    if (look == "magmaBolt") return ProjectileLook::MagmaBolt;
    if (look == "glacialShard") return ProjectileLook::GlacialShard;
    if (look == "glacialOrb") return ProjectileLook::GlacialOrb;
    if (look == "glacialLance") return ProjectileLook::GlacialLance;
    if (look == "abyssOrb") return ProjectileLook::AbyssOrb;
    if (look == "tideSpear") return ProjectileLook::TideSpear;
    if (look == "thunderQuill") return ProjectileLook::ThunderQuill;
    if (look == "venomGlob") return ProjectileLook::VenomGlob;
    if (look == "venomSpike") return ProjectileLook::VenomSpike;
    return LookFor(e, basic);
}

constexpr Color kHealText{120, 240, 130, 255};
constexpr Color kShieldText{130, 200, 255, 255};
constexpr Color kBuffText{255, 236, 140, 255};

// Visual area of a charging Ultimate (same numbers as the gameplay hit test).
vfx::ChargeArea ChargeAreaOf(const Pet& pet, const SkillData& s, int r) {
    vfx::ChargeArea area;
    area.at = pet.position;
    Vector2 dir = Sub(pet.chargeAim, pet.position);
    area.angle = LengthSq(dir) < 1.0f ? pet.facing : std::atan2(dir.y, dir.x);
    area.radius = s.Get("radius", r, 0.0f);
    area.range = s.Get("range", r, 0.0f);
    area.spread = s.Get("angle", r, 0.0f) * kDegToRad;
    if(s.id=="tidal_surge" || s.id=="earthen_rupture") area.angle=std::atan2(pet.chargeDirection.y,pet.chargeDirection.x);
    if(s.id=="thunderstorm") area.at=pet.chargeAim;
    if (s.id == "inferno") {
        area.angle = std::atan2(pet.chargeDirection.y, pet.chargeDirection.x);
        area.radius = s.Get("projectileRadius", r, 28.0f) * 1.5f;
    }
    if (!s.fx.empty()) {
        area.fx = s.fx;
        area.element = s.element;
        area.angle = std::atan2(pet.chargeDirection.y, pet.chargeDirection.x);
        if (s.behavior == SkillBehavior::GroundZone && s.targeting != SkillTargeting::SelfArea) area.at = pet.chargeAim;
    }
    return area;
}
}  // namespace

void SkillSystem::Init(const PetDatabase* database, const PetRulesConfig* rules) {
    db_ = database;
    rules_ = rules;
}

const SkillData* SkillSystem::Skill(const Pet& pet, SkillSlot slot) const {
    if (db_ == nullptr || !pet.Valid()) return nullptr;
    const std::string& id = pet.SkillId(slot);
    return id.empty() ? nullptr : db_->Skill(id);
}

const SkillData* SkillSystem::BasicAttack(const Pet& pet) const {
    return (db_ != nullptr && pet.Valid()) ? db_->Skill(pet.Data()->basicAttack) : nullptr;
}

const SkillData* SkillSystem::Passive(const Pet& pet) const {
    return (db_ != nullptr && pet.Valid()) ? db_->Skill(pet.Data()->passive) : nullptr;
}

HitPayload SkillSystem::Payload(const SkillData& s, int r, const Pet& pet) const {
    HitPayload h;
    h.element = s.element;
    h.petTag = pet.Tag();
    h.brittleIceSound = s.id == "ice_shard" || s.id == "frost_wind" || s.id == "glacial_bloom";
    h.glacial = s.element == Element::Glacial;
    const float atk = pet.Attack();
    h.damage = s.Get("damage", r) + s.Get("attackScaling", r) * atk;
    if (s.Has("burnDps")) {
        h.burnDps = s.Get("burnDps", r) + s.Get("burnAttackScaling", r) * atk;
        h.burnDuration = s.Get("burnDuration", r, 3.0f);
        h.burnStacks = static_cast<int>(s.Get("maxStacks", r, 1.0f));
    }
    if (s.Has("infernoDps")) {
        h.infernoDps = s.Get("infernoDps", r);
        h.infernoDuration = s.Get("infernoDuration", r, 4.0f);
    }
    if (s.Has("poisonDps")) {
        h.poisonDps = s.Get("poisonDps", r) + s.Get("poisonAttackScaling", r) * atk;
        h.poisonDuration = s.Get("poisonDuration", r, 4.0f);
        h.poisonStacks = static_cast<int>(s.Get("maxStacks", r, 3.0f));
    }
    if (s.Has("slowPct")) {
        h.slowPct = s.Get("slowPct", r) / 100.0f;
        h.slowDuration = s.Get("slowDuration", r, 1.5f);
    }
    h.stunDuration = s.Get("stunDuration", r);
    if (s.behavior != SkillBehavior::GroundZone) h.freezeDuration = s.Get("freezeDuration", r);
    h.petrifyDuration = s.Get("petrifyDuration", r);
    h.knockback = s.Get("knockback", r);
    if (s.Has("healingReductionPct") || s.Has("defenseReductionPct")) {
        h.decayHealPct = s.Get("healingReductionPct", r) / 100.0f;
        h.decayDefPct = s.Get("defenseReductionPct", r) / 100.0f;
        h.decayDuration = s.Get("duration", r, 5.0f);
    }
    // Base Pet Expansion
    h.lifestealPct = s.Get("lifestealPct", r) / 100.0f;
    h.pull = s.Get("pull", r);
    if (s.Has("bonusVsStatus")) {
        h.bonusVsMask = static_cast<int>(s.Get("bonusVsStatus", r));
        h.bonusPct = s.Get("bonusPct", r) / 100.0f;
    }
    if (s.Has("critPct")) {  // Jaguar Skull Crusher / Thunder Ambush
        h.critChance = s.Get("critPct", r) / 100.0f;
        h.critMultiplier = s.Get("critMultiplier", r, 1.75f);
    }
    if (s.Has("executeBelowPct")) {
        h.executeBelow = s.Get("executeBelowPct", r) / 100.0f;
        h.executeBonus = s.Get("bonusPct", r) / 100.0f;
    }
    return h;
}

HitPayload SkillSystem::BasicPayload(const Pet& pet) const {
    HitPayload h;
    const SkillData* basic = BasicAttack(pet);
    h.element = basic != nullptr ? basic->element : Element::Neutral;
    h.petTag = pet.Tag();
    h.damage = pet.Attack();
    const SkillData* passive = Passive(pet);
    if (passive != nullptr && passive->passive == PassiveEffect::OnHitStatus) {
        HitPayload extra = Payload(*passive, 0, pet);
        extra.damage = 0.0f;
        h.Merge(extra);
    }
    return h;
}

Vector2 SkillSystem::GroundPoint(const Pet& pet, const SkillData& skill, int r, Vector2 aim) const {
    const float range = skill.Get("range", r, 300.0f);
    const Vector2 to = Sub(aim, pet.position);
    const float dist = Length(to);
    if (dist <= range) return aim;
    return Add(pet.position, Scale(to, range / dist));
}

int SkillSystem::UnitTarget(const Pet& pet, const SkillData& skill, int r, Vector2 aim, const UnitSystem& units) const {
    const float range = skill.Get("range", r, 300.0f);
    // Prefer the enemy under / near the cursor, as long as it is in range of the pet.
    const int nearCursor = units.NearestTo(aim, 160.0f);
    if (const Unit* u = units.Get(nearCursor)) {
        if (Distance(u->position, pet.position) <= range + u->radius) return nearCursor;
    }
    if (pet.targetUnit >= 0 && units.IsAlive(pet.targetUnit)) {
        const Unit* u = units.Get(pet.targetUnit);
        if (Distance(u->position, pet.position) <= range + u->radius) return pet.targetUnit;
    }
    return units.NearestTo(pet.position, range);
}

SkillSystem::DashPlan SkillSystem::PlanDash(const Pet& pet, const SkillData& skill, int r, Vector2 aim,
                                            const UnitSystem& units) const {
    DashPlan plan;
    const float maxDist = skill.Get("dashDistance", r, 250.0f);
    const bool leap = skill.Get("leap", r) > 0.0f;
    const Vector2 to = Sub(aim, pet.position);
    const float len = Length(to);
    plan.direction = len > 1.0f ? Scale(to, 1.0f / len) : FromAngle(pet.facing);
    plan.distance = std::clamp(len, std::min(leap ? 70.0f : 90.0f, maxDist), maxDist);
    if (skill.slot != "R") return plan;

    // 1) The enemy under / near the aim, if the dash can reach it.
    int best = -1;
    const int nearAim = units.NearestTo(aim, 160.0f);
    if (const Unit* u = units.Get(nearAim)) {
        if (Distance(u->position, pet.position) <= maxDist + u->radius) best = nearAim;
    }
    // 2) Otherwise the first enemy in a lane along the aim (an enemy right in front, the cursor beyond it).
    if (best < 0) {
        const float lane = std::max(60.0f, skill.Get("pathWidth", r, 60.0f) * 0.5f);
        float bestAlong = maxDist;
        for (const Unit& u : units.Units()) {
            if (!u.alive || u.dormant) continue;
            const Vector2 d = Sub(u.position, pet.position);
            const float along = Dot(d, plan.direction);
            if (along <= 0.0f || along - u.radius > bestAlong) continue;
            if (std::fabs(d.x * plan.direction.y - d.y * plan.direction.x) > lane + u.radius) continue;
            bestAlong = along - u.radius;
            best = u.id;
        }
    }
    const Unit* u = units.Get(best);
    if (u == nullptr) return plan;
    const Vector2 d = Sub(u->position, pet.position);
    const float dist = Length(d);
    plan.target = best;
    if (dist > 1.0f) plan.direction = Scale(d, 1.0f / dist);
    // A leap lands on top of the target; a charge stops as it rams into it (its path has already hit it).
    const float stop = (u->radius + pet.Radius()) * (leap ? 0.3f : 0.7f);
    plan.distance = std::clamp(dist - stop, std::min(30.0f, maxDist), maxDist);
    return plan;
}

CastResult SkillSystem::CanCast(const Pet& pet, SkillSlot slot) const {
    if (!pet.Valid()) return CastResult::NoSkill;
    if (pet.IsKnockedOut()) return CastResult::KnockedOut;
    if (Skill(pet, slot) == nullptr) return CastResult::NoSkill;
    if (pet.SkillRank(slot) <= 0) return CastResult::NotLearned;
    if (pet.Charging()) return CastResult::Charging;
    if (pet.CooldownRemaining(slot) > 0.0f) return CastResult::OnCooldown;
    if (!pet.status.CanCast() || pet.dashing || pet.emergeTimer > 0.0f) return CastResult::CannotAct;
    return CastResult::Cast;
}

CastResult SkillSystem::Cast(Pet& pet, SkillSlot slot, Vector2 aim, Player& player, UnitSystem& units,
                             CombatSystem& combat, EffectsSystem& effects) const {
    const CastResult check = CanCast(pet, slot);
    if (check != CastResult::Cast) return check;
    const SkillData& s = *Skill(pet, slot);
    const int r = pet.SkillRank(slot) - 1;
    Vector2 dir = Sub(aim, pet.position);
    if (LengthSq(dir) < 1.0f) dir = FromAngle(pet.facing);
    const float angle = std::atan2(dir.y, dir.x);

    // Ultimates with a charge: cooldown starts now, the effect fires in UpdateCharge.
    const float charge = s.Get("chargeTime", r);
    if (charge > 0.0f) {
        pet.chargeSlot = static_cast<int>(slot);
        pet.chargeRemaining = charge;
        pet.chargeTotal = charge;
        pet.chargeAim = aim;
        if (s.behavior == SkillBehavior::GroundZone) pet.chargeAim = GroundPoint(pet, s, r, aim);  // Thunderstorm + beast zones
        pet.chargeDirection = FromAngle(angle);
        // A dash Ultimate turns towards the enemy it will land on (re-aimed when it fires, in Execute).
        if (s.behavior == SkillBehavior::Dash) pet.chargeDirection = PlanDash(pet, s, r, aim, units).direction;
        pet.chargeFx = 0.0f;
        pet.StartCooldown(slot, s.Get("cooldown", r, 60.0f));
        pet.facing = std::atan2(pet.chargeDirection.y, pet.chargeDirection.x);
        pet.castAnim = 1.0f;
        pet.castTimer = charge + (rules_ != nullptr ? rules_->castTime : 0.0f);  // stands still while charging
        {
            const vfx::BeastSignature signature(pet.Data() != nullptr ? pet.Data()->id : std::string());
            vfx::UltimateChargeStart(effects, s.id, ChargeAreaOf(pet, s, r));
        }
        return CastResult::Cast;
    }

    const CastResult result = Execute(pet, s, r, aim, player, units, combat, effects);
    if (result != CastResult::Cast) return result;
    pet.StartCooldown(slot, s.Get("cooldown", r, 8.0f));
    pet.facing = angle;
    pet.castAnim = 1.0f;
    if (!pet.dashing && rules_ != nullptr) pet.castTimer = rules_->castTime;
    return CastResult::Cast;
}

ChargeEvent SkillSystem::UpdateCharge(Pet& pet, float dt, Player& player, UnitSystem& units, CombatSystem& combat,
                                      EffectsSystem& effects) const {
    const vfx::BeastSignature signature(pet.Data() != nullptr ? pet.Data()->id : std::string());  // personal hit marks
    if (!pet.Charging()) return ChargeEvent::None;
    const SkillSlot slot = static_cast<SkillSlot>(pet.chargeSlot);
    const SkillData* s = Skill(pet, slot);
    auto cancel = [&](float cooldown) {
        pet.chargeSlot = -1;
        pet.chargeRemaining = 0.0f;
        pet.castTimer = 0.0f;
        pet.StartCooldown(slot, cooldown);
        if (s != nullptr && s->id == "glacial_bloom") {
            effects.Sound("ice/fracture_thaw", pet.position, 2, 0.4f);
        } else if(s != nullptr && (s->element==Element::Water || s->element==Element::Earth || s->element==Element::Lightning)) {
            vfx::ElementBuff(effects,s->element,pet.position,pet.Radius(),true);
        } else {
            vfx::ChargeFizzle(effects, pet.position, s != nullptr && s->element == Element::Poison);
        }
        return ChargeEvent::Cancelled;
    };
    if (s == nullptr) {
        pet.chargeSlot = -1;
        return ChargeEvent::None;
    }
    if (pet.IsKnockedOut()) return cancel(0.0f);
    if (!pet.status.CanCast()) return cancel(kChargeCancelCooldown);  // Freeze / Shock / Petrify / Silence

    const int r = std::max(0, pet.SkillRank(slot) - 1);
    pet.chargeRemaining -= dt;
    const float progress = 1.0f - std::max(0.0f, pet.chargeRemaining) / std::max(0.01f, pet.chargeTotal);
    vfx::UltimateCharge(effects, s->id, ChargeAreaOf(pet, *s, r), progress, dt, pet.chargeFx);
    if (pet.chargeRemaining > 0.0f) return ChargeEvent::None;

    pet.chargeSlot = -1;
    pet.chargeRemaining = 0.0f;
    Execute(pet, *s, r, pet.chargeAim, player, units, combat, effects);
    pet.castAnim = 1.0f;
    return ChargeEvent::Fired;
}

bool SkillSystem::HasOwnEffects(const SkillData& s) {
    // Elements with VFX v2 presets and their own sounds: all six starters (D3-D5). Other elements
    // (future pets) fall back to the Phase 3 Burst / Ring / Cone / Bolt effects in Execute().
    return s.element == Element::Fire || s.element == Element::Poison || s.element == Element::Ice ||
           s.element == Element::Water || s.element == Element::Earth || s.element == Element::Lightning;
}

CastResult SkillSystem::Execute(Pet& pet, const SkillData& s, int r, Vector2 aim, Player& player, UnitSystem& units,
                                CombatSystem& combat, EffectsSystem& effects) const {
    const vfx::BeastSignature signature(pet.Data() != nullptr ? pet.Data()->id : std::string(), s.slot == "R");  // personal hit marks
    const bool fire = HasOwnEffects(s) && s.element == Element::Fire;
    const bool venom = HasOwnEffects(s) && s.element == Element::Poison;
    const bool ice = s.element == Element::Ice;
    const bool water=s.element==Element::Water, earth=s.element==Element::Earth, electric=s.element==Element::Lightning;
    const Color color = CombatSystem::ElementColor(s.element);
    const Color accent = CombatSystem::ElementAccent(s.element);

    Vector2 dir = Sub(aim, pet.position);
    if (LengthSq(dir) < 1.0f) dir = FromAngle(pet.facing);
    dir = Normalize(dir);
    if (s.id == "inferno" || s.id=="tidal_surge" || s.id=="earthen_rupture") dir = pet.chargeDirection;
    // Base Pet Expansion: skills with an fx use the shared beast presentation (BeastVfx).
    const bool beast = !s.fx.empty();
    if (beast && s.Get("chargeTime", r) > 0.0f && s.behavior != SkillBehavior::GroundZone) dir = pet.chargeDirection;
    const float angle = std::atan2(dir.y, dir.x);

    BurstStyle burst;
    burst.colorA = color;
    burst.colorB = accent;

    switch (s.behavior) {
        case SkillBehavior::Projectile: {
            if (beast) {
                const int count = std::max(1, static_cast<int>(s.Get("count", r, 1.0f)));
                const float fan = s.Get("spreadAngle", r, 28.0f) * kDegToRad;
                Projectile p;
                p.look = LookByName(s.look, s.element, false);
                p.element = s.element;
                p.position = Add(pet.position, Scale(dir, pet.Radius()));
                p.speed = s.Get("speed", r, 600.0f);
                p.radius = s.Get("projectileRadius", r, 14.0f);
                p.range = s.Get("range", r, 450.0f);
                p.pierce = s.Get("pierce", r) > 0.0f;
                p.explodeRadius = s.Get("explodeRadius", r);
                p.payload = Payload(s, r, pet);
                p.signature = vfx::CurrentBeastSignature();
                p.poolDuration = s.Get("poolDuration", r);
                p.poolDps = s.Get("poolDps", r);
                p.poolRadius = s.Get("poolRadius", r);
                if (p.poolDuration > 0.0f) p.poolSlowPct = s.Get("slowPct", r) / 100.0f;
                for (int i = 0; i < count; ++i) {
                    const float a = count > 1 ? angle + (static_cast<float>(i) / static_cast<float>(count - 1) - 0.5f) * fan : angle;
                    Projectile shot = p;
                    shot.velocity = Scale(FromAngle(a), p.speed);
                    combat.Fire(shot);
                }
                vfx::BeastCast(effects, s.fx, s.element, p.position, angle, pet.Radius());
                break;
            }
            Projectile p;
            p.look = LookFor(s.element, false);
            p.element = s.element;
            p.position = Add(pet.position, Scale(dir, pet.Radius()));
            p.speed = s.Get("speed", r, 600.0f);
            p.velocity = Scale(dir, p.speed);
            p.radius = s.Get("projectileRadius", r, 14.0f);
            p.range = s.Get("range", r, 450.0f);
            p.pierce = s.Get("pierce", r) > 0.0f;
            p.explodeRadius = s.Get("explodeRadius", r);
            p.payload = Payload(s, r, pet);
            if (s.id == "inferno") {
                p.look = ProjectileLook::InfernoOrb;
                p.groundDuration = s.Get("duration", r, 7.0f);
                p.groundDps = s.Get("tickDamage", r);
                p.groundTickInterval = s.Get("tickInterval", r, 0.5f);
            }
            if(s.id=="tidal_surge") {
                p.look=ProjectileLook::TidalWave; p.position=pet.position;
                const float heal=s.Get("heal",r)+s.Get("healScaling",r)*pet.Attack();
                if(Distance(player.Position(),pet.position)<=s.Get("healRadius",r,450)) {
                    player.Heal(heal);vfx::WaterHeal(effects,player.Position(),player.Radius());
                }
                pet.Heal(heal);vfx::WaterHeal(effects,pet.position,pet.Radius());
            }
            combat.Fire(p);
            if (s.id == "inferno") {
                vfx::InfernoLaunch(effects, p.position, angle);
            } else if(s.id=="tidal_surge") {
                vfx::TidalLaunch(effects,p.position,angle);
            } else if(water || earth) {
                vfx::ElementCast(effects,s.element,p.position,angle,false);
            } else if (fire) {
                vfx::FireballCast(effects, p.position, angle);
            } else if (venom) {
                vfx::PoisonOrbCast(effects, p.position, angle);
            } else if (ice) {
                vfx::IceCast(effects, p.position, angle, true);
            } else {
                burst.speedMax = 120.0f;
                effects.Burst(p.position, 8, burst);
            }
            break;
        }
        case SkillBehavior::Cone: {
            const float range = s.Get("range", r, 200.0f);
            const float spread = s.Get("angle", r, 60.0f) * kDegToRad;
            if (beast) {
                // The pet's own mark lands on every target the fan catches (before the hit can kill it).
                for (const Unit& u : units.Units()) {
                    if (!u.alive) continue;
                    const Vector2 to = Sub(u.position, pet.position);
                    const float dist = Length(to);
                    if (dist > range + u.radius) continue;
                    const float slack = dist > 1.0f ? std::atan(u.radius / dist) : kPi;
                    const float off = std::fabs(std::remainder(std::atan2(to.y, to.x) - angle, kTau));
                    if (off <= spread * 0.5f + slack) {
                        const float size = std::max(22.0f, u.radius * 0.9f);
                        if (s.fx == "spit") vfx::HairFlickHit(effects, u.position, angle, size);  // Tarantula Hair Flick
                        else vfx::BeastSignatureHit(effects, s.element, u.position, angle, size, 1.15f);
                    }
                }
            }
            combat.HitCone(pet.position, angle, spread, range, Payload(s, r, pet), units, effects);
            if (beast) {
                vfx::BeastCone(effects, s.fx, s.element, pet.position, angle, spread, range);
                break;
            }
            if(earth){vfx::EarthSlam(effects,pet.position,range,angle,spread);break;}
            if (fire) {
                vfx::FlameWave(effects, Add(pet.position, Scale(dir, pet.Radius() * 0.8f)), angle, spread, range);
                break;
            }
            if (venom) {  // Cobra Ultimate: Petrifying Venom fan
                vfx::PetrifyingVenom(effects, Add(pet.position, Scale(dir, pet.Radius() * 0.8f)), angle, spread, range);
                break;
            }
            if (ice) {
                vfx::FrostWind(effects, pet.position, angle, spread, range);
                break;
            }
            effects.Cone(pet.position, angle, spread, range, color, 0.35f);
            burst.direction = angle;
            burst.spread = spread;
            burst.speedMin = range * 1.2f;
            burst.speedMax = range * 2.6f;
            burst.sizeMin = 3.0f;
            burst.sizeMax = 7.0f;
            burst.life = 0.45f;
            effects.Burst(pet.position, 26, burst);
            break;
        }
        case SkillBehavior::Dash: {
            if (beast) {
                // Owner 2026-12-09: an Ultimate dash used to run its full distance, past an enemy right in
                // front; it now stops on its target (PlanDash), aimed at where the target is now.
                const DashPlan plan = PlanDash(pet, s, r, aim, units);
                const bool leap = s.Get("leap", r) > 0.0f;
                pet.dashing = true;
                pet.dashDirection = plan.direction;
                pet.dashRemaining = plan.distance;
                pet.dashTotal = pet.dashRemaining;
                pet.dashLeap = leap;
                pet.dashPayload = Payload(s, r, pet);
                pet.dashImpactRadius = s.Get("impactRadius", r);
                pet.dashImpactPayload = pet.dashPayload;
                pet.dashPathWidth = s.Get("pathWidth", r, 50.0f);
                pet.dashTrailDps = s.Get("trailDps", r);
                pet.dashTrailDuration = s.Get("trailDuration", r);
                pet.dashTrailAccum = 0.0f;
                pet.dashHits.clear();
                pet.dashFx = 0.0f;
                pet.dashStyle = s.fx;
                pet.dashUltimate = s.slot == "R";
                pet.dashPillars = static_cast<int>(s.Get("pillars", r));
                if (pet.dashPillars > 0) {  // Gargoyle Colossus Awakening: pillars erupt one after another round the landing
                    pet.dashPillarHit = Payload(s, r, pet);
                    pet.dashPillarHit.damage = s.Get("pillarDamage", r) + s.Get("pillarScaling", r) * pet.Attack();
                    pet.dashPillarHit.knockback = 0.0f;
                    pet.dashPillarHit.stunDuration = 0.15f;
                }
                // Basilisk Venom Strike: a small pool of venom is left where the strike ends. Magma Mythicals: lava.
                pet.dashPoolRadius = s.Get("poolRadius", r);
                pet.dashPoolDuration = s.Get("poolDuration", r);
                pet.dashPoolDps = s.Get("poolDps", r);
                pet.facing = std::atan2(plan.direction.y, plan.direction.x);
                if (s.element == Element::Venom && pet.dashPillars > 0) {
                    // Manticore Plague Execution (owner 2026-12-13): from high up it rains giant venom spikes on the
                    // battlefield first, then dives; the spikes start falling round the landing as it leaps.
                    GroundZone spikes;
                    spikes.element = s.element;
                    spikes.position = Add(pet.position, Scale(plan.direction, plan.distance));
                    spikes.radius = s.Get("impactRadius", r) * 1.25f;
                    spikes.duration = 1.3f;
                    spikes.remaining = spikes.duration + 0.2f;
                    spikes.strikes = pet.dashPillars;
                    spikes.tickInterval = spikes.duration / static_cast<float>(std::max(1, spikes.strikes));
                    spikes.tick = pet.dashPillarHit;
                    spikes.visual = 6;
                    spikes.style = venom_zone::kSpikes;
                    combat.AddZone(spikes);
                    pet.dashPillars = 0;
                }
                vfx::BeastDashStart(effects, s.fx, s.element, pet.position, pet.facing, leap);
                break;
            }
            const float maxDist = s.Get("dashDistance", r, 250.0f);
            const float toCursor = Distance(aim, pet.position);
            pet.dashing = true;
            pet.dashDirection = dir;
            pet.dashRemaining = std::clamp(toCursor, std::min(90.0f, maxDist), maxDist);
            pet.dashPayload = Payload(s, r, pet);
            pet.dashPathWidth = s.Get("pathWidth", r, 44.0f);
            pet.dashTrailDps = s.Get("trailDps", r);
            pet.dashTrailDuration = s.Get("trailDuration", r);
            pet.dashTrailAccum = 0.0f;
            pet.dashHits.clear();
            pet.dashFx = 0.0f;
            pet.dashLeap = false;
            pet.dashImpactRadius = 0.0f;
            pet.dashStyle.clear();
            pet.facing = angle;
            if (fire) {
                vfx::BlazingDashStart(effects, pet.position, angle);
            } else if (electric) {
                vfx::ElementCast(effects, Element::Lightning, pet.position, angle, false);
            } else {
                effects.Burst(pet.position, 12, burst);
            }
            break;
        }
        case SkillBehavior::Nova: {
            if (beast) {
                const float radius = s.Get("radius", r, 200.0f);
                combat.HitCircle(pet.position, radius, Payload(s, r, pet), units, effects);
                if (s.Get("tickDamage", r) > 0.0f && s.Get("duration", r) > 0.0f) {
                    GroundZone z;
                    z.element = s.element;
                    z.position = pet.position;
                    z.radius = radius;
                    z.duration = z.remaining = s.Get("duration", r);
                    z.tickInterval = s.Get("tickInterval", r, 0.5f);
                    z.tickTimer = z.tickInterval;
                    z.tick.element = s.element;
                    z.tick.petTag = pet.Tag();
                    z.tick.damage = s.Get("tickDamage", r) * z.tickInterval;
                    z.tick.infernoDps = s.Get("infernoDps", r);  // Phoenix Rebirth, Gates of Hell: lava
                    z.tick.infernoDuration = s.Get("infernoDuration", r);
                    if ((s.element == Element::Tidal || s.element == Element::Quake) && s.Has("slowPct")) {
                        // Wrath of the Deep: the flood drags at legs; Continental Collapse / Earthen Wings: broken ground, dust
                        z.tick.slowPct = s.Get("slowPct", r) / 100.0f;
                        z.tick.slowDuration = 0.6f;
                    }
                    if (s.element == Element::Venom) {  // Corrosive Tail: the corroding splash keeps poisoning and slowing
                        z.tick = Payload(s, r, pet);
                        z.tick.damage = s.Get("tickDamage", r) * z.tickInterval;
                        z.tick.stunDuration = z.tick.knockback = z.tick.pull = 0.0f;
                        z.tick.petrifyDuration = 0.0f;
                        z.tick.slowDuration = 0.6f;
                        z.tick.poisonDuration = std::min(2.0f, z.tick.poisonDuration);
                        z.style = venom_zone::kCorrode;
                    }
                    if (s.element == Element::Tidal) z.style = 4;  // the flood left by the tsunami
                    if (s.element == Element::Quake) z.style = s.fx == "q_wings" ? quake_zone::kDustWhirl : quake_zone::kBroken;
                    if (s.fx == "q_collapse") {
                        // Continental Collapse (owner 2026-12-13): the deformed battlefield outlives the damage (7 s, 2026-12-23); the damage zone keeps
                        // its own duration, the ruins draw the look of both.
                        z.style = quake_zone::kHidden;
                        combat.AddQuakeRuins(pet.position, radius, std::max(7.0f, z.duration), 0.3f, 0.7f, 1);
                    }
                    z.visual = 6;
                    combat.AddZone(z);
                }
                if (s.fx == "web") {
                    // Silk Cocoon (owner review 2026-12-07): a real orb web is left on the ground while the
                    // stun lasts (visual only: the zone never ticks) and every target is wrapped in silk.
                    const float stun = s.Get("stunDuration", r);
                    GroundZone web;
                    web.element = s.element;
                    web.position = pet.position;
                    web.radius = radius;
                    web.duration = web.remaining = std::max(1.2f, stun + 0.6f);
                    web.tickInterval = web.tickTimer = 1.0e6f;
                    web.visual = 6;
                    web.style = 1;
                    combat.AddZone(web);
                    for (const Unit& u : units.Units()) {
                        if (!u.alive || DistanceSq(u.position, pet.position) > (radius + u.radius) * (radius + u.radius)) continue;
                        vfx::SilkCocoon(effects, u.position, u.radius, stun);
                    }
                }
                vfx::BeastNova(effects, s.fx, s.element, pet.position, radius);
                break;
            }
            if (s.id == "glacial_bloom") {
                // Self-area: follow the Owl through charge, then leave the field where it erupts.
                const Vector2 center = pet.position;
                const float radius = s.Get("radius", r);
                HitPayload hit = Payload(s, r, pet);
                hit.slowPct = hit.slowDuration = 0.0f;
                combat.HitCircle(center, radius, hit, units, effects);
                GroundZone z;
                z.element = Element::Ice; z.position = center; z.radius = radius;
                z.mistDelay = s.Get("freezeDuration", r);
                z.duration = z.mistDelay + s.Get("duration", r);
                z.remaining = z.duration;
                z.tickInterval = s.Get("tickInterval", r, 0.5f);
                z.tickTimer = z.mistDelay;
                z.tick.element = Element::Ice;
                z.tick.petTag = pet.Tag();
                z.tick.brittleIceSound = true;
                z.tick.slowPct = s.Get("slowPct", r) / 100.0f;
                z.tick.slowDuration = s.Get("slowDuration", r, 0.6f);
                z.visual = 3;
                combat.AddZone(z);
                vfx::GlacialBloom(effects, center, radius, z.duration);
                break;
            }
            // Ultimate (Red Fox Inferno): burst on everything inside, then the ground keeps burning.
            const float radius = s.Get("radius", r, 200.0f);
            combat.HitCircle(pet.position, radius, Payload(s, r, pet), units, effects);
            GroundZone z;
            z.element = s.element;
            z.position = pet.position;
            z.radius = radius;
            z.duration = s.Get("duration", r, 3.0f);
            z.remaining = z.duration;
            z.tickInterval = s.Get("tickInterval", r, 0.5f);
            z.tickTimer = z.tickInterval;  // the burst already hit this frame
            z.tick.element = s.element;
            z.tick.petTag = pet.Tag();
            z.tick.damage = s.Get("tickDamage", r) * z.tickInterval;
            z.visual = 2;
            combat.AddZone(z);
            vfx::InfernoBurst(effects, pet.position, radius);
            break;
        }
        case SkillBehavior::GroundZone: {
            if (beast) {
                const Vector2 at = s.targeting == SkillTargeting::SelfArea ? pet.position : GroundPoint(pet, s, r, aim);
                const float radius = s.Get("radius", r, 100.0f);
                if (s.Has("strikes")) {  // storm: pulses strike everything inside (Thunderstorm frame)
                    GroundZone storm;
                    storm.element = s.element;
                    storm.position = at;
                    storm.radius = radius;
                    storm.duration = storm.remaining = s.Get("duration", r, 4.0f);
                    storm.strikes = static_cast<int>(s.Get("strikes", r));
                    storm.tick = Payload(s, r, pet);
                    storm.tickInterval = storm.duration / static_cast<float>(std::max(1, storm.strikes - 1));
                    const bool mythic = s.element == Element::Magma || s.element == Element::Glacial || s.element == Element::Tidal ||
                                        s.element == Element::Thunder || s.element == Element::Quake || s.element == Element::Venom;
                    storm.visual = mythic ? 6 : 5;  // Magma: a volcano, Glacial: falling ice, Tidal: tentacles; not a thunderstorm
                    storm.style = s.fx == "g_zero" ? 2 : 1;  // Glacial: 1 ice spears fall (Qilin), 2 ice pillars rise (Wyrm)
                    if (s.element == Element::Thunder) storm.style = s.fx == "s_wrath" ? 2 : 1;  // 2 = the great thunderstorm
                    if (s.element == Element::Quake) {  // Worldbreaker: boulders burst up; the broken ground stays 7 s after the last blow
                        storm.style = quake_zone::kQuake;
                        combat.AddQuakeRuins(at, radius, storm.duration + 7.0f, 0.3f, storm.duration * 0.9f, 0);
                    }
                    if (s.element == Element::Venom) storm.style = s.fx == "v_stare" ? venom_zone::kStare : venom_zone::kStorm;
                    if (s.Has("endDamage")) {  // Wrath of the Storm: the storm ends in a thunderclap over the whole area
                        storm.endBurst = true;
                        storm.endHit.element = s.element;
                        storm.endHit.petTag = pet.Tag();
                        storm.endHit.damage = s.Get("endDamage", r) + s.Get("endScaling", r) * pet.Attack();
                        storm.endHit.stunDuration = s.Get("endStun", r);
                    }
                    // Frost Wyrm Absolute Zero: the beam first freezes the whole area, then the strikes follow.
                    const float beamFreeze = s.Get("freezeDuration", r);
                    if (beamFreeze > 0.0f) {
                        HitPayload beam = storm.tick;
                        beam.damage = s.Get("burstDamage", r) + s.Get("burstScaling", r) * pet.Attack();
                        beam.freezeDuration = beamFreeze;
                        combat.HitCircle(at, radius, beam, units, effects);
                    }
                    // Basilisk Death Stare: the stare first turns everything in the area to stone.
                    const float stone = s.element == Element::Venom ? s.Get("petrifyDuration", r) : 0.0f;
                    if (stone > 0.0f) {
                        HitPayload stare = storm.tick;
                        stare.damage = s.Get("burstDamage", r) + s.Get("burstScaling", r) * pet.Attack();
                        stare.petrifyDuration = stone;
                        combat.HitCircle(at, radius, stare, units, effects);
                    }
                    storm.tick.freezeDuration = 0.0f;
                    storm.tick.petrifyDuration = 0.0f;
                    if (s.element == Element::Venom) storm.endHit.poisonDps = 0.0f;
                    combat.AddZone(storm);
                    vfx::BeastZoneStart(effects, s.fx, s.element, at, radius, storm.duration);
                    break;
                }
                HitPayload burst = Payload(s, r, pet);
                if (burst.damage > 0.0f) combat.HitCircle(at, radius, burst, units, effects);
                GroundZone z;
                z.element = s.element;
                z.position = at;
                z.radius = radius;
                z.duration = z.remaining = s.Get("duration", r, 4.0f);
                z.tickInterval = s.Get("tickInterval", r, 0.5f);
                z.tickTimer = burst.damage > 0.0f ? z.tickInterval : 0.0f;
                z.tick = burst;
                z.tick.damage = s.Get("tickDamage", r) * z.tickInterval;
                z.tick.stunDuration = z.tick.knockback = z.tick.pull = z.tick.lifestealPct = 0.0f;
                z.tick.freezeDuration = z.tick.petrifyDuration = 0.0f;
                z.tick.slowDuration = std::min(z.tick.slowDuration, 0.8f);
                z.endFreeze = s.Get("freezeDuration", r);
                z.visual = 6;
                if (s.element == Element::Tidal || s.element == Element::Thunder) {
                    // Mythical Tidal whirlpools keep dragging enemies to the centre (Maelstrom, Tidal Prison), and so
                    // does the Storm Pegasus' cyclone;
                    // the Maelstrom then collapses in a burst of water pressure.
                    z.tick.pull = s.Get("tickPull", r);
                    z.tick.slowPct = s.Get("slowPct", r) / 100.0f;
                    if (s.Has("endDamage")) {
                        z.endBurst = true;
                        z.endHit.element = s.element;
                        z.endHit.petTag = pet.Tag();
                        z.endHit.damage = s.Get("endDamage", r) + s.Get("endScaling", r) * pet.Attack();
                        z.endHit.stunDuration = s.Get("endStun", r);
                    }
                }
                // Tarantula web, dart-frog toxin rain, crocodile river, boar quake, scorpion venom eruption,
                // salamander firestorm.
                z.style = s.fx == "web" ? 1 : s.fx == "croak" ? 2 : (s.fx == "bite" && s.element == Element::Water) ? 3
                        : s.fx == "quake" ? 4 : s.fx == "sting" ? 5 : (s.fx == "spit" && s.element == Element::Fire) ? 6 : 0;
                // Mythical Tidal: 1 Maelstrom whirlpool, 2 Tidal Prison, 3 churned water after Crushing Tentacles.
                if (s.element == Element::Tidal) z.style = s.fx == "t_maelstrom" ? 1 : s.fx == "t_prison" ? 2 : 3;
                if (s.element == Element::Thunder) z.style = s.fx == "s_cyclone" ? 1 : 3;  // 1 cyclone, 3 charged ground
                if (s.element == Element::Quake) {  // World Turtle Earth Guardian: a ring of stone walls keeps enemies out
                    z.style = quake_zone::kWalls;
                    z.wall = true;
                    z.tick.damage = 0.0f;
                    z.tick.slowPct = z.tick.slowDuration = 0.0f;
                }
                combat.AddZone(z);
                vfx::BeastZoneStart(effects, s.fx, s.element, at, radius, z.duration);
                break;
            }
            if(s.id=="thunderstorm") {
                GroundZone storm;storm.element=Element::Lightning;storm.position=pet.chargeAim;
                storm.radius=s.Get("radius",r);storm.duration=storm.remaining=s.Get("duration",r);
                storm.strikes=static_cast<int>(s.Get("strikes",r));storm.tick=Payload(s,r,pet);
                storm.tickInterval=storm.duration/std::max(1,storm.strikes-1);storm.visual=5;
                combat.AddZone(storm);break;
            }
            GroundZone z;
            z.element = s.element;
            z.position = GroundPoint(pet, s, r, aim);
            z.radius = s.Get("radius", r, 100.0f);
            z.duration = s.Get("duration", r, 4.0f);
            z.remaining = z.duration;
            z.tickInterval = s.Get("tickInterval", r, 0.5f);
            z.tickTimer = 0.0f;
            z.tick = Payload(s, r, pet);
            z.tick.damage = s.Get("tickDamage", r) * z.tickInterval;
            z.endFreeze = s.Get("freezeDuration", r);
            combat.AddZone(z);
            if (venom) {
                vfx::ToxicPoolStart(effects, z.position, z.radius, z.duration);
            } else if (ice) {
                vfx::FrozenFieldStart(effects, z.position, z.radius, z.duration);
            } else {
                effects.Ring(z.position, z.radius, color, 0.4f);
            }
            break;
        }
        case SkillBehavior::SelfPulse: {
            const float radius = s.Get("radius", r, 150.0f);
            combat.HitCircle(pet.position, radius, Payload(s, r, pet), units, effects);
            if (beast) {
                vfx::BeastPulse(effects, s.fx, s.element, pet.position, radius);
                break;
            }
            if(earth){vfx::EarthSlam(effects,pet.position,radius);break;}
            effects.Ring(pet.position, radius, color, 0.5f);
            effects.Ring(pet.position, radius * 0.7f, accent, 0.4f);
            burst.squares = true;
            burst.speedMin = radius * 1.5f;
            burst.speedMax = radius * 3.0f;
            burst.sizeMin = 3.0f;
            burst.sizeMax = 7.0f;
            burst.life = 0.55f;
            effects.Burst(pet.position, 30, burst);
            break;
        }
        case SkillBehavior::HealAllies: {
            const float amount = s.Get("heal", r) + s.Get("attackScaling", r) * pet.Attack();
            const float radius = s.Get("radius", r, 400.0f);
            if (Distance(player.Position(), pet.position) <= radius) {
                const float healed = player.Heal(amount);
                effects.Text({player.Position().x, player.Position().y - 46.0f},
                             "+" + std::to_string(static_cast<int>(healed + 0.5f)) + " HP", kHealText, 24.0f, 1.1f);
                if(water && !beast)vfx::WaterHeal(effects,player.Position(),player.Radius());
                else if (beast) vfx::BeastHeal(effects, s.element, player.Position(), player.Radius());
                else effects.Ring(player.Position(), 70.0f, kHealText, 0.5f);
            }
            const float petHealed = pet.Heal(amount);
            effects.Text({pet.position.x, pet.position.y - 40.0f},
                         "+" + std::to_string(static_cast<int>(petHealed + 0.5f)) + " HP", kHealText, 20.0f, 1.0f);
            if (beast) {
                vfx::BeastHeal(effects, s.element, pet.position, pet.Radius());
                vfx::BeastBuff(effects, s.fx, s.element, pet.position, pet.Radius() * 2.2f);  // the pet's glow, not the heal radius
                break;
            }
            if(water){vfx::WaterHeal(effects,pet.position,pet.Radius());vfx::WaterHealWave(effects,pet.position,radius);break;}
            effects.Ring(pet.position, radius, color, 0.6f);
            burst.colorB = kHealText;
            effects.Burst(pet.position, 20, burst);
            break;
        }
        case SkillBehavior::ShieldAllies: {
            const float amount = s.Get("shield", r);
            const float duration = s.Get("duration", r, 4.0f);
            const float heal = s.Get("heal", r) + s.Get("healScaling", r) * pet.Attack();
            if (heal > 0) {
                pet.Heal(heal);
                if (beast) vfx::BeastHeal(effects, s.element, pet.position, pet.Radius());
                else vfx::WaterHeal(effects, pet.position, pet.Radius());
            }
            if (Distance(player.Position(), pet.position) <= s.Get("radius", r, 450.0f)) {
                if (heal > 0) {
                    player.Heal(heal);
                    if (beast) vfx::BeastHeal(effects, s.element, player.Position(), player.Radius());
                    else vfx::WaterHeal(effects, player.Position(), player.Radius());
                }
                player.Status().Apply(StatusType::Shield, duration, amount, 0.0f, 1, false, pet.Tag());
                effects.Text({player.Position().x, player.Position().y - 46.0f},
                             "Shield " + std::to_string(static_cast<int>(amount)), kShieldText, 22.0f, 1.1f);
                if (beast) vfx::BeastShield(effects, s.element, player.Position(), player.Radius());
                else if(water)vfx::ElementBuff(effects,Element::Water,player.Position(),player.Radius());
                else effects.Ring(player.Position(), 60.0f, kShieldText, 0.5f);
            }
            pet.status.Apply(StatusType::Shield, duration, amount * s.Get("petShieldRatio", r, 0.5f));
            if (beast) {
                vfx::BeastShield(effects, s.element, pet.position, pet.Radius());
                vfx::BeastBuff(effects, s.fx, s.element, pet.position, pet.Radius() * 2.0f);
                break;
            }
            if(water){vfx::ElementBuff(effects,Element::Water,pet.position,pet.Radius());break;}
            effects.Burst(pet.position, 14, burst);
            break;
        }
        case SkillBehavior::SelfBuff: {
            const float duration = s.Get("duration", r, 4.0f);
            if (s.id == "earth_armor" && Distance(player.Position(), pet.position) <= s.Get("radius", r, 450)) {
                player.Status().Apply(StatusType::Shield, duration, s.Get("shield", r), 0.0f, 1, false, pet.Tag());
                player.Status().Apply(StatusType::Fortify, duration, s.Get("defenseBonus", r), 0.0f, 1, false, pet.Tag());
                vfx::ElementBuff(effects, Element::Earth, player.Position(), player.Radius());
            }
            if (s.Has("shield")) pet.status.Apply(StatusType::Shield, duration, s.Get("shield", r));
            if (s.Has("defenseBonus")) pet.status.Apply(StatusType::Fortify, duration, s.Get("defenseBonus", r));
            if (s.Has("attackSpeedPct")) pet.status.Apply(StatusType::Overcharge, duration, s.Get("attackSpeedPct", r) / 100.0f);
            if (s.Has("moveSpeedPct")) pet.status.Apply(StatusType::Haste, duration, s.Get("moveSpeedPct", r) / 100.0f);
            effects.Text({pet.position.x, pet.position.y - 40.0f}, s.name + "!", kBuffText, 20.0f, 1.0f);
            if (beast && s.element == Element::Quake && (s.Has("tickDamage") || s.Has("endDamage"))) {
                // Behemoth Stone Fortress: jagged rock grinds whoever stands close. World Turtle Fortress Shell: it
                // withdraws and stores the force, released as a shockwave when it comes out (endHit).
                GroundZone z;
                z.element = s.element;
                z.position = pet.position;
                z.radius = s.Get("radius", r, 180.0f);
                z.duration = z.remaining = duration;
                z.followPet = true;
                z.tickInterval = s.Get("tickInterval", r, 0.5f);
                z.tickTimer = z.tickInterval;
                z.tick.element = s.element;
                z.tick.petTag = pet.Tag();
                z.tick.damage = s.Get("tickDamage", r) * z.tickInterval;
                z.visual = 6;
                z.style = s.Has("endDamage") ? quake_zone::kShell : quake_zone::kFortress;
                if (s.Has("endDamage")) {
                    z.endBurst = true;
                    z.endHit.element = s.element;
                    z.endHit.petTag = pet.Tag();
                    z.endHit.damage = s.Get("endDamage", r) + s.Get("endScaling", r) * pet.Attack();
                    z.endHit.stunDuration = s.Get("endStun", r);
                    z.endHit.knockback = s.Get("knockback", r);
                    pet.shellTimer = duration;
                    pet.velocity = {0.0f, 0.0f};
                }
                combat.AddZone(z);
            }
            if (beast) {
                if (s.Has("shield")) vfx::BeastShield(effects, s.element, pet.position, pet.Radius());
                vfx::BeastBuff(effects, s.fx, s.element, pet.position, pet.Radius() * 2.2f);
                break;
            }
            if(earth || electric){vfx::ElementBuff(effects,s.element,pet.position,pet.Radius());break;}
            effects.Ring(pet.position, 70.0f, color, 0.45f);
            effects.Burst(pet.position, 16, burst);
            break;
        }
        case SkillBehavior::ChainLightning: {
            const int first = UnitTarget(pet, s, r, aim, units);
            if (first < 0) return CastResult::NoTarget;
            if (beast && s.Get("volley", r) > 0.0f) {
                // Hydra Serpent Barrage (owner 2026-12-13): every head strikes at once in its own direction, bite after
                // bite on the enemies around the Hydra (nearest first); with fewer enemies the heads bite again.
                const float reach = s.Get("bounceRange", r, 340.0f);
                std::vector<std::pair<float, int>> around;
                for (const Unit& u : units.Units()) {
                    const float d = Distance(u.position, pet.position);
                    if (u.alive && d <= reach + u.radius) around.push_back({u.id == first ? -1.0f : d, u.id});
                }
                std::sort(around.begin(), around.end());
                const int bites = std::max(1, static_cast<int>(s.Get("bites", r, 5.0f)));
                const HitPayload h = Payload(s, r, pet);
                const float delay0 = effects.EmitDelay();
                for (int i = 0; i < bites && !around.empty(); ++i) {
                    const int id = around[static_cast<std::size_t>(i) % around.size()].second;
                    const Unit* u = units.Get(id);
                    if (u == nullptr || !u->alive) continue;
                    effects.SetEmitDelay(delay0 + 0.075f * static_cast<float>(i));
                    vfx::BeastChain(effects, s.fx, s.element, pet.position, u->position, i + 1 == bites);
                    effects.SetEmitDelay(delay0);
                    combat.ApplyHit(id, h, pet.position, units, effects);
                }
                pet.headTurn = 0;
                pet.targetUnit = pet.targetUnit < 0 ? first : pet.targetUnit;
                break;
            }
            HitPayload h = Payload(s, r, pet);
            const int bounces = static_cast<int>(s.Get("bounces", r, 2.0f));
            const float bounceRange = s.Get("bounceRange", r, 220.0f);
            const float falloff = s.Get("falloff", r, 0.8f);
            std::vector<int> hit;
            Vector2 from = pet.position;
            int current = first;
            Vector2 previous = pet.position;
            float lastRadius = 0.0f;
            for (int i = 0; i <= bounces && current >= 0; ++i) {
                const Vector2 to = units.Get(current)->position;
                lastRadius = units.Get(current)->radius;
                if (beast) {
                    const int next = i < bounces ? units.NearestTo(to, bounceRange, [&] { auto v = hit; v.push_back(current); return v; }()) : -1;
                    // Ultimates run the chain one leg after another (round 6); the hits still land at once.
                    const float delay0 = effects.EmitDelay();
                    if (s.slot == "R") effects.SetEmitDelay(delay0 + 0.09f * static_cast<float>(i));
                    vfx::BeastChain(effects, s.fx, s.element, from, to, next < 0);
                    effects.SetEmitDelay(delay0);
                } else {
                    vfx::ElectricStrike(effects,from,to);
                }
                combat.ApplyHit(current, h, from, units, effects);
                hit.push_back(current);
                previous = from;
                from = to;
                h.damage *= falloff;
                current = units.NearestTo(from, bounceRange, hit);
            }
            if (beast && s.Get("blink", r) > 0.0f) {  // the pet lands beside the last enemy it struck
                Vector2 back = Sub(previous, from);
                if (LengthSq(back) < 1.0f) back = FromAngle(pet.facing + kPi);
                pet.position = Add(from, Scale(Normalize(back), lastRadius + pet.Radius() + 6.0f));
                pet.velocity = {0.0f, 0.0f};
            }
            if (beast && s.Has("finishRadius")) {
                // Raiju Thunder God Rampage: the rampage ends in one giant blow on the last target (thunderclap +
                // shockwave around it). The legs of an Ultimate chain play 0.09 s apart, so the finisher waits too.
                HitPayload finish = Payload(s, r, pet);
                finish.damage = s.Get("finishDamage", r) + s.Get("finishScaling", r) * pet.Attack();
                finish.stunDuration = s.Get("finishStun", r);
                const float reach = s.Get("finishRadius", r);
                combat.HitCircle(from, reach, finish, units, effects);
                const float delay0 = effects.EmitDelay();
                if (s.slot == "R") effects.SetEmitDelay(delay0 + 0.09f * static_cast<float>(hit.size()));
                vfx::BeastImpact(effects, s.fx, s.element, from, reach);
                effects.SetEmitDelay(delay0);
            }
            pet.targetUnit = pet.targetUnit < 0 ? first : pet.targetUnit;
            break;
        }
        case SkillBehavior::TargetDebuff: {
            const int target = UnitTarget(pet, s, r, aim, units);
            if (target < 0) return CastResult::NoTarget;
            const Vector2 to = units.Get(target)->position;
            const float targetRadius = units.Get(target)->radius;
            const Vector2 from = pet.position;
            if (beast && s.Get("blink", r) > 0.0f) {  // Jaguar Skull Crusher: springs onto the prey's head
                Vector2 back = Sub(from, to);
                if (LengthSq(back) < 1.0f) back = FromAngle(pet.facing + kPi);
                pet.position = Add(to, Scale(Normalize(back), targetRadius + pet.Radius() * 0.6f));
                pet.velocity = {0.0f, 0.0f};
                pet.targetUnit = target;
                vfx::BeastDashStart(effects, s.fx, s.element, from, std::atan2(to.y - from.y, to.x - from.x), true);
            }
            combat.ApplyHit(target, Payload(s, r, pet), pet.position, units, effects);
            if (beast && s.Has("splashRadius")) {
                // Leviathan Abyssal Bite: the jaws slam shut and the water pressure bursts around the prey.
                HitPayload splash = Payload(s, r, pet);
                splash.damage *= s.Get("splashPct", r, 50.0f) / 100.0f;
                const float reach = s.Get("splashRadius", r, 120.0f);
                for (const Unit& u : units.Units()) {
                    if (!u.alive || u.id == target) continue;
                    const float d = reach + u.radius;
                    if (DistanceSq(u.position, to) <= d * d) combat.ApplyHit(u.id, splash, to, units, effects);
                }
            }
            if (beast) {
                // Mythical multi-bite (Cerberus Triple Bite): the next bites land a beat apart (PetController).
                const int hits = static_cast<int>(s.Get("hits", r, 1.0f));
                for (int i = 1; i < hits; ++i) {
                    Pet::FollowUpHit f;
                    f.unit = target;
                    f.hit = Payload(s, r, pet);
                    f.hit.damage *= s.Get("followUpPct", r, 100.0f) / 100.0f;
                    if (i < hits - 1) f.hit.stunDuration = 0.0f;  // the last bite carries the stun
                    f.timer = s.Get("hitInterval", r, 0.18f) * static_cast<float>(i);
                    f.index = i;
                    f.fx = s.fx;
                    pet.followUps.push_back(f);
                }
                pet.headTurn = 0;
                vfx::BeastBite(effects, s.fx, s.element, from, to, targetRadius);
                break;
            }
            if (venom) {
                const Vector2 toTarget = Normalize(Sub(to, pet.position));
                vfx::VenomCurse(effects, Add(pet.position, Scale(toTarget, pet.Radius() * 0.8f)), to, targetRadius);
                break;
            }
            effects.Bolt(pet.position, to, color, 4.0f, 0.35f);
            effects.Ring(to, 60.0f, color, 0.5f);
            burst.speedMax = 120.0f;
            effects.Burst(to, 18, burst);
            break;
        }
        default: return CastResult::NoSkill;
    }
    if (beast) {  // riders on any beast skill: self shield / self heal / partner shield
        const float duration = s.Get("duration", r, 4.0f);
        if (s.Has("selfShield") && s.behavior != SkillBehavior::SelfBuff) {
            pet.status.Apply(StatusType::Shield, duration, s.Get("selfShield", r));
            vfx::BeastShield(effects, s.element, pet.position, pet.Radius());
        }
        if (s.Has("selfHeal")) {
            const float healed = pet.Heal(s.Get("selfHeal", r) + s.Get("healScaling", r) * pet.Attack());
            if (healed >= 1.0f) {
                effects.Text({pet.position.x, pet.position.y - 40.0f}, "+" + std::to_string(static_cast<int>(healed + 0.5f)) + " HP",
                             kHealText, 20.0f, 1.0f);
            }
        }
        if (s.Has("playerShield") && Distance(player.Position(), pet.position) <= s.Get("radius", r, 450.0f) + 300.0f) {
            player.Status().Apply(StatusType::Shield, duration, s.Get("playerShield", r), 0.0f, 1, false, pet.Tag());
            effects.Text({player.Position().x, player.Position().y - 46.0f},
                         "Shield " + std::to_string(static_cast<int>(s.Get("playerShield", r))), kShieldText, 22.0f, 1.1f);
            vfx::BeastShield(effects, s.element, player.Position(), player.Radius());
        }
    }
    pet.facing = angle;
    return CastResult::Cast;
}

void SkillSystem::PerformBasicAttack(Pet& pet, int unitId, UnitSystem& units, CombatSystem& combat,
                                     EffectsSystem& effects) const {
    const vfx::BeastSignature signature(pet.Data() != nullptr ? pet.Data()->id : std::string());  // personal hit marks
    const SkillData* basic = BasicAttack(pet);
    const Unit* target = units.Get(unitId);
    if (basic == nullptr || target == nullptr || !target->alive) return;
    HitPayload payload = BasicPayload(pet);
    const Vector2 dir = Normalize(Sub(target->position, pet.position));
    pet.facing = std::atan2(dir.y, dir.x);
    pet.attackAnim = 1.0f;
    // Cerberus: the three heads take turns; the Hydra's five (drawing only).
    pet.headTurn = (pet.headTurn + 1) % (pet.Data() != nullptr && pet.Data()->id == "hydra" ? 4 : 3);
    // Base Pet Expansion: every Nth basic attack carries the passive (bonus damage, stun, freeze...).
    bool empowered = false;
    if (const SkillData* passive = Passive(pet); passive != nullptr && passive->passive == PassiveEffect::EveryNth) {
        const int every = std::max(2, static_cast<int>(passive->Get("everyNth", 0, 3.0f)));
        if (++pet.basicCount >= every) {
            pet.basicCount = 0;
            payload.Merge(Payload(*passive, 0, pet));
            empowered = true;
        }
    }

    if (basic->behavior == SkillBehavior::BasicMelee) {
        const Vector2 targetPos = target->position;
        combat.ApplyHit(unitId, payload, pet.position, units, effects);
        if (basic->Has("splashRadius")) {  // heavy swings clip what stands next to the target
            HitPayload splash = payload;
            splash.damage *= basic->Get("splashPct", 0, 40.0f) / 100.0f;
            splash.lifestealPct = 0.0f;
            const float reach = basic->Get("splashRadius", 0, 70.0f);
            std::vector<int> around;
            for (const Unit& u : units.Units()) {
                if (u.alive && u.id != unitId && Distance(u.position, targetPos) <= reach + u.radius) around.push_back(u.id);
            }
            for (int id : around) combat.ApplyHit(id, splash, pet.position, units, effects);
        }
        if (!basic->fx.empty()) {
            vfx::BeastStrike(effects, basic->fx, basic->element, pet.position, targetPos, pet.Radius(), empowered);
            return;
        }
        if(basic->element==Element::Lightning){vfx::ElectricStrike(effects,pet.position,target->position,false,true);return;}
        const Color c = CombatSystem::ElementColor(basic->element);
        effects.Cone(pet.position, pet.facing, 1.2f, pet.Radius() + basic->Get("strikeRadius", 0, 30.0f) + 20.0f, c, 0.18f);
        effects.Bolt(Add(target->position, {-14.0f, -10.0f}), Add(target->position, {12.0f, 12.0f}),
                     CombatSystem::ElementAccent(basic->element), 2.5f, 0.15f);
        return;
    }
    Projectile p;
    p.look = LookByName(basic->look, basic->element, true);
    p.element = basic->element;
    p.position = Add(pet.position, Scale(dir, pet.Radius() * 0.8f));
    p.speed = basic->Get("speed", 0, 550.0f);
    p.velocity = Scale(dir, p.speed);
    p.radius = basic->Get("projectileRadius", 0, 9.0f);
    p.range = pet.AttackRange() * 3.0f + 200.0f;
    p.homingUnit = unitId;
    p.payload = payload;
    p.poolDuration = basic->Get("poolDuration", 0);  // Phoenix: a feather leaves a spot of lava
    p.poolRadius = basic->Get("poolRadius", 0);
    p.payload.infernoDps = basic->Get("infernoDps", 0);
    p.payload.infernoDuration = basic->Get("infernoDuration", 0);
    if (!basic->fx.empty()) {
        p.signature = vfx::CurrentBeastSignature();
        vfx::BeastShot(effects, basic->fx, basic->element, p.position, pet.facing);
        // Kraken (Crushing Grip): every third ink ball, a great arm rises at the target and slams as it lands.
        if (empowered && basic->fx == "t_orb") {
            const float travel = Distance(p.position, target->position) / std::max(1.0f, p.speed);
            vfx::TidalTentacleSlam(effects, target->position, travel);
        }
        // Thunderbird (Sky's Judgement): every third feather, a bolt from the sky strikes as it lands.
        if (empowered && basic->fx == "s_quill") {
            const float travel = Distance(p.position, target->position) / std::max(1.0f, p.speed);
            vfx::ThunderSkyStrike(effects, target->position, travel);
        }
        combat.Fire(p);
        return;
    }
    if (basic->element == Element::Fire && HasOwnEffects(*basic)) vfx::FlameShotCast(effects, p.position, pet.facing);
    if (basic->element == Element::Poison && HasOwnEffects(*basic)) vfx::VenomShotCast(effects, p.position, pet.facing);
    if (basic->element == Element::Ice) vfx::IceCast(effects, p.position, pet.facing, false);
    if(basic->element==Element::Water || basic->element==Element::Earth)vfx::ElementCast(effects,basic->element,p.position,pet.facing,true);
    combat.Fire(p);
}

void SkillSystem::UpdatePassiveAura(Pet& pet, Player& player, float dt, EffectsSystem* effects) const {
    const vfx::BeastSignature signature(pet.Data() != nullptr ? pet.Data()->id : std::string());  // personal hit marks
    const SkillData* passive = Passive(pet);
    pet.damageReduction = 0.0f;
    if (passive == nullptr || pet.IsKnockedOut()) return;
    if (passive->passive == PassiveEffect::PetArmor) {
        pet.damageReduction = passive->Get("damageReductionPct", 0) / 100.0f;
        return;
    }
    if (passive->passive == PassiveEffect::ShieldPulse) {
        pet.passiveTimer += dt;
        const float every = passive->Get("shieldInterval", 0, 8.0f);
        if (pet.passiveTimer < every) return;
        pet.passiveTimer = 0.0f;
        const float lv = static_cast<float>(pet.Level() - 1);
        const float amount = passive->Get("shield", 0) + passive->Get("shieldPerLevel", 0) * lv;
        pet.status.Apply(StatusType::Shield, every * 0.6f, amount * 0.6f);
        if (Distance(pet.position, player.Position()) <= passive->Get("auraRadius", 0, 420.0f)) {
            player.Status().Apply(StatusType::Shield, every * 0.6f, amount, 0.0f, 1, false, pet.Tag());
            if (effects != nullptr) vfx::BeastShield(*effects, passive->element, player.Position(), player.Radius());
        }
        if (effects != nullptr) vfx::BeastShield(*effects, passive->element, pet.position, pet.Radius());
        return;
    }
    const float radius = passive->Get("auraRadius", 0, 300.0f);
    if (Distance(pet.position, player.Position()) > radius) return;
    const float lv = static_cast<float>(pet.Level() - 1);
    switch (passive->passive) {
        case PassiveEffect::PlayerRegen:
            if (!player.IsFullHealth()) {
                player.Status().Apply(StatusType::Regeneration, kPassiveAuraSeconds,
                                      passive->Get("regenPerSecond", 0) + passive->Get("regenPerLevel", 0) * lv, 0.0f, 1, false, pet.Tag());
            }
            break;
        case PassiveEffect::PlayerDefense:
            // Do not refresh the stronger timed Earth Armor buff indefinitely with the passive aura.
            if (const auto* fortify = player.Status().Find(StatusType::Fortify)) {
                if (fortify->strength > passive->Get("defenseBonus", 0) + passive->Get("defensePerLevel", 0) * lv) break;
            }
            player.Status().Apply(StatusType::Fortify, kPassiveAuraSeconds,
                                  passive->Get("defenseBonus", 0) + passive->Get("defensePerLevel", 0) * lv, 0.0f, 1, false, pet.Tag());
            break;
        case PassiveEffect::PlayerHaste:
            player.Status().Apply(StatusType::Haste, kPassiveAuraSeconds, passive->Get("hastePct", 0) / 100.0f, 0.0f, 1, false, pet.Tag());
            break;
        default: break;
    }
}

}  // namespace elymon
