#pragma once

#include <string>

#include "systems/VfxKit.h"

namespace elymon::vfx::art {

// VFX Overhaul (2026-12-22): one function per Base Pet holds its whole visual language, from the basic attack to the
// Ultimate. BeastVfx.cpp hands it the moment (Act) and the numbers of the skill; sounds shared by a body part stay there.
// Visual only: nothing here can hit, block, move or last longer than the drawing itself.
enum class Act {
    Hit,      // its mark where a blow lands: `at`, `angle` of the blow, `size` ~ the pet's body, `power` 1 basic .. 1.4 skill
    Shot,     // a basic projectile leaves the mouth / claws
    Cast,     // a skill projectile (or volley) leaves
    Fly,      // every frame of a projectile: `time` = dt, `size` its radius, `power` < 1 basic, 2 Ultimate
    Cone,     // from `at` toward `angle`, `spread` wide, `size` far
    Pulse,    // round the pet, radius `size`
    Nova,     // the big one round the pet
    Zone,     // a lasting area begins: `size` radius, `time` seconds
    Chain,    // one leg of a chain: `from` -> `at`, `last` on the final target
    Bite,     // one target struck by the skill: `from` -> `at`, `size` = target radius
    Buff,     // on itself, radius `size`
    Launch,   // a dash or leap starts: `at`, `angle`
    Dash,     // every frame of it: `time` = dt
    RunDown,  // a target hit on the way
    Land,     // it ends: `from` = where it started, `size` = impact radius
    Gather,   // the wind-up of the Ultimate
    Tick,     // every frame of its living ground: `time` = dt, `power` scales how much happens
    // Mythical Pets only (2026-12-23). Their art also plays its own sounds, at the moments they always had.
    Strike,   // a melee basic attack: `from` -> `at`, `size` = the pet's body, `last` = the empowered one
    Follow,   // one more blow on the same target after a Bite: `index` = 1, 2...
    Fall,     // one strike of a storm over an area: `size` 1 on a target, 0.8 on empty ground, `index` = zone style
    Burst,    // such an area ends with a blow: `size` = radius, `index` = zone style
    Windup,   // every frame of the Ultimate's charge: `size` = area, `spread` = progress 0..1, `time` = dt
    Aura,     // every frame round the living pet: `size` = body, `angle` = facing, `spread` = how fast it moves 0..1,
              // `power` = how hard it works, `time` = dt
};

struct Cue {
    Act act = Act::Hit;
    const std::string& style;  // skills.json fx
    bool ult = false;
    Vector2 at{0.0f, 0.0f}, from{0.0f, 0.0f};
    float angle = 0.0f, spread = 0.0f, size = 40.0f, time = 0.0f, power = 1.0f;
    bool last = false, leap = false;
    int index = 0;
};

using PetArt = void (*)(EffectsSystem&, const Cue&);

void RedFox(EffectsSystem&, const Cue&);  // the six starters: called from VfxLibrary / IceVfx / ElementVfx
void SnowyOwl(EffectsSystem&, const Cue&);
void Otter(EffectsSystem&, const Cue&);
void Pangolin(EffectsSystem&, const Cue&);
void Cheetah(EffectsSystem&, const Cue&);
void Cobra(EffectsSystem&, const Cue&);
void WildDog(EffectsSystem&, const Cue&);
void Tiger(EffectsSystem&, const Cue&);
void Lion(EffectsSystem&, const Cue&);
void Salamander(EffectsSystem&, const Cue&);
void ArcticFox(EffectsSystem&, const Cue&);
void PolarBear(EffectsSystem&, const Cue&);
void SnowLeopard(EffectsSystem&, const Cue&);
void Reindeer(EffectsSystem&, const Cue&);
void SeaTurtle(EffectsSystem&, const Cue&);
void Crocodile(EffectsSystem&, const Cue&);
void Octopus(EffectsSystem&, const Cue&);
void BlueCrab(EffectsSystem&, const Cue&);
void Boar(EffectsSystem&, const Cue&);
void Rhino(EffectsSystem&, const Cue&);
void Elephant(EffectsSystem&, const Cue&);
void Armadillo(EffectsSystem&, const Cue&);
void Jaguar(EffectsSystem&, const Cue&);
void GoldenEagle(EffectsSystem&, const Cue&);
void ElectricEel(EffectsSystem&, const Cue&);
void Falcon(EffectsSystem&, const Cue&);
void Scorpion(EffectsSystem&, const Cue&);
void Tarantula(EffectsSystem&, const Cue&);
void DartFrog(EffectsSystem&, const Cue&);
void Komodo(EffectsSystem&, const Cue&);
void Phoenix(EffectsSystem&, const Cue&);  // the 18 Mythical Pets: {Magma,Glacial,Tidal,Thunder,Quake,Venom}Pets.cpp
void MagmaChimera(EffectsSystem&, const Cue&);
void Cerberus(EffectsSystem&, const Cue&);
void Lava(EffectsSystem&, Vector2 at, float r, VfxRamp ramp, float life);  // MagmaPets.cpp
void Yeti(EffectsSystem&, const Cue&);
void GlacialQilin(EffectsSystem&, const Cue&);
void FrostWyrm(EffectsSystem&, const Cue&);
void Leviathan(EffectsSystem&, const Cue&);
void Kraken(EffectsSystem&, const Cue&);
void Hippocampus(EffectsSystem&, const Cue&);
void Thunderbird(EffectsSystem&, const Cue&);
void Raiju(EffectsSystem&, const Cue&);
void StormPegasus(EffectsSystem&, const Cue&);
void Behemoth(EffectsSystem&, const Cue&);
void WorldTurtle(EffectsSystem&, const Cue&);
void Gargoyle(EffectsSystem&, const Cue&);
void Hydra(EffectsSystem&, const Cue&);
void Basilisk(EffectsSystem&, const Cue&);
void Manticore(EffectsSystem&, const Cue&);

// Things that happen now and then during a dash or on a living ground.
inline bool Chance(EffectsSystem& fx, const Cue& c, float perSecond) { return fx.RandomUnit() < perSecond * c.power * c.time; }
bool Play(EffectsSystem& fx, const Cue& cue);  // hands the cue to the pet of the BeastSignature in force
// The legend itself, seen for a moment over its own skill: a figure charging along `angle` (side views stay upright), or
// rising with angle = -kPi / 2 and `upright`.
void Spirit(EffectsSystem& fx, VfxSprite figure, Vector2 at, float size, float angle, float speed, float life, bool upright, VfxRamp light);
// Something comes down out of the sky and arrives at `at` after `seconds` (burning rock, an ice lance, a spike).
void Drop(EffectsSystem& fx, VfxSprite thing, Vector2 at, float size, Vector2 from, float seconds, bool pointed, VfxRamp trail);
// Water, for the Water and Tidal pets (WaterPets.cpp): a splash with its crown and drops, a wave front with foam on its crest.
void Splash(EffectsSystem& fx, Vector2 at, float size, VfxRamp ramp, float power = 1.0f);
void Wave(EffectsSystem& fx, Vector2 at, float radius, VfxRamp ramp, float life, float thick, float angle = 0.0f, float spread = 0.0f);
// Venom, for the Poison and Venom pets (PoisonPets.cpp): it hits and splashes; its fumes roll off.
void Venom(EffectsSystem& fx, Vector2 at, float size, VfxRamp ramp, int drops, float power = 1.0f);
void Fumes(EffectsSystem& fx, Vector2 at, float radius, int puffs, VfxRamp ramp, float life = 1.4f);
// Ground, for the Earth and Quake pets (EarthPets.cpp): dust rolling outwards, the jump of the ground under a heavy blow.
void Dust(EffectsSystem& fx, Vector2 at, float radius, int puffs, VfxRamp ramp, float angle = 0.0f, float spread = 6.2831853f, float speed = 1.0f);
void Thud(EffectsSystem& fx, Vector2 at, float radius, VfxRamp ramp, float life = 0.45f);
inline void SoundAt(EffectsSystem& fx, float seconds, const char* name, Vector2 at, int priority, float volume) {
    kit::Beat beat(fx, seconds);
    fx.Sound(name, at, priority, volume);
}

}  // namespace elymon::vfx::art
