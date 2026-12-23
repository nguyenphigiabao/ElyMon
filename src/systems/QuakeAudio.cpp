#include <algorithm>
#include <cmath>

#include "systems/MythicAudio.h"

#include "systems/SfxHeavy.h"
#include "systems/SfxSynth.h"

// Mythical Pets, QUAKE batch (2026-12-11, docs/MYTHICAL_PETS_DESIGN.md §16): original layered synthesis for the
// Behemoth, the World Turtle and the Gargoyle ("quake/*", pets/QuakePets.cpp plays them through EffectsSystem). Owner brief:
// grinding stone, cracking strata, deep heavy impacts, quake rumble; the Gargoyle adds stone armour joints, stone
// wing beats and dive wind; the Ultimates need a very strong impact, the ground cracking and giant rocks rising.
// Built like the 2026-12-11 thunder and volcano rework (systems/SfxHeavy): the weight sits at 90-400 Hz where a
// laptop speaker still plays it, the envelopes are slow (no fast flutter that reads as a buzz), the top is small.
// Layers:
//   grind   - stone sliding on stone: a low band of noise with slow uneven scrapes and dull friction grains,
//   crack   - strata breaking: a dull split (cutoff falling fast) followed by a run of rock splitting,
//   impact  - the blow: deep booms (SfxHeavy::Boom) with rocks raining after (SfxHeavy::Rocks),
//   rumble  - the quake: a deep roll of slow swells with thumps inside (SfxHeavy::Rumble).
// Files in assets/audio/sfx/quake/<name>.wav|ogg replace any recipe. Untested by ear.
namespace elymon {

using namespace sfx;

namespace {

namespace hv = sfx::heavy;

float Pitch(int v) { return v == 0 ? 1.0f : (v == 1 ? 0.9f : 1.1f); }

// Heavy recipes end here: strip the sub-bass, drive, take the fizz off the top, fade, normalize.
Buffer Heavy(Buffer b, float peak, float fade, float drive = 1.7f, float lowPass = 1900.0f) {
    return hv::Finish(b, peak, fade, std::min(drive, 2.0f), 42.0f, lowPass);
}

Buffer Loop(Buffer b, float crossfade, float peak) {
    MakeLoopable(b, crossfade);
    Normalize(b, peak);
    return b;
}

// --- the anatomy of a quake -----------------------------------------------------------------------------------

// Stone grinding on stone: a low band of noise whose level scrapes up and down in slow uneven pushes, with dull
// grains of friction (rock catching and slipping) and a low groan under it.
void Grind(Buffer& b, Rng& rng, float start, float length, float volume, float pitch = 1.0f) {
    Buffer s = hv::BandNoise(rng, length, 110.0f * pitch, 620.0f * pitch);
    float push = 0.0f, goal = 0.6f, timer = 0.0f;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const float t = static_cast<float>(i) / kRate;
        timer -= 1.0f / kRate;
        if (timer <= 0.0f) {  // a new push every 0.12-0.35 s
            goal = rng.Range(0.25f, 1.0f);
            timer = rng.Range(0.12f, 0.35f);
        }
        push += (goal - push) * hv::Coef(9.0f);
        const float env = std::min(1.0f, t / 0.08f) * std::min(1.0f, (length - t) / 0.15f);
        s[i] *= push * env;
    }
    hv::PeakTo(s);
    hv::MixIn(b, start, s, volume);
    Crackle(b, rng, start, length, 26.0f, volume * 0.35f, 0.02f, 420.0f * pitch, 0.6f);
    Tone(b, start, length, 62.0f * pitch, 55.0f * pitch, volume * 0.22f, {length * 0.3f, length * 0.3f, length * 0.25f}, Wave::Triangle, 1.3f, 0.04f);
}

// Strata breaking: a dull split (noise whose cutoff falls from ~1.6 kHz in 30 ms) and a run of rock splitting
// after it (short knocks in the low mids), with a deep thump under the first split.
void Crack(Buffer& b, Rng& rng, float start, float volume, float length = 0.5f) {
    Buffer s = hv::Seg(0.3f);
    float l1 = 0.0f, l2 = 0.0f;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const float t = static_cast<float>(i) / kRate;
        const float c = hv::Coef(260.0f + 1350.0f * std::exp(-t / 0.03f));
        l1 += c * (rng.Signed() - l1);
        l2 += c * (l1 - l2);
        s[i] = l2 * std::min(1.0f, t / 0.002f) * std::exp(-t / 0.06f);
    }
    hv::PeakTo(s);
    hv::MixIn(b, start, s, volume * 0.8f);
    hv::Thump(b, start, volume * 0.7f, 110.0f, 60.0f, 0.18f, 0.6f);
    Crackle(b, rng, start + 0.03f, length, 34.0f, volume * 0.5f, 0.03f, 340.0f, 0.7f);
}

