#pragma once

#include <string>

#include "core/GameTypes.h"
#include "raylib.h"

namespace elymon {
class EffectsSystem;

// Mythical Pets (owner spec 2026-12-09, docs/MYTHICAL_PETS_DESIGN.md). Their skills come in through the same BeastVfx
// entry points as the Base Pets' and are drawn by one art function per pet (systems/pets/{Magma,Glacial,Tidal,Thunder,
// Quake,Venom}Pets.cpp, VFX Overhaul phase 3, 2026-12-23), which also plays that pet's sounds. Here: what the gameplay
// code calls for things only Mythicals have (storm strikes, collapsing areas, the aura, the evolution).
//
// fx vocabulary: basic + passive, Q, E, F, R
//   Magma    Phoenix m_feather m_orb m_eruption m_dive m_rebirth | Chimera m_maul m_goat m_tail m_pounce m_volcano
//            Cerberus m_bite m_triple m_charge m_roar m_hellgate
//   Glacial  Yeti g_fist g_smash g_avalanche g_roar g_cataclysm | Qilin g_bolt g_lance g_dash g_prison g_winter
//            Wyrm g_orb g_breath g_spikes g_wings g_zero
//   Tidal    Leviathan t_fang t_bite t_surge t_maelstrom t_wrath | Kraken t_orb t_tentacles t_grasp t_prison t_kraken
//            Hippocampus t_hoof t_spear t_rush t_kick t_breaker
//   Thunder  Thunderbird s_quill s_talons s_dive s_barrage s_wrath | Raiju s_rake s_claws s_flash s_chain s_rampage
//            Storm Pegasus s_hoof s_stomp s_flight s_cyclone s_heaven
//   Quake    Behemoth q_tusk q_slam q_charge q_fortress q_worldbreaker | World Turtle q_jaw q_stomp q_shell q_guardian q_collapse
//            Gargoyle q_claw q_talons q_dive q_wings q_colossus
//   Venom    Hydra v_fang v_bite v_barrage v_spit v_eternal | Basilisk v_strike v_gaze v_lunge v_tail v_stare
//            Manticore v_claw v_rake v_rush v_spikes v_plague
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

// All of these draw in the look of the pet named by the BeastSignature in force.
void MythicFollowUpBite(EffectsSystem&, const std::string& fx, int index, Vector2 from, Vector2 to, float targetRadius);  // a later blow of a chain of blows
void MythicFieldTick(EffectsSystem&, Vector2 at, float radius, float fade, int style, bool small, float dt);  // every frame of a lasting area
void MythicStrikeFall(EffectsSystem&, Vector2 at, float size, int style);     // one strike of a storm over an area lands
void MythicZoneBurst(EffectsSystem&, Vector2 at, float radius, int style);    // the last blow of an area as it ends
void MythicPool(EffectsSystem&, Element element, Vector2 at, float radius, float duration);  // a projectile leaves burning / corrosive ground
void MythicLava(EffectsSystem&, Vector2 at, float radius, float seconds, float delay);  // a pool of lava left by a blow, cooling (CombatSystem::LeaveLava)
void MythicEvolution(EffectsSystem&, Element element, Vector2 at, float radius);
// Every frame round a living Mythical: `moving` 0..1, `intensity` 1 idle .. 4 in a charge. stepTimer paces its footsteps.
void MythicAuraTick(EffectsSystem&, const std::string& petId, Vector2 at, float radius, float facing, float moving, float intensity, float dt, float& stepTimer);

void GlacialFreezeOn(EffectsSystem&, Vector2 at, float radius, bool boss);    // ice closes over the target (its block: DrawGlacialTomb)
void GlacialShatter(EffectsSystem&, Vector2 at, float radius, bool boss);     // and breaks off it
void VenomPoisonTick(EffectsSystem&, Vector2 at, float radius, int stacks);   // Mythical venom eats at its victim, fiercer with the stacks
void TidalTentacleSlam(EffectsSystem&, Vector2 at, float delay);              // Kraken: every third ink ball, an arm comes down with it
void ThunderSkyStrike(EffectsSystem&, Vector2 at, float delay);               // Thunderbird: every third feather, a bolt lands with it
void ThunderCycloneLash(EffectsSystem&, Vector2 cyclone, float radius, Vector2 target, int index);  // Storm Pegasus: the cyclone throws a bolt
void RaijuBoltTick(EffectsSystem&, Vector2 at, float radius, float facing, float dt);  // the Raiju galloping over water as a bolt
}  // namespace vfx
}  // namespace elymon
