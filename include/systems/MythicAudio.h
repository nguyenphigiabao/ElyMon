#pragma once

#include <vector>

#include "systems/SkillAudio.h"

namespace elymon {

class AudioSystem;

// Mythical Pets (2026-12-09): layered synthesized sounds of the Mythical forms ("mythic/*", MythicVfx plays them).
std::vector<SkillSoundRecipe> MythicSoundRecipes();
// GLACIAL batch (2026-12-10): "glacial/*" (systems/GlacialAudio.cpp). RegisterMythicSounds registers both banks.
std::vector<SkillSoundRecipe> GlacialSoundRecipes();
// TIDAL batch (2026-12-10): "tidal/*" (systems/TidalAudio.cpp).
std::vector<SkillSoundRecipe> TidalSoundRecipes();
// THUNDER batch (2026-12-10): "thunder/*" (systems/ThunderAudio.cpp), real thunder built from crack, boom and roll.
std::vector<SkillSoundRecipe> ThunderSoundRecipes();
// QUAKE batch (2026-12-11): "quake/*" (systems/QuakeAudio.cpp), grinding stone, breaking strata, deep impacts, rumble.
std::vector<SkillSoundRecipe> QuakeSoundRecipes();
std::vector<SkillSoundRecipe> VenomSoundRecipes();   // systems/VenomAudio.cpp (2026-12-13)
void RegisterMythicSounds(AudioSystem& audio);

}  // namespace elymon