// A heavy blow: deep booms and rocks raining down after.
void Impact(Buffer& b, Rng& rng, float start, float volume, float size, float pitch = 1.0f) {
    hv::Boom(b, rng, start, volume, size, pitch, 0.32f);
    if (size >= 0.8f) hv::Boom(b, rng, start + 0.22f * size * rng.Range(0.9f, 1.15f), volume * 0.55f, size * 0.7f, pitch * 0.9f, 0.2f);
    hv::Rocks(b, rng, start + 0.05f, 0.5f + 0.6f * size, 14.0f, volume * 0.42f);
}

// The quake: a deep roll with thumps inside.
void Quake(Buffer& b, Rng& rng, float start, float length, float volume, float spacing = 0.4f) {
    hv::Rumble(b, rng, start, length, volume, 45.0f, 300.0f, spacing, true);
}

// A heavy step: a dull low thud and grit.
void Footfall(Buffer& b, Rng& rng, float start, float volume, float pitch) {
    hv::Thump(b, start, volume, 90.0f * pitch, 52.0f * pitch, 0.12f, 0.5f);
    Noise(b, rng, start, 0.18f, volume * 0.4f, {0.003f, 0.01f, 0.05f}, Filter::LowPass, 700.0f, 200.0f, 0.8f);
}

// A great beat of stone wings: a heavy whump of air, the rush behind it and the plates of the wing clacking.
void StoneWing(Buffer& b, Rng& rng, float start, float volume) {
    Noise(b, rng, start, 0.35f, volume, {0.03f, 0.04f, 0.12f}, Filter::LowPass, 620.0f, 180.0f, 1.0f);
    hv::Thump(b, start + 0.01f, volume * 0.5f, 80.0f, 48.0f, 0.12f, 0.5f);
    Noise(b, rng, start + 0.05f, 0.45f, volume * 0.4f, {0.15f, 0.05f, 0.15f}, Filter::BandPass, 380.0f, 900.0f, 1.2f);
    Crackle(b, rng, start + 0.02f, 0.25f, 30.0f, volume * 0.3f, 0.02f, 520.0f, 0.5f);
}

// A beast's roar: a low voice through a throat (saw through a low-pass) with breath and gravel.
void Voice(Buffer& b, Rng& rng, float start, float length, float volume, float f0, float f1, float rasp) {
    Tone(b, start, length, f0, f1, volume, {0.08f, length * 0.45f, length * 0.25f}, Wave::Saw, 5.5f, 0.03f);
    Tone(b, start, length, f0 * 0.5f, f1 * 0.5f, volume * 0.6f, {0.1f, length * 0.4f, length * 0.25f}, Wave::Sine);
    Noise(b, rng, start, length, volume * rasp, {0.06f, length * 0.4f, length * 0.25f}, Filter::BandPass, f0 * 3.0f, f1 * 2.5f, 1.4f);
    Grind(b, rng, start, length * 0.9f, volume * 0.3f, 0.8f);
}

