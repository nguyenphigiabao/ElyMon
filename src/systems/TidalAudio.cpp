#include "systems/MythicAudio.h"

#include "systems/SfxSynth.h"

// Mythical Pets, TIDAL batch (2026-12-10): original layered synthesis for the Leviathan, the Kraken and the
// Hippocampus ("tidal/*", pets/TidalPets.cpp plays them through EffectsSystem). Owner brief: cinematic sea - waves,
// swirling water, water pressure, big waves crashing, water rebounding, the tide; the Ultimates are giant
// waves. Each sound stacks a deep body (sub swell, pressure thump, abyssal rumble), a texture (surf wash, foam
// hiss, bubbles, droplets) and a transient (splash, slap, crack of water). Files in
// assets/audio/sfx/tidal/<name>.wav|ogg replace any recipe. Untested by ear.
namespace elymon {

using namespace sfx;

namespace {

float Pitch(int v) { return v == 0 ? 1.0f : (v == 1 ? 0.92f : 1.08f); }

// --- shared layers -------------------------------------------------------------------------
// Surf: a wave washing in and out - low-passed noise that swells (cutoff rising) then drains, with foam hiss.
void Surf(Buffer& b, Rng& rng, float start, float length, float volume, float low = 380.0f, float high = 1600.0f) {
    Noise(b, rng, start, length, volume, {length * 0.4f, length * 0.15f, length * 0.3f}, Filter::LowPass, low, high, 0.8f);
    Noise(b, rng, start + length * 0.3f, length * 0.7f, volume * 0.45f, {length * 0.2f, length * 0.1f, length * 0.3f}, Filter::HighPass,
          3200.0f, 5200.0f, 0.6f);  // foam fizz after the crest
    Bubbles(b, rng, start + length * 0.35f, length * 0.6f, 14.0f, volume * 0.25f, 500.0f, 1600.0f);
}

// A big wave crashing: a sub boom, a broadband roar that collapses, a long fizzing tail, droplets.
void Crash(Buffer& b, Rng& rng, float start, float volume, float size) {
    Tone(b, start, 0.7f * size, 72.0f, 28.0f, volume * 0.9f, {0.004f, 0.05f, 0.3f * size}, Wave::Sine);
    Noise(b, rng, start, 1.1f * size, volume, {0.01f, 0.08f * size, 0.45f * size}, Filter::LowPass, 2600.0f, 300.0f, 0.7f);
    Noise(b, rng, start + 0.04f, 1.4f * size, volume * 0.5f, {0.06f, 0.1f, 0.6f * size}, Filter::HighPass, 4200.0f, 2400.0f, 0.6f);
    Crackle(b, rng, start + 0.05f, 0.9f * size, 70.0f, volume * 0.25f, 0.006f, 2800.0f, 0.6f);  // spray raining down
    Bubbles(b, rng, start + 0.2f, 0.9f * size, 20.0f, volume * 0.22f, 300.0f, 1400.0f);
}

// Water pressure: a compressed whump - a deep thump, a choked low burst, then the water rushing back.
void Pressure(Buffer& b, Rng& rng, float start, float volume, float size) {
    Tone(b, start, 0.45f * size, 110.0f, 34.0f, volume, {0.001f, 0.02f, 0.18f * size}, Wave::Sine);
    Tone(b, start, 0.12f, 230.0f, 80.0f, volume * 0.4f, {0.001f, 0.005f, 0.04f}, Wave::Triangle);
    Noise(b, rng, start, 0.4f * size, volume * 0.8f, {0.002f, 0.02f, 0.12f * size}, Filter::LowPass, 900.0f, 160.0f, 1.4f);
    Noise(b, rng, start + 0.08f * size, 0.5f * size, volume * 0.4f, {0.05f, 0.05f, 0.2f * size}, Filter::BandPass, 700.0f, 1800.0f, 1.0f);
}

// A splash: a sharp slap of water and droplets falling back.
void Splash(Buffer& b, Rng& rng, float start, float volume, float bright = 1.0f) {
    Noise(b, rng, start, 0.18f, volume, {0.001f, 0.01f, 0.06f}, Filter::BandPass, 1800.0f * bright, 900.0f, 0.9f);
    Noise(b, rng, start, 0.05f, volume * 0.6f, {0.0005f, 0.004f, 0.015f}, Filter::HighPass, 3000.0f, 2000.0f, 0.8f);
    Crackle(b, rng, start + 0.04f, 0.35f, 50.0f, volume * 0.3f, 0.006f, 3400.0f * bright, 0.6f);
}

// Swirling water: a band of noise whose centre wheels up and down, gurgles, a low churn.
void Swirl(Buffer& b, Rng& rng, float start, float length, float volume, float f0 = 500.0f) {
    const int laps = static_cast<int>(length / 0.45f) + 1;
    for (int i = 0; i < laps; ++i) {
        const float t = start + static_cast<float>(i) * 0.45f;
        Noise(b, rng, t, 0.6f, volume * 0.6f, {0.15f, 0.1f, 0.2f}, Filter::BandPass, f0, f0 * 2.2f, 2.2f);
    }
    Noise(b, rng, start, length, volume * 0.5f, {length * 0.2f, length * 0.5f, length * 0.3f}, Filter::LowPass, 220.0f, 160.0f, 0.9f);
    Bubbles(b, rng, start, length, 26.0f, volume * 0.3f, 250.0f, 1100.0f);
    Tremolo(b, start, length, 3.2f, 0.4f);
}

// The abyssal roar: a low saw growl with a rattling throat, water in the breath, a long cave echo.
void Roar(Buffer& b, Rng& rng, float start, float length, float f0, float volume) {
    Tone(b, start, length, f0, f0 * 0.72f, volume, {0.08f, length * 0.45f, length * 0.3f}, Wave::Saw, 6.0f, 0.06f);
    Tone(b, start, length, f0 * 1.51f, f0 * 1.1f, volume * 0.35f, {0.08f, length * 0.4f, length * 0.3f}, Wave::Square, 4.0f, 0.05f);
    Tone(b, start, length, f0 * 0.5f, f0 * 0.4f, volume * 0.6f, {0.1f, length * 0.5f, length * 0.3f}, Wave::Sine);
    Noise(b, rng, start, length, volume * 0.6f, {0.08f, length * 0.4f, length * 0.35f}, Filter::BandPass, f0 * 6.0f, f0 * 3.0f, 1.6f);
    Bubbles(b, rng, start, length, 18.0f, volume * 0.2f, 180.0f, 600.0f);
    Tremolo(b, start, length, 17.0f, 0.4f);
}

Buffer Done(Buffer b, float peak, float fade = 0.1f, float lowpass = 0.0f) {
    if (lowpass > 0.0f) LowPass(b, lowpass);
    FadeOut(b, fade);
    Normalize(b, peak);
    return b;
}

Buffer Loop(Buffer b, float crossfade, float peak) {
    MakeLoopable(b, crossfade);
    Normalize(b, peak);
    return b;
}

// --- loops -----------------------------------------------------------------------------------
Buffer Aura(Rng& rng, int) {  // the aura bed: a stormy sea held close - slow swells, churning, bubbles, foam
    Buffer b = Make(4.0f);
    Surf(b, rng, 0.0f, 2.2f, 0.5f, 300.0f, 1200.0f);
    Surf(b, rng, 1.8f, 2.2f, 0.45f, 280.0f, 1000.0f);
    Noise(b, rng, 0.0f, 4.0f, 0.22f, {0.3f, 3.4f, 0.3f}, Filter::LowPass, 140.0f, 120.0f, 0.8f);  // the deep under it
    Bubbles(b, rng, 0.0f, 4.0f, 6.0f, 0.15f, 200.0f, 700.0f);
    LowPass(b, 5200.0f);
    return Loop(b, 0.5f, 0.5f);
}

Buffer SeaLoop(Rng& rng, int) {  // a flooded / storm-churned area: waves breaking over and over
    Buffer b = Make(3.6f);
    for (int i = 0; i < 3; ++i) Surf(b, rng, static_cast<float>(i) * 1.2f, 1.8f, 0.55f, 360.0f, 1800.0f);
    Noise(b, rng, 0.0f, 3.6f, 0.3f, {0.3f, 3.0f, 0.3f}, Filter::LowPass, 180.0f, 150.0f, 0.8f);
    return Loop(b, 0.45f, 0.55f);
}

Buffer SurfLoop(Rng& rng, int) {  // wet churned ground: lapping water, fizz
    Buffer b = Make(2.8f);
    Surf(b, rng, 0.0f, 1.5f, 0.4f, 500.0f, 1400.0f);
    Surf(b, rng, 1.3f, 1.5f, 0.35f, 520.0f, 1300.0f);
    Crackle(b, rng, 0.0f, 2.8f, 14.0f, 0.12f, 0.008f, 3200.0f, 0.5f);
    return Loop(b, 0.35f, 0.42f);
}

Buffer WhirlLoop(Rng& rng, int) {  // a whirlpool turning: roaring swirl, gurgling
    Buffer b = Make(3.2f);
    Swirl(b, rng, 0.0f, 3.2f, 0.7f, 420.0f);
    return Loop(b, 0.4f, 0.55f);
}

// --- movement --------------------------------------------------------------------------------
Buffer Hoof(Rng& rng, int v) {  // a hoof striking wet ground: a solid clop and a splash of sea water
    Buffer b = Make(0.32f);
    Tone(b, 0.0f, 0.08f, 420.0f * Pitch(v), 180.0f, 0.5f, {0.001f, 0.005f, 0.025f}, Wave::Triangle);
    Tone(b, 0.0f, 0.16f, 90.0f * Pitch(v), 50.0f, 0.5f, {0.001f, 0.01f, 0.05f}, Wave::Sine);
    Splash(b, rng, 0.01f, 0.35f, 1.1f);
    return Done(b, 0.48f, 0.06f);
}

Buffer Slither(Rng& rng, int v) {  // a great body sliding through water
    Buffer b = Make(0.7f);
    Noise(b, rng, 0.0f, 0.7f, 0.5f, {0.15f, 0.2f, 0.2f}, Filter::BandPass, 400.0f * Pitch(v), 900.0f, 1.0f);
    Noise(b, rng, 0.0f, 0.6f, 0.35f, {0.1f, 0.2f, 0.2f}, Filter::LowPass, 160.0f, 120.0f, 0.9f);
    Bubbles(b, rng, 0.1f, 0.5f, 10.0f, 0.15f, 250.0f, 700.0f);
    return Done(b, 0.4f, 0.12f);
}

Buffer Squelch(Rng& rng, int v) {  // an arm dragging: a wet suck and slap
    Buffer b = Make(0.4f);
    Noise(b, rng, 0.0f, 0.2f, 0.5f, {0.02f, 0.03f, 0.06f}, Filter::BandPass, 700.0f * Pitch(v), 300.0f, 2.4f);
    Bubbles(b, rng, 0.02f, 0.2f, 30.0f, 0.3f, 300.0f, 900.0f);
    Splash(b, rng, 0.14f, 0.25f, 0.8f);
    return Done(b, 0.42f, 0.08f);
}

// --- basics ----------------------------------------------------------------------------------
Buffer Fang(Rng& rng, int v) {  // the Leviathan's jaws: a gulp of water, a crunch of teeth
    Buffer b = Make(0.45f);
    Noise(b, rng, 0.0f, 0.12f, 0.5f, {0.02f, 0.02f, 0.05f}, Filter::BandPass, 500.0f * Pitch(v), 1400.0f, 1.2f);
    Tone(b, 0.1f, 0.08f, 900.0f * Pitch(v), 400.0f, 0.4f, {0.001f, 0.005f, 0.02f}, Wave::Square);  // teeth clack
    Pressure(b, rng, 0.1f, 0.5f, 0.5f);
    return Done(b, 0.6f, 0.1f);
}

Buffer FangHit(Rng& rng, int v) {
    Buffer b = Make(0.5f);
    Pressure(b, rng, 0.0f, 0.6f, 0.6f * Pitch(v));
    Splash(b, rng, 0.0f, 0.5f, 0.9f);
    return Done(b, 0.6f, 0.1f);
}

Buffer JawSnap(Rng& rng, int v) {  // Abyssal Bite: a huge snap underwater, the pressure wave behind it
    Buffer b = Make(0.9f);
    Tone(b, 0.0f, 0.06f, 1200.0f * Pitch(v), 500.0f, 0.5f, {0.001f, 0.004f, 0.02f}, Wave::Square);
    Pressure(b, rng, 0.02f, 0.9f, 1.1f);
    Crash(b, rng, 0.06f, 0.5f, 0.6f);
    return Done(b, 0.72f, 0.2f);
}

Buffer OrbShot(Rng& rng, int v) {  // the Kraken spits a ball of abyssal water
    Buffer b = Make(0.4f);
    Noise(b, rng, 0.0f, 0.2f, 0.5f, {0.01f, 0.03f, 0.06f}, Filter::BandPass, 600.0f * Pitch(v), 1500.0f, 1.6f);
    Bubbles(b, rng, 0.0f, 0.3f, 40.0f, 0.35f, 300.0f, 1000.0f);
    Tone(b, 0.0f, 0.15f, 160.0f, 80.0f, 0.3f, {0.002f, 0.01f, 0.05f}, Wave::Sine);
    return Done(b, 0.45f, 0.08f);
}

Buffer OrbHit(Rng& rng, int v) {
    Buffer b = Make(0.45f);
    Splash(b, rng, 0.0f, 0.55f, 0.8f * Pitch(v));
    Pressure(b, rng, 0.0f, 0.4f, 0.4f);
    Bubbles(b, rng, 0.05f, 0.3f, 30.0f, 0.2f, 300.0f, 900.0f);
    return Done(b, 0.5f, 0.1f);
}

Buffer HoofHit(Rng& rng, int v) {  // the warhorse strikes: a hard hoof blow and a burst of spray
    Buffer b = Make(0.4f);
    Tone(b, 0.0f, 0.1f, 520.0f * Pitch(v), 200.0f, 0.5f, {0.001f, 0.005f, 0.03f}, Wave::Triangle);
    Tone(b, 0.0f, 0.22f, 110.0f, 45.0f, 0.6f, {0.001f, 0.01f, 0.07f}, Wave::Sine);
    Splash(b, rng, 0.0f, 0.5f, 1.2f);
    return Done(b, 0.55f, 0.08f);
}

// --- skills ----------------------------------------------------------------------------------
Buffer PressureSound(Rng& rng, int v) {  // a water-pressure blast (bites, slams, spear impacts)
    Buffer b = Make(0.9f);
    Pressure(b, rng, 0.0f, 0.9f, 1.0f * Pitch(v));
    Splash(b, rng, 0.02f, 0.5f, 0.9f);
    Bubbles(b, rng, 0.1f, 0.6f, 30.0f, 0.25f, 200.0f, 900.0f);
    return Done(b, 0.68f, 0.2f);
}

Buffer SplashSound(Rng& rng, int v) {
    Buffer b = Make(0.5f);
    Splash(b, rng, 0.0f, 0.7f, Pitch(v));
    return Done(b, 0.5f, 0.1f);
}

Buffer WaveSound(Rng& rng, int v) {  // a wave rising and slamming down (Tidal Surge, smaller waves)
    Buffer b = Make(1.3f);
    Noise(b, rng, 0.0f, 0.5f, 0.6f, {0.3f, 0.05f, 0.1f}, Filter::LowPass, 300.0f * Pitch(v), 2200.0f, 0.8f);  // the swell drawing up
    Crash(b, rng, 0.42f, 0.8f, 0.8f);
    return Done(b, 0.65f, 0.25f);
}

Buffer WaveBig(Rng& rng, int v) {  // a great wave: the swell, a roaring crest, the crash and a long rebound
    Buffer b = Make(2.4f);
    Noise(b, rng, 0.0f, 0.8f, 0.7f, {0.6f, 0.1f, 0.15f}, Filter::LowPass, 200.0f * Pitch(v), 2600.0f, 0.8f);
    Tone(b, 0.0f, 0.9f, 40.0f, 60.0f, 0.5f, {0.6f, 0.1f, 0.2f}, Wave::Sine);
    Crash(b, rng, 0.7f, 1.0f, 1.3f);
    Surf(b, rng, 1.4f, 1.0f, 0.35f, 400.0f, 1200.0f);  // the water rebounding
    return Done(b, 0.78f, 0.4f);
}

Buffer Tsunami(Rng& rng, int v) {  // the Ultimate: a wall of sea rising, roaring, crashing, two rebounds
    Buffer b = Make(3.6f);
    Noise(b, rng, 0.0f, 1.2f, 0.8f, {0.9f, 0.2f, 0.2f}, Filter::LowPass, 160.0f * Pitch(v), 3000.0f, 0.8f);
    Tone(b, 0.0f, 1.4f, 30.0f, 52.0f, 0.7f, {0.9f, 0.3f, 0.3f}, Wave::Sine);
    Crash(b, rng, 1.0f, 1.0f, 1.8f);
    Crash(b, rng, 1.6f, 0.6f, 1.2f);
    Surf(b, rng, 2.3f, 1.3f, 0.4f, 300.0f, 1100.0f);
    Echo(b, 0.21f, 0.3f, 0.25f);
    return Done(b, 0.85f, 0.6f);
}

Buffer Whirl(Rng& rng, int v) {  // a whirlpool opening
    Buffer b = Make(1.4f);
    Swirl(b, rng, 0.0f, 1.4f, 0.8f, 380.0f * Pitch(v));
    Pressure(b, rng, 0.0f, 0.4f, 0.6f);
    return Done(b, 0.62f, 0.3f);
}

Buffer Collapse(Rng& rng, int v) {  // Maelstrom's end: the whirlpool caves in and bursts up
    Buffer b = Make(1.6f);
    Noise(b, rng, 0.0f, 0.35f, 0.6f, {0.25f, 0.02f, 0.05f}, Filter::BandPass, 300.0f, 1600.0f * Pitch(v), 1.5f);  // the suck-in
    Pressure(b, rng, 0.3f, 1.0f, 1.4f);
    Crash(b, rng, 0.34f, 0.8f, 1.0f);
    return Done(b, 0.78f, 0.35f);
}

Buffer RoarSound(Rng& rng, int v) {  // the Leviathan: a deep abyssal roar
    Buffer b = Make(1.9f);
    Roar(b, rng, 0.0f, 1.7f, 62.0f * Pitch(v), 0.8f);
    Echo(b, 0.26f, 0.35f, 0.3f);
    return Done(b, 0.75f, 0.35f, 4200.0f);
}

Buffer Growl(Rng& rng, int v) {  // the Kraken: a low gurgling growl
    Buffer b = Make(1.3f);
    Roar(b, rng, 0.0f, 1.1f, 48.0f * Pitch(v), 0.7f);
    Bubbles(b, rng, 0.0f, 1.1f, 40.0f, 0.3f, 150.0f, 500.0f);
    return Done(b, 0.65f, 0.3f, 3000.0f);
}

Buffer Neigh(Rng& rng, int v) {  // the Hippocampus: a war-cry whinny, rough, with a spray of breath
    Buffer b = Make(1.2f);
    const float p = Pitch(v);
    Tone(b, 0.0f, 1.0f, 520.0f * p, 760.0f * p, 0.45f, {0.04f, 0.3f, 0.3f}, Wave::Saw, 22.0f, 0.06f);
    Tone(b, 0.25f, 0.8f, 760.0f * p, 300.0f * p, 0.4f, {0.02f, 0.3f, 0.25f}, Wave::Saw, 26.0f, 0.08f);
    Noise(b, rng, 0.0f, 1.1f, 0.35f, {0.04f, 0.5f, 0.3f}, Filter::BandPass, 1800.0f * p, 1100.0f, 1.4f);
    Noise(b, rng, 0.9f, 0.3f, 0.3f, {0.01f, 0.05f, 0.1f}, Filter::HighPass, 2400.0f, 1600.0f, 0.6f);  // the snort
    return Done(b, 0.55f, 0.25f, 5200.0f);
}

Buffer TentacleRise(Rng& rng, int v) {  // an arm erupting out of the water
    Buffer b = Make(0.8f);
    Noise(b, rng, 0.0f, 0.5f, 0.6f, {0.2f, 0.05f, 0.15f}, Filter::LowPass, 300.0f * Pitch(v), 1800.0f, 0.9f);
    Bubbles(b, rng, 0.0f, 0.4f, 40.0f, 0.3f, 200.0f, 800.0f);
    Splash(b, rng, 0.28f, 0.45f, 0.8f);
    return Done(b, 0.55f, 0.15f);
}

Buffer TentacleSlam(Rng& rng, int v) {  // an arm slamming down: a heavy wet whip-crack, the ground jolts
    Buffer b = Make(0.9f);
    Noise(b, rng, 0.0f, 0.15f, 0.4f, {0.1f, 0.0f, 0.03f}, Filter::BandPass, 400.0f, 2400.0f * Pitch(v), 1.2f);  // the swing
    Noise(b, rng, 0.14f, 0.05f, 0.8f, {0.0005f, 0.004f, 0.015f}, Filter::HighPass, 2400.0f, 1600.0f, 0.8f);  // wet crack
    Tone(b, 0.14f, 0.5f, 80.0f, 28.0f, 0.9f, {0.002f, 0.03f, 0.18f}, Wave::Sine);
    Pressure(b, rng, 0.14f, 0.7f, 0.8f);
    Splash(b, rng, 0.15f, 0.5f, 0.9f);
    return Done(b, 0.72f, 0.2f);
}

Buffer Grasp(Rng& rng, int v) {  // Abyssal Grasp: the arm wraps and hauls - creaking suckers, a drag of water
    Buffer b = Make(1.1f);
    Noise(b, rng, 0.0f, 0.3f, 0.5f, {0.02f, 0.05f, 0.1f}, Filter::BandPass, 800.0f * Pitch(v), 400.0f, 2.6f);
    Crackle(b, rng, 0.05f, 0.5f, 26.0f, 0.3f, 0.02f, 600.0f, 0.5f);  // suckers popping
    Noise(b, rng, 0.25f, 0.8f, 0.55f, {0.2f, 0.2f, 0.3f}, Filter::LowPass, 900.0f, 300.0f, 1.0f);  // the haul through water
    Bubbles(b, rng, 0.3f, 0.6f, 30.0f, 0.25f, 200.0f, 700.0f);
    return Done(b, 0.6f, 0.2f);
}

Buffer SpearForm(Rng& rng, int v) {  // water drawn together and compressed into a spear
    Buffer b = Make(0.6f);
    Noise(b, rng, 0.0f, 0.5f, 0.5f, {0.35f, 0.05f, 0.08f}, Filter::BandPass, 400.0f * Pitch(v), 2600.0f, 2.0f);
    Tone(b, 0.0f, 0.5f, 220.0f, 660.0f, 0.2f, {0.35f, 0.05f, 0.08f}, Wave::Sine);
    Bubbles(b, rng, 0.0f, 0.45f, 50.0f, 0.2f, 400.0f, 1600.0f);
    return Done(b, 0.5f, 0.08f);
}

Buffer SpearThrow(Rng& rng, int v) {  // the spear tearing through the air: a pressurised hiss, a jet of spray
    Buffer b = Make(0.7f);
    Noise(b, rng, 0.0f, 0.6f, 0.7f, {0.005f, 0.1f, 0.2f}, Filter::BandPass, 2600.0f * Pitch(v), 900.0f, 1.2f);
    Tone(b, 0.0f, 0.3f, 180.0f, 70.0f, 0.4f, {0.002f, 0.02f, 0.1f}, Wave::Sine);
    Crackle(b, rng, 0.05f, 0.4f, 60.0f, 0.2f, 0.005f, 3800.0f, 0.5f);
    return Done(b, 0.6f, 0.15f);
}

Buffer Rush(Rng& rng, int v) {  // Oceanic Rush: hooves and a wave tearing forward
    Buffer b = Make(0.9f);
    Noise(b, rng, 0.0f, 0.8f, 0.6f, {0.05f, 0.3f, 0.2f}, Filter::BandPass, 700.0f * Pitch(v), 2200.0f, 0.9f);
    for (int i = 0; i < 4; ++i) {
        Tone(b, 0.05f + 0.16f * static_cast<float>(i), 0.08f, 420.0f, 180.0f, 0.35f, {0.001f, 0.005f, 0.03f}, Wave::Triangle);
    }
    Surf(b, rng, 0.1f, 0.8f, 0.4f, 600.0f, 2000.0f);
    return Done(b, 0.62f, 0.15f);
}

Buffer Kick(Rng& rng, int v) {  // Whirlpool Kick: the spin whoosh, the double-hoof blow, water flung out
    Buffer b = Make(1.0f);
    Noise(b, rng, 0.0f, 0.35f, 0.5f, {0.2f, 0.0f, 0.08f}, Filter::BandPass, 500.0f, 2400.0f * Pitch(v), 1.4f);
    Tone(b, 0.3f, 0.1f, 520.0f, 200.0f, 0.5f, {0.001f, 0.005f, 0.03f}, Wave::Triangle);
    Tone(b, 0.36f, 0.1f, 480.0f, 180.0f, 0.5f, {0.001f, 0.005f, 0.03f}, Wave::Triangle);
    Pressure(b, rng, 0.32f, 0.7f, 0.8f);
    Swirl(b, rng, 0.35f, 0.6f, 0.4f, 600.0f);
    return Done(b, 0.68f, 0.2f);
}

Buffer BreakerLeap(Rng& rng, int v) {  // Tsunami Breaker take-off: hooves pounding, the sea surging up behind
    Buffer b = Make(1.0f);
    Tone(b, 0.0f, 0.2f, 100.0f, 45.0f, 0.6f, {0.002f, 0.02f, 0.06f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.9f, 0.7f, {0.5f, 0.1f, 0.2f}, Filter::LowPass, 250.0f * Pitch(v), 2600.0f, 0.8f);
    Splash(b, rng, 0.0f, 0.5f, 1.1f);
    return Done(b, 0.65f, 0.2f);
}

Buffer BreakerImpact(Rng& rng, int v) {  // the landing (2026-12-10 rework): the whole tsunami slams down at once
    Buffer b = Make(3.4f);
    // Two stacked sub booms (the hooves, then the sea itself), a choked pressure blast, the giant crash.
    Tone(b, 0.0f, 1.1f, 62.0f * Pitch(v), 20.0f, 1.0f, {0.001f, 0.08f, 0.5f}, Wave::Sine);
    Tone(b, 0.06f, 0.9f, 44.0f * Pitch(v), 18.0f, 0.8f, {0.004f, 0.08f, 0.45f}, Wave::Sine);
    Tone(b, 0.0f, 0.16f, 260.0f, 70.0f, 0.5f, {0.001f, 0.01f, 0.06f}, Wave::Triangle);  // the hard slap on top
    Pressure(b, rng, 0.0f, 1.0f, 1.7f);
    Crash(b, rng, 0.03f, 1.0f, 2.0f);
    // The wave rebounds off the ground and crashes a second time, smaller; the sea drains back.
    Crash(b, rng, 0.62f, 0.55f, 1.3f);
    Noise(b, rng, 0.0f, 2.6f, 0.45f, {0.02f, 0.6f, 1.8f}, Filter::LowPass, 160.0f, 90.0f, 0.9f);  // the rumble under it all
    Surf(b, rng, 1.5f, 1.7f, 0.4f, 380.0f, 1100.0f);
    Crackle(b, rng, 0.4f, 2.4f, 80.0f, 0.22f, 0.006f, 3200.0f, 0.6f);  // spray raining back down
    return Done(b, 0.92f, 0.6f);
}

Buffer BreakerWall(Rng& rng, int v) {  // Tsunami Breaker: the giant wave rearing up behind the charge
    Buffer b = Make(1.5f);
    Tone(b, 0.0f, 1.2f, 30.0f, 66.0f * Pitch(v), 0.7f, {0.3f, 0.5f, 0.4f}, Wave::Sine);  // the sea heaving up
    Noise(b, rng, 0.0f, 1.3f, 0.9f, {0.35f, 0.45f, 0.5f}, Filter::LowPass, 240.0f, 2400.0f, 0.8f);  // roaring wall of water
    Noise(b, rng, 0.25f, 1.2f, 0.45f, {0.3f, 0.4f, 0.5f}, Filter::HighPass, 3800.0f, 2600.0f, 0.6f);  // foam tearing off the crest
    Bubbles(b, rng, 0.1f, 1.2f, 24.0f, 0.2f, 250.0f, 1000.0f);
    return Done(b, 0.75f, 0.35f);
}

Buffer Geyser(Rng& rng, int v) {  // a fan of sea water bursting out of the ground
    Buffer b = Make(0.9f);
    Tone(b, 0.0f, 0.25f, 90.0f * Pitch(v), 40.0f, 0.6f, {0.002f, 0.02f, 0.1f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.55f, 0.8f, {0.01f, 0.12f, 0.3f}, Filter::BandPass, 900.0f * Pitch(v), 2600.0f, 0.8f);  // the jet
    Splash(b, rng, 0.0f, 0.55f, 1.0f);
    Crackle(b, rng, 0.25f, 0.6f, 50.0f, 0.25f, 0.006f, 3000.0f, 0.6f);  // falling back
    return Done(b, 0.6f, 0.2f);
}

Buffer SprayRain(Rng& rng, int) {  // the sea thrown up comes back down as a heavy shower
    Buffer b = Make(1.8f);
    Crackle(b, rng, 0.0f, 1.8f, 120.0f, 0.5f, 0.005f, 3200.0f, 0.6f);
    Noise(b, rng, 0.0f, 1.8f, 0.35f, {0.2f, 1.0f, 0.6f}, Filter::HighPass, 2400.0f, 1800.0f, 0.6f);
    Noise(b, rng, 0.0f, 1.8f, 0.2f, {0.2f, 1.0f, 0.6f}, Filter::LowPass, 300.0f, 200.0f, 0.8f);
    return Done(b, 0.5f, 0.5f);
}

Buffer Column(Rng& rng, int v) {  // Wrath of the Deep: the giant water column bursting up from the abyss
    Buffer b = Make(2.4f);
    Tone(b, 0.0f, 1.2f, 28.0f, 70.0f * Pitch(v), 0.8f, {0.3f, 0.4f, 0.3f}, Wave::Sine);
    Noise(b, rng, 0.0f, 1.6f, 0.9f, {0.2f, 0.6f, 0.5f}, Filter::LowPass, 300.0f, 3200.0f, 0.9f);  // roaring jet
    Noise(b, rng, 0.3f, 1.8f, 0.5f, {0.3f, 0.5f, 0.6f}, Filter::HighPass, 3600.0f, 2400.0f, 0.6f);
    Crackle(b, rng, 1.0f, 1.2f, 60.0f, 0.3f, 0.006f, 3000.0f, 0.6f);  // the column raining back down
    return Done(b, 0.8f, 0.5f);
}

Buffer Gather(Rng& rng, int v) {  // Ultimate charge: the sea drawing back, a rising swell and deep pressure
    Buffer b = Make(1.0f);
    Noise(b, rng, 0.0f, 1.0f, 0.6f, {0.8f, 0.05f, 0.1f}, Filter::LowPass, 1400.0f, 200.0f * Pitch(v), 1.0f);  // draining
    Tone(b, 0.0f, 1.0f, 30.0f, 64.0f, 0.6f, {0.8f, 0.05f, 0.1f}, Wave::Sine);
    Bubbles(b, rng, 0.0f, 0.9f, 30.0f, 0.25f, 200.0f, 900.0f);
    return Done(b, 0.6f, 0.08f);
}

Buffer Evolve(Rng& rng, int) {  // the Tidal evolution: the sea rises round the pet, a roar, a great crash
    Buffer b = Make(3.0f);
    Noise(b, rng, 0.0f, 1.2f, 0.7f, {1.0f, 0.1f, 0.1f}, Filter::LowPass, 200.0f, 2600.0f, 0.8f);
    Roar(b, rng, 0.9f, 1.3f, 58.0f, 0.6f);
    Crash(b, rng, 1.1f, 0.9f, 1.4f);
    Echo(b, 0.24f, 0.3f, 0.25f);
    return Done(b, 0.82f, 0.6f);
}

}  // namespace

std::vector<SkillSoundRecipe> TidalSoundRecipes() {
    return {
        {"tidal/aura", [](Rng& r, int v) { return Aura(r, v); }, 1},
        {"tidal/sea_loop", [](Rng& r, int v) { return SeaLoop(r, v); }, 1},
        {"tidal/surf_loop", [](Rng& r, int v) { return SurfLoop(r, v); }, 1},
        {"tidal/whirl_loop", [](Rng& r, int v) { return WhirlLoop(r, v); }, 1},
        {"tidal/hoof", [](Rng& r, int v) { return Hoof(r, v); }, 3},
        {"tidal/slither", [](Rng& r, int v) { return Slither(r, v); }, 2},
        {"tidal/squelch", [](Rng& r, int v) { return Squelch(r, v); }, 3},
        {"tidal/fang", [](Rng& r, int v) { return Fang(r, v); }, 3},
        {"tidal/fang_hit", [](Rng& r, int v) { return FangHit(r, v); }, 2},
        {"tidal/jaw_snap", [](Rng& r, int v) { return JawSnap(r, v); }, 2},
        {"tidal/orb_shot", [](Rng& r, int v) { return OrbShot(r, v); }, 3},
        {"tidal/orb_hit", [](Rng& r, int v) { return OrbHit(r, v); }, 2},
        {"tidal/hoof_hit", [](Rng& r, int v) { return HoofHit(r, v); }, 3},
        {"tidal/pressure", [](Rng& r, int v) { return PressureSound(r, v); }, 3},
        {"tidal/splash", [](Rng& r, int v) { return SplashSound(r, v); }, 3},
        {"tidal/wave", [](Rng& r, int v) { return WaveSound(r, v); }, 2},
        {"tidal/wave_big", [](Rng& r, int v) { return WaveBig(r, v); }, 2},
        {"tidal/tsunami", [](Rng& r, int v) { return Tsunami(r, v); }, 1},
        {"tidal/whirl", [](Rng& r, int v) { return Whirl(r, v); }, 2},
        {"tidal/collapse", [](Rng& r, int v) { return Collapse(r, v); }, 1},
        {"tidal/roar", [](Rng& r, int v) { return RoarSound(r, v); }, 2},
        {"tidal/growl", [](Rng& r, int v) { return Growl(r, v); }, 2},
        {"tidal/neigh", [](Rng& r, int v) { return Neigh(r, v); }, 2},
        {"tidal/tentacle_rise", [](Rng& r, int v) { return TentacleRise(r, v); }, 3},
        {"tidal/tentacle_slam", [](Rng& r, int v) { return TentacleSlam(r, v); }, 3},
        {"tidal/grasp", [](Rng& r, int v) { return Grasp(r, v); }, 1},
        {"tidal/spear_form", [](Rng& r, int v) { return SpearForm(r, v); }, 1},
        {"tidal/spear_throw", [](Rng& r, int v) { return SpearThrow(r, v); }, 2},
        {"tidal/rush", [](Rng& r, int v) { return Rush(r, v); }, 2},
        {"tidal/kick", [](Rng& r, int v) { return Kick(r, v); }, 2},
        {"tidal/breaker_leap", [](Rng& r, int v) { return BreakerLeap(r, v); }, 1},
        {"tidal/breaker_impact", [](Rng& r, int v) { return BreakerImpact(r, v); }, 1},
        {"tidal/breaker_wall", [](Rng& r, int v) { return BreakerWall(r, v); }, 1},
        {"tidal/geyser", [](Rng& r, int v) { return Geyser(r, v); }, 3},
        {"tidal/spray_rain", [](Rng& r, int v) { return SprayRain(r, v); }, 1},
        {"tidal/column", [](Rng& r, int v) { return Column(r, v); }, 1},
        {"tidal/gather", [](Rng& r, int v) { return Gather(r, v); }, 1},
        {"tidal/evolve", [](Rng& r, int v) { return Evolve(r, v); }, 1},
    };
}

}  // namespace elymon
