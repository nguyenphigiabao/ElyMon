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
};

struct Cue {
    Act act = Act::Hit;
    const std::string& style;  // skills.json fx
    bool ult = false;
    Vector2 at{0.0f, 0.0f}, from{0.0f, 0.0f};
    float angle = 0.0f, spread = 0.0f, size = 40.0f, time = 0.0f, power = 1.0f;
    bool last = false, leap = false;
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

// Things that happen now and then during a dash or on a living ground.
inline bool Chance(EffectsSystem& fx, const Cue& c, float perSecond) { return fx.RandomUnit() < perSecond * c.power * c.time; }

}  // namespace elymon::vfx::art