// --- loops -------------------------------------------------------------------------------------------------
Buffer Aura(Rng& rng, int) {  // the aura bed: the ground under a mountain on legs, groaning and settling
    Buffer b = Make(4.5f);
    Quake(b, rng, 0.0f, 4.4f, 0.55f, 0.7f);
    Grind(b, rng, 0.3f, 3.8f, 0.28f, 0.8f);
    hv::Rocks(b, rng, 0.5f, 3.6f, 2.5f, 0.15f);
    hv::HighPass(b, 42.0f);
    hv::Drive(b, 1.4f);
    LowPass(b, 1800.0f);
    return Loop(b, 0.6f, 0.45f);
}

Buffer RumbleLoop(Rng& rng, int) {  // over Worldbreaker: the quake rolling on and on, rocks tumbling
    Buffer b = Make(4.2f);
    Quake(b, rng, 0.0f, 4.2f, 0.9f, 0.35f);
    Grind(b, rng, 0.0f, 4.1f, 0.35f, 0.9f);
    hv::Rocks(b, rng, 0.2f, 3.8f, 6.0f, 0.3f);
    hv::HighPass(b, 42.0f);
    hv::Drive(b, 1.7f);
    LowPass(b, 1800.0f);
    return Loop(b, 0.6f, 0.62f);
}

Buffer GrindLoop(Rng& rng, int) {  // Earth Guardian: the walls of stone grinding and settling
    Buffer b = Make(4.0f);
    Grind(b, rng, 0.0f, 4.0f, 0.7f, 0.9f);
    Quake(b, rng, 0.0f, 4.0f, 0.4f, 0.8f);
    hv::Rocks(b, rng, 0.2f, 3.6f, 3.0f, 0.2f);
    hv::HighPass(b, 42.0f);
    hv::Drive(b, 1.5f);
    LowPass(b, 1800.0f);
    return Loop(b, 0.6f, 0.5f);
}

// --- one-shots -------------------------------------------------------------------------------------------------
Buffer Step(Rng& rng, int v) {  // a heavy footfall
    Buffer b = Make(0.5f);
    Footfall(b, rng, 0.0f, 1.0f, Pitch(v));
    hv::Rocks(b, rng, 0.03f, 0.3f, 10.0f, 0.18f);
    return Heavy(b, 0.5f, 0.12f, 1.4f, 1400.0f);
}

Buffer Grinding(Rng& rng, int v) {  // stone grinding (cast, fortress growing)
    Buffer b = Make(1.0f);
    Grind(b, rng, 0.0f, 0.95f, 1.0f, Pitch(v));
    return Heavy(b, 0.6f, 0.2f, 1.5f);
}

Buffer CrackSound(Rng& rng, int v) {  // strata breaking
    Buffer b = Make(1.1f);
    Crack(b, rng, 0.0f, 1.0f * Pitch(v), 0.5f);
    Crack(b, rng, 0.16f * Pitch(v), 0.6f, 0.4f);
    Quake(b, rng, 0.1f, 0.9f, 0.45f, 0.3f);
    return Heavy(b, 0.75f, 0.2f, 1.6f);
}

Buffer ImpactSound(Rng& rng, int v) {  // a heavy blow
    Buffer b = Make(1.3f);
    Impact(b, rng, 0.0f, 1.0f, 0.7f, Pitch(v));
    return Heavy(b, 0.75f, 0.25f, 1.7f);
}

Buffer Boulder(Rng& rng, int v) {  // a boulder bursting out of the ground
    Buffer b = Make(1.2f);
    Crack(b, rng, 0.0f, 0.8f, 0.35f);
    hv::Boom(b, rng, 0.02f, 0.8f, 0.6f, 1.1f * Pitch(v), 0.25f);
    Grind(b, rng, 0.05f, 0.4f, 0.4f, 1.1f);
    hv::Rocks(b, rng, 0.1f, 0.9f, 12.0f, 0.35f);
    return Heavy(b, 0.72f, 0.2f, 1.7f);
}

