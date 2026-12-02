#pragma once

#include <string>

#include "core/AssetManager.h"

namespace elymon {

// Phase 4G: hand-authored SVG parts of the biome bosses ("bosses/<set>/<part>", tools/gen_boss_verdant_svg.py).
// Same convention as the pet rigs: facing +X, 4 SVG units = 1 art unit, art radius 30 (120 SVG units).
std::string BossSpriteId(const std::string& set, const std::string& part);
void RegisterBossArt(AssetManager& assets, const std::string& assetRoot);

}  // namespace elymon
