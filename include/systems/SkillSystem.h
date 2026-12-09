#pragma once

#include "combat/HitPayload.h"
#include "core/GameTypes.h"
#include "data/PetDatabase.h"
#include "raylib.h"

namespace elymon {

class CombatSystem;
class EffectsSystem;
class Pet;
class Player;
class UnitSystem;
struct PetRulesConfig;

enum class CastResult { Cast, NotLearned, OnCooldown, NoTarget, CannotAct, KnockedOut, NoSkill, Charging };

// Ultimate charge rules (owner-approved, Phase 3.5H-D):
//  - hard CC (Freeze, Shock, Petrify, Silence) cancels the charge: no effect, cooldown set to 2 s;
//  - Knocked Out cancels it with the cooldown reset to 0;
//  - knockback does not cancel; the effect fires where the pet stands at the end;
//  - move / attack / recall orders are queued until the charge ends (Casting state);
//  - other skills are refused while charging; the aim is locked when the charge starts.
inline constexpr float kChargeCancelCooldown = 2.0f;
inline constexpr float kPassiveAuraSeconds = 0.6f;  // a passive aura on the player is refreshed for this long
enum class ChargeEvent { None, Fired, Cancelled };

// Turns skill data into actions. Every behaviour (projectile, cone, dash, zone...)
// is written once and reused by any pet whose data asks for it.
class SkillSystem {
public:
    void Init(const PetDatabase* database, const PetRulesConfig* rules);

    const SkillData* Skill(const Pet& pet, SkillSlot slot) const;
    const SkillData* BasicAttack(const Pet& pet) const;
    const SkillData* Passive(const Pet& pet) const;

    CastResult CanCast(const Pet& pet, SkillSlot slot) const;
    CastResult Cast(Pet& pet, SkillSlot slot, Vector2 aim, Player& player, UnitSystem& units, CombatSystem& combat,
                    EffectsSystem& effects) const;

    // Advances an Ultimate charge; fires or cancels it. Call once per frame.
    ChargeEvent UpdateCharge(Pet& pet, float dt, Player& player, UnitSystem& units, CombatSystem& combat,
                             EffectsSystem& effects) const;

    void PerformBasicAttack(Pet& pet, int unitId, UnitSystem& units, CombatSystem& combat, EffectsSystem& effects) const;
    // Partner auras (regen / defense / haste) and the beast passives: Pet Armor, Shield Pulse (needs dt).
    void UpdatePassiveAura(Pet& pet, Player& player, float dt = 0.0f, EffectsSystem* effects = nullptr) const;

    HitPayload Payload(const SkillData& skill, int rankIndex, const Pet& pet) const;
    HitPayload BasicPayload(const Pet& pet) const;
    // Skills already moved to the VFX v2 presets with their own sounds (Red Fox in D3).
    static bool HasOwnEffects(const SkillData& skill);

    // Targeting helpers shared with the skill indicators.
    Vector2 GroundPoint(const Pet& pet, const SkillData& skill, int rankIndex, Vector2 aim) const;
    int UnitTarget(const Pet& pet, const SkillData& skill, int rankIndex, Vector2 aim, const UnitSystem& units) const;

    // Where a dash goes. A dash runs to the aim point, clamped to its distance. An Ultimate (R) dash
    // (owner 2026-12-09) snaps to an enemy instead: the one near the aim, else the first one in a lane
    // along the aim, and stops on it (a leap lands on it, a charge rams into it) rather than always
    // running its full distance past it. Shared by the cast, the aim indicator and the charge telegraph.
    struct DashPlan {
        Vector2 direction{1.0f, 0.0f};
        float distance = 0.0f;
        int target = -1;
    };
    DashPlan PlanDash(const Pet& pet, const SkillData& skill, int rankIndex, Vector2 aim, const UnitSystem& units) const;

private:
    // The effect itself (shared by instant casts and charged Ultimates).
    CastResult Execute(Pet& pet, const SkillData& s, int rankIndex, Vector2 aim, Player& player, UnitSystem& units,
                       CombatSystem& combat, EffectsSystem& effects) const;

    const PetDatabase* db_ = nullptr;
    const PetRulesConfig* rules_ = nullptr;
};

}  // namespace elymon