Buffer PillarSound(Rng& rng, int v) {  // a giant stone pillar erupting: the ground splits, stone grinds up, it lands
    Buffer b = Make(1.6f);
    Crack(b, rng, 0.0f, 0.9f, 0.4f);
    Grind(b, rng, 0.02f, 0.5f, 0.9f, 1.2f * Pitch(v));
    hv::Boom(b, rng, 0.04f, 0.9f, 0.8f, 0.95f * Pitch(v), 0.25f);
    hv::Rocks(b, rng, 0.25f, 1.1f, 12.0f, 0.35f);
    return Heavy(b, 0.8f, 0.3f, 1.8f);
}

Buffer Slam(Rng& rng, int v) {  // Titan Slam / Worldbreaker: a stamp that splits the ground, the quake rolling out
    Buffer b = Make(2.6f);
    Impact(b, rng, 0.0f, 1.0f, 1.2f, 0.9f * Pitch(v));
    Crack(b, rng, 0.05f, 0.8f, 0.7f);
    Quake(b, rng, 0.2f, 2.3f, 0.75f, 0.38f);
    return Heavy(b, 0.95f, 0.5f, 1.9f);
}

Buffer Stomp(Rng& rng, int v) {  // Tectonic Stomp / Earth Guardian: one pillar-like foot comes down
    Buffer b = Make(1.9f);
    hv::Boom(b, rng, 0.0f, 1.0f, 1.0f, 0.85f * Pitch(v), 0.3f);
    Crack(b, rng, 0.04f, 0.7f, 0.8f);
    Quake(b, rng, 0.15f, 1.6f, 0.6f, 0.35f);
    return Heavy(b, 0.9f, 0.4f, 1.8f);
}

Buffer RumbleSound(Rng& rng, int v) {  // the quake rolling on after a blow
    Buffer b = Make(2.6f);
    Quake(b, rng, 0.0f, 2.5f, 1.0f, 0.36f * Pitch(v));
    hv::Rocks(b, rng, 0.3f, 2.0f, 5.0f, 0.3f);
    return Heavy(b, 0.72f, 0.6f, 1.7f);
}

Buffer Collapse(Rng& rng, int v) {  // Worldbreaker / Continental Collapse / Colossus: everything comes down at once
    Buffer b = Make(4.2f);
    Crack(b, rng, 0.0f, 0.9f, 0.8f);
    hv::Boom(b, rng, 0.02f, 1.0f, 1.6f, 0.82f * Pitch(v), 0.35f);
    hv::Boom(b, rng, 0.38f, 0.8f, 1.3f, 0.75f, 0.25f);
    hv::Boom(b, rng, 0.85f, 0.55f, 1.0f, 0.7f, 0.2f);
    Grind(b, rng, 0.2f, 2.2f, 0.45f, 0.75f);
    hv::Rocks(b, rng, 0.25f, 3.0f, 16.0f, 0.5f);
    Quake(b, rng, 0.5f, 3.6f, 0.85f, 0.4f);
    Echo(b, 0.3f, 0.3f, 0.2f);
    return Heavy(b, 0.98f, 0.9f, 2.0f);
}

Buffer Wall(Rng& rng, int v) {  // a wall of stone bursting up
    Buffer b = Make(1.1f);
    Grind(b, rng, 0.0f, 0.45f, 0.9f, 1.15f * Pitch(v));
    hv::Thump(b, 0.32f, 0.8f, 95.0f, 55.0f, 0.2f, 0.6f);
    hv::Rocks(b, rng, 0.35f, 0.6f, 10.0f, 0.3f);
    return Heavy(b, 0.65f, 0.2f, 1.6f);
}

Buffer RubbleSound(Rng& rng, int v) {  // rocks tumbling down
    Buffer b = Make(1.0f);
    hv::Rocks(b, rng, 0.0f, 0.85f, 18.0f * Pitch(v), 0.8f);
    return Heavy(b, 0.5f, 0.2f, 1.4f);
}

