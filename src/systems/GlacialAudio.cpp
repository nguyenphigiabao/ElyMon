#include "systems/MythicAudio.h"

#include "systems/SfxSynth.h"

// Mythical Pets, GLACIAL batch (2026-12-10): original layered synthesis for the Yeti, the Glacial Qilin and the
// Frost Wyrm ("glacial/*", pets/GlacialPets.cpp plays them through EffectsSystem). Owner brief: cold and violent - whistling
// wind, a roaring blizzard, shifting glaciers, cracking ice and deep heavy impacts, not only ice breaking. Each
// sound stacks a deep body (sub sweeps, glacier groan), a texture (wind, snow hiss, crystal grains) and a
// transient (crack, snap, whoosh). Files in assets/audio/sfx/glacial/<name>.wav|ogg replace any recipe.
// Untested by ear.
namespace elymon {

using namespace sfx;

namespace {

float Pitch(int v) { return v == 0 ? 1.0f : (v == 1 ? 0.92f : 1.08f); }

// --- shared layers -------------------------------------------------------------------------
// Wind: a band of noise whose centre sweeps, plus a thin whistle riding on top.
void Wind(Buffer& b, Rng& rng, float start, float length, float volume, float from, float to, float whistle = 0.35f) {
    Noise(b, rng, start, length, volume, {length * 0.3f, length * 0.3f, length * 0.35f}, Filter::BandPass, from, to, 1.4f);
    Noise(b, rng, start, length, volume * whistle, {length * 0.35f, length * 0.2f, length * 0.35f}, Filter::BandPass, from * 2.2f,
          to * 2.6f, 7.0f);  // the whistle (narrow, ringing)
    Tremolo(b, start, length, 2.3f, 0.35f);   // gusting
}

// Blizzard: wide hissing snow over a low roar of wind.
void Blizzard(Buffer& b, Rng& rng, float start, float length, float volume) {
    Noise(b, rng, start, length, volume * 0.8f, {length * 0.2f, length * 0.4f, length * 0.35f}, Filter::LowPass, 420.0f, 260.0f, 0.9f);
    Noise(b, rng, start, length, volume * 0.5f, {length * 0.2f, length * 0.4f, length * 0.35f}, Filter::HighPass, 3800.0f, 2600.0f, 0.7f);
    Wind(b, rng, start, length, volume * 0.6f, 500.0f, 900.0f, 0.4f);
    Crackle(b, rng, start, length, 60.0f, volume * 0.12f, 0.004f, 6000.0f, 0.5f);  // ice grains on the wind
}

// A glacier shifting: a slow groaning saw bending down, low-passed rumble, creaks.
void Groan(Buffer& b, Rng& rng, float start, float length, float volume, float f0) {
    Tone(b, start, length, f0, f0 * 0.78f, volume, {length * 0.25f, length * 0.4f, length * 0.3f}, Wave::Saw, 3.5f, 0.05f);
    Noise(b, rng, start, length, volume * 0.6f, {length * 0.2f, length * 0.4f, length * 0.35f}, Filter::LowPass, 180.0f, 90.0f, 1.0f);
    Crackle(b, rng, start + length * 0.2f, length * 0.7f, 8.0f, volume * 0.3f, 0.02f, 700.0f, 0.5f);
}

// A deep impact: sub thump, low body, a snap on top.
void Boom(Buffer& b, Rng& rng, float start, float volume, float size) {
    Tone(b, start, 0.55f * size, 86.0f, 26.0f, volume, {0.002f, 0.04f, 0.24f * size}, Wave::Sine);
    Tone(b, start, 0.2f, 170.0f, 55.0f, volume * 0.4f, {0.001f, 0.01f, 0.06f}, Wave::Triangle);
    Noise(b, rng, start, 0.6f * size, volume * 0.7f, {0.002f, 0.04f, 0.25f * size}, Filter::LowPass, 1500.0f, 110.0f, 1.0f);
}

// Ice cracking: a hard high snap + a bright crackle run + a short glassy ring.
void Crack(Buffer& b, Rng& rng, float start, float volume, float bright = 1.0f) {
    Noise(b, rng, start, 0.05f, volume, {0.0005f, 0.004f, 0.018f}, Filter::HighPass, 3200.0f * bright, 1800.0f, 0.9f);
    Crackle(b, rng, start, 0.22f, 120.0f, volume * 0.55f, 0.004f, 4200.0f * bright, 0.6f);
    Tone(b, start, 0.25f, 2600.0f * bright, 2350.0f * bright, volume * 0.12f, {0.001f, 0.0f, 0.07f}, Wave::Sine);
}

// Shards falling and skittering on hard ground.
void Tinkle(Buffer& b, Rng& rng, float start, float length, float volume) {
    Crackle(b, rng, start, length, 40.0f, volume, 0.006f, 5200.0f, 0.5f);
    Crackle(b, rng, start + 0.05f, length, 18.0f, volume * 0.7f, 0.012f, 2600.0f, 0.4f);
}

// Crystal resonance: a few detuned high sines ringing out together (the Qilin).
void Ring(Buffer& b, float start, float length, float volume, float f0) {
    const float notes[] = {1.0f, 1.498f, 2.013f, 2.996f};
    for (int i = 0; i < 4; ++i) {
        Tone(b, start + 0.008f * static_cast<float>(i), length, f0 * notes[i], f0 * notes[i] * 0.995f, volume / (1.0f + i * 0.6f),
             {0.004f, 0.02f, length * 0.4f}, Wave::Sine, 5.0f, 0.003f);
    }
}

void Growl(Buffer& b, Rng& rng, float start, float length, float f0, float volume) {
    Tone(b, start, length, f0, f0 * 0.8f, volume, {0.05f, length * 0.5f, length * 0.3f}, Wave::Saw, 9.0f, 0.06f);
    Tone(b, start, length, f0 * 2.03f, f0 * 1.65f, volume * 0.35f, {0.05f, length * 0.4f, length * 0.3f}, Wave::Square, 6.0f, 0.05f);
    Noise(b, rng, start, length, volume * 0.55f, {0.05f, length * 0.5f, length * 0.3f}, Filter::BandPass, f0 * 7.0f, f0 * 4.0f, 2.0f);
    Tremolo(b, start, length, 21.0f, 0.45f);  // throat rattle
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

// --- sounds --------------------------------------------------------------------------------
Buffer Aura(Rng& rng, int) {  // the loop: howling wind, a hiss of snow, a far glacier creak
    Buffer b = Make(3.4f);
    Wind(b, rng, 0.0f, 3.4f, 0.5f, 380.0f, 640.0f, 0.3f);
    Noise(b, rng, 0.0f, 3.4f, 0.18f, {0.2f, 3.0f, 0.2f}, Filter::HighPass, 3600.0f, 3000.0f, 0.6f);
    Crackle(b, rng, 1.2f, 1.4f, 4.0f, 0.12f, 0.02f, 800.0f, 0.5f);
    LowPass(b, 5200.0f);
    return Loop(b, 0.45f, 0.5f);
}

Buffer StormLoop(Rng& rng, int) {  // a blizzard raging over an area (zones)
    Buffer b = Make(3.0f);
    Blizzard(b, rng, 0.0f, 3.0f, 0.7f);
    return Loop(b, 0.4f, 0.55f);
}

Buffer FrostLoop(Rng& rng, int) {  // frozen ground creaking and ticking (small zones)
    Buffer b = Make(2.4f);
    Noise(b, rng, 0.0f, 2.4f, 0.25f, {0.2f, 2.0f, 0.2f}, Filter::BandPass, 900.0f, 1400.0f, 1.2f);
    Crackle(b, rng, 0.0f, 2.4f, 10.0f, 0.3f, 0.008f, 3600.0f, 0.6f);
    Crackle(b, rng, 0.3f, 1.8f, 3.0f, 0.25f, 0.03f, 500.0f, 0.4f);
    return Loop(b, 0.35f, 0.45f);
}

Buffer Step(Rng& rng, int v) {  // a heavy foot crunching packed snow and ice
    Buffer b = Make(0.34f);
    Tone(b, 0.0f, 0.2f, 66.0f * Pitch(v), 38.0f, 0.7f, {0.002f, 0.02f, 0.07f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.16f, 0.45f, {0.004f, 0.03f, 0.05f}, Filter::BandPass, 1800.0f, 900.0f, 0.8f);  // crunch
    Crackle(b, rng, 0.01f, 0.12f, 70.0f, 0.2f, 0.005f, 3400.0f, 0.5f);
    return Done(b, 0.5f, 0.06f);
}

Buffer Punch(Rng& rng, int v) {  // Yeti fist: a heavy blow, ice splintering
    Buffer b = Make(0.5f);
    Boom(b, rng, 0.0f, 0.75f, 0.6f * Pitch(v));
    Crack(b, rng, 0.01f, 0.55f, 0.9f);
    Tinkle(b, rng, 0.06f, 0.3f, 0.2f);
    return Done(b, 0.65f, 0.12f);
}

Buffer FistHit(Rng& rng, int v) {
    Buffer b = Make(0.4f);
    Tone(b, 0.0f, 0.2f, 140.0f * Pitch(v), 60.0f, 0.5f, {0.002f, 0.02f, 0.06f}, Wave::Sine);
    Crack(b, rng, 0.0f, 0.5f, 0.8f);
    return Done(b, 0.55f, 0.1f);
}

Buffer ShardHit(Rng& rng, int v) {  // rime shards splintering
    Buffer b = Make(0.35f);
    Crack(b, rng, 0.0f, 0.6f, 1.15f * Pitch(v));
    Tinkle(b, rng, 0.03f, 0.25f, 0.25f);
    return Done(b, 0.5f, 0.1f);
}

Buffer OrbHit(Rng& rng, int v) {  // a frost orb bursting into cold
    Buffer b = Make(0.55f);
    Tone(b, 0.0f, 0.25f, 180.0f * Pitch(v), 70.0f, 0.45f, {0.002f, 0.02f, 0.08f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.45f, 0.55f, {0.003f, 0.05f, 0.15f}, Filter::BandPass, 2600.0f, 900.0f, 1.0f);
    Crackle(b, rng, 0.03f, 0.3f, 50.0f, 0.25f, 0.005f, 4800.0f, 0.5f);
    return Done(b, 0.55f, 0.15f);
}

Buffer BoltShot(Rng& rng, int v) {  // Qilin: a hiss of rime and a short crystal ping
    Buffer b = Make(0.3f);
    Noise(b, rng, 0.0f, 0.2f, 0.5f, {0.002f, 0.02f, 0.06f}, Filter::BandPass, 4200.0f * Pitch(v), 2400.0f, 1.2f);
    Ring(b, 0.0f, 0.22f, 0.2f, 1320.0f * Pitch(v));
    return Done(b, 0.45f, 0.08f);
}

Buffer OrbShot(Rng& rng, int v) {  // Wyrm: a cold exhale behind the orb
    Buffer b = Make(0.42f);
    Noise(b, rng, 0.0f, 0.35f, 0.6f, {0.02f, 0.06f, 0.12f}, Filter::BandPass, 900.0f * Pitch(v), 2400.0f, 1.0f);
    Tone(b, 0.0f, 0.3f, 120.0f, 80.0f, 0.3f, {0.01f, 0.05f, 0.1f}, Wave::Triangle);
    return Done(b, 0.5f, 0.1f);
}

Buffer LanceForm(Rng& rng, int) {  // ice forming on the horn: crystals growing, rising resonance
    Buffer b = Make(0.6f);
    Crackle(b, rng, 0.0f, 0.4f, 90.0f, 0.4f, 0.004f, 5200.0f, 0.5f);
    for (int i = 0; i < 3; ++i) Tone(b, 0.04f * static_cast<float>(i), 0.45f, 880.0f + 220.0f * i, 1500.0f + 300.0f * i, 0.13f,
                                     {0.02f, 0.2f, 0.15f}, Wave::Sine, 6.0f, 0.004f);
    return Done(b, 0.5f, 0.12f);
}

Buffer LanceThrow(Rng& rng, int v) {  // a powerful piercing whoosh tearing through cold air
    Buffer b = Make(0.6f);
    Noise(b, rng, 0.0f, 0.45f, 0.8f, {0.01f, 0.05f, 0.18f}, Filter::BandPass, 5200.0f * Pitch(v), 1400.0f, 2.2f);
    Tone(b, 0.0f, 0.3f, 1900.0f, 700.0f, 0.2f, {0.002f, 0.05f, 0.1f}, Wave::Saw);
    Tone(b, 0.0f, 0.3f, 110.0f, 60.0f, 0.4f, {0.004f, 0.04f, 0.1f}, Wave::Sine);  // the shove of the throw
    return Done(b, 0.7f, 0.15f);
}

Buffer GroundCrack(Rng& rng, int v) {  // the ground splitting along a line
    Buffer b = Make(0.7f);
    Groan(b, rng, 0.0f, 0.5f, 0.4f, 70.0f * Pitch(v));
    Crack(b, rng, 0.05f, 0.6f, 0.7f);
    Crack(b, rng, 0.2f, 0.4f, 0.8f);
    return Done(b, 0.6f, 0.15f);
}

Buffer Pillar(Rng& rng, int v) {  // a glacier column heaving up: deep thrust, grinding, crack at the top
    Buffer b = Make(0.9f);
    Tone(b, 0.0f, 0.4f, 60.0f * Pitch(v), 96.0f, 0.5f, {0.01f, 0.1f, 0.15f}, Wave::Saw, 5.0f, 0.04f);
    Noise(b, rng, 0.0f, 0.4f, 0.5f, {0.02f, 0.15f, 0.15f}, Filter::LowPass, 300.0f, 900.0f, 1.0f);  // grinding up
    Boom(b, rng, 0.08f, 0.5f, 0.7f);
    Crack(b, rng, 0.25f, 0.5f, 0.9f);
    Tinkle(b, rng, 0.3f, 0.4f, 0.18f);
    return Done(b, 0.65f, 0.2f);
}

Buffer BlockRise(Rng& rng, int v) {  // a giant ice block: heavier, slower
    Buffer b = Make(1.1f);
    Groan(b, rng, 0.0f, 0.5f, 0.5f, 52.0f * Pitch(v));
    Boom(b, rng, 0.12f, 0.8f, 1.0f);
    Crack(b, rng, 0.15f, 0.45f, 0.75f);
    Tinkle(b, rng, 0.2f, 0.5f, 0.2f);
    return Done(b, 0.75f, 0.25f);
}

Buffer Shatter(Rng& rng, int v) {  // ice tomb / ice exploding: a heavy break, a cascade of shards
    Buffer b = Make(0.9f);
    Boom(b, rng, 0.0f, 0.55f, 0.7f);
    Crack(b, rng, 0.0f, 0.9f, 1.0f * Pitch(v));
    Crack(b, rng, 0.04f, 0.6f, 1.2f * Pitch(v));
    Tinkle(b, rng, 0.06f, 0.6f, 0.35f);
    Noise(b, rng, 0.0f, 0.4f, 0.3f, {0.002f, 0.05f, 0.15f}, Filter::HighPass, 5000.0f, 3000.0f, 0.7f);
    return Done(b, 0.8f, 0.25f);
}

Buffer FreezeOn(Rng& rng, int v) {  // ice closing over a body: a rushing creak, a deep lock
    Buffer b = Make(0.7f);
    Crackle(b, rng, 0.0f, 0.4f, 140.0f, 0.4f, 0.004f, 4600.0f * Pitch(v), 0.6f);
    Noise(b, rng, 0.0f, 0.4f, 0.35f, {0.1f, 0.1f, 0.15f}, Filter::BandPass, 1200.0f, 3400.0f, 1.5f);
    Tone(b, 0.32f, 0.3f, 90.0f, 50.0f, 0.5f, {0.002f, 0.03f, 0.1f}, Wave::Sine);
    Crack(b, rng, 0.32f, 0.4f, 0.7f);
    return Done(b, 0.6f, 0.12f);
}

// Ice meeting lava (owner 2026-12-20): a violent burst of steam, frying crackle, popping lava bubbles under a low
// boiling roar, then the hiss fading as the steam rises.
Buffer LavaSizzle(Rng& rng, int v) {
    const float p = Pitch(v);
    Buffer b = Make(1.3f);
    Noise(b, rng, 0.0f, 1.25f, 0.7f, {0.01f, 0.35f, 0.8f}, Filter::HighPass, 3000.0f * p, 1800.0f * p, 0.8f);  // steam hiss
    Noise(b, rng, 0.0f, 1.0f, 0.45f, {0.01f, 0.2f, 0.7f}, Filter::BandPass, 1600.0f * p, 900.0f * p, 1.1f);    // rushing body
    Crackle(b, rng, 0.0f, 1.1f, 160.0f, 0.4f, 0.004f, 5200.0f * p, 0.6f);                                     // frying
    Crackle(b, rng, 0.05f, 0.9f, 40.0f, 0.3f, 0.01f, 2200.0f * p, 0.5f);
    Bubbles(b, rng, 0.05f, 0.9f, 18.0f, 0.3f, 90.0f, 320.0f);                                                 // lava pops
    Noise(b, rng, 0.0f, 0.9f, 0.4f, {0.02f, 0.3f, 0.5f}, Filter::LowPass, 260.0f, 140.0f, 1.0f);              // boiling roar
    Crack(b, rng, 0.0f, 0.3f, 0.8f);                                                                          // the ice cracks
    Tremolo(b, 0.0f, 1.2f, 11.0f, 0.25f);
    return Done(b, 0.62f, 0.35f);
}

Buffer SpearImpact(Rng& rng, int v) {  // an ice spear from the sky hitting the ground
    Buffer b = Make(0.6f);
    Noise(b, rng, 0.0f, 0.12f, 0.4f, {0.04f, 0.02f, 0.03f}, Filter::BandPass, 2400.0f, 5000.0f, 2.0f);  // incoming whistle
    Boom(b, rng, 0.1f, 0.6f, 0.6f * Pitch(v));
    Crack(b, rng, 0.1f, 0.55f, 1.0f);
    return Done(b, 0.6f, 0.15f);
}

Buffer YetiRoar(Rng& rng, int v) {  // a deep beast roar with storm wind in it
    Buffer b = Make(1.4f);
    Growl(b, rng, 0.0f, 1.1f, 62.0f * Pitch(v), 0.7f);
    Noise(b, rng, 0.05f, 1.1f, 0.5f, {0.08f, 0.6f, 0.3f}, Filter::BandPass, 500.0f, 260.0f, 1.2f);  // breath
    Wind(b, rng, 0.2f, 1.1f, 0.3f, 600.0f, 1000.0f, 0.5f);
    return Done(b, 0.85f, 0.35f, 4200.0f);
}

Buffer DragonRoar(Rng& rng, int v) {  // an ancient dragon: low roar + a cold screech overtone
    Buffer b = Make(1.5f);
    Growl(b, rng, 0.0f, 1.2f, 84.0f * Pitch(v), 0.65f);
    Noise(b, rng, 0.1f, 0.9f, 0.3f, {0.2f, 0.3f, 0.3f}, Filter::BandPass, 1400.0f, 900.0f, 3.0f);  // screech
    Tone(b, 0.1f, 0.9f, 640.0f, 420.0f, 0.12f, {0.15f, 0.3f, 0.3f}, Wave::Saw, 7.0f, 0.03f);
    Wind(b, rng, 0.3f, 1.1f, 0.25f, 400.0f, 800.0f, 0.4f);
    return Done(b, 0.85f, 0.4f, 4800.0f);
}

Buffer Breath(Rng& rng, int) {  // the freezing breath: a roaring jet of cold, crackling frost
    Buffer b = Make(1.1f);
    Noise(b, rng, 0.0f, 0.95f, 0.8f, {0.05f, 0.5f, 0.3f}, Filter::BandPass, 700.0f, 2400.0f, 0.9f);
    Noise(b, rng, 0.0f, 0.95f, 0.4f, {0.05f, 0.5f, 0.3f}, Filter::LowPass, 260.0f, 160.0f, 1.0f);
    Crackle(b, rng, 0.1f, 0.9f, 90.0f, 0.3f, 0.004f, 5000.0f, 0.6f);
    return Done(b, 0.75f, 0.25f);
}

Buffer WingBeat(Rng& rng, int v) {  // a huge wing coming down: a deep whump of air
    Buffer b = Make(0.6f);
    Noise(b, rng, 0.0f, 0.4f, 0.9f, {0.08f, 0.06f, 0.15f}, Filter::LowPass, 520.0f * Pitch(v), 160.0f, 1.0f);
    Tone(b, 0.06f, 0.3f, 72.0f, 40.0f, 0.5f, {0.01f, 0.05f, 0.1f}, Wave::Sine);
    return Done(b, 0.6f, 0.12f);
}

Buffer Gust(Rng& rng, int v) {  // a blast of storm wind full of ice
    Buffer b = Make(0.9f);
    Wind(b, rng, 0.0f, 0.85f, 0.8f, 700.0f * Pitch(v), 300.0f, 0.5f);
    Crackle(b, rng, 0.05f, 0.7f, 80.0f, 0.25f, 0.004f, 5200.0f, 0.5f);
    return Done(b, 0.7f, 0.25f);
}

Buffer BlizzardSound(Rng& rng, int v) {  // a roaring blizzard spinning up
    Buffer b = Make(1.6f);
    Blizzard(b, rng, 0.0f, 1.5f, 0.85f);
    Wind(b, rng, 0.0f, 1.4f, 0.4f, 500.0f * Pitch(v), 1300.0f, 0.6f);
    return Done(b, 0.75f, 0.45f);
}

Buffer BlizzardBig(Rng& rng, int) {
    Buffer b = Make(2.4f);
    Blizzard(b, rng, 0.0f, 2.3f, 0.9f);
    Groan(b, rng, 0.0f, 1.4f, 0.35f, 46.0f);
    Wind(b, rng, 0.2f, 2.0f, 0.4f, 380.0f, 1100.0f, 0.7f);
    return Done(b, 0.85f, 0.6f);
}

Buffer Smash(Rng& rng, int v) {  // Frozen Smash: the arm drives the ground apart
    Buffer b = Make(1.1f);
    Boom(b, rng, 0.0f, 1.0f, 1.2f * Pitch(v));
    Crack(b, rng, 0.0f, 0.8f, 0.8f);
    Crack(b, rng, 0.06f, 0.5f, 1.0f);
    Tinkle(b, rng, 0.1f, 0.7f, 0.3f);
    Groan(b, rng, 0.2f, 0.6f, 0.25f, 58.0f);
    return Done(b, 0.85f, 0.3f);
}

Buffer Cataclysm(Rng& rng, int) {  // Glacial Cataclysm: the fist, the earth splitting, a glacier breaking loose
    Buffer b = Make(2.2f);
    Boom(b, rng, 0.0f, 1.0f, 2.0f);
    Crack(b, rng, 0.0f, 0.9f, 0.7f);
    Groan(b, rng, 0.1f, 1.6f, 0.6f, 40.0f);
    Tinkle(b, rng, 0.2f, 1.4f, 0.3f);
    return Done(b, 0.9f, 0.5f);
}

Buffer WinterCast(Rng& rng, int) {  // Eternal Winter: a crystal chord rising into the storm
    Buffer b = Make(2.0f);
    Ring(b, 0.0f, 1.5f, 0.3f, 660.0f);
    Ring(b, 0.3f, 1.3f, 0.22f, 990.0f);
    Blizzard(b, rng, 0.2f, 1.7f, 0.6f);
    Tone(b, 0.0f, 1.4f, 55.0f, 80.0f, 0.35f, {0.4f, 0.5f, 0.4f}, Wave::Saw, 3.0f, 0.04f);
    return Done(b, 0.8f, 0.5f, 6000.0f);
}

Buffer Beam(Rng& rng, int) {  // Absolute Zero: a column of cold driving down - a rising whine, a deep strike
    Buffer b = Make(1.6f);
    Tone(b, 0.0f, 0.5f, 400.0f, 1800.0f, 0.25f, {0.3f, 0.1f, 0.1f}, Wave::Saw, 9.0f, 0.03f);
    Noise(b, rng, 0.0f, 0.5f, 0.4f, {0.3f, 0.1f, 0.1f}, Filter::BandPass, 800.0f, 4000.0f, 2.0f);
    Boom(b, rng, 0.45f, 1.0f, 1.8f);
    Crack(b, rng, 0.45f, 0.8f, 0.8f);
    Noise(b, rng, 0.45f, 1.0f, 0.4f, {0.01f, 0.3f, 0.4f}, Filter::HighPass, 4400.0f, 2400.0f, 0.8f);  // the cold hiss after
    return Done(b, 0.9f, 0.45f);
}

Buffer FreezeWave(Rng& rng, int v) {  // the whole area freezing at once: a rushing crackle, a lock
    Buffer b = Make(1.2f);
    Crackle(b, rng, 0.0f, 0.8f, 180.0f, 0.5f, 0.004f, 4400.0f * Pitch(v), 0.6f);
    Noise(b, rng, 0.0f, 0.8f, 0.5f, {0.05f, 0.3f, 0.3f}, Filter::BandPass, 3000.0f, 900.0f, 1.0f);
    Groan(b, rng, 0.1f, 0.9f, 0.4f, 50.0f);
    return Done(b, 0.8f, 0.35f);
}

Buffer CrystalRise(Rng& rng, int v) {  // crystals growing out of the ground round the target
    Buffer b = Make(0.6f);
    Crackle(b, rng, 0.0f, 0.4f, 110.0f, 0.4f, 0.004f, 4600.0f, 0.5f);
    Ring(b, 0.05f, 0.45f, 0.22f, 1046.0f * Pitch(v));
    return Done(b, 0.5f, 0.12f);
}

Buffer Prison(Rng& rng, int v) {  // the crystals slam shut: a heavy crack and a ringing chord
    Buffer b = Make(1.0f);
    Boom(b, rng, 0.0f, 0.55f, 0.6f);
    Crack(b, rng, 0.0f, 0.75f, 1.0f * Pitch(v));
    Ring(b, 0.0f, 0.8f, 0.25f, 523.0f * Pitch(v));
    return Done(b, 0.7f, 0.3f);
}

Buffer Dash(Rng& rng, int v) {  // Glacial Dash: a sharp cold whoosh, hooves on ice
    Buffer b = Make(0.5f);
    Noise(b, rng, 0.0f, 0.4f, 0.8f, {0.02f, 0.06f, 0.14f}, Filter::BandPass, 1200.0f * Pitch(v), 4200.0f, 1.4f);
    Crack(b, rng, 0.0f, 0.35f, 1.1f);
    return Done(b, 0.6f, 0.12f);
}

Buffer Slash(Rng& rng, int v) {  // an edge of ice cutting through
    Buffer b = Make(0.35f);
    Noise(b, rng, 0.0f, 0.2f, 0.7f, {0.002f, 0.02f, 0.06f}, Filter::BandPass, 4800.0f * Pitch(v), 2200.0f, 1.8f);
    Crack(b, rng, 0.02f, 0.4f, 1.2f);
    return Done(b, 0.55f, 0.08f);
}

Buffer Avalanche(Rng& rng, int v) {  // the roll begins: a snow-slide roar and rumble
    Buffer b = Make(1.2f);
    Noise(b, rng, 0.0f, 1.1f, 0.8f, {0.15f, 0.5f, 0.4f}, Filter::LowPass, 240.0f * Pitch(v), 600.0f, 1.0f);
    Noise(b, rng, 0.0f, 1.1f, 0.4f, {0.15f, 0.5f, 0.4f}, Filter::BandPass, 1600.0f, 2600.0f, 0.8f);  // snow hiss
    Tone(b, 0.0f, 1.0f, 48.0f, 40.0f, 0.4f, {0.1f, 0.6f, 0.3f}, Wave::Sine, 6.0f, 0.06f);
    return Done(b, 0.75f, 0.3f);
}

Buffer AvalancheHit(Rng& rng, int v) {  // the avalanche bursts
    Buffer b = Make(1.2f);
    Boom(b, rng, 0.0f, 1.0f, 1.4f * Pitch(v));
    Noise(b, rng, 0.0f, 0.9f, 0.6f, {0.003f, 0.2f, 0.4f}, Filter::BandPass, 2000.0f, 700.0f, 0.8f);  // snow blast
    Crack(b, rng, 0.03f, 0.6f, 0.8f);
    Tinkle(b, rng, 0.1f, 0.6f, 0.25f);
    return Done(b, 0.85f, 0.3f);
}

Buffer Gather(Rng& rng, int) {  // an Ultimate wind-up: cold pressure building, wind sucked in
    Buffer b = Make(1.0f);
    Tone(b, 0.0f, 0.95f, 50.0f, 90.0f, 0.5f, {0.5f, 0.3f, 0.1f}, Wave::Saw, 4.0f, 0.04f);
    Wind(b, rng, 0.0f, 0.95f, 0.5f, 300.0f, 1400.0f, 0.6f);
    return Done(b, 0.7f, 0.1f);
}

Buffer Evolve(Rng& rng, int) {  // Lv 40 evolution: a storm building, a glacier breaking, a cold chord
    Buffer b = Make(3.2f);
    Wind(b, rng, 0.0f, 1.3f, 0.6f, 300.0f, 1500.0f, 0.6f);
    Tone(b, 0.0f, 1.2f, 40.0f, 120.0f, 0.45f, {0.6f, 0.5f, 0.1f}, Wave::Saw, 4.0f, 0.05f);
    Boom(b, rng, 1.2f, 1.0f, 2.2f);
    Crack(b, rng, 1.2f, 0.8f, 0.8f);
    Groan(b, rng, 1.25f, 1.6f, 0.5f, 44.0f);
    Ring(b, 1.25f, 1.8f, 0.25f, 523.0f);
    Tinkle(b, rng, 1.3f, 1.4f, 0.3f);
    return Done(b, 0.92f, 0.6f);
}

}  // namespace

std::vector<SkillSoundRecipe> GlacialSoundRecipes() {
    return {
        {"glacial/aura", [](Rng& r, int v) { return Aura(r, v); }, 1},
        {"glacial/storm_loop", [](Rng& r, int v) { return StormLoop(r, v); }, 1},
        {"glacial/frost_loop", [](Rng& r, int v) { return FrostLoop(r, v); }, 1},
        {"glacial/step", [](Rng& r, int v) { return Step(r, v); }, 3},
        {"glacial/punch", [](Rng& r, int v) { return Punch(r, v); }, 3},
        {"glacial/fist_hit", [](Rng& r, int v) { return FistHit(r, v); }, 2},
        {"glacial/shard_hit", [](Rng& r, int v) { return ShardHit(r, v); }, 3},
        {"glacial/orb_hit", [](Rng& r, int v) { return OrbHit(r, v); }, 2},
        {"glacial/bolt_shot", [](Rng& r, int v) { return BoltShot(r, v); }, 3},
        {"glacial/orb_shot", [](Rng& r, int v) { return OrbShot(r, v); }, 2},
        {"glacial/lance_form", [](Rng& r, int v) { return LanceForm(r, v); }, 1},
        {"glacial/lance_throw", [](Rng& r, int v) { return LanceThrow(r, v); }, 2},
        {"glacial/ground_crack", [](Rng& r, int v) { return GroundCrack(r, v); }, 2},
        {"glacial/pillar", [](Rng& r, int v) { return Pillar(r, v); }, 3},
        {"glacial/block_rise", [](Rng& r, int v) { return BlockRise(r, v); }, 3},
        {"glacial/shatter", [](Rng& r, int v) { return Shatter(r, v); }, 3},
        {"glacial/freeze_on", [](Rng& r, int v) { return FreezeOn(r, v); }, 2},
        {"glacial/lava_sizzle", [](Rng& r, int v) { return LavaSizzle(r, v); }, 3},
        {"glacial/spear_impact", [](Rng& r, int v) { return SpearImpact(r, v); }, 3},
        {"glacial/yeti_roar", [](Rng& r, int v) { return YetiRoar(r, v); }, 2},
        {"glacial/dragon_roar", [](Rng& r, int v) { return DragonRoar(r, v); }, 2},
        {"glacial/breath", [](Rng& r, int v) { return Breath(r, v); }, 1},
        {"glacial/wing_beat", [](Rng& r, int v) { return WingBeat(r, v); }, 2},
        {"glacial/gust", [](Rng& r, int v) { return Gust(r, v); }, 2},
        {"glacial/blizzard", [](Rng& r, int v) { return BlizzardSound(r, v); }, 2},
        {"glacial/blizzard_big", [](Rng& r, int v) { return BlizzardBig(r, v); }, 1},
        {"glacial/smash", [](Rng& r, int v) { return Smash(r, v); }, 2},
        {"glacial/cataclysm", [](Rng& r, int v) { return Cataclysm(r, v); }, 1},
        {"glacial/winter_cast", [](Rng& r, int v) { return WinterCast(r, v); }, 1},
        {"glacial/beam", [](Rng& r, int v) { return Beam(r, v); }, 1},
        {"glacial/freeze_wave", [](Rng& r, int v) { return FreezeWave(r, v); }, 2},
        {"glacial/crystal_rise", [](Rng& r, int v) { return CrystalRise(r, v); }, 2},
        {"glacial/prison", [](Rng& r, int v) { return Prison(r, v); }, 2},
        {"glacial/dash", [](Rng& r, int v) { return Dash(r, v); }, 2},
        {"glacial/slash", [](Rng& r, int v) { return Slash(r, v); }, 3},
        {"glacial/avalanche", [](Rng& r, int v) { return Avalanche(r, v); }, 2},
        {"glacial/avalanche_hit", [](Rng& r, int v) { return AvalancheHit(r, v); }, 2},
        {"glacial/gather", [](Rng& r, int v) { return Gather(r, v); }, 1},
        {"glacial/evolve", [](Rng& r, int v) { return Evolve(r, v); }, 1},
    };
}

}  // namespace elymon
