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
//
// THUNDER (Thunderbird, Raiju, Storm Pegasus; 2026-12-10, systems/ThunderVfx.cpp, sounds "thunder/*"): branching
// natural lightning, storm clouds and flashes are energy (flat tones + capped additive glow, no ink); storm
// crystal shards are solids. The sound is real thunder (clap, roll, echo), never a plain zap. fx names start
// with "s_" (storm) and are routed from every Mythic* entry point to the Thunder* twin below.
//   Thunderbird:   s_quill (basic + passive), s_talons (Q), s_dive (E), s_barrage (F), s_wrath (R)
//   Raiju:         s_rake (basic + passive), s_claws (Q), s_flash (E), s_chain (F), s_rampage (R)
//   Storm Pegasus: s_hoof (basic + passive), s_stomp (Q), s_flight (E), s_cyclone (F), s_heaven (R)
//
// QUAKE (Behemoth, World Turtle, Gargoyle; 2026-12-11, systems/QuakeVfx.cpp, sounds "quake/*"): seismic power,
// mountain rock and the destruction of the ground. Boulders, pillars, strata plates, walls and shards are solids
// (cel shading + ink); dust, glowing crack light and shock fronts are energy (flat tones, no ink; fronts are dust
// thrown outward and cracks racing out, never a ring). fx names start with "q_".
//   Behemoth:     q_tusk (basic + passive), q_slam (Q), q_charge (E), q_fortress (F), q_worldbreaker (R)
//   World Turtle: q_jaw (basic + passive), q_stomp (Q), q_shell (E), q_guardian (F), q_collapse (R)
//   Gargoyle:     q_claw (basic + passive), q_talons (Q), q_dive (E), q_wings (F), q_colossus (R)
//
// VENOM (Hydra, Basilisk, Manticore; 2026-12-13, systems/VenomVfx.cpp, sounds "venom/*"): deadly venom, corrosion
// and toxins. Toxic mist, clouds, corrosive liquid and the glow of venom are energy (flat tones, a thin capped
// additive glow, a dark violet rim, no ink); spikes, fangs and the stone of the stare are solids (cel + ink).
// fx names start with "v_".
//   Hydra:     v_fang (basic + passive), v_bite (Q), v_barrage (E), v_spit (F), v_eternal (R)
//   Basilisk:  v_strike (basic + passive), v_gaze (Q), v_lunge (E), v_tail (F), v_stare (R)
//   Manticore: v_claw (basic + passive), v_rake (Q), v_rush (E), v_spikes (F), v_plague (R)
namespace vfx {
bool IsMythicFx(const std::string& fx);
bool IsMythicPet(const std::string& petId);
bool IsGlacialFx(const std::string& fx);
bool IsGlacialPet(const std::string& petId);
bool IsTidalFx(const std::string& fx);
bool IsTidalPet(const std::string& petId);
bool IsThunderFx(const std::string& fx);
bool IsThunderPet(const std::string& petId);
bool IsQuakeFx(const std::string& fx);
bool IsQuakePet(const std::string& petId);
bool IsVenomFx(const std::string& fx);
bool IsVenomPet(const std::string& petId);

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

// Thunder twins of the entry points above (ThunderVfx.cpp).
void ThunderStrike(EffectsSystem&, const std::string& fx, Vector2 from, Vector2 to, float petRadius, bool empowered);
void ThunderShot(EffectsSystem&, const std::string& fx, Vector2 at, float angle);
void ThunderCast(EffectsSystem&, const std::string& fx, Vector2 at, float angle, float petRadius);
void ThunderCone(EffectsSystem&, const std::string& fx, Vector2 origin, float angle, float spread, float range);
void ThunderPulse(EffectsSystem&, const std::string& fx, Vector2 at, float radius);
void ThunderNova(EffectsSystem&, const std::string& fx, Vector2 at, float radius);
void ThunderZoneStart(EffectsSystem&, const std::string& fx, Vector2 at, float radius, float duration);
void ThunderBite(EffectsSystem&, const std::string& fx, Vector2 from, Vector2 to, float targetRadius);
void ThunderFollowUp(EffectsSystem&, const std::string& fx, int index, Vector2 from, Vector2 to, float targetRadius);
void ThunderChain(EffectsSystem&, const std::string& fx, Vector2 from, Vector2 to, bool last);
void ThunderDashStart(EffectsSystem&, const std::string& fx, Vector2 at, float angle, bool leap);
void ThunderDashStep(EffectsSystem&, const std::string& fx, Vector2 at, float angle, bool leap, float dt, float& accumulator);
void ThunderDashHit(EffectsSystem&, const std::string& fx, Vector2 at);
void ThunderImpact(EffectsSystem&, const std::string& fx, Vector2 at, float radius);
void ThunderChargeStart(EffectsSystem&, const std::string& fx, Vector2 at);
void ThunderCharge(EffectsSystem&, const std::string& fx, Vector2 at, float radius, float progress, float dt, float& accumulator);
void ThunderSignatureHit(EffectsSystem&, const std::string& petId, Vector2 at, float angle, float size, float power);
void ThunderEvolution(EffectsSystem&, Vector2 at, float radius);
// The ridden Raiju galloping over water as a lightning beast: a bolt trail, spray of sparks on the water, crackle.
void RaijuBoltTick(EffectsSystem&, Vector2 at, float radius, float facing, float dt, float& accumulator);
void ThunderAuraTick(EffectsSystem&, const std::string& petId, Vector2 at, float radius, float facing, float moving,
                     float intensity, float dt, float& accumulator, float& soundTimer);
// Thunder matter: zones (style 0 storm, 1 cyclone, 2 great thunderstorm, 3 charged ground, 4 storm under strikes),
// the thunder quill in flight, one bolt of a storm zone (style 1 barrage, 2 Wrath of the Storm), the
// thunderclap that ends the Wrath, and the Thunderbird's empowered feather (a bolt from the sky after `delay`).
void ThunderFieldTick(EffectsSystem&, Vector2 at, float radius, float fade, int style, bool small, float dt, float& accumulator);
void ThunderTravel(EffectsSystem&, Vector2 at, Vector2 velocity, float radius, int kind, float dt, float& accumulator);
void ThunderStrikeFall(EffectsSystem&, Vector2 at, float size, int style);
void ThunderClap(EffectsSystem&, Vector2 at, float radius);
void ThunderCycloneLash(EffectsSystem&, Vector2 cyclone, float radius, Vector2 target, int index);  // F Cyclone Wings
void ThunderSkyStrike(EffectsSystem&, Vector2 at, float delay);
// A natural branching lightning bolt from `from` to `to` (midpoint displacement, forks that thin out).
void ThunderBolt(EffectsSystem&, Vector2 from, Vector2 to, float width, float life, int forks);

// Quake twins of the entry points above (QuakeVfx.cpp).
void QuakeStrike(EffectsSystem&, const std::string& fx, Vector2 from, Vector2 to, float petRadius, bool empowered);
void QuakeShot(EffectsSystem&, const std::string& fx, Vector2 at, float angle);
void QuakeCast(EffectsSystem&, const std::string& fx, Vector2 at, float angle, float petRadius);
void QuakeCone(EffectsSystem&, const std::string& fx, Vector2 origin, float angle, float spread, float range);
void QuakePulse(EffectsSystem&, const std::string& fx, Vector2 at, float radius);
void QuakeNova(EffectsSystem&, const std::string& fx, Vector2 at, float radius);
void QuakeZoneStart(EffectsSystem&, const std::string& fx, Vector2 at, float radius, float duration);
void QuakeBite(EffectsSystem&, const std::string& fx, Vector2 from, Vector2 to, float targetRadius);
void QuakeFollowUp(EffectsSystem&, const std::string& fx, int index, Vector2 from, Vector2 to, float targetRadius);
void QuakeDashStart(EffectsSystem&, const std::string& fx, Vector2 at, float angle, bool leap);
void QuakeDashStep(EffectsSystem&, const std::string& fx, Vector2 at, float angle, bool leap, float dt, float& accumulator);
void QuakeDashHit(EffectsSystem&, const std::string& fx, Vector2 at);
void QuakeImpact(EffectsSystem&, const std::string& fx, Vector2 at, float radius);
void QuakeChargeStart(EffectsSystem&, const std::string& fx, Vector2 at);
void QuakeCharge(EffectsSystem&, const std::string& fx, Vector2 at, float radius, float progress, float dt, float& accumulator);
void QuakeBuff(EffectsSystem&, const std::string& fx, Vector2 at, float radius);  // Stone Fortress, Fortress Shell
void QuakeSignatureHit(EffectsSystem&, const std::string& petId, Vector2 at, float angle, float size, float power);
void QuakeEvolution(EffectsSystem&, Vector2 at, float radius);
void QuakeAuraTick(EffectsSystem&, const std::string& petId, Vector2 at, float radius, float facing, float moving,
                   float intensity, float dt, float& accumulator, float& soundTimer);
// Quake matter: zones (style = quake_zone::k* in CombatSystem.h), one strike of a storm zone (a boulder bursting up
// under the target for Worldbreaker, a giant stone pillar for Colossus Awakening), and a zone's final blast (the
// Worldbreaker collapse, the Fortress Shell shockwave).
void QuakeFieldTick(EffectsSystem&, Vector2 at, float radius, float fade, int style, bool small, float dt, float& accumulator);
void QuakeStrikeFall(EffectsSystem&, Vector2 at, float size, int style);
void QuakeCollapse(EffectsSystem&, Vector2 at, float radius, int style);

// Venom twins of the entry points above (VenomVfx.cpp).
void VenomStrike(EffectsSystem&, const std::string& fx, Vector2 from, Vector2 to, float petRadius, bool empowered);
void VenomShot(EffectsSystem&, const std::string& fx, Vector2 at, float angle);
void VenomCast(EffectsSystem&, const std::string& fx, Vector2 at, float angle, float petRadius);
void VenomCone(EffectsSystem&, const std::string& fx, Vector2 origin, float angle, float spread, float range);
void VenomPulse(EffectsSystem&, const std::string& fx, Vector2 at, float radius);
void VenomNova(EffectsSystem&, const std::string& fx, Vector2 at, float radius);
void VenomZoneStart(EffectsSystem&, const std::string& fx, Vector2 at, float radius, float duration);
void VenomBite(EffectsSystem&, const std::string& fx, Vector2 from, Vector2 to, float targetRadius);
void VenomFollowUp(EffectsSystem&, const std::string& fx, int index, Vector2 from, Vector2 to, float targetRadius);
void VenomChain(EffectsSystem&, const std::string& fx, Vector2 from, Vector2 to, bool last);  // Serpent Barrage: one head's bite
void VenomDashStart(EffectsSystem&, const std::string& fx, Vector2 at, float angle, bool leap);
void VenomDashStep(EffectsSystem&, const std::string& fx, Vector2 at, float angle, bool leap, float dt, float& accumulator);
void VenomDashHit(EffectsSystem&, const std::string& fx, Vector2 at);
void VenomImpact(EffectsSystem&, const std::string& fx, Vector2 at, float radius);
void VenomChargeStart(EffectsSystem&, const std::string& fx, Vector2 at);
void VenomCharge(EffectsSystem&, const std::string& fx, Vector2 at, float radius, float progress, float dt, float& accumulator);
void VenomSignatureHit(EffectsSystem&, const std::string& petId, Vector2 at, float angle, float size, float power);
void VenomEvolution(EffectsSystem&, Vector2 at, float radius);
void VenomAuraTick(EffectsSystem&, const std::string& petId, Vector2 at, float radius, float facing, float moving,
                   float intensity, float dt, float& accumulator, float& soundTimer);
// Venom matter: zones (style = venom_zone::k* in CombatSystem.h), the glob / spike in flight (kind 0 / 1), a pool
// opening, one strike of a storm zone (a torrent of venom, the stare crushing a target, a giant spike falling), a
// zone's final burst, and one damage tick of a Venom pet's poison on its victim (fiercer with the stacks).
void VenomFieldTick(EffectsSystem&, Vector2 at, float radius, float fade, int style, bool small, float dt, float& accumulator);
void VenomMythTravel(EffectsSystem&, Vector2 at, Vector2 velocity, float radius, int kind, float dt, float& accumulator);
void VenomPool(EffectsSystem&, Vector2 at, float radius, float duration);
void VenomStrikeFall(EffectsSystem&, Vector2 at, float size, int style);
void VenomBurst(EffectsSystem&, Vector2 at, float radius, int style);
void VenomPoisonTick(EffectsSystem&, Vector2 at, float radius, int stacks, float damage);

// The evolution itself (GameSession::UpdateEvolution): an eruption of the new element around the pet.
void MythicEvolution(EffectsSystem&, Element element, Vector2 at, float radius);
// Always-on aura particles of a Mythical pet (GameSession, every frame while it is out): embers, smoke,
// heat, lava drips and the aura sound bed. `intensity` 1 at rest, up to ~2 while charging / casting.
void MythicAuraTick(EffectsSystem&, const std::string& petId, Vector2 at, float radius, float facing, float moving,
                    float intensity, float dt, float& accumulator, float& soundTimer);
}  // namespace vfx
}  // namespace elymon