Buffer Fortress(Rng& rng, int v) {  // Stone Fortress: plates of rock grow out of the armour and lock shut
    Buffer b = Make(1.8f);
    Grind(b, rng, 0.0f, 1.1f, 0.9f, 0.9f * Pitch(v));
    for (int i = 0; i < 4; ++i) hv::Thump(b, 0.2f + 0.22f * static_cast<float>(i), 0.6f, 120.0f - 10.0f * static_cast<float>(i), 60.0f, 0.12f, 0.6f);
    hv::Boom(b, rng, 1.05f, 0.85f, 0.7f, 0.9f, 0.25f);
    return Heavy(b, 0.85f, 0.3f, 1.7f);
}

Buffer Shell(Rng& rng, int v) {  // Fortress Shell: the shell grinds shut over head and legs
    Buffer b = Make(1.3f);
    Grind(b, rng, 0.0f, 0.7f, 1.0f, 0.75f * Pitch(v));
    hv::Boom(b, rng, 0.62f, 0.9f, 0.7f, 0.8f, 0.2f);
    hv::Rocks(b, rng, 0.65f, 0.5f, 8.0f, 0.25f);
    return Heavy(b, 0.8f, 0.25f, 1.7f);
}

Buffer ShellBurst(Rng& rng, int v) {  // the turtle bursts out of its shell: the stored force goes off
    Buffer b = Make(2.2f);
    Impact(b, rng, 0.0f, 1.0f, 1.1f, 0.88f * Pitch(v));
    Crack(b, rng, 0.03f, 0.7f, 0.6f);
    Quake(b, rng, 0.2f, 1.8f, 0.6f, 0.35f);
    return Heavy(b, 0.92f, 0.5f, 1.9f);
}

Buffer Charge(Rng& rng, int v) {  // Mountain Charge: a landslide on legs
    Buffer b = Make(1.9f);
    for (int i = 0; i < 6; ++i) Footfall(b, rng, 0.05f + 0.24f * static_cast<float>(i), 0.9f, 0.9f * Pitch(v));
    Grind(b, rng, 0.0f, 1.7f, 0.5f, 0.8f);
    hv::Rocks(b, rng, 0.1f, 1.6f, 14.0f, 0.4f);
    Quake(b, rng, 0.0f, 1.8f, 0.5f, 0.3f);
    return Heavy(b, 0.85f, 0.3f, 1.8f);
}

Buffer Tusk(Rng& rng, int v) {  // Behemoth basic: stone-capped tusks smash down
    Buffer b = Make(0.8f);
    Noise(b, rng, 0.0f, 0.12f, 0.5f, {0.03f, 0.02f, 0.05f}, Filter::BandPass, 300.0f, 700.0f, 1.0f);  // the swing
    hv::Boom(b, rng, 0.1f, 0.9f, 0.5f, 1.05f * Pitch(v), 0.3f);
    hv::Rocks(b, rng, 0.13f, 0.45f, 12.0f, 0.3f);
    return Heavy(b, 0.7f, 0.15f, 1.6f);
}

Buffer Jaw(Rng& rng, int v) {  // World Turtle basic: a stone beak crushes down
    Buffer b = Make(0.7f);
    Crack(b, rng, 0.0f, 0.9f * Pitch(v), 0.25f);
    hv::Thump(b, 0.01f, 0.8f, 100.0f * Pitch(v), 55.0f, 0.15f, 0.6f);
    return Heavy(b, 0.65f, 0.15f, 1.5f);
}

Buffer Claw(Rng& rng, int v) {  // Gargoyle: stone talons rake (grating stone, chips)
    Buffer b = Make(0.6f);
    Noise(b, rng, 0.0f, 0.16f, 0.7f, {0.01f, 0.04f, 0.06f}, Filter::BandPass, 500.0f * Pitch(v), 1100.0f, 1.3f);
    Crackle(b, rng, 0.02f, 0.2f, 60.0f, 0.4f, 0.015f, 700.0f, 0.5f);
    hv::Thump(b, 0.03f, 0.6f, 120.0f, 70.0f, 0.1f, 0.6f);
    hv::Rocks(b, rng, 0.06f, 0.3f, 14.0f, 0.25f);
    return Heavy(b, 0.62f, 0.12f, 1.5f, 2200.0f);
}

