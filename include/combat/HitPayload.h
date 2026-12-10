#pragma once

#include <algorithm>

#include "core/GameTypes.h"

namespace elymon {

// Everything one hit does to a target: damage plus optional statuses and push.
// Built from skill data (SkillSystem::Payload) so behaviours stay reusable.
struct HitPayload {
    Element element = Element::Neutral;
    int petTag = 0;  // Phase 4F: which pet species dealt it (Pet::Tag), 0 = the active pet
    float damage = 0.0f;
    float burnDps = 0.0f;
    float burnDuration = 0.0f;
    int burnStacks = 1;
    float infernoDps = 0.0f;       // enhanced burn (Red Fox Ultimate)
    float infernoDuration = 0.0f;
    float poisonDps = 0.0f;
    float poisonDuration = 0.0f;
    int poisonStacks = 1;
    float slowPct = 0.0f;      // 0..1
    float slowDuration = 0.0f;
    float stunDuration = 0.0f; // Shock
    float freezeDuration = 0.0f;
    float petrifyDuration = 0.0f;  // Petrify (stone): hard CC, skills.json "petrifyDuration"
    float knockback = 0.0f;
    float decayHealPct = 0.0f; // 0..1
    float decayDefPct = 0.0f;  // 0..1
    float decayDuration = 0.0f;
    bool brittleIceSound = false; // presentation only: Q/E/R fracture sounds, F keeps its approved bank
    bool glacial = false;         // Mythical Glacial: its freeze is the Glacial one (3 s / bosses 2.5 s, shatters)
    // Base Pet Expansion (2026-12-06): beast mechanics, all data-driven (skills.json).
    float lifestealPct = 0.0f;  // 0..1 of the damage dealt heals the pet (CombatSystem::TakeLifesteal)
    float pull = 0.0f;          // drags the target toward the hit origin (tentacles, tongue)
    int bonusVsMask = 0;        // kStatus* bits: extra damage against targets with one of these statuses
    float bonusPct = 0.0f;      // 0..1 extra damage for bonusVsMask
    float executeBelow = 0.0f;  // 0..1 HP ratio under which executeBonus applies
    float executeBonus = 0.0f;  // 0..1 extra damage on weakened targets
    float critChance = 0.0f;    // 0..1 chance of a critical hit (Jaguar, 2026-12-07)
    float critMultiplier = 1.0f; // damage multiplier of a critical hit
    static constexpr int kStatusBurn = 1, kStatusChill = 2, kStatusShock = 4, kStatusPoison = 8, kStatusFreeze = 16,
                         kStatusPetrify = 32, kStatusDecay = 64;

    // Adds the statuses of another payload (used for on-hit passives).
    void Merge(const HitPayload& other) {
        brittleIceSound = brittleIceSound || other.brittleIceSound;
        glacial = glacial || other.glacial;
        damage += other.damage;
        if (other.burnDps > 0.0f) {
            burnDps = std::max(burnDps, other.burnDps);
            burnDuration = std::max(burnDuration, other.burnDuration);
            burnStacks = std::max(burnStacks, other.burnStacks);
        }
        if (other.poisonDps > 0.0f) {
            poisonDps = std::max(poisonDps, other.poisonDps);
            poisonDuration = std::max(poisonDuration, other.poisonDuration);
            poisonStacks = std::max(poisonStacks, other.poisonStacks);
        }
        if (other.slowPct > 0.0f) {
            slowPct = std::max(slowPct, other.slowPct);
            slowDuration = std::max(slowDuration, other.slowDuration);
        }
        stunDuration = std::max(stunDuration, other.stunDuration);
        freezeDuration = std::max(freezeDuration, other.freezeDuration);
        petrifyDuration = std::max(petrifyDuration, other.petrifyDuration);
        knockback = std::max(knockback, other.knockback);
        lifestealPct = std::max(lifestealPct, other.lifestealPct);
        pull = std::max(pull, other.pull);
        if (other.bonusVsMask != 0) {
            bonusVsMask |= other.bonusVsMask;
            bonusPct = std::max(bonusPct, other.bonusPct);
        }
        if (other.critChance > 0.0f) {
            critChance = std::max(critChance, other.critChance);
            critMultiplier = std::max(critMultiplier, other.critMultiplier);
        }
        if (other.executeBelow > 0.0f) {
            executeBelow = std::max(executeBelow, other.executeBelow);
            executeBonus = std::max(executeBonus, other.executeBonus);
        }
        if (other.decayDuration > 0.0f && decayDuration <= 0.0f) {
            decayHealPct = other.decayHealPct;
            decayDefPct = other.decayDefPct;
            decayDuration = other.decayDuration;
        }
    }
};

}  // namespace elymon
