#include <algorithm>
#include <cmath>

#include "systems/MythicAudio.h"

#include "systems/SfxHeavy.h"
#include "systems/SfxSynth.h"

// Mythical Pets, VENOM batch (2026-12-13, docs/MYTHICAL_PETS_DESIGN.md §18): original layered synthesis for the
// Hydra, the Basilisk and the Manticore ("venom/*", pets/VenomPets.cpp plays them through EffectsSystem). Owner brief: the
// sound must show venom attacking the target without pause; when the target loses HP fast to the poison the
// sound comes in waves with every tick, and when the venom is at full strength it turns fierce and frightening.
// Hydra: many serpent heads hissing, fangs biting, venom spraying, venom bubbling and corroding. Basilisk: a deep
// hiss, corrosion, power building up, a crushing drone under the Petrifying Gaze. Manticore: a lion's roar, claws
// raking, the scorpion tail tearing the air, spikes launched, corrosion.
// Layers:
//   hiss     - a serpent's hiss: band noise high in the mids with a slow flutter of the breath, a low breath under,
//   corrode  - acid eating in: dense wet sizzle grains, small acid bubbles, a faint hiss of fumes,
//   splash   - liquid venom hitting: a wet slap (noise with the cutoff falling fast) and a gulp of bubbles,
//   bite     - fangs: a dull snap and a wet squelch,
//   heavy    - the weight of the blasts and the slams (systems/SfxHeavy Boom / Thump), kept at 90-400 Hz.
// The poison ticks (VenomPoisonTick) have three steps: corrode_hit (a few stacks), corrode_heavy (half the stacks
// and up: a crunching sizzle over a throb) and corrode_surge (near full: flesh dissolving, a deep pulse, a scream
// of fumes). Files in assets/audio/sfx/venom/<name>.wav|ogg replace any recipe. Untested by ear.
namespace elymon {

using namespace sfx;

namespace {

namespace hv = sfx::heavy;

float Pitch(int v) { return v == 0 ? 1.0f : (v == 1 ? 0.88f : 1.12f); }

Buffer Finish(Buffer b, float peak, float fade, float drive = 1.4f, float lowPass = 6500.0f) {
    return hv::Finish(b, peak, fade, std::min(drive, 2.0f), 45.0f, lowPass);
}

Buffer Loop(Buffer b, float crossfade, float peak) {
    MakeLoopable(b, crossfade);
    Normalize(b, peak);
    return b;
}

// --- the anatomy of venom ----------------------------------------------------------------------------------------

// A serpent's hiss: breathy band noise (centre `freq`) that swells and ebbs, fluttering a little, a low breath under.
void Hiss(Buffer& b, Rng& rng, float start, float length, float volume, float freq = 3000.0f, float flutter = 9.0f) {
    Noise(b, rng, start, length, volume, {length * 0.18f, length * 0.45f, length * 0.25f}, Filter::BandPass, freq * 0.9f, freq * 1.1f, 1.1f);
    Noise(b, rng, start, length, volume * 0.45f, {length * 0.2f, length * 0.4f, length * 0.25f}, Filter::BandPass, freq * 0.45f, freq * 0.5f, 0.9f);
    Noise(b, rng, start, length, volume * 0.35f, {length * 0.2f, length * 0.4f, length * 0.3f}, Filter::LowPass, 380.0f, 300.0f, 0.7f);
    Tremolo(b, start, length, flutter, 0.35f);
}

// Acid eating in: dense wet sizzle grains, acid bubbles, a faint hiss of fumes rising.
void Corrode(Buffer& b, Rng& rng, float start, float length, float volume, float density = 90.0f) {
    Crackle(b, rng, start, length, density, volume * 0.6f, 0.008f, 2600.0f, 0.7f);
    Crackle(b, rng, start, length, density * 0.4f, volume * 0.45f, 0.02f, 900.0f, 0.5f);
    Bubbles(b, rng, start, length, density * 0.18f, volume * 0.45f, 260.0f, 720.0f);
    Noise(b, rng, start, length, volume * 0.3f, {length * 0.2f, length * 0.4f, length * 0.3f}, Filter::BandPass, 4200.0f, 3400.0f, 0.9f);
}

// Liquid venom hitting something: a wet slap with the cutoff falling fast and a gulp of thick bubbles.
void Splash(Buffer& b, Rng& rng, float start, float volume, float size = 1.0f) {
    Noise(b, rng, start, 0.25f * size, volume, {0.003f, 0.01f, 0.06f * size}, Filter::LowPass, 3200.0f, 380.0f, 1.4f);
    Bubbles(b, rng, start + 0.03f, 0.3f * size, 40.0f, volume * 0.55f, 140.0f, 420.0f);
    hv::Thump(b, start, volume * 0.45f * size, 140.0f, 80.0f, 0.08f * size, 0.5f);
}

// Fangs: a dull snap and a wet squelch.
void Fangs(Buffer& b, Rng& rng, float start, float volume, float pitch = 1.0f) {
    Noise(b, rng, start, 0.05f, volume * 0.8f, {0.001f, 0.004f, 0.015f}, Filter::BandPass, 1800.0f * pitch, 1300.0f, 1.6f);
    hv::Thump(b, start, volume * 0.7f, 170.0f * pitch, 95.0f, 0.07f, 0.6f);
    Noise(b, rng, start + 0.02f, 0.18f, volume * 0.55f, {0.01f, 0.02f, 0.06f}, Filter::BandPass, 700.0f, 300.0f, 2.2f);
    Bubbles(b, rng, start + 0.03f, 0.12f, 60.0f, volume * 0.3f, 300.0f, 700.0f);
}

// A tearing rake (claws through hide): a fast bright sweep and a rip.
void Rake(Buffer& b, Rng& rng, float start, float volume, float pitch = 1.0f) {
    Noise(b, rng, start, 0.13f, volume, {0.005f, 0.03f, 0.04f}, Filter::BandPass, 1400.0f * pitch, 3600.0f * pitch, 1.8f);
    Crackle(b, rng, start + 0.01f, 0.1f, 160.0f, volume * 0.4f, 0.006f, 2200.0f, 0.6f);
    hv::Thump(b, start + 0.02f, volume * 0.5f, 130.0f, 80.0f, 0.08f, 0.5f);
}

// Air torn by a whipping tail / a launched spike.
void Whoosh(Buffer& b, Rng& rng, float start, float length, float volume, float lo, float hi) {
    Noise(b, rng, start, length, volume, {length * 0.55f, 0.0f, length * 0.25f}, Filter::BandPass, lo, hi, 1.5f);
}

// A big cat's voice: a saw through a throat, breath and gravel.
void Roar(Buffer& b, Rng& rng, float start, float length, float volume, float f0, float f1) {
    Tone(b, start, length, f0, f1, volume, {0.06f, length * 0.45f, length * 0.25f}, Wave::Saw, 6.0f, 0.04f);
    Tone(b, start, length, f0 * 0.5f, f1 * 0.5f, volume * 0.55f, {0.08f, length * 0.4f, length * 0.25f}, Wave::Sine);
    Noise(b, rng, start, length, volume * 0.6f, {0.05f, length * 0.4f, length * 0.25f}, Filter::BandPass, f0 * 4.0f, f1 * 3.0f, 1.3f);
    Noise(b, rng, start, length, volume * 0.35f, {0.05f, length * 0.4f, length * 0.25f}, Filter::LowPass, 520.0f, 300.0f, 0.8f);
}

// The drone of power building (the Basilisk's stare): a low pulsing hum with a rising whine above it.
void Drone(Buffer& b, Rng& rng, float start, float length, float volume, float f0, float f1, float rise) {
    Tone(b, start, length, f0, f1, volume, {length * 0.6f, length * 0.3f, length * 0.1f}, Wave::Saw, 7.0f, 0.06f);
    Tone(b, start, length, f0 * 2.0f, f1 * 2.0f, volume * 0.4f, {length * 0.6f, length * 0.3f, length * 0.1f}, Wave::Triangle, 5.0f, 0.05f);
    Tone(b, start, length, f0 * 6.0f, f1 * 6.0f * rise, volume * 0.18f, {length * 0.7f, length * 0.2f, length * 0.1f}, Wave::Sine, 9.0f, 0.02f);
    Noise(b, rng, start, length, volume * 0.3f, {length * 0.5f, length * 0.3f, length * 0.2f}, Filter::BandPass, 900.0f, 1500.0f, 1.0f);
    Tremolo(b, start, length, 6.0f, 0.3f);
}

// Stone closing over flesh: a dull crust cracking (the petrify) in short knocks.
void Stone(Buffer& b, Rng& rng, float start, float length, float volume) {
    Crackle(b, rng, start, length, 40.0f, volume, 0.02f, 520.0f, 0.6f);
    hv::Thump(b, start, volume * 0.6f, 120.0f, 70.0f, 0.12f, 0.6f);
}

// --- loops ---------------------------------------------------------------------------------------------------
Buffer Aura(Rng& rng, int) {  // the aura bed: venom bubbling round the body, slow hisses of breath, fumes
    Buffer b = Make(4.6f);
    Bubbles(b, rng, 0.0f, 4.5f, 10.0f, 0.4f, 120.0f, 380.0f);
    Corrode(b, rng, 0.1f, 4.3f, 0.25f, 30.0f);
    Hiss(b, rng, 0.6f, 1.2f, 0.32f, 2600.0f, 6.0f);
    Hiss(b, rng, 2.6f, 1.4f, 0.28f, 2200.0f, 5.0f);
    hv::Rumble(b, rng, 0.0f, 4.6f, 0.25f, 60.0f, 220.0f, 0.9f, false);
    return Loop(b, 0.6f, 0.42f);
}

Buffer StormLoop(Rng& rng, int) {  // a toxic storm: a roaring gale of gas, venom bubbling and hissing all over
    Buffer b = Make(4.2f);
    hv::Roar(b, rng, 0.0f, 4.2f, 0.7f, 120.0f, 900.0f, 0.3f);
    Corrode(b, rng, 0.0f, 4.2f, 0.55f, 120.0f);
    Bubbles(b, rng, 0.0f, 4.2f, 18.0f, 0.45f, 110.0f, 360.0f);
    for (int i = 0; i < 5; ++i) Hiss(b, rng, 0.2f + 0.8f * static_cast<float>(i), 0.7f, 0.25f, 2200.0f + 300.0f * static_cast<float>(i % 3), 8.0f);
    return Loop(b, 0.6f, 0.6f);
}

Buffer SizzleLoop(Rng& rng, int) {  // a corrosive pool eating at the ground
    Buffer b = Make(3.6f);
    Corrode(b, rng, 0.0f, 3.6f, 0.8f, 70.0f);
    Bubbles(b, rng, 0.0f, 3.6f, 9.0f, 0.4f, 120.0f, 300.0f);
    return Loop(b, 0.5f, 0.42f);
}

// --- one-shots -----------------------------------------------------------------------------------------------
Buffer HissSound(Rng& rng, int v) {  // one serpent head hissing
    Buffer b = Make(0.9f);
    Hiss(b, rng, 0.0f, 0.8f, 0.9f, 3000.0f * Pitch(v), 10.0f);
    return Finish(b, 0.55f, 0.2f, 1.2f, 7500.0f);
}

Buffer HissMany(Rng& rng, int v) {  // the Hydra: many heads hissing at once, out of step
    Buffer b = Make(1.4f);
    for (int i = 0; i < 5; ++i) {
        Hiss(b, rng, 0.06f * static_cast<float>(i) + rng.Range(0.0f, 0.05f), 0.9f + 0.1f * static_cast<float>(i % 2), 0.45f,
             (2300.0f + 380.0f * static_cast<float>(i)) * Pitch(v), 8.0f + static_cast<float>(i));
    }
    Roar(b, rng, 0.0f, 1.1f, 0.25f, 120.0f, 95.0f);
    return Finish(b, 0.7f, 0.3f, 1.3f, 7500.0f);
}

Buffer HissLow(Rng& rng, int v) {  // the Basilisk: a deep, menacing hiss with a growl in it
    Buffer b = Make(1.3f);
    Hiss(b, rng, 0.0f, 1.1f, 0.8f, 1400.0f * Pitch(v), 5.0f);
    Roar(b, rng, 0.05f, 1.0f, 0.35f, 95.0f * Pitch(v), 75.0f);
    return Finish(b, 0.68f, 0.3f, 1.4f, 5500.0f);
}

Buffer Bite(Rng& rng, int v) {  // fangs sink in
    Buffer b = Make(0.5f);
    Fangs(b, rng, 0.0f, 1.0f, Pitch(v));
    Corrode(b, rng, 0.06f, 0.3f, 0.3f, 60.0f);
    return Finish(b, 0.62f, 0.12f, 1.4f);
}

Buffer Inject(Rng& rng, int v) {  // venom pumped through the fangs: a thick wet gulp, a sizzle
    Buffer b = Make(0.6f);
    Bubbles(b, rng, 0.0f, 0.3f, 50.0f, 0.8f, 100.0f * Pitch(v), 260.0f);
    hv::Thump(b, 0.0f, 0.6f, 110.0f * Pitch(v), 70.0f, 0.1f, 0.6f);
    Corrode(b, rng, 0.1f, 0.4f, 0.4f, 80.0f);
    return Finish(b, 0.6f, 0.15f, 1.4f);
}

Buffer Spit(Rng& rng, int v) {  // a jet of venom sprayed from the jaws
    Buffer b = Make(0.7f);
    Noise(b, rng, 0.0f, 0.45f, 0.9f, {0.01f, 0.1f, 0.12f}, Filter::BandPass, 2400.0f * Pitch(v), 900.0f, 1.0f);
    Noise(b, rng, 0.0f, 0.4f, 0.5f, {0.01f, 0.1f, 0.12f}, Filter::LowPass, 900.0f, 300.0f, 1.0f);
    Bubbles(b, rng, 0.02f, 0.35f, 40.0f, 0.35f, 200.0f, 600.0f);
    return Finish(b, 0.6f, 0.15f, 1.3f, 7000.0f);
}

Buffer Splat(Rng& rng, int v) {  // a glob of venom splatting on the ground, starting to eat into it
    Buffer b = Make(0.9f);
    Splash(b, rng, 0.0f, 1.0f, Pitch(v));
    Corrode(b, rng, 0.08f, 0.7f, 0.45f, 90.0f);
    return Finish(b, 0.62f, 0.25f, 1.4f);
}

Buffer Sizzle(Rng& rng, int v) {  // venom eating in (zones, pools, the aftermath)
    Buffer b = Make(1.0f);
    Corrode(b, rng, 0.0f, 0.95f, 0.9f * Pitch(v), 110.0f);
    return Finish(b, 0.5f, 0.3f, 1.2f, 7500.0f);
}

Buffer Bubble(Rng& rng, int v) {  // thick acid bubbles bursting
    Buffer b = Make(0.8f);
    Bubbles(b, rng, 0.0f, 0.7f, 22.0f, 0.9f, 120.0f * Pitch(v), 420.0f);
    hv::Glugs(b, rng, 0.0f, 0.7f, 6.0f, 0.5f, 70.0f, 160.0f);
    return Finish(b, 0.5f, 0.2f, 1.3f, 5000.0f);
}

// The poison ticks: they come with every damage tick of a Venom pet's poison (every 0.5 s per victim) and grow
// fiercer with the stacks.
Buffer CorrodeHit(Rng& rng, int v) {  // a few stacks: a short "tsss" of acid and a pop
    Buffer b = Make(0.4f);
    Corrode(b, rng, 0.0f, 0.28f, 0.9f, 140.0f);
    hv::Thump(b, 0.0f, 0.45f, 180.0f * Pitch(v), 110.0f, 0.05f, 0.5f);
    return Finish(b, 0.45f, 0.1f, 1.3f, 7000.0f);
}

Buffer CorrodeHeavy(Rng& rng, int v) {  // half the stacks and up: a crunching sizzle over a throb, flesh giving way
    Buffer b = Make(0.6f);
    Corrode(b, rng, 0.0f, 0.45f, 1.0f, 200.0f);
    hv::Thump(b, 0.0f, 0.8f, 120.0f * Pitch(v), 70.0f, 0.12f, 0.6f);
    Crackle(b, rng, 0.01f, 0.25f, 90.0f, 0.5f, 0.012f, 700.0f, 0.5f);  // crunch
    Noise(b, rng, 0.02f, 0.35f, 0.35f, {0.02f, 0.1f, 0.1f}, Filter::BandPass, 1600.0f, 900.0f, 2.0f);  // a fizzing shriek
    return Finish(b, 0.6f, 0.15f, 1.6f, 6500.0f);
}

Buffer CorrodeSurge(Rng& rng, int v) {  // near full: dissolving, a deep pulse, a scream of fumes - fierce, frightening
    Buffer b = Make(0.9f);
    hv::Boom(b, rng, 0.0f, 0.8f, 0.45f, 1.15f * Pitch(v), 0.2f);
    Corrode(b, rng, 0.0f, 0.7f, 1.0f, 260.0f);
    Noise(b, rng, 0.02f, 0.55f, 0.55f, {0.05f, 0.15f, 0.2f}, Filter::BandPass, 900.0f, 2600.0f, 3.0f);  // the scream of fumes
    Tone(b, 0.02f, 0.5f, 210.0f * Pitch(v), 150.0f, 0.3f, {0.02f, 0.15f, 0.15f}, Wave::Saw, 11.0f, 0.08f);
    Bubbles(b, rng, 0.05f, 0.6f, 50.0f, 0.5f, 90.0f, 260.0f);
    return Finish(b, 0.75f, 0.2f, 1.8f, 6000.0f);
}

Buffer Barrage(Rng& rng, int v) {  // Serpent Barrage: hisses and bites all round, one after another
    Buffer b = Make(1.3f);
    for (int i = 0; i < 6; ++i) {
        const float t = 0.075f * static_cast<float>(i);
        Fangs(b, rng, t + 0.1f, 0.7f, (0.9f + 0.05f * static_cast<float>(i % 3)) * Pitch(v));
        Hiss(b, rng, t, 0.3f, 0.3f, 2400.0f + 300.0f * static_cast<float>(i % 3), 10.0f);
    }
    Corrode(b, rng, 0.4f, 0.8f, 0.4f, 90.0f);
    return Finish(b, 0.78f, 0.3f, 1.5f);
}

Buffer HeadsRise(Rng& rng, int v) {  // Eternal Venom charge: every head rears up, hisses rising together, a groan
    Buffer b = Make(1.4f);
    for (int i = 0; i < 5; ++i) {
        Noise(b, rng, 0.05f * static_cast<float>(i), 1.2f, 0.4f, {0.8f, 0.2f, 0.15f}, Filter::BandPass,
              (1500.0f + 200.0f * static_cast<float>(i)) * Pitch(v), (3200.0f + 300.0f * static_cast<float>(i)) * Pitch(v), 1.3f);
    }
    Roar(b, rng, 0.0f, 1.3f, 0.5f, 80.0f, 120.0f);
    Bubbles(b, rng, 0.2f, 1.1f, 20.0f, 0.3f, 150.0f, 500.0f);
    return Finish(b, 0.72f, 0.2f, 1.5f);
}

Buffer Torrent(Rng& rng, int v) {  // a torrent of venom flooding down (Eternal Venom strikes)
    Buffer b = Make(1.1f);
    Noise(b, rng, 0.0f, 0.6f, 0.9f, {0.02f, 0.2f, 0.2f}, Filter::LowPass, 2600.0f * Pitch(v), 500.0f, 1.0f);
    Splash(b, rng, 0.12f, 0.9f, 1.2f);
    Corrode(b, rng, 0.2f, 0.8f, 0.5f, 110.0f);
    return Finish(b, 0.66f, 0.3f, 1.5f);
}

Buffer GazeCharge(Rng& rng, int v) {  // the eyes gather power
    Buffer b = Make(1.0f);
    Drone(b, rng, 0.0f, 0.95f, 0.8f, 70.0f * Pitch(v), 120.0f * Pitch(v), 1.6f);
    return Finish(b, 0.62f, 0.15f, 1.5f, 5000.0f);
}

Buffer Gaze(Rng& rng, int v) {  // Petrifying Gaze: a crushing pulse of power, flesh crusting to stone
    Buffer b = Make(1.2f);
    hv::Boom(b, rng, 0.0f, 0.7f, 0.5f, 1.2f * Pitch(v), 0.15f);
    Drone(b, rng, 0.0f, 0.8f, 0.7f, 110.0f * Pitch(v), 60.0f, 0.5f);
    Stone(b, rng, 0.15f, 0.6f, 0.7f);
    Corrode(b, rng, 0.3f, 0.7f, 0.3f, 70.0f);
    return Finish(b, 0.72f, 0.3f, 1.6f, 5500.0f);
}

Buffer Stare(Rng& rng, int v) {  // Death Stare: the full weight of the stare comes down on everything
    Buffer b = Make(2.6f);
    Drone(b, rng, 0.0f, 0.6f, 0.8f, 60.0f, 140.0f * Pitch(v), 2.0f);
    hv::Boom(b, rng, 0.55f, 1.0f, 1.3f, 0.85f * Pitch(v), 0.25f);
    hv::Boom(b, rng, 0.9f, 0.6f, 0.9f, 0.8f, 0.2f);
    Drone(b, rng, 0.55f, 1.9f, 0.6f, 80.0f, 45.0f, 0.6f);
    Stone(b, rng, 0.6f, 1.2f, 0.8f);
    Hiss(b, rng, 0.0f, 0.7f, 0.5f, 1400.0f * Pitch(v), 5.0f);  // the deep hiss as the stare opens
    Roar(b, rng, 0.0f, 0.7f, 0.3f, 95.0f, 75.0f);
    return Finish(b, 0.95f, 0.6f, 1.9f, 5000.0f);
}

Buffer Lunge(Rng& rng, int v) {  // Venom Strike: a serpent darting forward through the air
    Buffer b = Make(0.6f);
    Whoosh(b, rng, 0.0f, 0.35f, 0.8f, 500.0f * Pitch(v), 2200.0f);
    Hiss(b, rng, 0.0f, 0.4f, 0.4f, 2600.0f, 12.0f);
    return Finish(b, 0.55f, 0.15f, 1.3f, 7000.0f);
}

Buffer TailSlam(Rng& rng, int v) {  // Corrosive Tail: a heavy tail slapping down into a splash of acid
    Buffer b = Make(1.5f);
    Whoosh(b, rng, 0.0f, 0.18f, 0.5f, 300.0f, 1200.0f);
    hv::Boom(b, rng, 0.16f, 0.9f, 0.8f, 1.0f * Pitch(v), 0.3f);
    Splash(b, rng, 0.17f, 0.9f, 1.5f);
    Corrode(b, rng, 0.3f, 1.1f, 0.6f, 130.0f);
    return Finish(b, 0.85f, 0.4f, 1.7f);
}

Buffer Claw(Rng& rng, int v) {  // Manticore: lion claws rake
    Buffer b = Make(0.5f);
    Rake(b, rng, 0.0f, 1.0f, Pitch(v));
    return Finish(b, 0.6f, 0.12f, 1.4f, 7000.0f);
}

Buffer TripleRake(Rng& rng, int v) {  // Venom Claw: three rakes, venom dripping in
    Buffer b = Make(0.9f);
    for (int i = 0; i < 3; ++i) Rake(b, rng, 0.12f * static_cast<float>(i), 0.9f, (1.0f + 0.08f * static_cast<float>(i)) * Pitch(v));
    Corrode(b, rng, 0.3f, 0.5f, 0.4f, 90.0f);
    return Finish(b, 0.7f, 0.2f, 1.5f, 7000.0f);
}

Buffer TailWhoosh(Rng& rng, int v) {  // the scorpion tail tearing the air
    Buffer b = Make(0.5f);
    Whoosh(b, rng, 0.0f, 0.3f, 1.0f, 600.0f * Pitch(v), 2600.0f);
    Whoosh(b, rng, 0.04f, 0.26f, 0.4f, 200.0f, 700.0f);
    return Finish(b, 0.55f, 0.1f, 1.3f, 7500.0f);
}

Buffer Sting(Rng& rng, int v) {  // the stinger driven in: a whip, a hard punch, venom pumped
    Buffer b = Make(0.8f);
    Whoosh(b, rng, 0.0f, 0.12f, 0.6f, 800.0f, 3000.0f);
    hv::Thump(b, 0.1f, 1.0f, 160.0f * Pitch(v), 80.0f, 0.12f, 0.6f);
    Noise(b, rng, 0.1f, 0.05f, 0.7f, {0.001f, 0.004f, 0.02f}, Filter::BandPass, 2200.0f, 1600.0f, 1.8f);
    Bubbles(b, rng, 0.14f, 0.3f, 40.0f, 0.5f, 120.0f, 300.0f);
    Corrode(b, rng, 0.18f, 0.5f, 0.35f, 80.0f);
    return Finish(b, 0.7f, 0.2f, 1.6f);
}

Buffer Spike(Rng& rng, int v) {  // a venom spike launched
    Buffer b = Make(0.45f);
    Whoosh(b, rng, 0.0f, 0.2f, 0.8f, 1200.0f * Pitch(v), 3400.0f);
    hv::Thump(b, 0.0f, 0.4f, 200.0f, 120.0f, 0.05f, 0.5f);
    return Finish(b, 0.5f, 0.1f, 1.3f, 7500.0f);
}

Buffer SpikeLand(Rng& rng, int v) {  // a spike driven into the ground, venom splashing round it
    Buffer b = Make(0.8f);
    hv::Thump(b, 0.0f, 0.9f, 150.0f * Pitch(v), 75.0f, 0.12f, 0.6f);
    Noise(b, rng, 0.0f, 0.05f, 0.6f, {0.001f, 0.004f, 0.02f}, Filter::BandPass, 1400.0f, 900.0f, 1.6f);
    Splash(b, rng, 0.03f, 0.6f, 0.8f);
    Corrode(b, rng, 0.1f, 0.6f, 0.4f, 90.0f);
    return Finish(b, 0.66f, 0.2f, 1.6f);
}

Buffer Rush(Rng& rng, int v) {  // Scorpion Rush: heavy paws pounding, the tail whipping
    Buffer b = Make(1.0f);
    for (int i = 0; i < 4; ++i) hv::Thump(b, 0.04f + 0.14f * static_cast<float>(i), 0.6f, 110.0f * Pitch(v), 65.0f, 0.08f, 0.5f);
    Whoosh(b, rng, 0.0f, 0.7f, 0.6f, 400.0f, 1800.0f);
    Roar(b, rng, 0.0f, 0.6f, 0.4f, 150.0f * Pitch(v), 110.0f);
    return Finish(b, 0.72f, 0.2f, 1.6f);
}

Buffer RoarLion(Rng& rng, int v) {  // the Manticore's roar
    Buffer b = Make(1.6f);
    Roar(b, rng, 0.0f, 1.4f, 1.0f, 150.0f * Pitch(v), 95.0f * Pitch(v));
    hv::Thump(b, 0.0f, 0.4f, 90.0f, 60.0f, 0.3f, 0.5f);
    return Finish(b, 0.8f, 0.3f, 1.7f, 4200.0f);
}

Buffer Burst(Rng& rng, int v) {  // a blast of venom (impacts, the storm's end)
    Buffer b = Make(1.6f);
    hv::Boom(b, rng, 0.0f, 1.0f, 0.9f, 1.05f * Pitch(v), 0.25f);
    Splash(b, rng, 0.02f, 1.0f, 1.6f);
    Corrode(b, rng, 0.15f, 1.3f, 0.65f, 140.0f);
    Bubbles(b, rng, 0.1f, 1.0f, 20.0f, 0.4f, 90.0f, 260.0f);
    return Finish(b, 0.9f, 0.4f, 1.8f);
}

Buffer BurstBig(Rng& rng, int v) {  // the Ultimate finale: the venom erupts - two blasts, a gurgling roar, acid everywhere
    Buffer b = Make(3.2f);
    hv::Boom(b, rng, 0.0f, 1.0f, 1.5f, 0.9f * Pitch(v), 0.3f);
    hv::Boom(b, rng, 0.3f, 0.75f, 1.1f, 0.8f, 0.2f);
    Splash(b, rng, 0.02f, 1.0f, 2.2f);
    hv::Roar(b, rng, 0.05f, 1.8f, 0.6f, 90.0f, 700.0f, 0.05f);
    Corrode(b, rng, 0.2f, 2.8f, 0.7f, 160.0f);
    hv::Glugs(b, rng, 0.3f, 2.4f, 8.0f, 0.5f, 60.0f, 140.0f);
    Noise(b, rng, 0.1f, 1.2f, 0.35f, {0.1f, 0.3f, 0.4f}, Filter::BandPass, 900.0f, 2400.0f, 2.6f);  // the shriek of fumes
    Echo(b, 0.25f, 0.3f, 0.2f);
    return Finish(b, 0.97f, 0.8f, 1.9f);
}

Buffer Plague(Rng& rng, int v) {  // Plague Execution: the dive lands - a blast, the lion roars, the plague spreads
    Buffer b = Make(2.8f);
    Whoosh(b, rng, 0.0f, 0.15f, 0.5f, 500.0f, 2400.0f);
    hv::Boom(b, rng, 0.1f, 1.0f, 1.4f, 0.88f * Pitch(v), 0.3f);
    Splash(b, rng, 0.12f, 1.0f, 2.0f);
    Roar(b, rng, 0.25f, 1.2f, 0.55f, 140.0f, 90.0f);
    Corrode(b, rng, 0.3f, 2.3f, 0.6f, 150.0f);
    hv::Rumble(b, rng, 0.3f, 2.3f, 0.5f, 60.0f, 260.0f, 0.4f, true);
    return Finish(b, 0.96f, 0.7f, 1.9f);
}

Buffer Dash(Rng& rng, int v) {  // a serpent body rushing over the ground
    Buffer b = Make(0.7f);
    Noise(b, rng, 0.0f, 0.6f, 0.7f, {0.08f, 0.25f, 0.15f}, Filter::BandPass, 600.0f * Pitch(v), 1400.0f, 1.0f);
    Hiss(b, rng, 0.05f, 0.5f, 0.35f, 2800.0f, 12.0f);
    return Finish(b, 0.55f, 0.15f, 1.3f, 7000.0f);
}

Buffer Evolve(Rng& rng, int) {  // the Venom evolution: venom boils up, hisses rise, the beast erupts out of the fumes
    Buffer b = Make(5.5f);
    Bubbles(b, rng, 0.0f, 1.6f, 25.0f, 0.5f, 100.0f, 400.0f);
    Corrode(b, rng, 0.0f, 1.6f, 0.5f, 120.0f);
    for (int i = 0; i < 5; ++i) Hiss(b, rng, 0.3f + 0.2f * static_cast<float>(i), 0.9f, 0.3f, 2000.0f + 300.0f * static_cast<float>(i), 7.0f);
    hv::Boom(b, rng, 1.5f, 1.0f, 1.6f, 0.85f, 0.3f);
    Splash(b, rng, 1.52f, 1.0f, 2.2f);
    hv::Roar(b, rng, 1.55f, 2.4f, 0.55f, 90.0f, 700.0f, 0.05f);
    Corrode(b, rng, 1.7f, 3.6f, 0.6f, 140.0f);
    Echo(b, 0.3f, 0.3f, 0.2f);
    return Finish(b, 0.95f, 1.0f, 1.8f);
}

}  // namespace

std::vector<SkillSoundRecipe> VenomSoundRecipes() {
    return {
        {"venom/aura", [](Rng& r, int v) { return Aura(r, v); }, 1},
        {"venom/storm_loop", [](Rng& r, int v) { return StormLoop(r, v); }, 1},
        {"venom/sizzle_loop", [](Rng& r, int v) { return SizzleLoop(r, v); }, 1},
        {"venom/hiss", [](Rng& r, int v) { return HissSound(r, v); }, 3},
        {"venom/hiss_many", [](Rng& r, int v) { return HissMany(r, v); }, 2},
        {"venom/hiss_low", [](Rng& r, int v) { return HissLow(r, v); }, 2},
        {"venom/bite", [](Rng& r, int v) { return Bite(r, v); }, 3},
        {"venom/inject", [](Rng& r, int v) { return Inject(r, v); }, 2},
        {"venom/spit", [](Rng& r, int v) { return Spit(r, v); }, 3},
        {"venom/splat", [](Rng& r, int v) { return Splat(r, v); }, 3},
        {"venom/sizzle", [](Rng& r, int v) { return Sizzle(r, v); }, 3},
        {"venom/bubble", [](Rng& r, int v) { return Bubble(r, v); }, 2},
        {"venom/corrode_hit", [](Rng& r, int v) { return CorrodeHit(r, v); }, 3},
        {"venom/corrode_heavy", [](Rng& r, int v) { return CorrodeHeavy(r, v); }, 3},
        {"venom/corrode_surge", [](Rng& r, int v) { return CorrodeSurge(r, v); }, 2},
        {"venom/barrage", [](Rng& r, int v) { return Barrage(r, v); }, 1},
        {"venom/heads_rise", [](Rng& r, int v) { return HeadsRise(r, v); }, 1},
        {"venom/torrent", [](Rng& r, int v) { return Torrent(r, v); }, 3},
        {"venom/gaze_charge", [](Rng& r, int v) { return GazeCharge(r, v); }, 1},
        {"venom/gaze", [](Rng& r, int v) { return Gaze(r, v); }, 2},
        {"venom/stare", [](Rng& r, int v) { return Stare(r, v); }, 1},
        {"venom/lunge", [](Rng& r, int v) { return Lunge(r, v); }, 2},
        {"venom/tail_slam", [](Rng& r, int v) { return TailSlam(r, v); }, 2},
        {"venom/claw", [](Rng& r, int v) { return Claw(r, v); }, 3},
        {"venom/triple_rake", [](Rng& r, int v) { return TripleRake(r, v); }, 1},
        {"venom/tail_whoosh", [](Rng& r, int v) { return TailWhoosh(r, v); }, 2},
        {"venom/sting", [](Rng& r, int v) { return Sting(r, v); }, 2},
        {"venom/spike", [](Rng& r, int v) { return Spike(r, v); }, 3},
        {"venom/spike_land", [](Rng& r, int v) { return SpikeLand(r, v); }, 3},
        {"venom/rush", [](Rng& r, int v) { return Rush(r, v); }, 1},
        {"venom/roar", [](Rng& r, int v) { return RoarLion(r, v); }, 2},
        {"venom/burst", [](Rng& r, int v) { return Burst(r, v); }, 2},
        {"venom/burst_big", [](Rng& r, int v) { return BurstBig(r, v); }, 1},
        {"venom/plague", [](Rng& r, int v) { return Plague(r, v); }, 1},
        {"venom/dash", [](Rng& r, int v) { return Dash(r, v); }, 2},
        {"venom/evolve", [](Rng& r, int v) { return Evolve(r, v); }, 1},
    };
}

}  // namespace elymon