Buffer Shard(Rng& rng, int v) {  // sharp stone shards flung out
    Buffer b = Make(0.8f);
    Crackle(b, rng, 0.0f, 0.5f, 50.0f, 0.7f, 0.02f, 640.0f * Pitch(v), 0.6f);
    Noise(b, rng, 0.0f, 0.4f, 0.4f, {0.05f, 0.05f, 0.15f}, Filter::BandPass, 500.0f, 300.0f, 1.0f);
    hv::Rocks(b, rng, 0.05f, 0.6f, 16.0f, 0.35f);
    return Heavy(b, 0.55f, 0.2f, 1.4f, 2200.0f);
}

Buffer Wing(Rng& rng, int v) {  // a great beat of stone wings
    Buffer b = Make(0.9f);
    StoneWing(b, rng, 0.0f, 0.95f * Pitch(v));
    StoneWing(b, rng, 0.36f, 0.5f);
    return Heavy(b, 0.66f, 0.2f, 1.5f);
}

Buffer DiveWind(Rng& rng, int v) {  // air tearing past a diving statue
    Buffer b = Make(1.0f);
    Noise(b, rng, 0.0f, 0.95f, 0.8f, {0.5f, 0.1f, 0.2f}, Filter::BandPass, 300.0f * Pitch(v), 900.0f, 1.2f);
    Noise(b, rng, 0.0f, 0.95f, 0.45f, {0.5f, 0.1f, 0.2f}, Filter::LowPass, 240.0f, 400.0f, 0.8f);
    return Heavy(b, 0.55f, 0.2f, 1.3f, 1700.0f);
}

Buffer DiveCrash(Rng& rng, int v) {  // Ruinous Dive / Colossus Awakening: a statue diving into the ground
    Buffer b = Make(2.6f);
    Noise(b, rng, 0.0f, 0.12f, 0.5f, {0.08f, 0.0f, 0.03f}, Filter::BandPass, 500.0f, 900.0f, 1.0f);  // the last of the wind
    Impact(b, rng, 0.1f, 1.0f, 1.3f, 0.85f * Pitch(v));
    Crack(b, rng, 0.12f, 0.8f, 0.7f);
    Quake(b, rng, 0.35f, 2.1f, 0.7f, 0.38f);
    return Heavy(b, 0.96f, 0.5f, 2.0f);
}

Buffer RoarBehemoth(Rng& rng, int v) {  // a deep bellowing roar, the stone armour grinding with it
    Buffer b = Make(1.6f);
    Voice(b, rng, 0.0f, 1.4f, 0.9f, 95.0f * Pitch(v), 70.0f * Pitch(v), 0.5f);
    return Heavy(b, 0.75f, 0.3f, 1.6f, 1800.0f);
}

Buffer RoarTurtle(Rng& rng, int v) {  // an ancient groaning bellow, deeper, more stone than voice
    Buffer b = Make(1.8f);
    Voice(b, rng, 0.0f, 1.6f, 0.75f, 72.0f * Pitch(v), 58.0f * Pitch(v), 0.35f);
    Grind(b, rng, 0.0f, 1.6f, 0.5f, 0.7f);
    return Heavy(b, 0.75f, 0.35f, 1.6f, 1600.0f);
}

Buffer Shriek(Rng& rng, int v) {  // the Gargoyle: a grating stone screech over a growl
    Buffer b = Make(1.3f);
    Tone(b, 0.0f, 1.0f, 420.0f * Pitch(v), 300.0f * Pitch(v), 0.45f, {0.05f, 0.4f, 0.25f}, Wave::Square, 7.0f, 0.03f);
    Noise(b, rng, 0.0f, 1.1f, 0.55f, {0.05f, 0.45f, 0.25f}, Filter::BandPass, 900.0f, 700.0f, 2.0f);
    Voice(b, rng, 0.0f, 1.1f, 0.5f, 110.0f, 85.0f, 0.4f);
    return Heavy(b, 0.7f, 0.25f, 1.5f, 2300.0f);
}

