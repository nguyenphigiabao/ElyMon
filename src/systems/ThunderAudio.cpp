#include <algorithm>
#include <cmath>

#include "systems/MythicAudio.h"

#include "systems/SfxHeavy.h"
#include "systems/SfxSynth.h"

// Mythical Pets, THUNDER batch (2026-12-10, thunder rebuilt 2026-12-11): original layered synthesis for the Thunderbird, the Raiju and the
// Storm Pegasus ("thunder/*", pets/ThunderPets.cpp plays them through EffectsSystem). Owner brief: this element needs the
// most care in sound. Real, natural, powerful thunder is mandatory; no electronic sound or simple "zap" as the
// main sound. So every strike is built like real thunder:
//   crack  - the snap of the channel (a very short broadband burst) and the tearing rip along it (dense crackle),
//   boom   - the shock arriving: a broadband blast whose cutoff collapses into a deep thump (sub sine under it),
//   roll   - the rumble rolling away: overlapping low swells at random times, some louder (a roll), each lower and
//            quieter, with reflections (echo) - a close clap is crack + boom + a long roll, a distant one only
//            the low roll.
// Wind, rain, wings, hooves, claws, the eagle cry, the Raiju roar and the war-horse neigh sit on top. Files in
// assets/audio/sfx/thunder/<name>.wav|ogg replace any recipe. Untested by ear.
namespace elymon {

using namespace sfx;

namespace {

float Pitch(int v) { return v == 0 ? 1.0f : (v == 1 ? 0.9f : 1.1f); }

Buffer Done(Buffer b, float peak, float fade = 0.1f, float lowpass = 0.0f) {  // lowpass <= 5200: the SVF is unstable above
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

// --- the anatomy of thunder ---------------------------------------------------------------------------------
// Rework 2 (2026-12-11): the owner still heard the rebuilt thunder as "electric" and asked for "đùng đùng", the
// thunder of a stormy day. Measured: most of its weight sat under 120 Hz (a laptop speaker plays almost none
// of it), so the crack and the rattle on top were all that was heard. Now (systems/SfxHeavy): every clap is a
// short dull edge and two or three deep booms one after another ("đùng ... đùng"), each with its body at
// 55-330 Hz and a pitched low thump with harmonics; then a roll of slow swells with more booms inside it. No
// tearing rip, no bright snap, no fast flutter.
namespace hv = sfx::heavy;

// The snap of the channel, kept small and dull: noise whose cutoff falls from ~2 kHz in 25 ms.
void Snap(Buffer& b, Rng& rng, float start, float volume) {
    Buffer s = hv::Seg(0.25f);
    float l1 = 0.0f, l2 = 0.0f;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const float t = static_cast<float>(i) / kRate;
        const float c = hv::Coef(320.0f + 1700.0f * std::exp(-t / 0.025f));
        l1 += c * (rng.Signed() - l1);
        l2 += c * (l1 - l2);
        s[i] = l2 * std::min(1.0f, t / 0.0015f) * std::exp(-t / 0.045f);
    }
    hv::PeakTo(s);
    hv::MixIn(b, start, s, volume);
}

// A close crack: the small snap and one short boom.
void Crack(Buffer& b, Rng& rng, float start, float volume, float /*tear*/) {
    Snap(b, rng, start, volume * 0.35f);
    hv::Boom(b, rng, start + 0.01f, volume * 0.9f, 0.6f, 1.05f, 0.3f);
}

// One deep boom.
void Boom(Buffer& b, Rng& rng, float start, float volume, float size) { hv::Boom(b, rng, start, volume, size, 1.0f, 0.25f); }

// Thunder rolling on: slow swells with booms inside them (the deep band and a band laptops play).
void Roll(Buffer& b, Rng& rng, float start, float length, float volume, float /*lowCut*/, float highCut, float density = 1.0f) {
    hv::Rumble(b, rng, start, length, volume, 50.0f, std::max(260.0f, highCut * 0.9f), 0.42f / density, true);
}

// A full thunderclap: "ĐÙNG ... đùng (... đùng)" and the roll.
void Clap(Buffer& b, Rng& rng, float start, float volume, float size, float rollLength) {
    Snap(b, rng, start, volume * 0.4f);
    hv::Boom(b, rng, start + 0.01f, volume, size, 1.0f, 0.3f);
    hv::Boom(b, rng, start + 0.34f * size * rng.Range(0.85f, 1.2f), volume * 0.72f, size * 0.8f, 0.9f, 0.2f);
    if (size >= 0.95f) hv::Boom(b, rng, start + 0.8f * size * rng.Range(0.9f, 1.15f), volume * 0.48f, size * 0.7f, 0.85f, 0.15f);
    Roll(b, rng, start + 0.3f * size, rollLength, volume * 0.7f, 0.0f, 320.0f, 1.0f);
}

// Thunder recipes end here: strip the sub-bass that eats the headroom, drive, fade, normalize.
Buffer Thunder(Buffer b, float peak, float fade, float drive = 1.8f) { return hv::Finish(b, peak, fade, std::min(drive, 1.9f), 42.0f, 1500.0f); }

// Storm wind: a band of noise swelling and gusting.
void Wind(Buffer& b, Rng& rng, float start, float length, float volume, float f0 = 380.0f, float f1 = 900.0f) {
    Noise(b, rng, start, length, volume, {length * 0.35f, length * 0.2f, length * 0.35f}, Filter::BandPass, f0, f1, 1.1f);
    Noise(b, rng, start, length, volume * 0.5f, {length * 0.3f, length * 0.3f, length * 0.3f}, Filter::LowPass, 260.0f, 200.0f, 0.8f);
    Tremolo(b, start, length, 1.3f, 0.35f);
}

// Rain hiss with drops.
void RainHiss(Buffer& b, Rng& rng, float start, float length, float volume) {
    Noise(b, rng, start, length, volume * 0.6f, {0.3f, length - 0.6f, 0.3f}, Filter::BandPass, 1300.0f, 1100.0f, 0.6f);
    Noise(b, rng, start, length, volume * 0.5f, {0.3f, length - 0.6f, 0.3f}, Filter::BandPass, 600.0f, 520.0f, 0.7f);
    Crackle(b, rng, start, length, 50.0f, volume * 0.25f, 0.008f, 900.0f, 0.6f);  // drops (dull, not sparks)
}

// A whoosh of air (a swipe, a dive, a flash of speed): band of noise sweeping.
void Whoosh(Buffer& b, Rng& rng, float start, float length, float volume, float f0, float f1) {
    Noise(b, rng, start, length, volume, {length * 0.4f, length * 0.1f, length * 0.3f}, Filter::BandPass, f0, f1, 1.3f);
}

// A great wingbeat: a heavy whump of air and the rush behind it.
void Wingbeat(Buffer& b, Rng& rng, float start, float volume) {
    Noise(b, rng, start, 0.3f, volume, {0.03f, 0.04f, 0.1f}, Filter::LowPass, 700.0f, 200.0f, 1.0f);
    Tone(b, start, 0.2f, 85.0f, 50.0f, volume * 0.4f, {0.01f, 0.02f, 0.07f}, Wave::Sine);
    Whoosh(b, rng, start + 0.05f, 0.4f, volume * 0.45f, 600.0f, 1500.0f);
}

// --- loops -------------------------------------------------------------------------------------------------
Buffer Aura(Rng& rng, int) {  // the aura bed: a storm held close - thunder grumbling far off, wind
    Buffer b = Make(4.5f);
    Wind(b, rng, 0.0f, 4.5f, 0.22f, 300.0f, 700.0f);
    Roll(b, rng, 0.2f, 3.8f, 0.55f, 80.0f, 220.0f, 0.6f);
    hv::HighPass(b, 42.0f);
    hv::Drive(b, 1.5f);
    return Loop(b, 0.6f, 0.45f);
}

Buffer StormLoop(Rng& rng, int) {  // over a storm zone: driving rain, gusts, thunder rolling on and on
    Buffer b = Make(4.4f);
    RainHiss(b, rng, 0.0f, 4.4f, 0.16f);
    Wind(b, rng, 0.0f, 4.4f, 0.3f, 360.0f, 820.0f);
    Roll(b, rng, 0.0f, 2.6f, 0.75f, 100.0f, 320.0f, 0.9f);
    Roll(b, rng, 2.0f, 2.4f, 0.65f, 90.0f, 300.0f, 0.9f);
    hv::HighPass(b, 42.0f);
    hv::Drive(b, 1.7f);
    return Loop(b, 0.6f, 0.62f);
}

Buffer CycloneLoop(Rng& rng, int) {  // the cyclone: a roaring whirl of wind, debris, thunder rumbling inside
    Buffer b = Make(3.6f);
    for (int i = 0; i < 6; ++i) {
        const float t = static_cast<float>(i) * 0.6f;
        Noise(b, rng, t, 0.9f, 0.45f, {0.25f, 0.15f, 0.3f}, Filter::BandPass, 320.0f, 1100.0f, 1.8f);
    }
    hv::Roar(b, rng, 0.0f, 3.6f, 0.55f, 60.0f, 300.0f, 0.2f);
    Crackle(b, rng, 0.0f, 3.6f, 22.0f, 0.1f, 0.012f, 500.0f, 0.7f);  // debris (low, woody, not sparks)
    Roll(b, rng, 0.3f, 3.0f, 0.55f, 100.0f, 300.0f, 0.8f);
    Tremolo(b, 0.0f, 3.6f, 2.6f, 0.3f);
    hv::HighPass(b, 42.0f);
    hv::Drive(b, 1.7f);
    return Loop(b, 0.45f, 0.62f);
}

// --- thunder -------------------------------------------------------------------------------------------------
Buffer ClapSound(Rng& rng, int v) {  // a close thunderclap
    Buffer b = Make(4.2f);
    Clap(b, rng, 0.0f, 1.0f, 1.0f * Pitch(v), 3.4f);
    Echo(b, 0.34f, 0.3f, 0.2f);
    return Thunder(b, 0.95f, 0.7f, 1.8f);
}

Buffer ClapHuge(Rng& rng, int) {  // the end of the Wrath / Heaven's Thunder / the Rampage: the sky splits
    Buffer b = Make(6.5f);
    Snap(b, rng, 0.0f, 0.4f);
    Boom(b, rng, 0.01f, 1.0f, 1.7f);  // ĐÙNG
    Boom(b, rng, 0.42f, 0.8f, 1.4f);  // ĐÙNG
    Boom(b, rng, 0.95f, 0.62f, 1.2f);  // đùng
    Boom(b, rng, 1.7f, 0.45f, 1.0f);  // đùng
    Roll(b, rng, 0.5f, 5.8f, 0.85f, 130.0f, 380.0f, 1.3f);
    Echo(b, 0.4f, 0.35f, 0.24f);
    return Thunder(b, 0.97f, 1.0f, 3.0f);
}

Buffer Strike(Rng& rng, int v) {  // a bolt striking nearby (storm strikes, sky bolts)
    Buffer b = Make(3.0f);
    Clap(b, rng, 0.0f, 1.0f, 0.9f * Pitch(v), 2.4f);
    Echo(b, 0.28f, 0.25f, 0.16f);
    return Thunder(b, 0.9f, 0.5f, 2.6f);
}

Buffer CrackSound(Rng& rng, int v) {  // a sharp crack of thunder (small strikes, hits)
    Buffer b = Make(1.9f);
    Snap(b, rng, 0.0f, 0.35f);
    Boom(b, rng, 0.01f, 1.0f, 0.75f * Pitch(v));
    Boom(b, rng, 0.3f, 0.6f, 0.6f);
    Roll(b, rng, 0.25f, 1.5f, 0.5f, 120.0f, 320.0f, 1.2f);
    return Thunder(b, 0.86f, 0.35f, 2.4f);
}

Buffer RollSound(Rng& rng, int) {  // thunder rolling away, long and echoing
    Buffer b = Make(5.6f);
    Boom(b, rng, 0.0f, 0.55f, 1.0f);
    Roll(b, rng, 0.1f, 5.3f, 1.0f, 100.0f, 340.0f, 1.0f);
    Echo(b, 0.42f, 0.35f, 0.22f);
    return Thunder(b, 0.85f, 1.0f, 2.2f);
}

Buffer RollShort(Rng& rng, int) {  // a short peal rolling off after a skill
    Buffer b = Make(2.8f);
    Roll(b, rng, 0.0f, 2.6f, 1.0f, 110.0f, 360.0f, 1.2f);
    Echo(b, 0.3f, 0.3f, 0.18f);
    return Thunder(b, 0.75f, 0.6f, 2.2f);
}

Buffer Distant(Rng& rng, int) {  // far thunder: only the low roll
    Buffer b = Make(3.8f);
    Roll(b, rng, 0.0f, 3.6f, 1.0f, 80.0f, 200.0f, 0.9f);
    return Thunder(b, 0.6f, 0.7f, 1.6f);
}

Buffer BoltHit(Rng& rng, int v) {  // a quill / a hoof blow strikes: a small thunder crack and its grumble
    Buffer b = Make(1.2f);
    Snap(b, rng, 0.0f, 0.3f);
    Boom(b, rng, 0.01f, 1.0f, 0.6f * Pitch(v));
    Roll(b, rng, 0.15f, 1.0f, 0.45f, 130.0f, 320.0f, 1.4f);
    return Thunder(b, 0.72f, 0.25f, 2.2f);
}

Buffer Arc(Rng& rng, int v) {  // Chain Thunder leaping to the next enemy: a quick tearing rip, then the crack
    Buffer b = Make(1.4f);
    Whoosh(b, rng, 0.0f, 0.14f, 0.2f, 300.0f * Pitch(v), 900.0f);
    Snap(b, rng, 0.02f, 0.3f);
    Boom(b, rng, 0.03f, 1.0f, 0.65f);
    Boom(b, rng, 0.3f, 0.5f, 0.5f);
    Roll(b, rng, 0.25f, 1.0f, 0.35f, 120.0f, 340.0f, 1.3f);
    return Thunder(b, 0.82f, 0.25f, 2.4f);
}

Buffer Static(Rng& rng, int v) {  // standing still: thunder grumbling far off in the pet's storm
    Buffer b = Make(1.6f);
    Roll(b, rng, 0.0f, 1.5f, 1.0f, 80.0f * Pitch(v), 200.0f, 1.0f);
    return Thunder(b, 0.32f, 0.4f, 1.5f);
}

Buffer StaticBuild(Rng& rng, int) {  // charge building: wind drawn in, thunder rumbling louder and louder
    Buffer b = Make(1.5f);
    Noise(b, rng, 0.0f, 1.4f, 0.4f, {1.1f, 0.05f, 0.1f}, Filter::BandPass, 260.0f, 1200.0f, 1.2f);
    Buffer swell = hv::BandNoise(rng, 1.4f, 50.0f, 300.0f);
    for (std::size_t i = 0; i < swell.size(); ++i) swell[i] *= std::pow(static_cast<float>(i) / static_cast<float>(swell.size()), 1.6f);
    hv::MixIn(b, 0.0f, swell, 1.0f);
    Boom(b, rng, 1.15f, 0.45f, 0.5f);
    return Thunder(b, 0.75f, 0.1f, 2.2f);
}

Buffer StormGather(Rng& rng, int) {  // the storm gathers: wind rising, thunder rolling in, a peal
    Buffer b = Make(3.4f);
    Wind(b, rng, 0.0f, 2.6f, 0.4f, 250.0f, 900.0f);
    Roll(b, rng, 0.0f, 3.2f, 0.9f, 90.0f, 300.0f, 1.0f);
    Boom(b, rng, 1.2f, 0.6f, 1.1f);
    Echo(b, 0.36f, 0.3f, 0.2f);
    return Thunder(b, 0.85f, 0.6f, 2.2f);
}

Buffer Stomp(Rng& rng, int v) {  // both forehooves crashing down: two blows, a clap of thunder
    Buffer b = Make(2.6f);
    for (int k = 0; k < 2; ++k) {
        const float t = 0.07f * static_cast<float>(k);
        Tone(b, t, 0.12f, 300.0f * Pitch(v), 130.0f, 0.35f, {0.001f, 0.005f, 0.03f}, Wave::Triangle);
        Tone(b, t, 0.4f, 90.0f, 34.0f, 0.8f, {0.001f, 0.02f, 0.14f}, Wave::Sine);
        Noise(b, rng, t, 0.3f, 0.6f, {0.001f, 0.02f, 0.09f}, Filter::LowPass, 1400.0f, 200.0f, 0.8f);
    }
    Clap(b, rng, 0.1f, 1.0f, 0.85f, 1.9f);
    return Thunder(b, 0.9f, 0.4f, 1.8f);
}

Buffer Cyclone(Rng& rng, int) {  // the cyclone rises: a rush of wind winding up into a roar, thunder inside
    Buffer b = Make(2.4f);
    Noise(b, rng, 0.0f, 1.8f, 0.6f, {0.6f, 0.4f, 0.4f}, Filter::BandPass, 200.0f, 1200.0f, 1.6f);
    Wingbeat(b, rng, 0.0f, 0.7f);
    Snap(b, rng, 0.45f, 0.3f);
    Boom(b, rng, 0.46f, 0.9f, 0.8f);
    Boom(b, rng, 0.78f, 0.55f, 0.6f);
    Roll(b, rng, 0.7f, 1.6f, 0.55f, 110.0f, 320.0f, 1.0f);
    return Thunder(b, 0.85f, 0.35f, 2.2f);
}

// --- creatures -----------------------------------------------------------------------------------------------
Buffer EagleCry(Rng& rng, int v) {  // the Thunderbird: a raptor scream, rough and piercing, echoing off the storm
    Buffer b = Make(1.4f);
    const float p = Pitch(v);
    Tone(b, 0.0f, 0.16f, 1500.0f * p, 2200.0f * p, 0.4f, {0.01f, 0.1f, 0.05f}, Wave::Saw, 32.0f, 0.02f);
    Tone(b, 0.12f, 0.75f, 2200.0f * p, 1250.0f * p, 0.45f, {0.01f, 0.4f, 0.2f}, Wave::Saw, 28.0f, 0.035f);
    Tone(b, 0.12f, 0.75f, 3300.0f * p, 1900.0f * p, 0.15f, {0.01f, 0.4f, 0.2f}, Wave::Triangle, 28.0f, 0.035f);
    Noise(b, rng, 0.0f, 0.9f, 0.3f, {0.01f, 0.45f, 0.2f}, Filter::BandPass, 2600.0f * p, 1800.0f, 2.0f);
    Echo(b, 0.24f, 0.3f, 0.26f);
    return Done(b, 0.55f, 0.4f, 5000.0f);
}

Buffer Roar(Rng& rng, int v) {  // the Raiju: a beast roar and the thunder that answers it
    Buffer b = Make(2.6f);
    const float p = Pitch(v);
    Tone(b, 0.0f, 1.3f, 120.0f * p, 78.0f * p, 0.6f, {0.05f, 0.55f, 0.35f}, Wave::Saw, 7.0f, 0.07f);
    Tone(b, 0.0f, 1.3f, 182.0f * p, 120.0f * p, 0.25f, {0.05f, 0.5f, 0.35f}, Wave::Square, 5.0f, 0.05f);
    Tone(b, 0.0f, 1.3f, 60.0f * p, 42.0f * p, 0.5f, {0.08f, 0.55f, 0.35f}, Wave::Sine);
    Noise(b, rng, 0.0f, 1.3f, 0.5f, {0.05f, 0.5f, 0.35f}, Filter::BandPass, 800.0f * p, 450.0f, 1.5f);
    Tremolo(b, 0.0f, 1.3f, 19.0f, 0.35f);
    Crack(b, rng, 0.25f, 0.6f, 0.04f);
    Boom(b, rng, 0.3f, 0.5f, 1.0f);
    Roll(b, rng, 0.7f, 1.8f, 0.5f, 100.0f, 300.0f, 1.0f);
    return Thunder(b, 0.85f, 0.5f, 2.0f);
}

Buffer Growl(Rng& rng, int v) {  // the Raiju crouching: a low growl over a grumble of thunder
    Buffer b = Make(1.4f);
    const float p = Pitch(v);
    Tone(b, 0.0f, 1.1f, 78.0f * p, 70.0f * p, 0.55f, {0.1f, 0.6f, 0.3f}, Wave::Saw, 5.0f, 0.06f);
    Noise(b, rng, 0.0f, 1.1f, 0.35f, {0.1f, 0.6f, 0.3f}, Filter::BandPass, 500.0f * p, 380.0f, 1.6f);
    Tremolo(b, 0.0f, 1.1f, 23.0f, 0.45f);
    Roll(b, rng, 0.1f, 1.2f, 0.45f, 90.0f, 240.0f, 1.0f);
    return Done(b, 0.7f, 0.25f, 5000.0f);
}

Buffer Neigh(Rng& rng, int v) {  // the Storm Pegasus: a war-horse whinny, rough, thunder answering it
    Buffer b = Make(2.4f);
    const float p = Pitch(v);
    Tone(b, 0.0f, 0.9f, 560.0f * p, 820.0f * p, 0.42f, {0.04f, 0.3f, 0.3f}, Wave::Saw, 22.0f, 0.06f);
    Tone(b, 0.25f, 0.8f, 820.0f * p, 320.0f * p, 0.4f, {0.02f, 0.3f, 0.25f}, Wave::Saw, 26.0f, 0.08f);
    Noise(b, rng, 0.0f, 1.1f, 0.35f, {0.04f, 0.5f, 0.3f}, Filter::BandPass, 1900.0f * p, 1100.0f, 1.4f);
    Noise(b, rng, 0.95f, 0.3f, 0.3f, {0.01f, 0.05f, 0.1f}, Filter::HighPass, 2400.0f, 1600.0f, 0.6f);  // the snort
    Roll(b, rng, 0.6f, 1.7f, 0.55f, 100.0f, 300.0f, 1.0f);
    return Done(b, 0.68f, 0.35f, 5000.0f);
}

// --- movement -------------------------------------------------------------------------------------------------
Buffer Hoof(Rng& rng, int v) {  // a shod hoof on hard ground
    Buffer b = Make(0.3f);
    Tone(b, 0.0f, 0.07f, 520.0f * Pitch(v), 220.0f, 0.45f, {0.001f, 0.004f, 0.022f}, Wave::Triangle);
    Tone(b, 0.0f, 0.15f, 100.0f * Pitch(v), 55.0f, 0.5f, {0.001f, 0.01f, 0.05f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.06f, 0.3f, {0.001f, 0.005f, 0.02f}, Filter::BandPass, 1600.0f, 1000.0f, 1.0f);
    return Done(b, 0.45f, 0.05f);
}

Buffer HoofStrike(Rng& rng, int v) {  // a hoof blow on an enemy: a hard clop and a clap of thunder
    Buffer b = Make(1.4f);
    Tone(b, 0.0f, 0.1f, 480.0f * Pitch(v), 200.0f, 0.45f, {0.001f, 0.005f, 0.03f}, Wave::Triangle);
    Tone(b, 0.0f, 0.25f, 110.0f, 45.0f, 0.6f, {0.001f, 0.01f, 0.08f}, Wave::Sine);
    Crack(b, rng, 0.02f, 0.8f, 0.015f);
    Roll(b, rng, 0.15f, 1.1f, 0.4f, 120.0f, 340.0f, 1.3f);
    return Thunder(b, 0.75f, 0.25f, 2.2f);
}

Buffer Step(Rng& rng, int v) {  // a Raiju paw: a soft pad
    Buffer b = Make(0.2f);
    Tone(b, 0.0f, 0.08f, 150.0f * Pitch(v), 80.0f, 0.4f, {0.001f, 0.01f, 0.03f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.06f, 0.2f, {0.001f, 0.01f, 0.02f}, Filter::LowPass, 1400.0f, 600.0f, 0.8f);
    return Done(b, 0.35f, 0.04f);
}

Buffer WingSoft(Rng& rng, int v) {  // a soft wingbeat in flight
    Buffer b = Make(0.5f);
    Noise(b, rng, 0.0f, 0.35f, 0.5f, {0.06f, 0.05f, 0.12f}, Filter::LowPass, 500.0f * Pitch(v), 220.0f, 0.9f);
    Whoosh(b, rng, 0.04f, 0.35f, 0.25f, 500.0f, 1200.0f);
    return Done(b, 0.32f, 0.1f);
}

// --- skills -----------------------------------------------------------------------------------------------------
Buffer Quill(Rng& rng, int v) {  // a storm feather flung with a wingbeat; thunder cracks off it
    Buffer b = Make(1.1f);
    Whoosh(b, rng, 0.0f, 0.3f, 0.35f, 400.0f * Pitch(v), 1300.0f);
    Noise(b, rng, 0.0f, 0.18f, 0.3f, {0.01f, 0.03f, 0.06f}, Filter::LowPass, 600.0f, 250.0f, 0.9f);
    Crack(b, rng, 0.06f, 0.7f, 0.0f);
    Roll(b, rng, 0.15f, 0.8f, 0.3f, 120.0f, 320.0f, 1.4f);
    return Thunder(b, 0.6f, 0.2f, 2.0f);
}

Buffer Claw(Rng& rng, int v) {  // a lightning claw: a fast heavy swipe, the rake, a crack of thunder
    Buffer b = Make(1.1f);
    Whoosh(b, rng, 0.0f, 0.12f, 0.35f, 450.0f * Pitch(v), 1300.0f);
    for (int k = 0; k < 3; ++k) {
        Noise(b, rng, 0.06f + 0.018f * static_cast<float>(k), 0.05f, 0.25f, {0.001f, 0.005f, 0.02f}, Filter::BandPass, 900.0f, 600.0f, 1.2f);
    }
    Crack(b, rng, 0.07f, 0.95f, 0.02f);
    Roll(b, rng, 0.2f, 0.8f, 0.3f, 120.0f, 320.0f, 1.4f);
    return Thunder(b, 0.72f, 0.2f, 2.2f);
}

Buffer Talon(Rng& rng, int v) {  // the Thunderbird's talons: a heavy rake, then thunder bursts on the prey
    Buffer b = Make(2.2f);
    Whoosh(b, rng, 0.0f, 0.2f, 0.35f, 400.0f * Pitch(v), 1300.0f);
    for (int k = 0; k < 4; ++k) {
        Noise(b, rng, 0.1f + 0.022f * static_cast<float>(k), 0.07f, 0.28f, {0.001f, 0.006f, 0.03f}, Filter::BandPass, 900.0f, 600.0f, 1.2f);
    }
    Crack(b, rng, 0.16f, 1.0f, 0.04f);
    Boom(b, rng, 0.2f, 0.7f, 0.8f);
    Roll(b, rng, 0.45f, 1.6f, 0.5f, 120.0f, 340.0f, 1.2f);
    return Thunder(b, 0.88f, 0.35f, 2.4f);
}

Buffer Flash(Rng& rng, int v) {  // the Raiju flashes as a bolt: air ripped open at speed, a thunderclap behind
    Buffer b = Make(1.6f);
    Whoosh(b, rng, 0.0f, 0.18f, 0.4f, 350.0f * Pitch(v), 1400.0f);
    Crack(b, rng, 0.03f, 1.0f, 0.04f);
    Boom(b, rng, 0.08f, 0.55f, 0.55f);
    Roll(b, rng, 0.3f, 1.2f, 0.4f, 120.0f, 340.0f, 1.2f);
    return Thunder(b, 0.85f, 0.3f, 2.4f);
}

Buffer DiveWhoosh(Rng& rng, int v) {  // a plunge out of the sky: air screaming past, falling in pitch
    Buffer b = Make(0.8f);
    Whoosh(b, rng, 0.0f, 0.7f, 0.6f, 1700.0f * Pitch(v), 300.0f);
    Noise(b, rng, 0.2f, 0.5f, 0.35f, {0.2f, 0.1f, 0.15f}, Filter::LowPass, 600.0f, 300.0f, 0.9f);
    return Done(b, 0.55f, 0.15f);
}

Buffer WingBeatSound(Rng& rng, int v) {  // a great wingbeat (Storm Dive climb, Tempest Flight, Heaven's Thunder)
    Buffer b = Make(0.8f);
    Wingbeat(b, rng, 0.0f, 0.9f * Pitch(v));
    Wingbeat(b, rng, 0.32f, 0.5f);
    return Done(b, 0.65f, 0.15f);
}

Buffer WindGust(Rng& rng, int v) {  // a gale blowing past
    Buffer b = Make(1.3f);
    Wind(b, rng, 0.0f, 1.25f, 0.7f, 300.0f * Pitch(v), 1100.0f);
    return Done(b, 0.55f, 0.3f);
}

Buffer Evolve(Rng& rng, int) {  // the Thunder evolution: the storm gathers, the sky splits, thunder rolls on
    Buffer b = Make(6.8f);
    Wind(b, rng, 0.0f, 1.4f, 0.45f, 250.0f, 900.0f);
    Roll(b, rng, 0.0f, 1.3f, 0.6f, 90.0f, 260.0f, 1.0f);
    Snap(b, rng, 0.3f, 0.4f);
    Boom(b, rng, 0.31f, 1.0f, 1.7f);
    Boom(b, rng, 0.75f, 0.75f, 1.3f);
    Boom(b, rng, 1.3f, 0.5f, 1.1f);
    Roll(b, rng, 0.8f, 5.8f, 0.9f, 120.0f, 400.0f, 1.2f);
    Echo(b, 0.4f, 0.35f, 0.24f);
    return Thunder(b, 0.97f, 1.0f, 2.8f);
}

}  // namespace

std::vector<SkillSoundRecipe> ThunderSoundRecipes() {
    return {
        {"thunder/aura", [](Rng& r, int v) { return Aura(r, v); }, 1},
        {"thunder/storm_loop", [](Rng& r, int v) { return StormLoop(r, v); }, 1},
        {"thunder/cyclone_loop", [](Rng& r, int v) { return CycloneLoop(r, v); }, 1},
        {"thunder/clap", [](Rng& r, int v) { return ClapSound(r, v); }, 3},
        {"thunder/clap_huge", [](Rng& r, int v) { return ClapHuge(r, v); }, 1},
        {"thunder/strike", [](Rng& r, int v) { return Strike(r, v); }, 3},
        {"thunder/crack", [](Rng& r, int v) { return CrackSound(r, v); }, 3},
        {"thunder/roll", [](Rng& r, int v) { return RollSound(r, v); }, 2},
        {"thunder/roll_short", [](Rng& r, int v) { return RollShort(r, v); }, 2},
        {"thunder/distant", [](Rng& r, int v) { return Distant(r, v); }, 2},
        {"thunder/bolt_hit", [](Rng& r, int v) { return BoltHit(r, v); }, 3},
        {"thunder/arc", [](Rng& r, int v) { return Arc(r, v); }, 3},
        {"thunder/static", [](Rng& r, int v) { return Static(r, v); }, 3},
        {"thunder/static_build", [](Rng& r, int v) { return StaticBuild(r, v); }, 1},
        {"thunder/storm_gather", [](Rng& r, int v) { return StormGather(r, v); }, 1},
        {"thunder/stomp", [](Rng& r, int v) { return Stomp(r, v); }, 2},
        {"thunder/cyclone", [](Rng& r, int v) { return Cyclone(r, v); }, 1},
        {"thunder/eagle_cry", [](Rng& r, int v) { return EagleCry(r, v); }, 3},
        {"thunder/roar", [](Rng& r, int v) { return Roar(r, v); }, 2},
        {"thunder/growl", [](Rng& r, int v) { return Growl(r, v); }, 2},
        {"thunder/neigh", [](Rng& r, int v) { return Neigh(r, v); }, 2},
        {"thunder/hoof", [](Rng& r, int v) { return Hoof(r, v); }, 3},
        {"thunder/hoof_strike", [](Rng& r, int v) { return HoofStrike(r, v); }, 3},
        {"thunder/step", [](Rng& r, int v) { return Step(r, v); }, 3},
        {"thunder/wing_soft", [](Rng& r, int v) { return WingSoft(r, v); }, 2},
        {"thunder/quill", [](Rng& r, int v) { return Quill(r, v); }, 3},
        {"thunder/claw", [](Rng& r, int v) { return Claw(r, v); }, 3},
        {"thunder/talon", [](Rng& r, int v) { return Talon(r, v); }, 2},
        {"thunder/flash", [](Rng& r, int v) { return Flash(r, v); }, 2},
        {"thunder/dive_whoosh", [](Rng& r, int v) { return DiveWhoosh(r, v); }, 2},
        {"thunder/wing_beat", [](Rng& r, int v) { return WingBeatSound(r, v); }, 2},
        {"thunder/wind_gust", [](Rng& r, int v) { return WindGust(r, v); }, 2},
        {"thunder/evolve", [](Rng& r, int v) { return Evolve(r, v); }, 1},
    };
}

}  // namespace elymon
