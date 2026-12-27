#pragma once

#include <string>

#include "raylib.h"
#include "systems/VfxField.h"
#include "world/Biome.h"

namespace elymon {

class EffectsSystem;
struct BossShot;
struct BossStrike;

// Celestial Crystal System (2026-12-13): presentation of the crystals and their guardians, tinted by the biome.
// 2026-12-14 (owner review): no crystal spires or crystal pieces rise any more. Blows show only the biome's elemental
// power (leaves and vines, snow and frost, gloom, sunlight, water, fire and lava); a Celestial claws its way up out
// of the ground (it heaves, bursts, earth thrown up) and leaves it broken behind. No generic rings or discs.
namespace celestialvfx {

struct Tint {
    Color dark, mid, light, glow;
};
Tint Of(Biome biome);
VfxRamp Ramp(Biome biome);  // the four tones of its effects

// Seconds a Celestial takes to rise out of the ground (Small, Large, Ancient), and the fraction of that spent
// rumbling underground before it breaks the surface. Shared by BossSystem (Emerge), the brain and the renderer.
constexpr float kRiseSeconds[3] = {1.8f, 2.3f, 2.8f};
constexpr float kBreachAt = 0.35f;
// The ground really breaks (render/ScarRenderer, 2026-12-27): this far round the crystal that burst, and round the pit its
// Celestial climbs out of. Both stay until the biome shifts.
constexpr float kCraterRadius[3] = {66.0f, 92.0f, 132.0f};
constexpr float kRiseRadius[3] = {98.0f, 148.0f, 192.0f};

// What each element sounds like (owner, 2026-12-27: no crystal sound anywhere in the Celestials, only their element).
struct Sounds {
    const char *slash, *smash, *burst, *spire, *beam, *ring, *star;  // the blows, by StrikeLook (smash = a heavy body's slash)
    const char *bolt, *boltHit, *charge, *ward, *heal, *blink, *elite;
    const char *stir, *breach;  // under the ground, breaking out of it (its voices: roarSound, dieSound in celestials.json)
    const char* fade;           // a crystal nothing woke in, or gone with its biome
    float level = 1.0f;                // these come from sound sets of different loudness
};
const Sounds& Sfx(Biome biome);

void Impact(EffectsSystem& fx, const BossStrike& strike, Biome biome, bool heavy, const std::string& move);  // a Celestial blow lands
void Trail(EffectsSystem& fx, const BossShot& shot, Biome biome, float dt);          // every frame of a thrown bolt
void Undertow(EffectsSystem& fx, Vector2 at, float radius, float angle, float along, Biome biome);  // a whirlpool pulling (call every few frames)
void ShardBreak(EffectsSystem& fx, Vector2 at, Biome biome);                         // a thrown bolt bursts
void Element(EffectsSystem& fx, Vector2 at, float radius, Biome biome, int count);   // leaves, snow, gloom, sun motes...
void Charge(EffectsSystem& fx, Vector2 at, float radius, Biome biome);              // a crystal gathering light (call ~10/s)
void Awaken(EffectsSystem& fx, Vector2 at, float radius, Biome biome);              // the crystal breaks open, its light pours out
// The Celestial rising at `at` (call every frame of BossState::Emerge with the state time before and after the step).
void Rising(EffectsSystem& fx, Vector2 at, float radius, Biome biome, float before, float now, float length);
void Fizzle(EffectsSystem& fx, Vector2 at, float radius, Biome biome);              // the crystal dims: nothing woke
void Dissolve(EffectsSystem& fx, Vector2 at, float radius, Biome biome);            // gone with its biome, no reward
void Shatter(EffectsSystem& fx, Vector2 at, float radius, Biome biome, bool big);  // defeated
void Heal(EffectsSystem& fx, Vector2 at, float radius, Biome biome);                // a blessing lands on a Celestial
void Ward(EffectsSystem& fx, Vector2 at, float radius, Biome biome, float lift = 0.0f);  // its element closes round it as a shield, `lift` above `at`
void Blink(EffectsSystem& fx, Vector2 at, float radius, Biome biome);               // vanishes / reappears

}  // namespace celestialvfx
}  // namespace elymon