Buffer Evolve(Rng& rng, int) {  // the Quake evolution: the ground groans, splits, the mountain rises
    Buffer b = Make(6.0f);
    Quake(b, rng, 0.0f, 1.4f, 0.6f, 0.45f);
    Grind(b, rng, 0.2f, 1.6f, 0.5f, 0.8f);
    Crack(b, rng, 1.2f, 0.9f, 0.8f);
    hv::Boom(b, rng, 1.22f, 1.0f, 1.7f, 0.82f, 0.35f);
    hv::Boom(b, rng, 1.6f, 0.75f, 1.3f, 0.78f, 0.25f);
    hv::Rocks(b, rng, 1.4f, 2.6f, 12.0f, 0.45f);
    Quake(b, rng, 1.5f, 4.3f, 0.9f, 0.4f);
    Echo(b, 0.35f, 0.3f, 0.2f);
    return Heavy(b, 0.97f, 1.0f, 2.0f);
}

}  // namespace

std::vector<SkillSoundRecipe> QuakeSoundRecipes() {
    return {
        {"quake/aura", [](Rng& r, int v) { return Aura(r, v); }, 1},
        {"quake/rumble_loop", [](Rng& r, int v) { return RumbleLoop(r, v); }, 1},
        {"quake/grind_loop", [](Rng& r, int v) { return GrindLoop(r, v); }, 1},
        {"quake/step", [](Rng& r, int v) { return Step(r, v); }, 3},
        {"quake/grind", [](Rng& r, int v) { return Grinding(r, v); }, 2},
        {"quake/crack", [](Rng& r, int v) { return CrackSound(r, v); }, 3},
        {"quake/impact", [](Rng& r, int v) { return ImpactSound(r, v); }, 3},
        {"quake/boulder", [](Rng& r, int v) { return Boulder(r, v); }, 3},
        {"quake/pillar", [](Rng& r, int v) { return PillarSound(r, v); }, 3},
        {"quake/slam", [](Rng& r, int v) { return Slam(r, v); }, 2},
        {"quake/stomp", [](Rng& r, int v) { return Stomp(r, v); }, 2},
        {"quake/rumble", [](Rng& r, int v) { return RumbleSound(r, v); }, 2},
        {"quake/collapse", [](Rng& r, int v) { return Collapse(r, v); }, 1},
        {"quake/wall", [](Rng& r, int v) { return Wall(r, v); }, 3},
        {"quake/rubble", [](Rng& r, int v) { return RubbleSound(r, v); }, 3},
        {"quake/fortress", [](Rng& r, int v) { return Fortress(r, v); }, 1},
        {"quake/shell", [](Rng& r, int v) { return Shell(r, v); }, 1},
        {"quake/shell_burst", [](Rng& r, int v) { return ShellBurst(r, v); }, 1},
        {"quake/charge", [](Rng& r, int v) { return Charge(r, v); }, 1},
        {"quake/tusk", [](Rng& r, int v) { return Tusk(r, v); }, 3},
        {"quake/jaw", [](Rng& r, int v) { return Jaw(r, v); }, 3},
        {"quake/claw", [](Rng& r, int v) { return Claw(r, v); }, 3},
        {"quake/shard", [](Rng& r, int v) { return Shard(r, v); }, 2},
        {"quake/wing", [](Rng& r, int v) { return Wing(r, v); }, 2},
        {"quake/dive_wind", [](Rng& r, int v) { return DiveWind(r, v); }, 2},
        {"quake/dive_crash", [](Rng& r, int v) { return DiveCrash(r, v); }, 1},
        {"quake/roar_behemoth", [](Rng& r, int v) { return RoarBehemoth(r, v); }, 2},
        {"quake/roar_turtle", [](Rng& r, int v) { return RoarTurtle(r, v); }, 2},
        {"quake/gargoyle_shriek", [](Rng& r, int v) { return Shriek(r, v); }, 2},
        {"quake/evolve", [](Rng& r, int v) { return Evolve(r, v); }, 1},
    };
}

}  // namespace elymon
