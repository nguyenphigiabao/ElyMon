#pragma once

#include <vector>

#include "systems/SkillAudio.h"

namespace elymon {

class AudioSystem;

// Phase 4G: original synthesized sounds of the biome bosses (Verdant Forest). CC0 files can replace any name.
std::vector<SkillSoundRecipe> BossSoundRecipes();
void RegisterBossSounds(AudioSystem& audio);

}  // namespace elymon
