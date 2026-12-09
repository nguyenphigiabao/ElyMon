#pragma once

#include <vector>

#include "systems/SkillAudio.h"

namespace elymon {

class AudioSystem;

// Base Pet Expansion: synthesized body sounds of the new Base Pets ("beast/*", BeastVfx plays them).
std::vector<SkillSoundRecipe> BeastSoundRecipes();
void RegisterBeastSounds(AudioSystem& audio);

}  // namespace elymon
