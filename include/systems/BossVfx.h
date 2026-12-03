#pragma once

#include "raylib.h"

namespace elymon {

class EffectsSystem;

// Phase 4G: effects of the Verdant bosses (presentation only).
namespace bossvfx {
void Dust(EffectsSystem& fx, Vector2 at, float radius, int count);
void Leaves(EffectsSystem& fx, Vector2 at, float radius, int count, float direction = 0.0f, float spread = 6.2831853f);
void Splinters(EffectsSystem& fx, Vector2 at, int count, float speed);
void Soil(EffectsSystem& fx, Vector2 at, int count, float speed);  // rock and earth chips
void Motes(EffectsSystem& fx, Vector2 at, float radius, int count, Color color);
void Slam(EffectsSystem& fx, Vector2 at, float radius);
void SpikesRise(EffectsSystem& fx, Vector2 at, float radius, bool sound);
void Roar(EffectsSystem& fx, Vector2 at, float radius, Color color);
void Amber(EffectsSystem& fx, Vector2 at, bool broken);
// Frozen Tundra
void Snow(EffectsSystem& fx, Vector2 at, float radius, int count, float direction = 0.0f, float spread = 6.2831853f);
void IceBurst(EffectsSystem& fx, Vector2 at, float radius, int count);   // ice shards flying out
void IceSlam(EffectsSystem& fx, Vector2 at, float radius);                // frost shockwave + rime decal
void Breath(EffectsSystem& fx, Vector2 from, float angle, float range, float spread, int count);
void Frost(EffectsSystem& fx, Vector2 at, float radius);                  // rime decal
void Furrow(EffectsSystem& fx, Vector2 at, float angle);                  // churned snow behind a burrowing mound
}  // namespace bossvfx

}  // namespace elymon
