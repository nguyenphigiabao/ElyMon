#pragma once

#include <string>

#include "core/GameTypes.h"
#include "raylib.h"
#include "systems/VfxField.h"

namespace elymon {
class EffectsSystem;

// Base Pet Expansion (2026-12-06): shared VFX + SFX for the 24 new Base Pets (systems/BeastVfx.cpp,
// sounds in systems/BeastAudio.cpp). A skill's `fx` (skills.json) names the body part or motion that
// delivers it; the element tints it. Two groups as everywhere (ART_DIRECTION 9c): energy (fire, frost,
// water, sparks, venom mist) flat tones + thin additive glow; solids (rock, dust, debris, ice chips)
// cel shaded with ink. Heavy beasts (fx stomp/gore/maul/trunk/quake...) shake the screen and use the
// deep impact sounds.
//
// fx vocabulary:
//   claw, bite, gore (horn / tusk), maul (heavy paw), stomp, trunk, tail, pincer, sting, talon,
//   roar, howl, trumpet, screech, croak, hiss, ink, web, spit, feather, shock, shell, burrow, wing,
//   dive, tentacle, tongue, pounce, charge, quake, frenzy, storm, aurora
namespace vfx {
// The pet whose attack is playing (visual only, 2026-12-07 review 2): picks its personal hit mark.
// SkillSystem / PetController open one around every beast VFX call; nesting restores the previous one.
class BeastSignature {
public:
    explicit BeastSignature(const std::string& petId, bool ultimate = false);
    ~BeastSignature();
    BeastSignature(const BeastSignature&) = delete;
    BeastSignature& operator=(const BeastSignature&) = delete;

private:
    std::string previous_;
    bool previousUltimate_ = false;
};
const std::string& CurrentBeastSignature();
bool CurrentBeastUltimate();  // the skill playing is the pet's R
VfxRamp PetRamp(const std::string& petId, VfxRamp otherwise);  // a Base Pet's own four tones
// A Base Pet's own shot in flight (it borrows a starter's bolt); false: not one of them.
bool BeastTravel(EffectsSystem&, Vector2 at, Vector2 velocity, float radius, float dt);
// The current pet's personal hit mark (tiger flame rake, jaguar rosettes, boar tusks...); replaces the old
// shared spark burst (that look belongs to the Execution Cleaver). power 1 = basic hit, ~1.4 skill, 2+ big
// impact. Returns false when no Base Pet is set (the caller draws a plain element hit instead).
bool BeastSignatureHit(EffectsSystem&, Element, Vector2 at, float angle, float size, float power);

// Tarantula Hair Flick on one target: barbed hair tufts stuck in it (replaces the silk mark for that skill).
void HairFlickHit(EffectsSystem&, Vector2 at, float angle, float size);

bool BeastHeavy(const std::string& fx);  // heavy-impact family: deeper sounds, bigger dust, screen shake

// Basic attacks.
void BeastStrike(EffectsSystem&, const std::string& fx, Element, Vector2 from, Vector2 to, float petRadius, bool empowered);
void BeastShot(EffectsSystem&, const std::string& fx, Element, Vector2 at, float angle);

// Skills.
void BeastCast(EffectsSystem&, const std::string& fx, Element, Vector2 at, float angle, float petRadius);
void BeastCone(EffectsSystem&, const std::string& fx, Element, Vector2 origin, float angle, float spread, float range);
void BeastPulse(EffectsSystem&, const std::string& fx, Element, Vector2 at, float radius);
void BeastNova(EffectsSystem&, const std::string& fx, Element, Vector2 at, float radius);
void BeastZoneStart(EffectsSystem&, const std::string& fx, Element, Vector2 at, float radius, float duration);
void BeastPool(EffectsSystem&, Element, Vector2 at, float radius, float duration);
void BeastChain(EffectsSystem&, const std::string& fx, Element, Vector2 from, Vector2 to, bool last);
void BeastBite(EffectsSystem&, const std::string& fx, Element, Vector2 from, Vector2 to, float targetRadius);
void BeastBuff(EffectsSystem&, const std::string& fx, Element, Vector2 at, float radius);
void BeastHeal(EffectsSystem&, Element, Vector2 at, float radius);
void BeastShield(EffectsSystem&, Element, Vector2 at, float radius);

// Dashes / pounces (PetController::UpdateDash).
void BeastDashStart(EffectsSystem&, const std::string& fx, Element, Vector2 at, float angle, bool leap);
void BeastDashStep(EffectsSystem&, const std::string& fx, Element, Vector2 at, float angle, bool leap, float dt, float& accumulator);
void BeastDashHit(EffectsSystem&, const std::string& fx, Element, Vector2 at);
void BeastImpact(EffectsSystem&, const std::string& fx, Element, Vector2 at, float radius);

// Ultimate wind-up (VfxLibrary UltimateChargeStart / UltimateCharge for skills with an fx).
void BeastChargeStart(EffectsSystem&, const std::string& fx, Element, Vector2 at);
void BeastCharge(EffectsSystem&, const std::string& fx, Element, Vector2 at, float radius, float progress, float dt,
                 float& accumulator);

// Zone particles every frame (CombatSystem, GroundZone::visual 6).
void BeastZoneTick(EffectsSystem&, Element, Vector2 at, float radius, float fade, float dt, float& accumulator);

// ---- Signatures (owner review 2026-12-07) ----
// Storm feathers (Golden Eagle, Peregrine Falcon) and the eel's plasma pulse: lightning projectiles.
void StormTravel(EffectsSystem&, Vector2 at, Vector2 velocity, bool plasma, float dt, float& accumulator);
void StormHit(EffectsSystem&, Vector2 at, bool plasma);
// Tarantula: silk ball in flight / hitting; the web (GroundZone::style 1) drips venom beads.
void WebTravel(EffectsSystem&, Vector2 at, Vector2 velocity, float dt, float& accumulator);
void WebHit(EffectsSystem&, Vector2 at);
void WebZoneTick(EffectsSystem&, Vector2 at, float radius, float fade, float dt, float& accumulator);
void SilkCocoon(EffectsSystem&, Vector2 at, float targetRadius, float life);  // wrap on a target (Silk Cocoon)
// Poison Dart Frog Toxic Monsoon (GroundZone::style 2): azure toxin drops fall on a fixed schedule so
// the renderer (drop + splat) and the simulation (smoke + splash on landing) agree without sharing state.
struct FrogRain {
    static constexpr float kStart = 0.18f;  // first landings after the cast
    static constexpr float kFall = 0.34f;   // a drop is visible this long before it lands
    static constexpr float kSplat = 1.5f;   // a splat stays on the ground this long
    static int Count(float radius);
    static float Period(int drop);
    static float Offset(int drop);
    static Vector2 Spot(Vector2 center, float radius, int drop, int cycle);
    static float Seed(Vector2 center);  // per-zone variation
};
// Crocodile river (3), boar quake (4), scorpion venom eruption (5): bubbles, tremors, venom geysers.
void BeastStyleZoneTick(EffectsSystem&, int style, Vector2 at, float radius, float fade, float dt);
void FrogRainTick(EffectsSystem&, Vector2 at, float radius, float age, float dt, float duration);
}  // namespace vfx
}  // namespace elymon
