#pragma once

#include <string>

#include "core/GameTypes.h"
#include "raylib.h"

namespace elymon {
class EffectsSystem;

// Mythical Pets (owner spec 2026-12-09, docs/MYTHICAL_PETS_DESIGN.md): the presentation of the Mythical
// skills (systems/MythicVfx.cpp, sounds "mythic/*" in systems/MythicAudio.cpp). It plugs into the Base Pet
// beast frame: a skill whose `fx` starts with "m_" is routed here by every BeastVfx entry point, so the
// gameplay side (SkillSystem, PetController, CombatSystem) stays one system.
//
// MAGMA (Phoenix, Magma Chimera, Cerberus): molten lava is the liquid/energy group (flat tones + thin additive
// glow, dark crimson rim, no ink); volcanic rock and obsidian are the solid group (cel shading + ink).
// Every skill plays in beats - prepare, cast, impact, aftermath - staged with EffectsSystem::SetEmitDelay.
// Main shapes are `essential` (kept at VFX Quality Low); extra layers only at High / Ultra.
//
// fx vocabulary (Magma):
//   Phoenix:   m_feather (basic + passive), m_orb (Q), m_eruption (E), m_dive (F), m_rebirth (R)
//   Chimera:   m_maul (basic + passive), m_goat (Q), m_tail (E), m_pounce (F), m_volcano (R)
//   Cerberus:  m_bite (basic + passive), m_triple (Q), m_charge (E), m_roar (F), m_hellgate (R)
namespace vfx {
bool IsMythicFx(const std::string& fx);
bool IsMythicPet(const std::string& petId);

// Beast-frame entry points (called by the matching Beast* function when IsMythicFx).
void MythicStrike(EffectsSystem&, const std::string& fx, Vector2 from, Vector2 to, float petRadius, bool empowered);
void MythicShot(EffectsSystem&, const std::string& fx, Vector2 at, float angle);
void MythicCast(EffectsSystem&, const std::string& fx, Vector2 at, float angle, float petRadius);
void MythicCone(EffectsSystem&, const std::string& fx, Vector2 origin, float angle, float spread, float range);
void MythicPulse(EffectsSystem&, const std::string& fx, Vector2 at, float radius);
void MythicNova(EffectsSystem&, const std::string& fx, Vector2 at, float radius);
void MythicZoneStart(EffectsSystem&, const std::string& fx, Vector2 at, float radius, float duration);
void MythicBite(EffectsSystem&, const std::string& fx, Vector2 from, Vector2 to, float targetRadius);
void MythicDashStart(EffectsSystem&, const std::string& fx, Vector2 at, float angle, bool leap);
void MythicDashStep(EffectsSystem&, const std::string& fx, Vector2 at, float angle, bool leap, float dt, float& accumulator);
void MythicDashHit(EffectsSystem&, const std::string& fx, Vector2 at);
void MythicImpact(EffectsSystem&, const std::string& fx, Vector2 at, float radius);
void MythicChargeStart(EffectsSystem&, const std::string& fx, Vector2 at);
void MythicCharge(EffectsSystem&, const std::string& fx, Vector2 at, float radius, float progress, float dt, float& accumulator);
// A Mythical pet's personal hit mark (molten feather, magma claw rakes, glowing fang marks).
void MythicSignatureHit(EffectsSystem&, const std::string& petId, Vector2 at, float angle, float size, float power);
// Cerberus Triple Bite: bite 2 and 3 (PetController follow-up hits); `index` = which head bites.
void MythicFollowUpBite(EffectsSystem&, const std::string& fx, int index, Vector2 from, Vector2 to, float targetRadius);

// Magma matter (any Magma zone / projectile).
void MagmaPool(EffectsSystem&, Vector2 at, float radius, float duration);            // a lava pool opens
void MagmaFieldTick(EffectsSystem&, Vector2 at, float radius, float fade, bool small, float dt, float& accumulator);
void MagmaTravel(EffectsSystem&, Vector2 at, Vector2 velocity, float radius, bool feather, float dt, float& accumulator);
void MagmaBomb(EffectsSystem&, Vector2 at, float size);                             // a volcanic bomb lands (Volcanic Eruption)

// The evolution itself (GameSession::UpdateEvolution): an eruption of the new element around the pet.
void MythicEvolution(EffectsSystem&, Element element, Vector2 at, float radius);
// Always-on aura particles of a Mythical pet (GameSession, every frame while it is out): embers, smoke,
// heat, lava drips and the aura sound bed. `intensity` 1 at rest, up to ~2 while charging / casting.
void MythicAuraTick(EffectsSystem&, const std::string& petId, Vector2 at, float radius, float facing, float moving,
                    float intensity, float dt, float& accumulator, float& soundTimer);
}  // namespace vfx
}  // namespace elymon
