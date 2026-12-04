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
// Shadow Woods
void Shadow(EffectsSystem& fx, Vector2 at, float radius, int count, float direction = 0.0f, float spread = 6.2831853f);  // dark violet smoke
void Spores(EffectsSystem& fx, Vector2 at, float radius, int count, Color glow);  // spore mist + glowing motes
void Gloomwave(EffectsSystem& fx, Vector2 at, float radius);              // a dark ring rolling out on the ground
void WebSnare(EffectsSystem& fx, Vector2 at);                             // silk strands round a snared target
// Golden Dunes
void SandSpray(EffectsSystem& fx, Vector2 at, float direction, float spread, int count, float speed);  // a band of thrown sand
void SandBurst(EffectsSystem& fx, Vector2 at, float radius, int count, float speed);  // sand and stone from a rim
void RockChips(EffectsSystem& fx, Vector2 at, int count, float speed, float direction = 0.0f, float spread = 6.2831853f);  // sandstone chips
void AmberFlash(EffectsSystem& fx, Vector2 at, float radius, int glints);  // amber light, glints and splinters
void DustSettle(EffectsSystem& fx, Vector2 at, float radius, int count);   // low dust that hangs, then settles
void SandRing(EffectsSystem& fx, Vector2 at, float from, float to, float thickness, Color color, float life);  // shockwave
void Thorns(EffectsSystem& fx, Vector2 at, float radius, int count);       // cactus needles flung out
void SandSink(EffectsSystem& fx, Vector2 at, float radius, int count);     // grains pouring into a hole
void Steam(EffectsSystem& fx, Vector2 at, float radius, int count);        // heat venting upwards
}  // namespace bossvfx

}  // namespace elymon
