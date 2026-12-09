#pragma once

#include <vector>

#include "systems/SkillAudio.h"

namespace elymon {

class AudioSystem;

// Mythical Pets (2026-12-09): layered synthesized sounds of the Mythical forms ("mythic/*", MythicVfx plays them).
std::vector<SkillSoundRecipe> MythicSoundRecipes();
void RegisterMythicSounds(AudioSystem& audio);

}  // namespace elymon
