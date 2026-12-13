#include "systems/MythicAudio.h"

#include "systems/AudioSystem.h"
#include "systems/SfxHeavy.h"
#include "systems/SfxSynth.h"

// Mythical Pets, MAGMA batch (2026-12-09): original layered synthesis for Phoenix, Magma Chimera and
// Cerberus ("mythic/*", MythicVfx plays them through EffectsSystem). Each sound is built from layers:
// a deep body (sub sine sweeps, low-passed rumble), a texture (magma bubbling, rock crackle, fire roar)
// and a transient (crack, snap, whoosh). Cinematic but kept short; the mixer limits the sum. Files in
// assets/audio/sfx/mythic/<name>.wav|ogg replace any recipe. Untested by ear.
// 2026-12-11 (owner): every skill should sound like a volcano erupting. The shared Boom is now a volcanic
// blast (systems/SfxHeavy): a deep ground-shaking boom and a second burst a beat later, the roaring jet of
// gas and ash it throws up, rocks raining back down; lava glugs under the magma; the bright crackle (sparks
// at 1.5-3 kHz) is taken down to dull spitting so nothing reads as a fizz.
namespace elymon {

using namespace sfx;

namespace {

float Pitch(int v) { return v == 0 ? 1.0f : (v == 1 ? 0.92f : 1.07f); }

// --- shared layers -------------------------------------------------------------------------
namespace hv = sfx::heavy;

// The ground groaning: a low rolling rumble with deep thumps inside it.
void Rumble(Buffer& b, Rng& rng, float start, float length, float volume) {
    hv::Rumble(b, rng, start, length, volume, 45.0f, 240.0f, 0.3f, true);
    Tone(b, start, length, 46.0f, 34.0f, volume * 0.4f, {length * 0.2f, length * 0.4f, length * 0.4f}, Wave::Sine, 3.0f, 0.04f);
}

// A volcanic blast: the "BÙM" that shakes the ground (a deep boom and a second burst a beat later), the roaring
// jet of gas and ash thrown up, and rocks raining back down. `size` 1 = a big one.
void Boom(Buffer& b, Rng& rng, float start, float volume, float size) {
    hv::Boom(b, rng, start, volume, size, 0.82f, 0.4f);
    hv::Boom(b, rng, start + 0.07f * size + 0.02f, volume * 0.55f, size * 0.6f, 0.95f, 0.3f);
    hv::Roar(b, rng, start + 0.02f, 0.5f + 0.7f * size, volume * 0.45f, 70.0f, 650.0f, 0.03f);
    hv::Rocks(b, rng, start + 0.12f, 0.3f + 0.6f * size, 14.0f, volume * 0.3f);
}

void Debris(Buffer& b, Rng& rng, float start, float length, float volume) { hv::Rocks(b, rng, start, length, 22.0f, volume * 0.8f); }

void Magma(Buffer& b, Rng& rng, float start, float length, float volume) {
    hv::Glugs(b, rng, start, length, 10.0f, volume * 0.8f, 55.0f, 130.0f);
    Bubbles(b, rng, start, length, 10.0f, volume * 0.6f, 70.0f, 240.0f);
    Noise(b, rng, start, length, volume * 0.35f, {0.05f, length * 0.6f, length * 0.3f}, Filter::LowPass, 420.0f, 260.0f, 1.1f);
    Crackle(b, rng, start, length, 12.0f, volume * 0.18f, 0.01f, 1100.0f, 0.5f);  // dull spitting
}

void FireRoar(Buffer& b, Rng& rng, float start, float length, float volume, float from, float to) {
    Noise(b, rng, start, length, volume, {length * 0.2f, length * 0.3f, length * 0.4f}, Filter::BandPass,
          std::min(from, 1400.0f), std::min(to, 1400.0f), 1.0f);
    hv::Roar(b, rng, start, length, volume * 0.6f, 60.0f, 420.0f, length * 0.2f);  // the low roar of the flames
    Crackle(b, rng, start, length, 18.0f, volume * 0.18f, 0.008f, 1200.0f, 0.5f);
}

// Heavy recipes end here: strip the sub-bass that eats the headroom, drive, take the fizz off, normalize.
Buffer Heavy(Buffer b, float peak, float fade) { return hv::Finish(b, peak, fade, 1.7f, 38.0f, 2400.0f); }

void Growl(Buffer& b, Rng& rng, float start, float length, float f0, float volume) {
    Tone(b, start, length, f0, f0 * 0.82f, volume, {0.04f, length * 0.5f, length * 0.3f}, Wave::Saw, 11.0f, 0.06f);
    Tone(b, start, length, f0 * 2.02f, f0 * 1.7f, volume * 0.35f, {0.05f, length * 0.4f, length * 0.3f}, Wave::Square, 7.0f, 0.05f);
    Noise(b, rng, start, length, volume * 0.5f, {0.05f, length * 0.5f, length * 0.3f}, Filter::BandPass, f0 * 6.0f, f0 * 4.0f, 2.2f);
    Tremolo(b, start, length, 23.0f, 0.45f);  // throat rattle
}

Buffer Done(Buffer b, float peak, float fade = 0.1f, float lowpass = 0.0f) {
    if (lowpass > 0.0f) LowPass(b, lowpass);
    FadeOut(b, fade);
    Normalize(b, peak);
    return b;
}

// --- sounds --------------------------------------------------------------------------------
Buffer Aura(Rng& rng, int) {  // the loop: magma bubbling under a deep molten rumble, a little crackle
    Buffer b = Make(3.2f);
    Bubbles(b, rng, 0.0f, 3.2f, 6.0f, 0.5f, 60.0f, 190.0f);
    Noise(b, rng, 0.0f, 3.2f, 0.45f, {0.2f, 2.8f, 0.2f}, Filter::LowPass, 140.0f, 110.0f, 0.8f);
    Crackle(b, rng, 0.0f, 3.2f, 7.0f, 0.18f, 0.01f, 1900.0f, 0.6f);
    LowPass(b, 2400.0f);
    MakeLoopable(b, 0.4f);
    Normalize(b, 0.5f);
    return b;
}

Buffer Boil(Rng& rng, int) {  // lava pools and zones (loop)
    Buffer b = Make(2.6f);
    Magma(b, rng, 0.0f, 2.6f, 0.6f);
    MakeLoopable(b, 0.35f);
    Normalize(b, 0.5f);
    return b;
}

Buffer Step(Rng& rng, int v) {  // heavy armoured footfall on stone
    Buffer b = Make(0.32f);
    Tone(b, 0.0f, 0.2f, 70.0f * Pitch(v), 40.0f, 0.7f, {0.002f, 0.02f, 0.07f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.12f, 0.35f, {0.002f, 0.01f, 0.05f}, Filter::LowPass, 900.0f, 200.0f, 0.9f);
    Crackle(b, rng, 0.01f, 0.1f, 50.0f, 0.15f, 0.008f, 2000.0f, 0.5f);
    return Done(b, 0.5f, 0.06f);
}

Buffer WingFlap(Rng& rng, int v) {  // a huge burning wing beat
    Buffer b = Make(0.55f);
    Noise(b, rng, 0.0f, 0.32f, 0.8f, {0.06f, 0.06f, 0.12f}, Filter::LowPass, 700.0f * Pitch(v), 220.0f, 1.0f);
    FireRoar(b, rng, 0.04f, 0.4f, 0.35f, 700.0f, 1800.0f);
    return Done(b, 0.55f, 0.12f);
}

Buffer FeatherShot(Rng& rng, int v) {
    Buffer b = Make(0.3f);
    FireRoar(b, rng, 0.0f, 0.22f, 0.6f, 700.0f * Pitch(v), 1300.0f);
    Tone(b, 0.0f, 0.12f, 520.0f, 260.0f, 0.2f, {0.002f, 0.01f, 0.05f}, Wave::Triangle);
    return Done(b, 0.45f, 0.08f);
}

Buffer FeatherHit(Rng& rng, int v) {
    Buffer b = Make(0.9f);
    Boom(b, rng, 0.0f, 0.9f, 0.45f * Pitch(v));
    Bubbles(b, rng, 0.05f, 0.25f, 30.0f, 0.25f, 120.0f, 380.0f);  // sizzle of lava
    return Heavy(b, 0.6f, 0.2f);
}

Buffer OrbCast(Rng& rng, int) {
    Buffer b = Make(0.9f);
    FireRoar(b, rng, 0.0f, 0.55f, 0.7f, 400.0f, 1600.0f);
    Tone(b, 0.0f, 0.5f, 90.0f, 140.0f, 0.4f, {0.02f, 0.2f, 0.15f}, Wave::Saw, 6.0f, 0.05f);
    Magma(b, rng, 0.0f, 0.5f, 0.35f);
    Rumble(b, rng, 0.0f, 0.6f, 0.6f);
    return Heavy(b, 0.68f, 0.15f);
}

Buffer OrbBurst(Rng& rng, int v) {  // Magma Orb explodes into a lava pool
    Buffer b = Make(1.3f);
    Boom(b, rng, 0.0f, 0.9f, 1.2f * Pitch(v));
    Debris(b, rng, 0.04f, 0.6f, 0.35f);
    Magma(b, rng, 0.2f, 1.0f, 0.4f);
    return Heavy(b, 0.85f, 0.3f);
}

Buffer Eruption(Rng& rng, int v) {  // a lava pillar bursting out of the ground
    Buffer b = Make(1.5f);
    Rumble(b, rng, 0.0f, 0.4f, 0.5f);
    Boom(b, rng, 0.12f, 0.9f, 0.8f * Pitch(v));
    Noise(b, rng, 0.12f, 0.6f, 0.6f, {0.01f, 0.1f, 0.25f}, Filter::BandPass, 300.0f * Pitch(v), 1200.0f, 0.9f);  // the gush
    Magma(b, rng, 0.2f, 0.8f, 0.45f);
    Debris(b, rng, 0.15f, 0.4f, 0.25f);
    return Heavy(b, 0.75f, 0.25f);
}

Buffer EruptionBig(Rng& rng, int v) {
    Buffer b = Make(1.8f);
    Rumble(b, rng, 0.0f, 0.6f, 0.7f);
    Boom(b, rng, 0.18f, 1.0f, 1.5f * Pitch(v));
    Noise(b, rng, 0.2f, 1.0f, 0.7f, {0.01f, 0.2f, 0.4f}, Filter::BandPass, 250.0f, 1600.0f, 0.9f);
    Debris(b, rng, 0.22f, 0.9f, 0.4f);
    Magma(b, rng, 0.5f, 1.2f, 0.4f);
    return Heavy(b, 0.9f, 0.4f);
}

Buffer Explosion(Rng& rng, int v) {
    Buffer b = Make(1.2f);
    Boom(b, rng, 0.0f, 1.0f, 1.2f * Pitch(v));
    Debris(b, rng, 0.03f, 0.6f, 0.4f);
    FireRoar(b, rng, 0.02f, 0.6f, 0.4f, 900.0f, 300.0f);
    return Heavy(b, 0.85f, 0.3f);
}

Buffer ExplosionBig(Rng& rng, int v) {  // deep magma explosion: long sub tail, rock rain
    Buffer b = Make(2.2f);
    Boom(b, rng, 0.0f, 1.0f, 2.0f * Pitch(v));
    Tone(b, 0.0f, 1.6f, 55.0f, 24.0f, 0.7f, {0.004f, 0.2f, 0.6f}, Wave::Sine);
    Debris(b, rng, 0.05f, 1.2f, 0.4f);
    FireRoar(b, rng, 0.03f, 1.1f, 0.45f, 1200.0f, 250.0f);
    Magma(b, rng, 0.6f, 1.4f, 0.3f);
    return Heavy(b, 0.92f, 0.5f);
}

Buffer RockCrack(Rng& rng, int v) {  // stone splitting, glowing seams opening
    Buffer b = Make(1.1f);
    Crackle(b, rng, 0.0f, 0.5f, 70.0f, 0.35f, 0.01f, 1100.0f * Pitch(v), 0.6f);
    Crackle(b, rng, 0.05f, 0.6f, 40.0f, 0.4f, 0.015f, 600.0f, 0.4f);
    Boom(b, rng, 0.0f, 0.7f, 0.55f);
    return Heavy(b, 0.72f, 0.25f);
}

Buffer RumbleSound(Rng& rng, int) {  // the ground groans (charges, volcano wind-up)
    Buffer b = Make(1.6f);
    Rumble(b, rng, 0.0f, 1.6f, 0.9f);
    Crackle(b, rng, 0.2f, 1.2f, 25.0f, 0.2f, 0.012f, 900.0f, 0.5f);
    return Heavy(b, 0.75f, 0.4f);
}

Buffer Pressure(Rng& rng, int) {  // Ultimate wind-up: pressure building inside the earth / the body
    Buffer b = Make(0.9f);
    Tone(b, 0.0f, 0.85f, 50.0f, 110.0f, 0.6f, {0.3f, 0.4f, 0.1f}, Wave::Saw, 5.0f, 0.06f);
    Noise(b, rng, 0.0f, 0.85f, 0.4f, {0.3f, 0.4f, 0.1f}, Filter::BandPass, 200.0f, 1100.0f, 1.3f);
    Rumble(b, rng, 0.0f, 0.85f, 0.8f);
    Magma(b, rng, 0.2f, 0.65f, 0.35f);
    return Heavy(b, 0.72f, 0.06f);
}

Buffer Bite(Rng& rng, int v) {  // stone jaws crunching shut
    Buffer b = Make(0.9f);
    Tone(b, 0.004f, 0.18f, 200.0f * Pitch(v), 70.0f, 0.6f, {0.002f, 0.02f, 0.07f}, Wave::Sine);
    Crackle(b, rng, 0.0f, 0.16f, 120.0f, 0.3f, 0.006f, 1100.0f, 0.5f);  // crunch
    Boom(b, rng, 0.02f, 0.8f, 0.45f);
    Bubbles(b, rng, 0.06f, 0.25f, 24.0f, 0.2f, 120.0f, 320.0f);  // magma in the wound
    return Heavy(b, 0.68f, 0.2f);
}

Buffer FangHit(Rng& rng, int v) {
    Buffer b = Make(0.8f);
    Boom(b, rng, 0.0f, 0.85f, 0.4f * Pitch(v));
    Bubbles(b, rng, 0.03f, 0.2f, 28.0f, 0.2f, 140.0f, 360.0f);
    return Heavy(b, 0.58f, 0.2f);
}

Buffer Lunge(Rng& rng, int v) {
    Buffer b = Make(0.35f);
    Noise(b, rng, 0.0f, 0.3f, 0.6f, {0.02f, 0.05f, 0.1f}, Filter::BandPass, 400.0f * Pitch(v), 1800.0f, 1.0f);
    Growl(b, rng, 0.0f, 0.28f, 95.0f, 0.4f);
    return Done(b, 0.55f, 0.08f);
}

Buffer Growl3(Rng& rng, int v) {  // three throats at once: deep, middle, snarling
    Buffer b = Make(1.0f);
    const float p = Pitch(v);
    Growl(b, rng, 0.0f, 0.85f, 62.0f * p, 0.55f);
    Growl(b, rng, 0.06f, 0.8f, 84.0f * p, 0.45f);
    Growl(b, rng, 0.12f, 0.7f, 118.0f * p, 0.35f);
    return Done(b, 0.75f, 0.25f, 3200.0f);
}

Buffer Roar3(Rng& rng, int v) {  // Hellfire Roar / Gates of Hell: three heads roar, fire and rumble under
    Buffer b = Make(1.7f);
    const float p = Pitch(v);
    Growl(b, rng, 0.0f, 1.3f, 58.0f * p, 0.6f);
    Growl(b, rng, 0.05f, 1.25f, 79.0f * p, 0.5f);
    Growl(b, rng, 0.1f, 1.15f, 112.0f * p, 0.4f);
    Noise(b, rng, 0.0f, 1.3f, 0.5f, {0.06f, 0.6f, 0.4f}, Filter::BandPass, 500.0f, 1400.0f, 1.4f);
    FireRoar(b, rng, 0.15f, 1.2f, 0.35f, 600.0f, 1500.0f);
    Rumble(b, rng, 0.1f, 1.4f, 0.45f);
    return Done(b, 0.88f, 0.4f, 3600.0f);
}

Buffer Hellgate(Rng& rng, int) {  // the earth tears open: a long low groan, splitting stone, distant fire
    Buffer b = Make(2.4f);
    Rumble(b, rng, 0.0f, 2.2f, 0.8f);
    Tone(b, 0.0f, 2.2f, 36.0f, 28.0f, 0.6f, {0.3f, 1.4f, 0.5f}, Wave::Saw, 2.0f, 0.04f);
    Crackle(b, rng, 0.1f, 1.8f, 50.0f, 0.35f, 0.014f, 800.0f, 0.6f);
    Boom(b, rng, 0.25f, 0.8f, 1.2f);  // the earth bursts open
    FireRoar(b, rng, 0.4f, 1.8f, 0.35f, 300.0f, 900.0f);
    return Heavy(b, 0.85f, 0.5f);
}

Buffer Charge(Rng& rng, int v) {  // Infernal Charge: claws dig in, a burst of speed
    Buffer b = Make(0.9f);
    Crackle(b, rng, 0.0f, 0.2f, 80.0f, 0.3f, 0.01f, 1000.0f, 0.5f);
    Noise(b, rng, 0.05f, 0.55f, 0.6f, {0.05f, 0.15f, 0.2f}, Filter::BandPass, 250.0f * Pitch(v), 1200.0f, 1.0f);
    Rumble(b, rng, 0.0f, 0.6f, 0.5f);
    Tone(b, 0.0f, 0.3f, 90.0f, 50.0f, 0.5f, {0.002f, 0.04f, 0.12f}, Wave::Sine);
    return Heavy(b, 0.7f, 0.15f);
}

Buffer ClawScrape(Rng& rng, int v) {
    Buffer b = Make(0.22f);
    Noise(b, rng, 0.0f, 0.16f, 0.45f, {0.002f, 0.04f, 0.05f}, Filter::BandPass, 1500.0f * Pitch(v), 1000.0f, 1.6f);
    Crackle(b, rng, 0.0f, 0.14f, 90.0f, 0.25f, 0.006f, 1100.0f, 0.4f);
    return Done(b, 0.4f, 0.06f);
}

Buffer ChargeHit(Rng& rng, int v) {
    Buffer b = Make(1.0f);
    Boom(b, rng, 0.0f, 0.7f, 0.6f * Pitch(v));
    Crackle(b, rng, 0.0f, 0.2f, 70.0f, 0.25f, 0.008f, 1000.0f, 0.5f);
    return Heavy(b, 0.65f, 0.12f);
}

Buffer Pounce(Rng& rng, int v) {  // Chimera springs: a grunt and stone pushing off
    Buffer b = Make(0.9f);
    Growl(b, rng, 0.0f, 0.4f, 70.0f * Pitch(v), 0.5f);
    Noise(b, rng, 0.0f, 0.45f, 0.6f, {0.03f, 0.1f, 0.15f}, Filter::BandPass, 300.0f, 1500.0f, 1.0f);
    Crackle(b, rng, 0.0f, 0.15f, 60.0f, 0.25f, 0.01f, 900.0f, 0.5f);
    hv::Boom(b, rng, 0.0f, 0.5f, 0.45f, 0.9f, 0.3f);  // stone heaving under the spring
    return Heavy(b, 0.65f, 0.12f);
}

Buffer Slam(Rng& rng, int v) {  // armour hits stone, magma shockwave
    Buffer b = Make(1.5f);
    Boom(b, rng, 0.0f, 1.0f, 1.6f * Pitch(v));
    Debris(b, rng, 0.0f, 0.8f, 0.45f);
    Tone(b, 0.0f, 0.08f, 300.0f, 120.0f, 0.3f, {0.001f, 0.01f, 0.04f}, Wave::Triangle);  // the plates clank
    Magma(b, rng, 0.3f, 1.0f, 0.3f);
    return Heavy(b, 0.9f, 0.35f);
}

Buffer Maul(Rng& rng, int v) {  // Chimera basic: the claws rake through stone
    Buffer b = Make(1.0f);
    Noise(b, rng, 0.0f, 0.18f, 0.45f, {0.004f, 0.03f, 0.08f}, Filter::BandPass, 1400.0f, 600.0f, 1.0f);
    Boom(b, rng, 0.02f, 0.85f, 0.5f * Pitch(v));
    Crackle(b, rng, 0.01f, 0.25f, 60.0f, 0.25f, 0.008f, 1000.0f, 0.5f);
    Bubbles(b, rng, 0.08f, 0.3f, 20.0f, 0.2f, 100.0f, 300.0f);
    return Heavy(b, 0.72f, 0.2f);
}

Buffer ClawHit(Rng& rng, int v) {
    Buffer b = Make(0.85f);
    Boom(b, rng, 0.0f, 0.9f, 0.45f * Pitch(v));
    Crackle(b, rng, 0.0f, 0.15f, 70.0f, 0.25f, 0.007f, 1000.0f, 0.5f);
    return Heavy(b, 0.6f, 0.2f);
}

Buffer GoatBleat(Rng& rng, int v) {  // the goat head: a demonic, distorted bleat over a growl
    Buffer b = Make(0.9f);
    Tone(b, 0.0f, 0.7f, 300.0f * Pitch(v), 230.0f, 0.5f, {0.02f, 0.4f, 0.2f}, Wave::Square, 9.5f, 0.09f);
    Tone(b, 0.0f, 0.7f, 150.0f * Pitch(v), 115.0f, 0.4f, {0.02f, 0.4f, 0.2f}, Wave::Saw, 9.5f, 0.09f);
    Growl(b, rng, 0.0f, 0.75f, 60.0f, 0.4f);
    return Done(b, 0.6f, 0.2f, 2800.0f);
}

Buffer BoltCast(Rng& rng, int) {  // the goat spits three molten bolts
    Buffer b = Make(0.9f);
    for (int i = 0; i < 3; ++i) {
        FireRoar(b, rng, 0.09f * static_cast<float>(i), 0.22f, 0.5f, 600.0f, 1300.0f);
        hv::Boom(b, rng, 0.09f * static_cast<float>(i), 0.45f, 0.35f, 0.9f, 0.3f);  // each bolt spat with a thump
    }
    return Heavy(b, 0.66f, 0.15f);
}

Buffer BoltBurst(Rng& rng, int v) {
    Buffer b = Make(1.2f);
    Boom(b, rng, 0.0f, 0.8f, 0.9f * Pitch(v));
    Bubbles(b, rng, 0.08f, 0.5f, 26.0f, 0.3f, 90.0f, 280.0f);
    return Heavy(b, 0.75f, 0.2f);
}

Buffer Hiss(Rng& rng, int v) {  // the serpent tail rears
    Buffer b = Make(0.6f);
    Noise(b, rng, 0.0f, 0.55f, 0.45f, {0.04f, 0.3f, 0.12f}, Filter::BandPass, 2400.0f * Pitch(v), 2000.0f, 0.9f);
    Tremolo(b, 0.0f, 0.55f, 16.0f, 0.35f);
    Crackle(b, rng, 0.0f, 0.5f, 30.0f, 0.15f, 0.006f, 2600.0f, 0.5f);
    return Done(b, 0.45f, 0.12f);
}

Buffer TailLash(Rng& rng, int v) {  // the serpent whips a lava arc
    Buffer b = Make(1.1f);
    Noise(b, rng, 0.0f, 0.3f, 0.6f, {0.05f, 0.05f, 0.1f}, Filter::BandPass, 400.0f, 1500.0f * Pitch(v), 1.1f);  // whip
    Boom(b, rng, 0.28f, 0.75f, 0.5f);  // the lava arc slams down
    Magma(b, rng, 0.3f, 0.45f, 0.45f);
    return Heavy(b, 0.7f, 0.15f);
}

Buffer LavaSplash(Rng& rng, int v) {
    Buffer b = Make(1.0f);
    Noise(b, rng, 0.0f, 0.3f, 0.6f, {0.004f, 0.04f, 0.12f}, Filter::LowPass, 1200.0f * Pitch(v), 300.0f, 1.0f);
    hv::Boom(b, rng, 0.0f, 0.6f, 0.5f, 0.9f, 0.3f);
    Bubbles(b, rng, 0.02f, 0.6f, 30.0f, 0.4f, 80.0f, 300.0f);
    Tone(b, 0.0f, 0.2f, 90.0f, 50.0f, 0.4f, {0.002f, 0.02f, 0.08f}, Wave::Sine);
    return Heavy(b, 0.6f, 0.15f);
}

Buffer Volcano(Rng& rng, int) {  // Volcanic Eruption: a volcano heaves up and blows
    Buffer b = Make(2.6f);
    Rumble(b, rng, 0.0f, 0.9f, 0.7f);
    Boom(b, rng, 0.35f, 1.0f, 2.2f);
    Tone(b, 0.35f, 1.8f, 48.0f, 22.0f, 0.7f, {0.004f, 0.3f, 0.7f}, Wave::Sine);
    Noise(b, rng, 0.4f, 1.6f, 0.6f, {0.02f, 0.4f, 0.6f}, Filter::BandPass, 200.0f, 1100.0f, 0.9f);
    Debris(b, rng, 0.4f, 1.6f, 0.4f);
    Magma(b, rng, 0.9f, 1.6f, 0.35f);
    return Heavy(b, 0.95f, 0.5f);
}

// 2026-12-10, the owner asked Volcanic Eruption to sound more explosive and relentless: a long rolling
// explosion that keeps going, rapid blast chains, and thick bubbling lava.
// A big glugging lava bubble: a low resonant "blorp" (pitch rising as it opens) and its splash.
void Glug(Buffer& b, Rng& rng, float start, float f, float volume) {
    const float len = rng.Range(0.09f, 0.16f);
    Tone(b, start, len, f, f * rng.Range(2.0f, 2.8f), volume, {0.004f, len * 0.3f, len * 0.5f}, Wave::Sine);
    Tone(b, start, len * 0.8f, f * 0.5f, f * 0.9f, volume * 0.5f, {0.004f, len * 0.2f, len * 0.5f}, Wave::Sine);
    Noise(b, rng, start + len * 0.7f, 0.08f, volume * 0.35f, {0.002f, 0.01f, 0.05f}, Filter::BandPass, 900.0f, 500.0f, 1.2f);
}

Buffer VolcanoRoar(Rng& rng, int) {  // the eruption keeps going: a rolling explosion that will not stop (3.6 s)
    Buffer b = Make(3.8f);
    Rumble(b, rng, 0.0f, 3.6f, 0.85f);
    Tone(b, 0.0f, 3.4f, 40.0f, 26.0f, 0.6f, {0.05f, 2.4f, 0.9f}, Wave::Sine, 5.0f, 0.08f);  // the mountain groaning
    hv::Roar(b, rng, 0.0f, 3.5f, 0.6f, 60.0f, 520.0f, 0.1f);  // the jet of gas and ash, on and on
    const float at[] = {0.0f, 0.22f, 0.5f, 0.68f, 1.0f, 1.25f, 1.6f, 1.85f, 2.3f, 2.8f};
    const float sz[] = {1.6f, 0.8f, 1.3f, 0.7f, 1.2f, 0.9f, 1.1f, 0.7f, 0.9f, 0.7f};
    for (int i = 0; i < 10; ++i) Boom(b, rng, at[i] + rng.Range(-0.03f, 0.03f), 0.95f - 0.05f * static_cast<float>(i), sz[i]);
    Debris(b, rng, 0.05f, 3.3f, 0.45f);
    for (int i = 0; i < 14; ++i) Glug(b, rng, rng.Range(0.6f, 3.4f), rng.Range(55.0f, 110.0f), 0.4f);
    return Heavy(b, 0.95f, 0.8f);
}

Buffer BlastChain(Rng& rng, int v) {  // rapid-fire blasts from the crater, one on top of the other
    Buffer b = Make(1.5f);
    const float p = Pitch(v);
    for (int i = 0; i < 5; ++i) {
        const float s = 0.1f * static_cast<float>(i) + rng.Range(0.0f, 0.03f);
        Boom(b, rng, s, 1.0f - 0.1f * static_cast<float>(i), (1.1f - 0.1f * static_cast<float>(i)) * p);
    }
    Debris(b, rng, 0.04f, 0.9f, 0.45f);
    FireRoar(b, rng, 0.0f, 0.9f, 0.4f, 1100.0f, 300.0f);
    Rumble(b, rng, 0.0f, 1.2f, 0.5f);
    return Heavy(b, 0.9f, 0.35f);
}

Buffer LavaBoil(Rng& rng, int) {  // thick lava boiling hard (loop): deep glugs, dense small bubbles, a molten roar
    Buffer b = Make(3.0f);
    for (int i = 0; i < 26; ++i) Glug(b, rng, rng.Range(0.0f, 2.85f), rng.Range(48.0f, 120.0f), rng.Range(0.35f, 0.7f));
    Bubbles(b, rng, 0.0f, 3.0f, 36.0f, 0.4f, 90.0f, 320.0f);
    Noise(b, rng, 0.0f, 3.0f, 0.4f, {0.2f, 2.6f, 0.2f}, Filter::LowPass, 220.0f, 160.0f, 1.0f);
    Crackle(b, rng, 0.0f, 3.0f, 14.0f, 0.18f, 0.008f, 2200.0f, 0.5f);  // spitting
    LowPass(b, 3200.0f);
    MakeLoopable(b, 0.4f);
    Normalize(b, 0.6f);
    return b;
}

Buffer LavaGlug(Rng& rng, int v) {  // a burst of big lava bubbles bursting at the surface
    Buffer b = Make(0.7f);
    const int n = 3 + v;
    for (int i = 0; i < n; ++i) Glug(b, rng, 0.03f + 0.12f * static_cast<float>(i) + rng.Range(0.0f, 0.04f), rng.Range(60.0f, 130.0f), 0.8f);
    Bubbles(b, rng, 0.0f, 0.6f, 30.0f, 0.3f, 120.0f, 380.0f);
    return Done(b, 0.6f, 0.15f);
}

Buffer Bomb(Rng& rng, int v) {  // a burning rock whistling down, then the impact
    Buffer b = Make(1.3f);
    Tone(b, 0.0f, 0.28f, 900.0f * Pitch(v), 380.0f, 0.12f, {0.05f, 0.15f, 0.05f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.28f, 0.2f, {0.1f, 0.1f, 0.05f}, Filter::BandPass, 1100.0f, 500.0f, 1.6f);
    Boom(b, rng, 0.28f, 0.8f, 0.8f);
    Debris(b, rng, 0.3f, 0.35f, 0.3f);
    return Heavy(b, 0.7f, 0.2f);
}

Buffer PhoenixCry(Rng& rng, int v) {  // a raptor scream with a roaring flame inside it
    Buffer b = Make(1.2f);
    const float p = Pitch(v);
    Tone(b, 0.0f, 0.9f, 1500.0f * p, 900.0f * p, 0.45f, {0.02f, 0.3f, 0.3f}, Wave::Saw, 14.0f, 0.05f);
    Tone(b, 0.0f, 0.9f, 2250.0f * p, 1380.0f * p, 0.2f, {0.02f, 0.3f, 0.3f}, Wave::Square, 14.0f, 0.05f);
    Noise(b, rng, 0.0f, 0.9f, 0.3f, {0.02f, 0.3f, 0.3f}, Filter::BandPass, 2600.0f, 1600.0f, 2.0f);
    FireRoar(b, rng, 0.1f, 0.9f, 0.4f, 500.0f, 1300.0f);
    Echo(b, 0.14f, 0.3f, 0.25f);
    return Done(b, 0.7f, 0.3f, 4500.0f);
}

Buffer Dive(Rng& rng, int v) {  // the firebird stoops: roaring air
    Buffer b = Make(0.8f);
    Noise(b, rng, 0.0f, 0.7f, 0.8f, {0.3f, 0.2f, 0.15f}, Filter::BandPass, 500.0f * Pitch(v), 2600.0f, 1.0f);
    FireRoar(b, rng, 0.1f, 0.6f, 0.45f, 800.0f, 2000.0f);
    return Done(b, 0.65f, 0.12f);
}

Buffer Rebirth(Rng& rng, int) {  // Phoenix Rebirth: a column of fire, a rising chord of heat, the blast
    Buffer b = Make(2.4f);
    FireRoar(b, rng, 0.0f, 1.6f, 0.7f, 300.0f, 2000.0f);
    const float notes[] = {110.0f, 164.8f, 220.0f};
    for (int i = 0; i < 3; ++i) {
        Tone(b, 0.05f * static_cast<float>(i), 1.4f, notes[i], notes[i] * 1.5f, 0.25f, {0.3f, 0.5f, 0.5f}, Wave::Saw, 5.0f, 0.03f);
    }
    Boom(b, rng, 0.14f, 0.9f, 1.8f);
    Debris(b, rng, 0.2f, 0.8f, 0.3f);
    return Heavy(b, 0.9f, 0.5f);
}

Buffer FireWave(Rng& rng, int v) {
    Buffer b = Make(1.1f);
    FireRoar(b, rng, 0.0f, 0.6f, 0.7f, 1200.0f * Pitch(v), 400.0f);
    Boom(b, rng, 0.0f, 0.7f, 0.6f);
    return Heavy(b, 0.55f, 0.2f);
}

Buffer Evolve(Rng& rng, int) {  // Lv 40 evolution: a long build of pressure, a cry, an eruption
    Buffer b = Make(3.2f);
    Tone(b, 0.0f, 1.2f, 40.0f, 140.0f, 0.5f, {0.6f, 0.5f, 0.1f}, Wave::Saw, 4.0f, 0.05f);
    Noise(b, rng, 0.0f, 1.2f, 0.5f, {0.6f, 0.5f, 0.1f}, Filter::BandPass, 200.0f, 2000.0f, 1.2f);
    Boom(b, rng, 1.2f, 1.0f, 2.2f);
    Tone(b, 1.2f, 1.8f, 55.0f, 24.0f, 0.6f, {0.004f, 0.3f, 0.7f}, Wave::Sine);
    FireRoar(b, rng, 1.2f, 1.8f, 0.5f, 1200.0f, 300.0f);
    Debris(b, rng, 1.25f, 1.4f, 0.35f);
    return Heavy(b, 0.92f, 0.6f);
}

}  // namespace

std::vector<SkillSoundRecipe> MythicSoundRecipes() {
    return {
        {"mythic/aura", [](Rng& r, int v) { return Aura(r, v); }, 1},
        {"mythic/boil", [](Rng& r, int v) { return Boil(r, v); }, 1},
        {"mythic/step", [](Rng& r, int v) { return Step(r, v); }, 3},
        {"mythic/wing_flap", [](Rng& r, int v) { return WingFlap(r, v); }, 2},
        {"mythic/feather_shot", [](Rng& r, int v) { return FeatherShot(r, v); }, 3},
        {"mythic/feather_hit", [](Rng& r, int v) { return FeatherHit(r, v); }, 2},
        {"mythic/orb_cast", [](Rng& r, int v) { return OrbCast(r, v); }, 1},
        {"mythic/orb_burst", [](Rng& r, int v) { return OrbBurst(r, v); }, 2},
        {"mythic/eruption", [](Rng& r, int v) { return Eruption(r, v); }, 3},
        {"mythic/eruption_big", [](Rng& r, int v) { return EruptionBig(r, v); }, 2},
        {"mythic/explosion", [](Rng& r, int v) { return Explosion(r, v); }, 3},
        {"mythic/explosion_big", [](Rng& r, int v) { return ExplosionBig(r, v); }, 2},
        {"mythic/rock_crack", [](Rng& r, int v) { return RockCrack(r, v); }, 3},
        {"mythic/rumble", [](Rng& r, int v) { return RumbleSound(r, v); }, 1},
        {"mythic/pressure", [](Rng& r, int v) { return Pressure(r, v); }, 1},
        {"mythic/bite", [](Rng& r, int v) { return Bite(r, v); }, 3},
        {"mythic/fang_hit", [](Rng& r, int v) { return FangHit(r, v); }, 2},
        {"mythic/lunge", [](Rng& r, int v) { return Lunge(r, v); }, 2},
        {"mythic/growl", [](Rng& r, int v) { return Growl3(r, v); }, 3},
        {"mythic/roar3", [](Rng& r, int v) { return Roar3(r, v); }, 2},
        {"mythic/hellgate", [](Rng& r, int v) { return Hellgate(r, v); }, 1},
        {"mythic/charge", [](Rng& r, int v) { return Charge(r, v); }, 2},
        {"mythic/claw_scrape", [](Rng& r, int v) { return ClawScrape(r, v); }, 3},
        {"mythic/charge_hit", [](Rng& r, int v) { return ChargeHit(r, v); }, 2},
        {"mythic/pounce", [](Rng& r, int v) { return Pounce(r, v); }, 2},
        {"mythic/slam", [](Rng& r, int v) { return Slam(r, v); }, 2},
        {"mythic/maul", [](Rng& r, int v) { return Maul(r, v); }, 3},
        {"mythic/claw_hit", [](Rng& r, int v) { return ClawHit(r, v); }, 2},
        {"mythic/goat_bleat", [](Rng& r, int v) { return GoatBleat(r, v); }, 2},
        {"mythic/bolt_cast", [](Rng& r, int v) { return BoltCast(r, v); }, 1},
        {"mythic/bolt_burst", [](Rng& r, int v) { return BoltBurst(r, v); }, 3},
        {"mythic/hiss", [](Rng& r, int v) { return Hiss(r, v); }, 2},
        {"mythic/tail_lash", [](Rng& r, int v) { return TailLash(r, v); }, 2},
        {"mythic/lava_splash", [](Rng& r, int v) { return LavaSplash(r, v); }, 3},
        {"mythic/volcano", [](Rng& r, int v) { return Volcano(r, v); }, 1},
        {"mythic/bomb", [](Rng& r, int v) { return Bomb(r, v); }, 3},
        {"mythic/volcano_roar", [](Rng& r, int v) { return VolcanoRoar(r, v); }, 1},
        {"mythic/blast_chain", [](Rng& r, int v) { return BlastChain(r, v); }, 3},
        {"mythic/lava_boil", [](Rng& r, int v) { return LavaBoil(r, v); }, 1},
        {"mythic/lava_glug", [](Rng& r, int v) { return LavaGlug(r, v); }, 3},
        {"mythic/phoenix_cry", [](Rng& r, int v) { return PhoenixCry(r, v); }, 2},
        {"mythic/dive", [](Rng& r, int v) { return Dive(r, v); }, 2},
        {"mythic/rebirth", [](Rng& r, int v) { return Rebirth(r, v); }, 1},
        {"mythic/fire_wave", [](Rng& r, int v) { return FireWave(r, v); }, 2},
        {"mythic/evolve", [](Rng& r, int v) { return Evolve(r, v); }, 1},
    };
}

void RegisterMythicSounds(AudioSystem& audio) {
    for (const auto& r : MythicSoundRecipes()) audio.RegisterRecipe(r.name, r.render, r.variations);
    for (const auto& r : GlacialSoundRecipes()) audio.RegisterRecipe(r.name, r.render, r.variations);
    for (const auto& r : TidalSoundRecipes()) audio.RegisterRecipe(r.name, r.render, r.variations);
    for (const auto& r : ThunderSoundRecipes()) audio.RegisterRecipe(r.name, r.render, r.variations);
    for (const auto& r : QuakeSoundRecipes()) audio.RegisterRecipe(r.name, r.render, r.variations);
    for (const auto& r : VenomSoundRecipes()) audio.RegisterRecipe(r.name, r.render, r.variations);
}

}  // namespace elymon
