#pragma once

#include <string>

#include "combat/StatusEffects.h"
#include "core/Config.h"
#include "core/GameTypes.h"
#include "raylib.h"

namespace elymon {

// Player gameplay state. Pure logic: no drawing happens here.
class Player {
public:
    void Reset(const PlayerConfig& config, const ProgressionConfig& progression, Vector2 spawn);

    // moveInput is a normalized direction (or zero); aimWorld is the mouse in world space.
    // sprint = Shift held: faster while stamina lasts.
    void Update(float dt, Vector2 moveInput, Vector2 aimWorld, bool sprint = false);

    Vector2 Position() const { return position_; }
    void SetPosition(Vector2 position) { position_ = position; }
    Vector2 Velocity() const { return velocity_; }
    float Radius() const { return radius_; }
    float Facing() const { return facing_; }  // radians, 0 = +X
    float MoveSpeed() const { return moveSpeed_ * status_.MoveMultiplier(); }
    float BaseMoveSpeed() const { return moveSpeed_; }

    // --- Sprint & stamina ---
    float Stamina() const { return stamina_; }
    float MaxStamina() const { return sprint_.staminaMax; }
    bool IsSprinting() const { return sprinting_; }
    bool IsWinded() const { return winded_; }      // ran dry: no sprint until it refills a little
    float StaminaDrain() const;                    // per second of sprinting at the current level
    void RefillStamina() { stamina_ = sprint_.staminaMax; winded_ = false; sprinting_ = false; restTimer_ = 0.0f; }

    const std::string& Name() const { return name_; }

    // --- Progression (GAME_DESIGN.md section 6) ---
    int Level() const { return level_; }
    int MaxLevel() const { return progression_.maxLevel; }
    bool IsMaxLevel() const { return level_ >= progression_.maxLevel; }
    int Experience() const { return experience_; }
    int ExperienceToNextLevel() const;           // 0 at max level
    int AddExperience(int amount);               // returns the number of levels gained
    void SetLevel(int level);                    // used by saves / dev tools; keeps HP ratio
    // Demo save: exact level, EXP (kept below the next level) and HP (0 only when `dead`).
    void RestoreProgress(int level, int experience, float hp, bool dead);

    float Hp() const { return hp_; }
    float MaxHp() const;
    bool IsFullHealth() const { return hp_ >= MaxHp() - 0.01f; }
    // Returns the HP actually restored (never above Max HP; Decay reduces healing).
    float Heal(float amount);
    // Applies Defense (level + armour, diminishing, capped: kMinDamageTaken) and shields. Non-lethal damage
    // (the sparring dummy) stops at 1 HP; lethal damage (wild animals, Phase 4B) can bring HP to 0, which
    // GameSession turns into death. `elemental` = a boss/Celestial attack (Elemental Armor resists it).
    float TakeDamage(float rawDamage, bool lethal = false, bool elemental = false);
    static constexpr float kMinDamageTaken = 0.4f;  // Defense never cuts more than 60 %
    // Player Equipment (2026-12-14): what the worn armour adds, set every frame from the gear (never stored).
    // Max HP going down clamps HP; going up never heals.
    void SetGearStats(float armor, float maxHp, float elementalResist);
    float GearArmor() const { return gearArmor_; }
    float GearMaxHp() const { return gearHp_; }
    float ElementalResist() const { return elementalResist_; }
    bool IsDead() const { return hp_ <= 0.0f; }
    void Revive();  // full HP, statuses cleared (respawn)
    // DuckFeed Boots: water is walkable ground (set by GameSession from the equipment slots).
    void SetWaterWalker(bool on) { waterWalker_ = on; }
    bool WaterWalker() const { return waterWalker_; }
    // Ground under the feet (GameSession, every frame): speed multiplier (swimming 0.2), traction (ice < 1 =
    // slow to start, turn and stop), and whether the explorer is swimming (drawing).
    void SetFooting(float speed, float traction, bool swimming) { footSpeed_ = speed; traction_ = traction; swimming_ = swimming; }
    bool Swimming() const { return swimming_; }
    float Traction() const { return traction_; }
    // Drowning: HP lost straight away (no Defense, no shield); can kill.
    float Suffocate(float amount);
    StatusEffects& Status() { return status_; }
    // Damage over time (boss poison) dealt since the last call, for the floating number.
    float TakeDotReport() { const float d = dotReport_; dotReport_ = 0.0f; return d; }
    const StatusEffects& Status() const { return status_; }
    float AttackBonus() const;                   // level bonus added to the tool's damage
    float Defense() const;
    float AttackSpeed() const;                   // multiplier on tool swing rate

    Inventory& Items() { return inventory_; }
    const Inventory& Items() const { return inventory_; }

    // --- Tool swing (shared by gathering now and combat in Phase 4) ---
    bool IsSwinging() const { return swingDuration_ > 0.0f; }
    float SwingProgress() const;                 // 0..1 while swinging, 0 otherwise
    int SwingCount() const { return swingCount_; }  // alternates punching hands
    void StartSwing(float duration, float impactTime);
    bool ConsumeImpact();                        // true once per swing at the impact moment

    // Animation inputs for the renderer.
    float AnimTime() const { return animTime_; }
    float WalkPhase() const { return walkPhase_; }
    float MoveBlend() const { return moveBlend_; }  // 0 idle .. 1 walking

private:
    void ApplyLevelStats(float previousMaxHp);

    ProgressionConfig progression_;
    PlayerConfig sprint_;
    float stamina_ = 100.0f;
    float restTimer_ = 0.0f;
    bool sprinting_ = false;
    bool winded_ = false;
    std::string name_ = "Explorer";
    Vector2 position_{0.0f, 0.0f};
    Vector2 velocity_{0.0f, 0.0f};
    float radius_ = 34.0f;
    float moveSpeed_ = 280.0f;
    float acceleration_ = 16.0f;
    float facing_ = 0.0f;

    float baseMaxHp_ = 100.0f;
    float gearArmor_ = 0.0f;
    float gearHp_ = 0.0f;
    float elementalResist_ = 0.0f;
    int level_ = 1;
    int experience_ = 0;
    float hp_ = 100.0f;
    Inventory inventory_;

    StatusEffects status_;
    float dotReport_ = 0.0f;
    bool waterWalker_ = false;
    float footSpeed_ = 1.0f;
    float traction_ = 1.0f;
    bool swimming_ = false;
    float swingTime_ = 0.0f;
    float swingDuration_ = 0.0f;
    float swingImpact_ = 0.5f;
    bool impactPending_ = false;
    int swingCount_ = 0;

    float animTime_ = 0.0f;
    float walkPhase_ = 0.0f;
    float moveBlend_ = 0.0f;
};

}  // namespace elymon
