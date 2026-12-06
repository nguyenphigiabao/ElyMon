#pragma once

#include "raylib.h"

namespace elymon {

class EffectsSystem;
struct BossStrike;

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
// Azure Coast
void Splash(EffectsSystem& fx, Vector2 at, float radius, int count, float direction = 0.0f, float spread = 6.2831853f);  // drops + spray
void Foam(EffectsSystem& fx, Vector2 at, float radius, int count);         // white foam flecks that linger on the ground
void WaterRing(EffectsSystem& fx, Vector2 at, float from, float to, float life);  // a ripple/shock ring of water
void Bubbles(EffectsSystem& fx, Vector2 at, float radius, int count);      // bubbles rising and popping
void InkCloud(EffectsSystem& fx, Vector2 at, float radius, int count);     // dark ink billowing out
void Spout(EffectsSystem& fx, Vector2 at, float radius, int count);        // a column of water thrown straight up
// Inferno Highlands (src/systems/InfernoVfx.cpp). Fire is the energy group (flat flame sprites, a little additive
// light, no ink); molten rock is the solid group (obsidian chips with ink, glowing on the inside).
void Flames(EffectsSystem& fx, Vector2 at, float radius, int count, float direction = -1.5707963f, float spread = 1.2f);  // flame tongues
void Cinders(EffectsSystem& fx, Vector2 at, float radius, int count);     // embers drifting up, cooling gold -> red
void MagmaChunks(EffectsSystem& fx, Vector2 at, int count, float speed, float direction = 0.0f, float spread = 6.2831853f);  // molten rock
void LavaBurst(EffectsSystem& fx, Vector2 at, float radius, int count);   // lava thrown up in gobbets + flames
void AshSmoke(EffectsSystem& fx, Vector2 at, float radius, int count);    // dark volcanic smoke
void HeatHaze(EffectsSystem& fx, Vector2 at, float radius, int count);    // pale shimmering wisps rising off hot things
void FireRing(EffectsSystem& fx, Vector2 at, float from, float to, float life);  // a rolling ring of heat
void Scorched(EffectsSystem& fx, Vector2 at, float radius, float life);   // burnt ground + glowing cracks
void FireBreath(EffectsSystem& fx, Vector2 from, float angle, float range, float spread, int count);  // a stream of flame
void MeteorBlast(EffectsSystem& fx, Vector2 at, float radius);            // a meteor strikes: flash, rock, fire, ring
void BurnFlare(EffectsSystem& fx, Vector2 at, float radius, int count);   // burn catching on the player / pet
// What an Inferno strike throws when it lands (presentation only).
void InfernoImpact(EffectsSystem& fx, const BossStrike& strike);
// Elements on the player / pet (src/systems/ElementBossVfx.cpp)
void Venom(EffectsSystem& fx, Vector2 at, float radius, int count);        // poison splash, mist and bubbles
void StunDust(EffectsSystem& fx, Vector2 at, float radius);                // earth jolt + dizzy stars
void FrostMotes(EffectsSystem& fx, Vector2 at, float radius, int count);   // frost gathering (a stack)
void FreezeBurst(EffectsSystem& fx, Vector2 at, float radius);             // frozen solid
void TideHeal(EffectsSystem& fx, Vector2 at, float radius, bool cut);      // sea boss regeneration (cut: Decay)
void VineBind(EffectsSystem& fx, Vector2 at, float radius);                // vines snapping shut
void RotBloom(EffectsSystem& fx, Vector2 at, float radius);                // Mycelium King: a rot vein bursting
void Geyser(EffectsSystem& fx, Vector2 at, float radius);                  // Reefbreaker: a water spout erupting
void ArmorCrush(EffectsSystem& fx, Vector2 at, float radius, int stacks, Vector2 dir);  // Execution Cleaver: a stack bites in
void ArmorShatter(EffectsSystem& fx, Vector2 at, float radius);           // armour / shield broken by the cleaver
// What a Coast strike throws when it lands (presentation only; nothing for a strike that does no damage).
void CoastImpact(EffectsSystem& fx, const BossStrike& strike);
}  // namespace bossvfx

}  // namespace elymon
