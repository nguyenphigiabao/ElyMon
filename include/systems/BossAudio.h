#pragma once

#include <vector>

#include "systems/SkillAudio.h"

namespace elymon {

class AudioSystem;

// Phase 4G: original synthesized sounds of the biome bosses (Verdant Forest). CC0 files can replace any name.
std::vector<SkillSoundRecipe> BossSoundRecipes();
// Inferno Highlands (src/systems/InfernoAudio.cpp), appended to BossSoundRecipes().
std::vector<SkillSoundRecipe> InfernoBossRecipes();
// Celestial Crystal System (src/systems/CelestialAudio.cpp), appended too.
std::vector<SkillSoundRecipe> CelestialRecipes();
std::vector<SkillSoundRecipe> EventRecipes();  // Dynamic World Events (2026-12-27, EventAudio.cpp)
std::vector<SkillSoundRecipe> WeaponRecipes();  // Weapon Expansion (2026-12-15, WeaponAudio.cpp)
std::vector<SkillSoundRecipe> ElemenStaffRecipes();  // its Fire, Ice and Water (2026-12-26, ElemenStaffAudio.cpp)
void RegisterBossSounds(AudioSystem& audio);

}  // namespace elymon
