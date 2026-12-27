#pragma once

#include <vector>

#include "raylib.h"
#include "systems/VfxField.h"
#include "systems/WorldEventSystem.h"

namespace elymon {

class EffectsSystem;

// Dynamic World Events: particles, broken ground and sounds. What stays for a while (the falling stone, cores, the pillar
// of light, motes) is drawn by render/EventRenderer.cpp.
namespace eventvfx {

inline constexpr float kGlowSeconds = 1.2f;   // the ground warms up where it will hit
inline constexpr float kFallSeconds = 0.85f;  // then it comes down
Vector2 MeteorAt(const EventPiece& piece);    // the falling stone on screen (its height is part of y)

void Omen(EffectsSystem& fx, const WorldEvent& e, float dt);  // the warning, at the place itself
void Falling(EffectsSystem& fx, const EventPiece& piece, float dt);
void Impact(EffectsSystem& fx, Vector2 at, bool star, float distance);
void Smoulder(EffectsSystem& fx, Vector2 at, bool star, float dt);
void Taken(EffectsSystem& fx, Vector2 at, VfxRamp ramp);
void Rise(EffectsSystem& fx, const std::vector<Vector2>& spots, Biome biome);  // the crystals break through
void Pillar(EffectsSystem& fx, const WorldEvent& e, float dt);
void HerdDust(EffectsSystem& fx, const WorldEvent& e, float dt);
void StormAir(EffectsSystem& fx, Biome biome, Vector2 around, float dt, float& due);
void StormStrike(EffectsSystem& fx, Biome biome, Vector2 at);
void MoteTrail(EffectsSystem& fx, const EventPiece& piece, Biome biome, float dt);

}  // namespace eventvfx
}  // namespace elymon
