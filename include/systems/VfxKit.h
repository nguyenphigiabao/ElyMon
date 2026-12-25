#pragma once

#include <vector>

#include "raylib.h"
#include "systems/EffectsSystem.h"
#include "systems/VfxField.h"

namespace elymon {

// Shared vocabulary of the VFX Overhaul (2026-12-22): one call = one readable element of an effect (a torn pressure
// front, a claw arc of flame, the ground breaking, stones thrown up that land and lie still). A skill is told with
// several of them plus its own sprites and beats (EffectsSystem::SetEmitDelay). Visual only; sizes are world units.
namespace vfx::kit {

struct Look {              // every body of energy; the defaults fit most
    float life = 0.5f;
    float glow = 0.55f;    // 0 matter .. 1 light
    float alpha = 1.0f;
    float light = 0.5f;    // lights the world round it
    float rough = 0.5f;    // how torn the shape is
    int layer = 2;         // VfxLayer: 0 Ground, 1 Under the bodies, 2 Over, 3 Top
};

void Flash(EffectsSystem& fx, Vector2 at, float size, VfxRamp ramp, float life = 0.2f);
void Blast(EffectsSystem& fx, Vector2 at, float radius, VfxRamp ramp, const Look& look = {}, float spikes = 0.35f);
// Runs outwards along the ground; spread > 0: only a fan.
void Front(EffectsSystem& fx, Vector2 at, float radius, VfxRamp ramp, const Look& look = {}, float angle = 0.0f, float spread = 0.0f, float thick = 0.5f, float start = 0.15f);
void Breath(EffectsSystem& fx, Vector2 from, float angle, float spread, float range, VfxRamp ramp, const Look& look = {});
// Claw arcs round `pivot`, opening toward `angle`, reaching `size`.
void Claws(EffectsSystem& fx, Vector2 pivot, float angle, float spread, float size, VfxRamp ramp, int cuts, bool mirror, const Look& look = {}, float thick = 0.5f);
void Streak(EffectsSystem& fx, Vector2 from, Vector2 to, float width, VfxRamp ramp, const Look& look = {});
void Jet(EffectsSystem& fx, Vector2 foot, float direction, float length, float width, VfxRamp ramp, const Look& look = {}, float foot01 = 0.25f);
void Swirl(EffectsSystem& fx, Vector2 at, float radius, VfxRamp ramp, const Look& look = {}, float twist = 0.5f, int arms = 3, float hole = 0.1f);
void Cloud(EffectsSystem& fx, Vector2 at, float radius, VfxRamp ramp, const Look& look = {}, Vector2 drift = {0.0f, 0.0f});
void Dome(EffectsSystem& fx, Vector2 at, float radius, VfxRamp ramp, const Look& look = {});

// What an element leaves on ground that stays whole. Owner, 2026-12-23: nothing liquid or flowing lies on the ground, keep
// it simple. So: one soft, still stain (char, frost, damp, dust) and a few small live bits of the element standing on it
// (flames, frost glints, bubbles, sparks, leaves). Only the Earth pets and the Polar Bear break the ground.
VfxField Stain(VfxRamp ramp, Vector2 at, float radius);  // the mark alone, for a zone drawn by a renderer
VfxField LavaPool(VfxRamp ramp, Vector2 at, float radius, float life);  // Magma Mythicals only (owner, 2026-12-23)
VfxField IceSheet(VfxRamp ramp, Vector2 at, float radius, float life, float grow);  // Frostwing Dragon only (owner, 2026-12-24)
void Trace(EffectsSystem& fx, Vector2 at, float radius, VfxRamp ramp, float life);
// The same along a line (a charge, a dive).
void TraceLine(EffectsSystem& fx, Vector2 from, Vector2 to, float halfWidth, VfxRamp ramp, float life);

struct Ground {
    float force = 1.0f;     // height of the throw, depth of the hole
    float life = 3.2f;
    Color light{0, 0, 0, 0};  // energy in the hole
    Color coat{0, 0, 0, 0};   // frost, soot, slime on the plates
    float angle = 0.0f, spread = 0.0f;  // spread > 0: only a fan
};
void Shatter(EffectsSystem& fx, Vector2 at, float radius, const Ground& how = {});
void Furrow(EffectsSystem& fx, Vector2 from, Vector2 to, float halfWidth, const Ground& how = {});

enum class Matter { Stone, Clod, Ice, Snow, Water, Slime, Ember };
struct Toss {
    float size = 5.0f;
    float speed = 150.0f, lift = 230.0f;
    float angle = 0.0f, spread = 6.2831853f;
    float from = 0.0f;       // scattered this far round the start
    float life = 1.5f;       // stones and ice lie still, then fade
    bool essential = false;
    VfxSprite sprite = VfxSprite::None;  // another chunk than the matter's own (a slab, a boulder), untinted
};
// Thrown matter with a height, a shadow and a landing.
void Throw(EffectsSystem& fx, Vector2 at, int count, Matter matter, VfxRamp ramp, const Toss& toss = {});

Color Alpha(VfxRamp ramp, int tone, float amount);  // a ramp tone with an amount, for Ground::light / coat

// ---- Telling a skill in beats, with a beast's own sprites ----
// Everything emitted inside the scope starts `seconds` later (nests: adds to the outer beat).
struct Beat {
    Beat(EffectsSystem& fx, float seconds) : fx_(fx), previous_(fx.EmitDelay()) { fx.SetEmitDelay(previous_ + seconds); }
    ~Beat() { fx_.SetEmitDelay(previous_); }
    Beat(const Beat&) = delete;
    Beat& operator=(const Beat&) = delete;

private:
    EffectsSystem& fx_;
    float previous_;
};

float Rnd(EffectsSystem& fx, float lo, float hi);
Vector2 At(Vector2 from, float angle, float distance);
Vector2 Around(EffectsSystem& fx, Vector2 at, float radius, float inner = 0.0f);  // a random spot of the disc

// One sprite at a fixed rotation: pops in, holds, fades. Decal = the same, on the ground.
void Mark(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float angle, Color c = WHITE, float life = 0.4f,
          VfxLayer layer = VfxLayer::Over, float sizeEnd = 1.12f, VfxBlend blend = VfxBlend::Alpha, float alpha = 1.0f);
void Decal(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float angle, Color c, float life, float alpha = 0.7f);
// Something hard that comes up out of the ground and stands there (`at` = its foot), then fades: blocks and pillars of ice,
// stone spikes, spears planted in the soil. `rise` = seconds it takes to come up. Only where the owner asked for it.
void Stand(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float tilt, float life, float rise = 0.18f, Color tint = WHITE,
           VfxLayer layer = VfxLayer::Over);
// A spear or needle stuck point down in the ground, leaning (0: upright). reach: how far its middle stands above the hole, in sizes.
Vector2 Planted(Vector2 at, float size, float lean, float reach = 2.4f);  // where its middle is
void Plant(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float lean, float life, float reach = 2.4f, Color earth = WHITE);
struct Post { Vector2 at; float size, delay, tilt; };
void StandAll(EffectsSystem& fx, VfxSprite sprite, std::vector<Post> posts, float life, float rise = 0.18f);  // the near ones drawn over the far ones
// One sprite that travels. align = false keeps it upright (faces), true turns it along the motion.
void Travel(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float dir, float speed, float drag, float life, bool align,
            Color c = WHITE, VfxLayer layer = VfxLayer::Over, VfxBlend blend = VfxBlend::Alpha, float alpha = 1.0f,
            float sizeEnd = 1.2f);
// Loose bits blown through the air (feathers, leaves, bubbles, stars): no weight, unlike Throw.
struct Blow {
    float size = 5.0f, speed = 90.0f, angle = 0.0f, spread = 6.2831853f, gravity = 0.0f, drag = 2.5f, life = 0.7f, from = 0.0f;
    float spin = 0.0f;       // 0: turned along the motion
    Color tint = WHITE;
    bool light = false;      // additive
    int layer = 2;
};
void Drift(EffectsSystem& fx, VfxSprite sprite, Vector2 at, int count, const Blow& blow);
// Points of light rising (embers, frost glitter, aurora motes) in the ramp's bright tones.
void Motes(EffectsSystem& fx, Vector2 at, float from, int count, VfxRamp ramp, float size = 3.0f, float rise = 90.0f);
// Soft low mist: the air of an element after the blow.
void Haze(EffectsSystem& fx, Vector2 at, float radius, int count, VfxRamp ramp, float alpha = 0.4f);

// Two jaws snapping shut on a spot from both sides of `angle`, with the marks they leave.
void Jaws(EffectsSystem& fx, Vector2 at, float angle, float size, VfxRamp ramp, const Look& look = {});
// A fan of jets out of the ground (fire, water, dirt, venom), never one straight column.
void Geyser(EffectsSystem& fx, Vector2 foot, float height, VfxRamp ramp, int jets, float fan, const Look& look = {});
void Arc(EffectsSystem& fx, Vector2 from, Vector2 to, float width, VfxRamp ramp, float life = 0.24f, float bend = 0.0f);
// Lightning: branching forks along the ground; a bolt out of the sky with its branches, flash and scorch.
void Forks(EffectsSystem& fx, Vector2 at, int count, float reach, float width, VfxRamp ramp, float life = 0.24f, float angle = 0.0f, float spread = 6.2831853f);
void Current(EffectsSystem& fx, Vector2 from, Vector2 to, float width, VfxRamp ramp, float life = 0.24f, float sway = 0.12f);
void SkyBolt(EffectsSystem& fx, Vector2 at, float size, VfxRamp ramp, float power = 1.0f);
// The wind-up of an Ultimate: energy drawn in from all round, the ground trembling.
void Gather(EffectsSystem& fx, Vector2 at, float radius, VfxRamp ramp, Matter matter);

}  // namespace vfx::kit
}  // namespace elymon
