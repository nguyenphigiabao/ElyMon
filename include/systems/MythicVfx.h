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
//
// GLACIAL (Yeti, Glacial Qilin, Frost Wyrm; 2026-12-10, systems/GlacialVfx.cpp, sounds "glacial/*"): glacier ice,
// blocks and crystals are solids (cel + ink); cold light, frost and blizzard are energy (flat tones, no ink).
// fx names start with "g_" and are routed from every Mythic* entry point to the Glacial* twin below.
//   Yeti:      g_fist (basic + passive), g_smash (Q), g_avalanche (E), g_roar (F), g_cataclysm (R)
//   Qilin:     g_bolt (basic + passive), g_lance (Q), g_dash (E), g_prison (F), g_winter (R)
//   Wyrm:      g_orb (basic + passive), g_breath (Q), g_spikes (E), g_wings (F), g_zero (R)
//
// TIDAL (Leviathan, Kraken, Hippocampus; 2026-12-10, systems/TidalVfx.cpp, sounds "tidal/*"): sea water, foam,
// spray and abyssal light are energy (flat tones, no ink); the Kraken's armoured arms and sea crystals are
// solids. fx names start with "t_" and are routed from every Mythic* entry point to the Tidal* twin below.
//   Leviathan:   t_fang (basic + passive), t_bite (Q), t_surge (E), t_maelstrom (F), t_wrath (R)
//   Kraken:      t_orb (basic + passive), t_tentacles (Q), t_grasp (E), t_prison (F), t_kraken (R)
//   Hippocampus: t_hoof (basic + passive), t_spear (Q), t_rush (E), t_kick (F), t_breaker (R)
namespace vfx {
bool IsMythicFx(const std::string& fx);
bool IsMythicPet(const std::string& petId);
bool IsGlacialFx(const std::string& fx);
bool IsGlacialPet(const std::string& petId);
bool IsTidalFx(const std::string& fx);
bool IsTidalPet(const std::string& petId);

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

// Glacial twins of the entry points above (GlacialVfx.cpp).
void GlacialStrike(EffectsSystem&, const std::string& fx, Vector2 from, Vector2 to, float petRadius, bool empowered);
void GlacialShot(EffectsSystem&, const std::string& fx, Vector2 at, float angle);
void GlacialCast(EffectsSystem&, const std::string& fx, Vector2 at, float angle, float petRadius);
void GlacialCone(EffectsSystem&, const std::string& fx, Vector2 origin, float angle, float spread, float range);
void GlacialPulse(EffectsSystem&, const std::string& fx, Vector2 at, float radius);
void GlacialNova(EffectsSystem&, const std::string& fx, Vector2 at, float radius);
void GlacialZoneStart(EffectsSystem&, const std::string& fx, Vector2 at, float radius, float duration);
void GlacialBite(EffectsSystem&, const std::string& fx, Vector2 from, Vector2 to, float targetRadius);
void GlacialDashStart(EffectsSystem&, const std::string& fx, Vector2 at, float angle, bool leap);
void GlacialDashStep(EffectsSystem&, const std::string& fx, Vector2 at, float angle, bool leap, float dt, float& accumulator);
void GlacialDashHit(EffectsSystem&, const std::string& fx, Vector2 at);
void GlacialImpact(EffectsSystem&, const std::string& fx, Vector2 at, float radius);
void GlacialChargeStart(EffectsSystem&, const std::string& fx, Vector2 at);
void GlacialCharge(EffectsSystem&, const std::string& fx, Vector2 at, float radius, float progress, float dt, float& accumulator);
void GlacialSignatureHit(EffectsSystem&, const std::string& petId, Vector2 at, float angle, float size, float power);
void GlacialEvolution(EffectsSystem&, Vector2 at, float radius);
void GlacialAuraTick(EffectsSystem&, const std::string& petId, Vector2 at, float radius, float facing, float moving,
                     float intensity, float dt, float& accumulator, float& soundTimer);
// Glacial matter: frozen ground / blizzard zones, projectiles (kind 0 rime shard, 1 frost orb, 2 frost lance),
// a strike of a storm zone (an ice spear falling, or with `pillar` an ice pillar rising).
void GlacialFieldTick(EffectsSystem&, Vector2 at, float radius, float fade, bool small, float dt, float& accumulator);
void GlacialTravel(EffectsSystem&, Vector2 at, Vector2 velocity, float radius, int kind, float dt, float& accumulator);
void GlacialStrikeFall(EffectsSystem&, Vector2 at, float size, bool pillar);
// The Glacial freeze (owner 2026-12-10): ice closes over the body, and when it ends the tomb shatters off it.
void GlacialFreezeOn(EffectsSystem&, Vector2 at, float radius, bool boss);
void GlacialShatter(EffectsSystem&, Vector2 at, float radius, bool boss);

// Tidal twins of the entry points above (TidalVfx.cpp).
void TidalStrike(EffectsSystem&, const std::string& fx, Vector2 from, Vector2 to, float petRadius, bool empowered);
void TidalShot(EffectsSystem&, const std::string& fx, Vector2 at, float angle);
void TidalCast(EffectsSystem&, const std::string& fx, Vector2 at, float angle, float petRadius);
void TidalCone(EffectsSystem&, const std::string& fx, Vector2 origin, float angle, float spread, float range);
void TidalPulse(EffectsSystem&, const std::string& fx, Vector2 at, float radius);
void TidalNova(EffectsSystem&, const std::string& fx, Vector2 at, float radius);
void TidalZoneStart(EffectsSystem&, const std::string& fx, Vector2 at, float radius, float duration);
void TidalBite(EffectsSystem&, const std::string& fx, Vector2 from, Vector2 to, float targetRadius);
void TidalDashStart(EffectsSystem&, const std::string& fx, Vector2 at, float angle, bool leap);
void TidalDashStep(EffectsSystem&, const std::string& fx, Vector2 at, float angle, bool leap, float dt, float& accumulator);
void TidalDashHit(EffectsSystem&, const std::string& fx, Vector2 at);
void TidalImpact(EffectsSystem&, const std::string& fx, Vector2 at, float radius);
void TidalChargeStart(EffectsSystem&, const std::string& fx, Vector2 at);
void TidalCharge(EffectsSystem&, const std::string& fx, Vector2 at, float radius, float progress, float dt, float& accumulator);
void TidalSignatureHit(EffectsSystem&, const std::string& petId, Vector2 at, float angle, float size, float power);
void TidalEvolution(EffectsSystem&, Vector2 at, float radius);
void TidalAuraTick(EffectsSystem&, const std::string& petId, Vector2 at, float radius, float facing, float moving,
                   float intensity, float dt, float& accumulator, float& soundTimer);
// Tidal matter: zones (style 0 storm sea, 1 Maelstrom, 2 Tidal Prison, 3 churned water, 4 flood), projectiles
// (kind 0 abyssal orb, 1 tide spear), a strike of the Kraken's Wrath (a giant arm pounds the target), the
// Maelstrom collapsing (its end burst), and the Kraken's empowered orb (an arm slams the target after `delay`).
void TidalFieldTick(EffectsSystem&, Vector2 at, float radius, float fade, int style, bool small, float dt, float& accumulator);
void TidalTravel(EffectsSystem&, Vector2 at, Vector2 velocity, float radius, int kind, float dt, float& accumulator);
void TidalStrikeFall(EffectsSystem&, Vector2 at, float size);
void TidalCollapse(EffectsSystem&, Vector2 at, float radius);
void TidalTentacleSlam(EffectsSystem&, Vector2 at, float delay);

// The evolution itself (GameSession::UpdateEvolution): an eruption of the new element around the pet.
void MythicEvolution(EffectsSystem&, Element element, Vector2 at, float radius);
// Always-on aura particles of a Mythical pet (GameSession, every frame while it is out): embers, smoke,
// heat, lava drips and the aura sound bed. `intensity` 1 at rest, up to ~2 while charging / casting.
void MythicAuraTick(EffectsSystem&, const std::string& petId, Vector2 at, float radius, float facing, float moving,
                    float intensity, float dt, float& accumulator, float& soundTimer);
}  // namespace vfx
}  // namespace elymon
