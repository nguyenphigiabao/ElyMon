#include "systems/BossAudio.h"

#include "systems/AudioSystem.h"
#include "systems/SfxSynth.h"

namespace elymon {

using namespace sfx;

namespace {

// Giant boar: a deep, tearing squeal-roar.
Buffer BoarRoar(Rng& rng) {
    const float length = 1.3f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 1.1f, 120.0f, 74.0f, 0.5f, {0.05f, 0.5f, 0.4f}, Wave::Saw, 7.0f, 0.05f);
    Tone(b, 0.0f, 0.8f, 310.0f, 180.0f, 0.22f, {0.04f, 0.3f, 0.3f}, Wave::Saw, 11.0f, 0.08f);
    Noise(b, rng, 0.0f, 1.1f, 0.5f, {0.05f, 0.5f, 0.35f}, Filter::BandPass, 900.0f, 420.0f, 1.1f);
    Tremolo(b, 0.0f, length, 31.0f, 0.6f);
    LowPass(b, 2600.0f);
    Echo(b, 0.13f, 0.28f, 0.22f);
    FadeOut(b, 0.25f);
    Normalize(b, 0.75f);
    return b;
}

Buffer Snort(Rng& rng) {
    Buffer b = Make(0.4f);
    Noise(b, rng, 0.0f, 0.3f, 0.55f, {0.01f, 0.07f, 0.12f}, Filter::BandPass, 1100.0f, 420.0f, 1.5f);
    Tone(b, 0.0f, 0.22f, 140.0f, 80.0f, 0.35f, {0.01f, 0.05f, 0.1f}, Wave::Saw, 20.0f, 0.05f);
    LowPass(b, 2400.0f);
    FadeOut(b, 0.08f);
    Normalize(b, 0.55f);
    return b;
}

Buffer Stomp(Rng& rng) {
    Buffer b = Make(0.55f);
    Tone(b, 0.0f, 0.35f, 95.0f, 38.0f, 0.8f, {0.002f, 0.03f, 0.16f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.3f, 0.35f, {0.002f, 0.03f, 0.12f}, Filter::LowPass, 900.0f, 240.0f, 0.8f);
    FadeOut(b, 0.1f);
    Normalize(b, 0.7f);
    return b;
}

// The charge leaves: a burst of hooves, gathering speed.
Buffer Charge(Rng& rng) {
    const float length = 1.0f;
    Buffer b = Make(length);
    float at = 0.0f;
    for (int i = 0; i < 7; ++i) {
        Tone(b, at, 0.14f, 110.0f, 46.0f, 0.6f, {0.002f, 0.015f, 0.06f}, Wave::Sine);
        Noise(b, rng, at, 0.09f, 0.28f, {0.002f, 0.015f, 0.04f}, Filter::LowPass, 1100.0f, 360.0f, 0.8f);
        at += 0.16f - 0.012f * static_cast<float>(i);
    }
    FadeOut(b, 0.1f);
    Normalize(b, 0.7f);
    return b;
}

Buffer Hooves(Rng& rng) {
    Buffer b = Make(0.3f);
    Tone(b, 0.0f, 0.16f, 100.0f, 44.0f, 0.6f, {0.002f, 0.015f, 0.06f}, Wave::Sine);
    Noise(b, rng, 0.02f, 0.18f, 0.3f, {0.004f, 0.03f, 0.08f}, Filter::BandPass, 2600.0f, 1400.0f, 0.8f);  // torn leaves
    FadeOut(b, 0.06f);
    Normalize(b, 0.55f);
    return b;
}

// Tusks: a heavy swipe and a crunch.
Buffer Gore(Rng& rng) {
    Buffer b = Make(0.55f);
    Noise(b, rng, 0.0f, 0.22f, 0.5f, {0.03f, 0.04f, 0.1f}, Filter::BandPass, 700.0f, 2200.0f, 1.0f);
    Tone(b, 0.1f, 0.3f, 130.0f, 48.0f, 0.7f, {0.003f, 0.03f, 0.12f}, Wave::Sine);
    Crackle(b, rng, 0.1f, 0.2f, 90.0f, 0.35f, 0.012f, 1500.0f, 0.5f);
    FadeOut(b, 0.1f);
    Normalize(b, 0.7f);
    return b;
}

Buffer BoarHurt(Rng& rng) {
    Buffer b = Make(0.9f);
    Tone(b, 0.0f, 0.7f, 340.0f, 130.0f, 0.4f, {0.02f, 0.2f, 0.25f}, Wave::Saw, 13.0f, 0.09f);
    Noise(b, rng, 0.0f, 0.6f, 0.3f, {0.02f, 0.2f, 0.2f}, Filter::BandPass, 800.0f, 400.0f, 1.2f);
    LowPass(b, 2200.0f);
    FadeOut(b, 0.2f);
    Normalize(b, 0.6f);
    return b;
}

Buffer BoarDie(Rng& rng) {
    const float length = 2.2f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 1.5f, 220.0f, 52.0f, 0.5f, {0.04f, 0.6f, 0.6f}, Wave::Saw, 6.0f, 0.06f);
    Noise(b, rng, 0.0f, 1.4f, 0.35f, {0.05f, 0.5f, 0.6f}, Filter::BandPass, 700.0f, 260.0f, 1.0f);
    Tone(b, 1.25f, 0.6f, 80.0f, 34.0f, 0.8f, {0.003f, 0.05f, 0.25f}, Wave::Sine);
    Noise(b, rng, 1.3f, 0.8f, 0.25f, {0.1f, 0.2f, 0.4f}, Filter::HighPass, 3000.0f, 5000.0f, 0.7f);
    LowPass(b, 3400.0f);
    Echo(b, 0.17f, 0.3f, 0.25f);
    FadeOut(b, 0.4f);
    Normalize(b, 0.75f);
    return b;
}

// Thorn quills / razor leaves: a volley of dry whistles.
Buffer Quills(Rng& rng) {
    Buffer b = Make(0.6f);
    for (int i = 0; i < 6; ++i) {
        const float at = 0.02f * static_cast<float>(i);
        Noise(b, rng, at, 0.26f, 0.25f, {0.002f, 0.03f, 0.1f}, Filter::BandPass, rng.Range(2200.0f, 4200.0f), rng.Range(1000.0f, 1800.0f), 3.0f);
    }
    Crackle(b, rng, 0.0f, 0.12f, 140.0f, 0.3f, 0.008f, 2400.0f, 0.5f);
    FadeOut(b, 0.1f);
    Normalize(b, 0.6f);
    return b;
}

// Roots tear out of the ground: wood creak, soil and a thump.
Buffer Roots(Rng& rng) {
    Buffer b = Make(0.75f);
    Tone(b, 0.0f, 0.28f, 88.0f, 44.0f, 0.6f, {0.003f, 0.04f, 0.14f}, Wave::Sine);
    Crackle(b, rng, 0.0f, 0.35f, 70.0f, 0.5f, 0.02f, 900.0f, 0.6f);
    Noise(b, rng, 0.0f, 0.5f, 0.32f, {0.005f, 0.08f, 0.2f}, Filter::LowPass, 1500.0f, 400.0f, 0.9f);
    FadeOut(b, 0.15f);
    Normalize(b, 0.62f);
    return b;
}

// A fist the size of a boulder.
Buffer Slam(Rng& rng) {
    const float length = 1.2f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 0.7f, 82.0f, 28.0f, 0.95f, {0.002f, 0.06f, 0.3f}, Wave::Sine);
    Tone(b, 0.0f, 0.2f, 180.0f, 60.0f, 0.4f, {0.002f, 0.02f, 0.08f}, Wave::Triangle);
    Noise(b, rng, 0.0f, 0.7f, 0.5f, {0.002f, 0.06f, 0.28f}, Filter::LowPass, 1800.0f, 200.0f, 0.9f);
    Crackle(b, rng, 0.06f, 0.5f, 40.0f, 0.35f, 0.02f, 1200.0f, 0.5f);
    Echo(b, 0.12f, 0.25f, 0.2f);
    FadeOut(b, 0.3f);
    Normalize(b, 0.85f);
    return b;
}

Buffer LogHit(Rng& rng) {
    Buffer b = Make(0.8f);
    Tone(b, 0.0f, 0.3f, 150.0f, 62.0f, 0.7f, {0.002f, 0.03f, 0.12f}, Wave::Triangle);
    Tone(b, 0.0f, 0.4f, 74.0f, 34.0f, 0.7f, {0.002f, 0.04f, 0.18f}, Wave::Sine);
    Crackle(b, rng, 0.0f, 0.4f, 120.0f, 0.5f, 0.014f, 1700.0f, 0.6f);
    Noise(b, rng, 0.0f, 0.4f, 0.3f, {0.002f, 0.04f, 0.15f}, Filter::LowPass, 2200.0f, 500.0f, 0.8f);
    FadeOut(b, 0.15f);
    Normalize(b, 0.75f);
    return b;
}

// Old wood under strain: the Treant's wind-ups.
Buffer Creak(Rng& rng) {
    const float length = 0.8f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, length, 0.4f, {0.1f, 0.35f, 0.2f}, Filter::BandPass, 320.0f, 620.0f, 5.0f);
    Tone(b, 0.0f, length, 72.0f, 104.0f, 0.3f, {0.1f, 0.35f, 0.2f}, Wave::Saw, 9.0f, 0.05f);
    Tremolo(b, 0.0f, length, 23.0f, 0.75f);
    LowPass(b, 1700.0f);
    FadeOut(b, 0.15f);
    Normalize(b, 0.5f);
    return b;
}

Buffer Rumble(Rng& rng) {
    const float length = 1.2f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, length, 0.6f, {0.2f, 0.5f, 0.4f}, Filter::LowPass, 260.0f, 160.0f, 1.0f);
    Tone(b, 0.0f, length, 46.0f, 40.0f, 0.5f, {0.2f, 0.5f, 0.4f}, Wave::Sine);
    Tremolo(b, 0.0f, length, 14.0f, 0.5f);
    FadeOut(b, 0.3f);
    Normalize(b, 0.6f);
    return b;
}

// The forest speaks: a huge hollow wooden roar.
Buffer TreantRoar(Rng& rng) {
    const float length = 2.2f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 1.9f, 70.0f, 48.0f, 0.55f, {0.12f, 0.9f, 0.7f}, Wave::Saw, 5.0f, 0.04f);
    Tone(b, 0.0f, 1.9f, 105.0f, 72.0f, 0.3f, {0.15f, 0.8f, 0.7f}, Wave::Saw, 4.0f, 0.05f);
    Tone(b, 0.1f, 1.6f, 210.0f, 140.0f, 0.12f, {0.2f, 0.6f, 0.6f}, Wave::Triangle, 6.0f, 0.04f);
    Noise(b, rng, 0.0f, 1.9f, 0.5f, {0.15f, 0.8f, 0.7f}, Filter::BandPass, 420.0f, 220.0f, 0.9f);
    Noise(b, rng, 0.1f, 1.7f, 0.14f, {0.3f, 0.6f, 0.6f}, Filter::HighPass, 3200.0f, 4600.0f, 0.7f);  // leaves
    Tremolo(b, 0.0f, length, 19.0f, 0.45f);
    LowPass(b, 3000.0f);
    Echo(b, 0.19f, 0.36f, 0.3f);
    FadeOut(b, 0.5f);
    Normalize(b, 0.85f);
    return b;
}

Buffer TreantHurt(Rng& rng) {
    const float length = 1.8f;
    Buffer b = Make(length);
    Crackle(b, rng, 0.0f, 0.5f, 120.0f, 0.6f, 0.02f, 1100.0f, 0.6f);
    Tone(b, 0.0f, 1.4f, 130.0f, 46.0f, 0.5f, {0.04f, 0.5f, 0.6f}, Wave::Saw, 6.0f, 0.06f);
    Noise(b, rng, 0.0f, 1.3f, 0.4f, {0.04f, 0.5f, 0.5f}, Filter::BandPass, 520.0f, 220.0f, 1.0f);
    LowPass(b, 2600.0f);
    Echo(b, 0.17f, 0.3f, 0.25f);
    FadeOut(b, 0.4f);
    Normalize(b, 0.8f);
    return b;
}

// Awakening: the heartseed beats three times, then the ground opens.
Buffer Awaken(Rng& rng) {
    const float length = 3.2f;
    Buffer b = Make(length);
    for (int i = 0; i < 3; ++i) {
        const float at = 0.55f * static_cast<float>(i);
        Tone(b, at, 0.25f, 72.0f, 46.0f, 0.8f, {0.004f, 0.04f, 0.12f}, Wave::Sine);
        Tone(b, at + 0.17f, 0.2f, 60.0f, 42.0f, 0.5f, {0.004f, 0.03f, 0.1f}, Wave::Sine);
    }
    Noise(b, rng, 0.8f, 2.2f, 0.5f, {0.8f, 0.8f, 0.6f}, Filter::LowPass, 180.0f, 520.0f, 1.0f);
    Crackle(b, rng, 1.2f, 1.6f, 45.0f, 0.4f, 0.02f, 900.0f, 0.6f);
    Tone(b, 0.2f, 2.4f, 294.0f, 440.0f, 0.1f, {0.6f, 0.9f, 0.7f}, Wave::Triangle, 5.0f, 0.02f);
    Echo(b, 0.2f, 0.3f, 0.25f);
    FadeOut(b, 0.5f);
    Normalize(b, 0.8f);
    return b;
}

// A resin node bursts: glassy amber and splitting wood.
Buffer Crack(Rng& rng) {
    Buffer b = Make(0.8f);
    Crackle(b, rng, 0.0f, 0.3f, 220.0f, 0.6f, 0.01f, 2600.0f, 0.6f);
    Tone(b, 0.0f, 0.4f, 1180.0f, 640.0f, 0.25f, {0.001f, 0.03f, 0.14f}, Wave::Triangle);
    Tone(b, 0.0f, 0.3f, 170.0f, 64.0f, 0.6f, {0.002f, 0.03f, 0.12f}, Wave::Sine);
    Echo(b, 0.11f, 0.25f, 0.2f);
    FadeOut(b, 0.2f);
    Normalize(b, 0.7f);
    return b;
}

Buffer TreantDie(Rng& rng) {
    const float length = 4.0f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 2.8f, 92.0f, 30.0f, 0.6f, {0.1f, 1.3f, 1.2f}, Wave::Saw, 4.0f, 0.05f);
    Noise(b, rng, 0.0f, 2.6f, 0.4f, {0.1f, 1.2f, 1.1f}, Filter::BandPass, 420.0f, 160.0f, 0.9f);
    Crackle(b, rng, 0.4f, 2.4f, 60.0f, 0.5f, 0.02f, 900.0f, 0.6f);
    Tone(b, 2.4f, 0.9f, 70.0f, 26.0f, 0.95f, {0.003f, 0.08f, 0.4f}, Wave::Sine);
    Noise(b, rng, 2.3f, 1.5f, 0.3f, {0.2f, 0.5f, 0.7f}, Filter::HighPass, 2600.0f, 5200.0f, 0.7f);
    const float notes[3] = {392.0f, 523.3f, 659.3f};
    for (int i = 0; i < 3; ++i) Tone(b, 2.5f + 0.14f * static_cast<float>(i), 1.2f, notes[i], notes[i], 0.14f, {0.05f, 0.3f, 0.6f}, Wave::Triangle);
    LowPass(b, 4200.0f);
    Echo(b, 0.21f, 0.35f, 0.3f);
    FadeOut(b, 0.6f);
    Normalize(b, 0.85f);
    return b;
}

// ---------------------------------------------------------------------------------------------
// Frozen Tundra: Rimefang (frost wolf) and the Frostwing Dragon.
// ---------------------------------------------------------------------------------------------
// Ice shards: bright glassy grains over a short thump.
Buffer IceCrack(Rng& rng) {
    Buffer b = Make(0.6f);
    Tone(b, 0.0f, 0.2f, 140.0f, 60.0f, 0.55f, {0.002f, 0.02f, 0.08f}, Wave::Sine);
    Crackle(b, rng, 0.0f, 0.3f, 140.0f, 0.5f, 0.008f, 4200.0f, 0.5f);
    Noise(b, rng, 0.0f, 0.2f, 0.35f, {0.001f, 0.02f, 0.07f}, Filter::HighPass, 3000.0f, 5200.0f, 0.9f);
    FadeOut(b, 0.12f);
    Normalize(b, 0.62f);
    return b;
}

Buffer IceShatter(Rng& rng) {
    Buffer b = Make(0.9f);
    Tone(b, 0.0f, 0.3f, 120.0f, 46.0f, 0.6f, {0.002f, 0.03f, 0.12f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.35f, 0.5f, {0.001f, 0.03f, 0.12f}, Filter::HighPass, 2400.0f, 6000.0f, 1.0f);
    Crackle(b, rng, 0.02f, 0.6f, 110.0f, 0.55f, 0.012f, 5200.0f, 0.6f);
    Echo(b, 0.09f, 0.2f, 0.18f);
    FadeOut(b, 0.2f);
    Normalize(b, 0.7f);
    return b;
}

Buffer SnowThud(Rng& rng) {
    Buffer b = Make(0.5f);
    Tone(b, 0.0f, 0.25f, 110.0f, 48.0f, 0.7f, {0.002f, 0.02f, 0.1f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.3f, 0.6f, {0.002f, 0.04f, 0.12f}, Filter::LowPass, 1600.0f, 380.0f, 0.7f);
    Crackle(b, rng, 0.03f, 0.25f, 60.0f, 0.25f, 0.01f, 3600.0f, 0.5f);
    FadeOut(b, 0.1f);
    Normalize(b, 0.62f);
    return b;
}

Buffer SnowScoop(Rng& rng) {
    Buffer b = Make(0.55f);
    Noise(b, rng, 0.0f, 0.45f, 0.5f, {0.06f, 0.2f, 0.15f}, Filter::BandPass, 900.0f, 2400.0f, 0.8f);
    Crackle(b, rng, 0.0f, 0.45f, 70.0f, 0.25f, 0.01f, 2600.0f, 0.6f);
    FadeOut(b, 0.1f);
    Normalize(b, 0.5f);
    return b;
}

Buffer SnowThrow(Rng& rng) {
    Buffer b = Make(0.45f);
    Noise(b, rng, 0.0f, 0.35f, 0.55f, {0.02f, 0.05f, 0.12f}, Filter::BandPass, 500.0f, 2600.0f, 1.2f);
    Tone(b, 0.0f, 0.2f, 150.0f, 90.0f, 0.3f, {0.01f, 0.03f, 0.08f}, Wave::Saw, 18.0f, 0.06f);
    LowPass(b, 3200.0f);
    FadeOut(b, 0.08f);
    Normalize(b, 0.55f);
    return b;
}

// Big paws on packed snow.
Buffer Paws(Rng& rng) {
    Buffer b = Make(0.28f);
    Tone(b, 0.0f, 0.12f, 90.0f, 46.0f, 0.5f, {0.002f, 0.01f, 0.05f}, Wave::Sine);
    Crackle(b, rng, 0.0f, 0.16f, 120.0f, 0.4f, 0.008f, 2800.0f, 0.5f);
    FadeOut(b, 0.06f);
    Normalize(b, 0.45f);
    return b;
}

// Wolf voice: a growled snarl, a long howl, a yelp of pain, a dying whine.
Buffer WolfSnarl(Rng& rng) {
    Buffer b = Make(0.8f);
    Tone(b, 0.0f, 0.7f, 150.0f, 120.0f, 0.5f, {0.04f, 0.4f, 0.2f}, Wave::Saw, 9.0f, 0.06f);
    Tone(b, 0.0f, 0.6f, 300.0f, 260.0f, 0.18f, {0.04f, 0.3f, 0.2f}, Wave::Saw, 13.0f, 0.08f);
    Noise(b, rng, 0.0f, 0.7f, 0.4f, {0.04f, 0.4f, 0.2f}, Filter::BandPass, 800.0f, 600.0f, 1.4f);
    Tremolo(b, 0.0f, 0.8f, 26.0f, 0.55f);
    LowPass(b, 2400.0f);
    FadeOut(b, 0.15f);
    Normalize(b, 0.62f);
    return b;
}

Buffer WolfHowl(Rng& rng) {
    const float length = 2.4f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 0.5f, 300.0f, 520.0f, 0.45f, {0.12f, 0.3f, 0.2f}, Wave::Triangle, 5.0f, 0.02f);
    Tone(b, 0.4f, 1.5f, 520.0f, 420.0f, 0.5f, {0.05f, 1.0f, 0.5f}, Wave::Triangle, 5.5f, 0.025f);
    Tone(b, 0.0f, 1.9f, 1040.0f, 840.0f, 0.12f, {0.15f, 1.2f, 0.5f}, Wave::Sine, 5.5f, 0.025f);
    Noise(b, rng, 0.0f, 1.9f, 0.18f, {0.2f, 1.2f, 0.5f}, Filter::BandPass, 1400.0f, 1100.0f, 1.2f);
    Echo(b, 0.24f, 0.4f, 0.35f);
    FadeOut(b, 0.5f);
    Normalize(b, 0.72f);
    return b;
}

Buffer WolfLunge(Rng& rng) {
    Buffer b = Make(0.7f);
    Noise(b, rng, 0.0f, 0.5f, 0.6f, {0.02f, 0.1f, 0.2f}, Filter::BandPass, 400.0f, 2400.0f, 1.2f);  // rush of air
    Tone(b, 0.0f, 0.35f, 200.0f, 140.0f, 0.4f, {0.01f, 0.15f, 0.12f}, Wave::Saw, 22.0f, 0.06f);
    Crackle(b, rng, 0.0f, 0.4f, 90.0f, 0.3f, 0.008f, 3000.0f, 0.5f);
    LowPass(b, 3400.0f);
    FadeOut(b, 0.15f);
    Normalize(b, 0.66f);
    return b;
}

// Snow Burrow: frantic digging, a muffled rumble under the snow, then the burst out of it.
Buffer WolfDig(Rng& rng) {
    const float length = 0.95f;
    Buffer b = Make(length);
    for (int i = 0; i < 7; ++i) {
        const float at = 0.02f + 0.125f * static_cast<float>(i) + rng.Range(-0.015f, 0.015f);
        Noise(b, rng, at, 0.11f, 0.55f, {0.005f, 0.03f, 0.06f}, Filter::BandPass, 1300.0f, 700.0f, 0.9f);
        Crackle(b, rng, at, 0.1f, 140.0f, 0.3f, 0.006f, 3000.0f, 0.5f);
    }
    Tone(b, 0.0f, length, 70.0f, 60.0f, 0.2f, {0.1f, 0.6f, 0.2f}, Wave::Sine);
    LowPass(b, 3600.0f);
    FadeOut(b, 0.12f);
    Normalize(b, 0.58f);
    return b;
}

Buffer SnowRumble(Rng& rng) {
    const float length = 0.6f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, length, 0.6f, {0.08f, 0.3f, 0.2f}, Filter::LowPass, 420.0f, 260.0f, 1.0f);
    Tone(b, 0.0f, length, 52.0f, 46.0f, 0.45f, {0.08f, 0.3f, 0.2f}, Wave::Sine);
    Crackle(b, rng, 0.0f, length, 40.0f, 0.18f, 0.01f, 1500.0f, 0.5f);
    Tremolo(b, 0.0f, length, 11.0f, 0.4f);
    FadeOut(b, 0.15f);
    Normalize(b, 0.5f);
    return b;
}

Buffer WolfErupt(Rng& rng) {
    Buffer b = Make(1.1f);
    Tone(b, 0.0f, 0.4f, 120.0f, 40.0f, 0.8f, {0.002f, 0.05f, 0.3f}, Wave::Sine);                          // the ground gives
    Noise(b, rng, 0.0f, 0.6f, 0.7f, {0.003f, 0.08f, 0.4f}, Filter::BandPass, 600.0f, 2600.0f, 0.9f);       // spray of snow
    Crackle(b, rng, 0.02f, 0.7f, 120.0f, 0.5f, 0.012f, 4600.0f, 0.6f);                                     // crust breaking
    Tone(b, 0.08f, 0.5f, 190.0f, 130.0f, 0.4f, {0.02f, 0.25f, 0.2f}, Wave::Saw, 10.0f, 0.06f);            // snarl
    Echo(b, 0.11f, 0.25f, 0.2f);
    LowPass(b, 5200.0f);
    FadeOut(b, 0.25f);
    Normalize(b, 0.74f);
    return b;
}

Buffer Bite(Rng& rng) {
    Buffer b = Make(0.4f);
    Noise(b, rng, 0.0f, 0.12f, 0.5f, {0.01f, 0.02f, 0.05f}, Filter::BandPass, 900.0f, 2400.0f, 1.0f);
    Tone(b, 0.06f, 0.18f, 160.0f, 60.0f, 0.7f, {0.002f, 0.02f, 0.08f}, Wave::Sine);  // jaws snap shut
    Crackle(b, rng, 0.06f, 0.15f, 120.0f, 0.4f, 0.006f, 3200.0f, 0.5f);
    FadeOut(b, 0.08f);
    Normalize(b, 0.68f);
    return b;
}

Buffer WolfHurt(Rng& rng) {
    Buffer b = Make(0.7f);
    Tone(b, 0.0f, 0.5f, 620.0f, 300.0f, 0.5f, {0.01f, 0.15f, 0.2f}, Wave::Triangle, 7.0f, 0.03f);
    Tone(b, 0.0f, 0.4f, 180.0f, 110.0f, 0.4f, {0.01f, 0.1f, 0.2f}, Wave::Saw, 14.0f, 0.06f);
    Noise(b, rng, 0.0f, 0.4f, 0.25f, {0.01f, 0.1f, 0.15f}, Filter::BandPass, 1500.0f, 900.0f, 1.2f);
    LowPass(b, 3600.0f);
    FadeOut(b, 0.15f);
    Normalize(b, 0.66f);
    return b;
}

Buffer WolfDie(Rng& rng) {
    const float length = 2.4f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 1.6f, 520.0f, 240.0f, 0.45f, {0.05f, 0.7f, 0.6f}, Wave::Triangle, 5.0f, 0.03f);
    Tone(b, 0.0f, 1.2f, 150.0f, 70.0f, 0.35f, {0.05f, 0.5f, 0.5f}, Wave::Saw, 9.0f, 0.05f);
    Noise(b, rng, 1.2f, 1.0f, 0.35f, {0.1f, 0.4f, 0.5f}, Filter::HighPass, 2600.0f, 5200.0f, 0.7f);  // frost settles
    Crackle(b, rng, 1.2f, 1.0f, 50.0f, 0.3f, 0.01f, 4800.0f, 0.5f);
    LowPass(b, 4200.0f);
    Echo(b, 0.2f, 0.3f, 0.25f);
    FadeOut(b, 0.5f);
    Normalize(b, 0.75f);
    return b;
}

// Wind howling over the ice (a boss leaving, the altar waking).
Buffer FrostWind(Rng& rng) {
    const float length = 2.0f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, 1.8f, 0.6f, {0.4f, 0.8f, 0.6f}, Filter::BandPass, 500.0f, 1500.0f, 2.5f);
    Noise(b, rng, 0.2f, 1.6f, 0.3f, {0.3f, 0.7f, 0.5f}, Filter::BandPass, 1800.0f, 900.0f, 3.0f);
    Crackle(b, rng, 0.3f, 1.4f, 40.0f, 0.2f, 0.01f, 5000.0f, 0.5f);
    FadeOut(b, 0.4f);
    Normalize(b, 0.6f);
    return b;
}

Buffer FrostAwaken(Rng& rng) {
    const float length = 3.6f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, 3.0f, 0.55f, {0.6f, 1.6f, 0.8f}, Filter::BandPass, 400.0f, 1600.0f, 2.2f);
    Tone(b, 0.0f, 3.0f, 55.0f, 70.0f, 0.4f, {0.8f, 1.4f, 0.8f}, Wave::Sine);
    const float notes[4] = {440.0f, 554.4f, 659.3f, 880.0f};
    for (int i = 0; i < 4; ++i) Tone(b, 0.5f + 0.5f * static_cast<float>(i), 1.4f, notes[i], notes[i], 0.12f, {0.02f, 0.2f, 0.6f}, Wave::Triangle);
    Crackle(b, rng, 1.0f, 2.2f, 60.0f, 0.3f, 0.008f, 5200.0f, 0.5f);
    Echo(b, 0.27f, 0.4f, 0.35f);
    FadeOut(b, 0.6f);
    Normalize(b, 0.75f);
    return b;
}

// Dragon voice.
Buffer DragonRoar(Rng& rng) {
    const float length = 2.2f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 1.8f, 90.0f, 62.0f, 0.55f, {0.08f, 0.9f, 0.6f}, Wave::Saw, 6.0f, 0.05f);
    Tone(b, 0.0f, 1.5f, 220.0f, 160.0f, 0.25f, {0.08f, 0.7f, 0.5f}, Wave::Saw, 9.0f, 0.07f);
    Tone(b, 0.1f, 1.2f, 880.0f, 640.0f, 0.08f, {0.1f, 0.6f, 0.4f}, Wave::Triangle, 7.0f, 0.03f);  // crystal ring in the throat
    Noise(b, rng, 0.0f, 1.8f, 0.55f, {0.08f, 0.9f, 0.6f}, Filter::BandPass, 700.0f, 400.0f, 1.0f);
    Tremolo(b, 0.0f, length, 24.0f, 0.45f);
    LowPass(b, 2800.0f);
    Echo(b, 0.17f, 0.35f, 0.3f);
    FadeOut(b, 0.4f);
    Normalize(b, 0.82f);
    return b;
}

Buffer DragonGrowl(Rng& rng) {
    Buffer b = Make(0.8f);
    Tone(b, 0.0f, 0.7f, 80.0f, 70.0f, 0.55f, {0.05f, 0.35f, 0.25f}, Wave::Saw, 7.0f, 0.05f);
    Noise(b, rng, 0.0f, 0.7f, 0.35f, {0.05f, 0.35f, 0.25f}, Filter::BandPass, 500.0f, 380.0f, 1.2f);
    Tremolo(b, 0.0f, 0.8f, 20.0f, 0.5f);
    LowPass(b, 2000.0f);
    FadeOut(b, 0.15f);
    Normalize(b, 0.6f);
    return b;
}

Buffer DragonInhale(Rng& rng) {
    Buffer b = Make(1.2f);
    Noise(b, rng, 0.0f, 1.1f, 0.55f, {0.6f, 0.3f, 0.1f}, Filter::BandPass, 300.0f, 1800.0f, 1.6f);
    Tone(b, 0.2f, 0.9f, 300.0f, 900.0f, 0.12f, {0.5f, 0.3f, 0.1f}, Wave::Triangle);
    FadeOut(b, 0.05f);
    Normalize(b, 0.6f);
    return b;
}

Buffer FrostBreath(Rng& rng) {
    const float length = 1.9f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, 1.7f, 0.7f, {0.05f, 1.3f, 0.3f}, Filter::BandPass, 2600.0f, 1400.0f, 0.9f);
    Noise(b, rng, 0.0f, 1.7f, 0.4f, {0.05f, 1.3f, 0.3f}, Filter::LowPass, 700.0f, 500.0f, 0.8f);
    Crackle(b, rng, 0.1f, 1.6f, 130.0f, 0.35f, 0.008f, 5000.0f, 0.5f);
    Tremolo(b, 0.0f, length, 9.0f, 0.25f);
    FadeOut(b, 0.3f);
    Normalize(b, 0.72f);
    return b;
}

Buffer Wings(Rng& rng) {
    Buffer b = Make(1.0f);
    for (int i = 0; i < 3; ++i) {
        const float at = 0.3f * static_cast<float>(i);
        Noise(b, rng, at, 0.28f, 0.65f, {0.06f, 0.05f, 0.12f}, Filter::LowPass, 900.0f, 260.0f, 0.8f);
        Tone(b, at + 0.04f, 0.2f, 70.0f, 44.0f, 0.4f, {0.02f, 0.03f, 0.1f}, Wave::Sine);
    }
    FadeOut(b, 0.15f);
    Normalize(b, 0.66f);
    return b;
}

Buffer DragonDive(Rng& rng) {
    Buffer b = Make(1.0f);
    Noise(b, rng, 0.0f, 0.9f, 0.7f, {0.2f, 0.4f, 0.2f}, Filter::BandPass, 600.0f, 2600.0f, 1.8f);
    Tone(b, 0.0f, 0.8f, 520.0f, 220.0f, 0.18f, {0.2f, 0.3f, 0.2f}, Wave::Triangle, 6.0f, 0.03f);
    FadeOut(b, 0.15f);
    Normalize(b, 0.7f);
    return b;
}

Buffer DragonCrash(Rng& rng) {
    const float length = 1.4f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 0.6f, 70.0f, 28.0f, 1.0f, {0.002f, 0.06f, 0.3f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.5f, 0.6f, {0.002f, 0.05f, 0.25f}, Filter::LowPass, 1200.0f, 240.0f, 0.8f);
    Noise(b, rng, 0.02f, 0.6f, 0.4f, {0.002f, 0.05f, 0.25f}, Filter::HighPass, 2600.0f, 6000.0f, 1.0f);
    Crackle(b, rng, 0.02f, 0.9f, 120.0f, 0.5f, 0.012f, 4800.0f, 0.6f);
    Echo(b, 0.12f, 0.25f, 0.2f);
    FadeOut(b, 0.3f);
    Normalize(b, 0.85f);
    return b;
}

Buffer Claw(Rng& rng) {
    Buffer b = Make(0.5f);
    Noise(b, rng, 0.0f, 0.2f, 0.55f, {0.02f, 0.03f, 0.08f}, Filter::BandPass, 900.0f, 3600.0f, 1.2f);
    Crackle(b, rng, 0.08f, 0.22f, 150.0f, 0.4f, 0.006f, 4200.0f, 0.5f);
    Tone(b, 0.08f, 0.2f, 120.0f, 50.0f, 0.5f, {0.002f, 0.02f, 0.1f}, Wave::Sine);
    FadeOut(b, 0.1f);
    Normalize(b, 0.66f);
    return b;
}

Buffer Tail(Rng& rng) {
    Buffer b = Make(0.7f);
    Noise(b, rng, 0.0f, 0.4f, 0.6f, {0.08f, 0.1f, 0.15f}, Filter::BandPass, 300.0f, 1500.0f, 1.0f);
    Tone(b, 0.25f, 0.3f, 110.0f, 40.0f, 0.7f, {0.002f, 0.03f, 0.14f}, Wave::Sine);
    Crackle(b, rng, 0.25f, 0.3f, 100.0f, 0.4f, 0.01f, 4400.0f, 0.5f);
    FadeOut(b, 0.12f);
    Normalize(b, 0.7f);
    return b;
}

Buffer DragonHurt(Rng& rng) {
    Buffer b = Make(1.1f);
    Tone(b, 0.0f, 0.8f, 260.0f, 120.0f, 0.5f, {0.02f, 0.3f, 0.3f}, Wave::Saw, 10.0f, 0.06f);
    Tone(b, 0.0f, 0.7f, 990.0f, 700.0f, 0.12f, {0.02f, 0.3f, 0.3f}, Wave::Triangle, 7.0f, 0.03f);
    Noise(b, rng, 0.0f, 0.6f, 0.35f, {0.02f, 0.2f, 0.3f}, Filter::BandPass, 1100.0f, 600.0f, 1.2f);
    LowPass(b, 3200.0f);
    Echo(b, 0.13f, 0.25f, 0.2f);
    FadeOut(b, 0.2f);
    Normalize(b, 0.72f);
    return b;
}

Buffer DragonDie(Rng& rng) {
    const float length = 4.2f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 2.6f, 120.0f, 40.0f, 0.55f, {0.1f, 1.2f, 1.0f}, Wave::Saw, 5.0f, 0.05f);
    Noise(b, rng, 0.0f, 2.4f, 0.4f, {0.1f, 1.1f, 1.0f}, Filter::BandPass, 600.0f, 240.0f, 1.0f);
    Tone(b, 2.4f, 1.0f, 66.0f, 26.0f, 0.95f, {0.003f, 0.08f, 0.4f}, Wave::Sine);  // the body hits the ice
    Crackle(b, rng, 2.4f, 1.6f, 140.0f, 0.5f, 0.01f, 5200.0f, 0.6f);
    const float notes[3] = {659.3f, 830.6f, 987.8f};
    for (int i = 0; i < 3; ++i) Tone(b, 2.6f + 0.16f * static_cast<float>(i), 1.3f, notes[i], notes[i], 0.13f, {0.05f, 0.3f, 0.6f}, Wave::Triangle);
    LowPass(b, 5000.0f);
    Echo(b, 0.23f, 0.35f, 0.3f);
    FadeOut(b, 0.6f);
    Normalize(b, 0.85f);
    return b;
}

// A boss blow lands on someone.
Buffer Hit(Rng& rng) {
    Buffer b = Make(0.35f);
    Tone(b, 0.0f, 0.22f, 150.0f, 52.0f, 0.8f, {0.002f, 0.02f, 0.08f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.14f, 0.45f, {0.002f, 0.02f, 0.05f}, Filter::LowPass, 1900.0f, 600.0f, 0.8f);
    FadeOut(b, 0.06f);
    Normalize(b, 0.65f);
    return b;
}

// ---------------------------------------------------------------------------------------------
// Shadow Woods: Duskweaver (a hollow, breathy shade wolf) and the Mycelium King (wet, rumbling fungus)
// ---------------------------------------------------------------------------------------------
Buffer DuskHowl(Rng& rng) {
    const float length = 2.6f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 0.6f, 220.0f, 380.0f, 0.4f, {0.15f, 0.3f, 0.2f}, Wave::Triangle, 4.5f, 0.03f);
    Tone(b, 0.5f, 1.6f, 380.0f, 290.0f, 0.45f, {0.05f, 1.0f, 0.6f}, Wave::Triangle, 4.0f, 0.035f);
    Tone(b, 0.5f, 1.6f, 392.0f, 300.0f, 0.25f, {0.05f, 1.0f, 0.6f}, Wave::Saw, 4.3f, 0.03f);  // a second, detuned voice: hollow
    Noise(b, rng, 0.0f, 2.2f, 0.32f, {0.3f, 1.2f, 0.6f}, Filter::BandPass, 700.0f, 500.0f, 1.6f);  // breath
    LowPass(b, 2600.0f);
    Echo(b, 0.31f, 0.5f, 0.45f);
    FadeOut(b, 0.6f);
    Normalize(b, 0.72f);
    return b;
}

Buffer DuskGrowl(Rng& rng) {
    Buffer b = Make(0.8f);
    Tone(b, 0.0f, 0.6f, 110.0f, 92.0f, 0.5f, {0.04f, 0.3f, 0.2f}, Wave::Saw, 24.0f, 0.08f);
    Noise(b, rng, 0.0f, 0.6f, 0.35f, {0.05f, 0.25f, 0.2f}, Filter::BandPass, 500.0f, 380.0f, 1.4f);
    Tremolo(b, 0.0f, 0.7f, 26.0f, 0.5f);
    LowPass(b, 1800.0f);
    FadeOut(b, 0.2f);
    Normalize(b, 0.6f);
    return b;
}

Buffer DuskHurt(Rng& rng) {
    Buffer b = Make(0.8f);
    Tone(b, 0.0f, 0.55f, 560.0f, 240.0f, 0.45f, {0.01f, 0.15f, 0.25f}, Wave::Triangle, 8.0f, 0.04f);
    Tone(b, 0.0f, 0.5f, 150.0f, 96.0f, 0.4f, {0.01f, 0.12f, 0.2f}, Wave::Saw, 16.0f, 0.07f);
    Noise(b, rng, 0.0f, 0.5f, 0.3f, {0.01f, 0.1f, 0.2f}, Filter::BandPass, 1200.0f, 600.0f, 1.3f);
    LowPass(b, 3200.0f);
    Echo(b, 0.14f, 0.3f, 0.25f);
    FadeOut(b, 0.18f);
    Normalize(b, 0.62f);
    return b;
}

Buffer DuskDie(Rng& rng) {
    const float length = 2.6f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 1.6f, 420.0f, 120.0f, 0.45f, {0.05f, 0.6f, 0.6f}, Wave::Triangle, 5.0f, 0.04f);
    Noise(b, rng, 0.2f, 2.0f, 0.4f, {0.4f, 0.8f, 0.7f}, Filter::LowPass, 1800.0f, 300.0f, 0.9f);  // it scatters into smoke
    Echo(b, 0.29f, 0.45f, 0.4f);
    FadeOut(b, 0.6f);
    Normalize(b, 0.7f);
    return b;
}

// Melting into the shadows: a falling whoosh with a soft suck at the end.
Buffer ShadowSink(Rng& rng) {
    Buffer b = Make(0.9f);
    Noise(b, rng, 0.0f, 0.7f, 0.55f, {0.05f, 0.2f, 0.3f}, Filter::BandPass, 1800.0f, 260.0f, 1.6f);
    Tone(b, 0.0f, 0.6f, 240.0f, 70.0f, 0.4f, {0.02f, 0.2f, 0.25f}, Wave::Sine);
    Echo(b, 0.12f, 0.35f, 0.3f);
    FadeOut(b, 0.2f);
    Normalize(b, 0.6f);
    return b;
}

// Bursting out of a dark spot: a rising rush and a thump.
Buffer ShadowRise(Rng& rng) {
    Buffer b = Make(1.0f);
    Noise(b, rng, 0.0f, 0.45f, 0.6f, {0.25f, 0.05f, 0.1f}, Filter::BandPass, 220.0f, 2200.0f, 1.4f);
    Tone(b, 0.38f, 0.4f, 120.0f, 40.0f, 0.85f, {0.002f, 0.04f, 0.2f}, Wave::Sine);
    Noise(b, rng, 0.38f, 0.5f, 0.45f, {0.003f, 0.05f, 0.25f}, Filter::LowPass, 1600.0f, 300.0f, 0.9f);
    Tone(b, 0.4f, 0.4f, 160.0f, 110.0f, 0.35f, {0.02f, 0.15f, 0.2f}, Wave::Saw, 18.0f, 0.06f);
    Echo(b, 0.13f, 0.3f, 0.25f);
    FadeOut(b, 0.2f);
    Normalize(b, 0.75f);
    return b;
}

// Claws through the air.
Buffer Rend(Rng& rng) {
    Buffer b = Make(0.45f);
    Noise(b, rng, 0.0f, 0.18f, 0.55f, {0.01f, 0.03f, 0.08f}, Filter::BandPass, 900.0f, 4200.0f, 1.3f);
    Crackle(b, rng, 0.06f, 0.14f, 160.0f, 0.4f, 0.006f, 3400.0f, 0.5f);
    Tone(b, 0.08f, 0.2f, 140.0f, 60.0f, 0.5f, {0.002f, 0.02f, 0.1f}, Wave::Sine);
    FadeOut(b, 0.1f);
    Normalize(b, 0.66f);
    return b;
}

// A spray of silk: sticky, stringy flicks.
Buffer WebShoot(Rng& rng) {
    Buffer b = Make(0.6f);
    for (int i = 0; i < 5; ++i) {
        const float at = 0.03f * static_cast<float>(i);
        Noise(b, rng, at, 0.2f, 0.3f, {0.002f, 0.02f, 0.1f}, Filter::BandPass, rng.Range(1800.0f, 3200.0f), rng.Range(600.0f, 1000.0f), 2.5f);
    }
    Tone(b, 0.0f, 0.25f, 900.0f, 300.0f, 0.18f, {0.005f, 0.05f, 0.1f}, Wave::Triangle);
    FadeOut(b, 0.12f);
    Normalize(b, 0.58f);
    return b;
}

Buffer WebSnare(Rng& rng) {
    Buffer b = Make(0.5f);
    Crackle(b, rng, 0.0f, 0.3f, 220.0f, 0.5f, 0.01f, 1600.0f, 0.6f);
    Noise(b, rng, 0.0f, 0.25f, 0.35f, {0.002f, 0.05f, 0.1f}, Filter::LowPass, 2200.0f, 700.0f, 1.2f);
    Tone(b, 0.0f, 0.2f, 400.0f, 260.0f, 0.2f, {0.002f, 0.05f, 0.08f}, Wave::Triangle);
    FadeOut(b, 0.1f);
    Normalize(b, 0.6f);
    return b;
}

// Splitting into shades: a chord of breathy voices spreading apart.
Buffer ShadeSplit(Rng& rng) {
    const float length = 1.3f;
    Buffer b = Make(length);
    const float notes[3] = {196.0f, 233.1f, 277.2f};
    for (int i = 0; i < 3; ++i) {
        Tone(b, 0.0f, 1.0f, notes[i], notes[i] * (i == 1 ? 1.0f : i == 0 ? 0.94f : 1.06f), 0.2f, {0.05f, 0.5f, 0.4f}, Wave::Triangle, 5.0f, 0.03f);
    }
    Noise(b, rng, 0.0f, 0.9f, 0.4f, {0.02f, 0.3f, 0.4f}, Filter::BandPass, 300.0f, 2400.0f, 1.2f);
    Echo(b, 0.18f, 0.4f, 0.4f);
    FadeOut(b, 0.3f);
    Normalize(b, 0.66f);
    return b;
}

Buffer ShadePop(Rng& rng) {
    Buffer b = Make(0.5f);
    Noise(b, rng, 0.0f, 0.3f, 0.5f, {0.005f, 0.05f, 0.15f}, Filter::BandPass, 1400.0f, 300.0f, 1.2f);
    Tone(b, 0.0f, 0.2f, 520.0f, 180.0f, 0.3f, {0.002f, 0.04f, 0.1f}, Wave::Sine);
    Echo(b, 0.09f, 0.3f, 0.25f);
    FadeOut(b, 0.12f);
    Normalize(b, 0.55f);
    return b;
}

// Found out: a sharp crack of light and a yelp.
Buffer Reveal(Rng& rng) {
    Buffer b = Make(1.0f);
    Tone(b, 0.0f, 0.5f, 1320.0f, 1320.0f, 0.25f, {0.002f, 0.1f, 0.3f}, Wave::Triangle);
    Tone(b, 0.0f, 0.5f, 1760.0f, 1760.0f, 0.18f, {0.002f, 0.1f, 0.3f}, Wave::Triangle);
    Noise(b, rng, 0.0f, 0.3f, 0.5f, {0.002f, 0.04f, 0.12f}, Filter::HighPass, 2500.0f, 5000.0f, 0.8f);
    Tone(b, 0.1f, 0.45f, 700.0f, 300.0f, 0.35f, {0.01f, 0.1f, 0.2f}, Wave::Triangle, 9.0f, 0.04f);
    Echo(b, 0.17f, 0.35f, 0.3f);
    FadeOut(b, 0.25f);
    Normalize(b, 0.7f);
    return b;
}

// The Mycelium King: a deep, wet, many-voiced bellow.
Buffer KingRoar(Rng& rng) {
    const float length = 2.4f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 2.0f, 70.0f, 52.0f, 0.6f, {0.15f, 1.0f, 0.6f}, Wave::Saw, 5.0f, 0.05f);
    Tone(b, 0.1f, 1.8f, 104.0f, 80.0f, 0.35f, {0.2f, 0.9f, 0.5f}, Wave::Saw, 6.5f, 0.06f);
    Noise(b, rng, 0.0f, 2.0f, 0.45f, {0.15f, 1.0f, 0.6f}, Filter::BandPass, 450.0f, 300.0f, 1.3f);
    Bubbles(b, rng, 0.2f, 1.6f, 22.0f, 0.25f, 180.0f, 520.0f);
    Tremolo(b, 0.0f, length, 13.0f, 0.4f);
    LowPass(b, 2200.0f);
    Echo(b, 0.2f, 0.4f, 0.35f);
    FadeOut(b, 0.5f);
    Normalize(b, 0.8f);
    return b;
}

Buffer KingGrowl(Rng& rng) {
    Buffer b = Make(1.0f);
    Tone(b, 0.0f, 0.8f, 82.0f, 66.0f, 0.55f, {0.06f, 0.4f, 0.3f}, Wave::Saw, 9.0f, 0.06f);
    Bubbles(b, rng, 0.0f, 0.7f, 18.0f, 0.25f, 160.0f, 420.0f);
    Noise(b, rng, 0.0f, 0.7f, 0.3f, {0.05f, 0.3f, 0.3f}, Filter::BandPass, 380.0f, 260.0f, 1.3f);
    LowPass(b, 1800.0f);
    FadeOut(b, 0.25f);
    Normalize(b, 0.62f);
    return b;
}

Buffer KingHurt(Rng& rng) {
    Buffer b = Make(1.1f);
    Tone(b, 0.0f, 0.8f, 160.0f, 70.0f, 0.5f, {0.02f, 0.3f, 0.3f}, Wave::Saw, 7.0f, 0.07f);
    Bubbles(b, rng, 0.0f, 0.8f, 30.0f, 0.3f, 200.0f, 600.0f);
    Noise(b, rng, 0.0f, 0.6f, 0.3f, {0.02f, 0.2f, 0.25f}, Filter::BandPass, 700.0f, 300.0f, 1.2f);
    LowPass(b, 2400.0f);
    Echo(b, 0.15f, 0.3f, 0.25f);
    FadeOut(b, 0.3f);
    Normalize(b, 0.66f);
    return b;
}

Buffer KingDie(Rng& rng) {
    const float length = 4.0f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 2.6f, 90.0f, 34.0f, 0.6f, {0.1f, 1.2f, 1.0f}, Wave::Saw, 4.0f, 0.06f);
    Bubbles(b, rng, 0.3f, 2.6f, 26.0f, 0.3f, 120.0f, 480.0f);
    Noise(b, rng, 0.5f, 3.0f, 0.45f, {0.6f, 1.0f, 1.0f}, Filter::LowPass, 1400.0f, 200.0f, 0.9f);  // collapsing into spore dust
    Crackle(b, rng, 0.8f, 2.4f, 50.0f, 0.3f, 0.02f, 900.0f, 0.6f);
    Echo(b, 0.27f, 0.45f, 0.4f);
    FadeOut(b, 0.8f);
    Normalize(b, 0.8f);
    return b;
}

// The fungal ring wakes: a low swell, then glassy chimes like glowing caps opening.
Buffer FungalAwaken(Rng& rng) {
    const float length = 3.6f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 3.0f, 48.0f, 62.0f, 0.5f, {0.8f, 1.4f, 0.8f}, Wave::Sine);
    Noise(b, rng, 0.0f, 3.0f, 0.4f, {0.7f, 1.4f, 0.8f}, Filter::LowPass, 300.0f, 900.0f, 1.0f);
    Bubbles(b, rng, 0.6f, 2.4f, 16.0f, 0.25f, 150.0f, 500.0f);
    const float notes[4] = {311.1f, 369.99f, 415.3f, 554.4f};
    for (int i = 0; i < 4; ++i) Tone(b, 0.6f + 0.5f * static_cast<float>(i), 1.4f, notes[i], notes[i], 0.1f, {0.03f, 0.2f, 0.6f}, Wave::Triangle);
    Echo(b, 0.27f, 0.4f, 0.35f);
    FadeOut(b, 0.6f);
    Normalize(b, 0.75f);
    return b;
}

// A spore pod bursting: a wet pop and a hiss of spores.
Buffer SporeBurst(Rng& rng) {
    Buffer b = Make(0.8f);
    Tone(b, 0.0f, 0.12f, 260.0f, 90.0f, 0.6f, {0.002f, 0.02f, 0.06f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.7f, 0.5f, {0.005f, 0.1f, 0.35f}, Filter::BandPass, 2600.0f, 1200.0f, 0.9f);
    Bubbles(b, rng, 0.0f, 0.3f, 40.0f, 0.3f, 300.0f, 900.0f);
    FadeOut(b, 0.25f);
    Normalize(b, 0.64f);
    return b;
}

// Mushrooms pushing up out of the ground, quickly, one after another.
Buffer RingGrow(Rng& rng) {
    Buffer b = Make(1.4f);
    for (int i = 0; i < 9; ++i) {
        const float at = 0.12f * static_cast<float>(i);
        Tone(b, at, 0.16f, rng.Range(160.0f, 240.0f), rng.Range(320.0f, 440.0f), 0.25f, {0.01f, 0.04f, 0.08f}, Wave::Sine);
        Noise(b, rng, at, 0.1f, 0.15f, {0.005f, 0.02f, 0.05f}, Filter::LowPass, 900.0f, 400.0f, 0.8f);
    }
    Tone(b, 0.0f, 1.3f, 60.0f, 70.0f, 0.3f, {0.3f, 0.6f, 0.4f}, Wave::Sine);
    FadeOut(b, 0.2f);
    Normalize(b, 0.6f);
    return b;
}

// The mycelium carries the King under the ground.
Buffer MyceliumRumble(Rng& rng) {
    const float length = 1.8f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 1.6f, 44.0f, 38.0f, 0.7f, {0.2f, 0.9f, 0.5f}, Wave::Sine);
    Noise(b, rng, 0.0f, 1.6f, 0.5f, {0.2f, 0.9f, 0.5f}, Filter::LowPass, 500.0f, 260.0f, 0.9f);
    Crackle(b, rng, 0.0f, 1.5f, 70.0f, 0.3f, 0.015f, 700.0f, 0.6f);
    Tremolo(b, 0.0f, length, 7.0f, 0.4f);
    FadeOut(b, 0.4f);
    Normalize(b, 0.7f);
    return b;
}

// Rising beside a nest: soil and roots torn, a heavy thump.
Buffer Sprout(Rng& rng) {
    Buffer b = Make(1.1f);
    Tone(b, 0.0f, 0.5f, 96.0f, 34.0f, 0.9f, {0.002f, 0.05f, 0.3f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.7f, 0.6f, {0.003f, 0.08f, 0.35f}, Filter::LowPass, 1800.0f, 300.0f, 0.9f);
    Crackle(b, rng, 0.02f, 0.5f, 90.0f, 0.45f, 0.02f, 900.0f, 0.6f);
    Bubbles(b, rng, 0.05f, 0.5f, 30.0f, 0.25f, 200.0f, 700.0f);
    Echo(b, 0.12f, 0.25f, 0.2f);
    FadeOut(b, 0.3f);
    Normalize(b, 0.8f);
    return b;
}

Buffer NestBreak(Rng& rng) {
    Buffer b = Make(1.0f);
    Tone(b, 0.0f, 0.3f, 300.0f, 90.0f, 0.5f, {0.002f, 0.04f, 0.15f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.8f, 0.55f, {0.003f, 0.1f, 0.4f}, Filter::BandPass, 2200.0f, 800.0f, 0.9f);
    Bubbles(b, rng, 0.0f, 0.5f, 50.0f, 0.35f, 300.0f, 1000.0f);
    Tone(b, 0.05f, 0.6f, 830.0f, 520.0f, 0.12f, {0.01f, 0.1f, 0.3f}, Wave::Triangle);
    Echo(b, 0.14f, 0.3f, 0.25f);
    FadeOut(b, 0.3f);
    Normalize(b, 0.7f);
    return b;
}

Buffer SporelingPop(Rng& rng) {
    Buffer b = Make(0.4f);
    Tone(b, 0.0f, 0.1f, 520.0f, 200.0f, 0.5f, {0.002f, 0.02f, 0.05f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.3f, 0.35f, {0.003f, 0.05f, 0.12f}, Filter::BandPass, 2400.0f, 1200.0f, 0.9f);
    FadeOut(b, 0.1f);
    Normalize(b, 0.52f);
    return b;
}

// A sporeling swells before it bursts: a rising squeaky inflate.
Buffer SporelingSwell(Rng& rng) {
    Buffer b = Make(0.75f);
    Tone(b, 0.0f, 0.7f, 180.0f, 520.0f, 0.35f, {0.05f, 0.5f, 0.15f}, Wave::Triangle, 11.0f, 0.05f);
    Bubbles(b, rng, 0.0f, 0.6f, 20.0f, 0.2f, 300.0f, 800.0f);
    FadeOut(b, 0.1f);
    Normalize(b, 0.5f);
    return b;
}

// Tendrils whipping through the air.
Buffer Lash(Rng& rng) {
    Buffer b = Make(0.6f);
    Noise(b, rng, 0.0f, 0.3f, 0.6f, {0.04f, 0.04f, 0.1f}, Filter::BandPass, 500.0f, 2600.0f, 1.0f);
    Tone(b, 0.18f, 0.3f, 120.0f, 46.0f, 0.7f, {0.003f, 0.03f, 0.14f}, Wave::Sine);
    Bubbles(b, rng, 0.18f, 0.2f, 40.0f, 0.2f, 200.0f, 600.0f);
    FadeOut(b, 0.12f);
    Normalize(b, 0.7f);
    return b;
}

// The cap spinning: a whirring hum and a stream of soft puffs.
Buffer SporeSpiral(Rng& rng) {
    const float length = 2.8f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 2.6f, 90.0f, 140.0f, 0.4f, {0.2f, 2.0f, 0.4f}, Wave::Triangle, 6.0f, 0.04f);
    Noise(b, rng, 0.0f, 2.6f, 0.4f, {0.2f, 2.0f, 0.4f}, Filter::BandPass, 900.0f, 1600.0f, 1.4f);
    Tremolo(b, 0.0f, length, 9.0f, 0.6f);
    FadeOut(b, 0.4f);
    Normalize(b, 0.64f);
    return b;
}

// Dry rattling plates and loose grit. Each impulse is short enough for the spaces to read.
Buffer SandRattle(Rng& rng, bool collapse) {
    Buffer b = Make(collapse ? 1.35f : 0.58f);
    const int strikes = collapse ? 11 : 6;
    for (int i = 0; i < strikes; ++i) {
        const float at = collapse ? 0.06f * i + 0.004f * i * i : i * 0.071f;
        Noise(b, rng, at, 0.075f, 0.54f, {0.002f, 0.012f, 0.055f}, Filter::BandPass, 2700 - 110.f*i, 920, 1.1f);
        Tone(b, at, 0.085f, 280 - 10.f*i, 92, 0.28f, {0.002f, 0.01f, 0.06f}, Wave::Triangle);
    }
    if (collapse) Noise(b, rng, 0.3f, 0.85f, 0.45f, {0.01f, 0.2f, 0.55f}, Filter::LowPass, 1300, 160, 0.8f);
    FadeOut(b, 0.07f);
    Normalize(b, 0.69f);
    return b;
}

Buffer DuneImpact(Rng& rng, float bass, float length, bool thorns) {
    Buffer b = Make(length);
    Tone(b, 0, length * 0.73f, bass * 2.3f, bass, 0.8f, {0.003f, 0.03f, length * 0.5f}, Wave::Sine);
    Crackle(b, rng, 0.015f, length * 0.53f, thorns ? 100 : 50, 0.47f, 0.016f, thorns ? 3100 : 1480, 0.6f);
    Noise(b, rng, 0, length * 0.85f, 0.5f, {0.004f, 0.045f, length * 0.6f}, Filter::BandPass, thorns ? 2200 : 850, 240, 1.1f);
    FadeOut(b, 0.08f);
    Normalize(b, 0.77f);
    return b;
}

Buffer BuriedSun(Rng& rng, float length, float low, bool rising) {
    Buffer b = Make(length);
    const float end = low * (rising ? 1.5f : 0.62f);
    Tone(b, 0, length * 0.8f, low, end, 0.63f, {0.09f, 0.2f, length * 0.42f}, Wave::Triangle);
    Tone(b, 0.045f, length * 0.74f, low * 2.73f, end * 2.6f, 0.25f, {0.06f, 0.12f, length * 0.4f}, Wave::Sine);
    Noise(b, rng, 0, length * 0.85f, 0.35f, {0.12f, 0.15f, length * 0.38f}, Filter::BandPass, 540, rising ? 1700 : 340, 0.9f);
    Tremolo(b, 0, length, 12, 0.2f);
    Echo(b, 0.12f, 0.23f, 0.22f);
    FadeOut(b, 0.15f);
    Normalize(b, 0.72f);
    return b;
}

Buffer DuneGust(Rng& rng) {
    Buffer b = Make(1.05f);
    Noise(b, rng, 0, 0.96f, 0.6f, {0.12f, 0.21f, 0.54f}, Filter::BandPass, 480, 2300, 1.2f);
    Crackle(b, rng, 0.2f, 0.56f, 140, 0.28f, 0.008f, 2400, 0.5f);
    FadeOut(b, 0.12f);
    Normalize(b, 0.67f);
    return b;
}

// ---------------------------------------------------------------------------------------------
// Azure Coast: water (wash, splash, spout, whirl), a ray's whistling cry and a kraken's deep groan.
// ---------------------------------------------------------------------------------------------
// A wave breaking: a surge of filtered noise that swells, a low rumble under it, foam fizzing after.
Buffer Wash(Rng& rng, float length, float bright, float rumble, float fizz) {
    Buffer b = Make(length + 0.4f);
    Noise(b, rng, 0.0f, length, 0.75f, {length * 0.25f, length * 0.2f, length * 0.35f}, Filter::LowPass, bright * 0.4f, bright, 0.7f);
    Noise(b, rng, length * 0.2f, length * 0.8f, 0.35f, {0.05f, length * 0.3f, length * 0.3f}, Filter::BandPass, 2600.0f, 1400.0f, 0.9f);
    if (rumble > 0.0f) Tone(b, 0.0f, length, rumble, rumble * 0.7f, 0.45f, {length * 0.2f, length * 0.3f, length * 0.4f}, Wave::Sine);
    if (fizz > 0.0f) Crackle(b, rng, length * 0.4f, length * 0.6f + 0.3f, 90.0f * fizz, 0.18f, 0.012f, 5200.0f, 2000.0f);
    LowPass(b, 7000.0f);
    FadeOut(b, 0.25f);
    Normalize(b, 0.72f);
    return b;
}

// Something heavy lands in water / wet sand: a thump, a splash crown, drops falling back.
Buffer WaterHit(Rng& rng, float thump, float weight) {
    const float length = 0.6f + 0.5f * weight;
    Buffer b = Make(length);
    Tone(b, 0.0f, 0.3f + 0.2f * weight, thump, thump * 0.45f, 0.7f, {0.002f, 0.03f, 0.12f + 0.1f * weight}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.35f + 0.2f * weight, 0.7f, {0.003f, 0.04f, 0.12f + 0.08f * weight}, Filter::BandPass, 2400.0f, 700.0f, 0.9f);
    Bubbles(b, rng, 0.08f, length - 0.15f, 26.0f, 0.22f, 500.0f, 1500.0f);
    Crackle(b, rng, 0.15f, length - 0.2f, 40.0f, 0.15f, 0.01f, 4200.0f, 1800.0f);
    FadeOut(b, 0.15f);
    Normalize(b, 0.74f);
    return b;
}

// Reefbreaker's voice: a hollow, whistling cry that bends down (pain: shorter and broken).
Buffer RayCry(Rng& rng, float length, float hi, float lo, bool broken) {
    Buffer b = Make(length + 0.3f);
    Tone(b, 0.0f, length, hi, lo, 0.42f, {0.05f, length * 0.4f, length * 0.3f}, Wave::Sine, 5.5f, 0.04f);
    Tone(b, 0.0f, length, hi * 1.5f, lo * 1.5f, 0.12f, {0.06f, length * 0.3f, length * 0.25f}, Wave::Triangle, 5.5f, 0.04f);
    Tone(b, 0.0f, length * 0.8f, hi * 0.25f, lo * 0.25f, 0.3f, {0.08f, length * 0.3f, length * 0.3f}, Wave::Saw, 3.0f, 0.03f);
    Noise(b, rng, 0.0f, length, 0.16f, {0.06f, length * 0.4f, length * 0.3f}, Filter::BandPass, 1800.0f, 900.0f, 1.6f);
    if (broken) Tremolo(b, 0.0f, length, 14.0f, 0.6f);
    LowPass(b, 5200.0f);
    Echo(b, 0.11f, 0.3f, 0.25f);
    FadeOut(b, 0.25f);
    Normalize(b, 0.68f);
    return b;
}

// The Kraken: a huge, bubbling groan from under the water.
Buffer KrakenVoice(Rng& rng, float length, float f0, float f1, float bubbles, float rough) {
    Buffer b = Make(length + 0.5f);
    Tone(b, 0.0f, length, f0, f1, 0.6f, {length * 0.15f, length * 0.4f, length * 0.35f}, Wave::Saw, 4.0f, 0.05f);
    Tone(b, 0.0f, length, f0 * 0.5f, f1 * 0.5f, 0.5f, {length * 0.2f, length * 0.4f, length * 0.4f}, Wave::Sine);
    Tone(b, 0.05f, length * 0.8f, f0 * 2.02f, f1 * 1.9f, 0.14f, {0.1f, length * 0.3f, length * 0.3f}, Wave::Triangle, 6.0f, 0.06f);
    Noise(b, rng, 0.0f, length, 0.3f * rough, {length * 0.2f, length * 0.3f, length * 0.4f}, Filter::BandPass, 520.0f, 300.0f, 1.2f);
    if (rough > 0.0f) Tremolo(b, 0.0f, length, 23.0f, 0.35f * rough);
    if (bubbles > 0.0f) Bubbles(b, rng, 0.0f, length + 0.3f, 30.0f * bubbles, 0.2f, 180.0f, 700.0f);
    LowPass(b, 2400.0f);
    Echo(b, 0.17f, 0.32f, 0.28f);
    FadeOut(b, 0.35f);
    Normalize(b, 0.76f);
    return b;
}

// A tentacle sliding up out of a hole: wet sucking, water streaming off.
Buffer TentacleRise(Rng& rng) {
    const float length = 0.9f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, 0.8f, 0.5f, {0.25f, 0.2f, 0.25f}, Filter::BandPass, 500.0f, 1800.0f, 1.4f);
    Bubbles(b, rng, 0.0f, 0.8f, 40.0f, 0.3f, 300.0f, 1100.0f);
    Tone(b, 0.0f, 0.7f, 70.0f, 110.0f, 0.3f, {0.2f, 0.2f, 0.2f}, Wave::Sine);
    FadeOut(b, 0.2f);
    Normalize(b, 0.6f);
    return b;
}

// A rubbery whip-crack into water.
Buffer TentacleSlam(Rng& rng) {
    const float length = 0.8f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, 0.05f, 0.6f, {0.001f, 0.01f, 0.03f}, Filter::HighPass, 3000.0f, 1500.0f, 0.8f);
    Tone(b, 0.01f, 0.35f, 120.0f, 48.0f, 0.75f, {0.002f, 0.04f, 0.14f}, Wave::Sine);
    Noise(b, rng, 0.02f, 0.5f, 0.6f, {0.004f, 0.05f, 0.16f}, Filter::BandPass, 2000.0f, 600.0f, 0.9f);
    Bubbles(b, rng, 0.12f, 0.6f, 22.0f, 0.18f, 400.0f, 1200.0f);
    FadeOut(b, 0.15f);
    Normalize(b, 0.76f);
    return b;
}

// A tentacle cut through: a wet chop and a squelch.
Buffer TentacleCut(Rng& rng) {
    const float length = 0.6f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, 0.08f, 0.7f, {0.001f, 0.01f, 0.05f}, Filter::BandPass, 3200.0f, 1200.0f, 1.0f);
    Tone(b, 0.0f, 0.25f, 260.0f, 90.0f, 0.4f, {0.002f, 0.03f, 0.08f}, Wave::Triangle);
    Noise(b, rng, 0.05f, 0.4f, 0.45f, {0.01f, 0.05f, 0.12f}, Filter::LowPass, 1200.0f, 300.0f, 1.8f);
    Bubbles(b, rng, 0.1f, 0.45f, 30.0f, 0.2f, 300.0f, 900.0f);
    FadeOut(b, 0.1f);
    Normalize(b, 0.72f);
    return b;
}

// Ink: a thick spit (rising gurgle) or a splat (low wet slap).
Buffer Ink(Rng& rng, bool spit) {
    const float length = spit ? 0.7f : 0.5f;
    Buffer b = Make(length);
    if (spit) {
        Noise(b, rng, 0.0f, 0.5f, 0.5f, {0.15f, 0.1f, 0.15f}, Filter::BandPass, 300.0f, 1400.0f, 2.0f);
        Bubbles(b, rng, 0.0f, 0.5f, 45.0f, 0.3f, 200.0f, 700.0f);
        Tone(b, 0.35f, 0.25f, 160.0f, 70.0f, 0.5f, {0.005f, 0.03f, 0.1f}, Wave::Sine);
    } else {
        Tone(b, 0.0f, 0.2f, 140.0f, 55.0f, 0.6f, {0.002f, 0.02f, 0.08f}, Wave::Sine);
        Noise(b, rng, 0.0f, 0.3f, 0.6f, {0.002f, 0.02f, 0.1f}, Filter::LowPass, 1600.0f, 400.0f, 1.6f);
        Bubbles(b, rng, 0.05f, 0.35f, 30.0f, 0.18f, 200.0f, 600.0f);
    }
    FadeOut(b, 0.1f);
    Normalize(b, 0.66f);
    return b;
}

// A swirling current: a rising, phasing roar of water.
Buffer Whirl(Rng& rng, float length) {
    Buffer b = Make(length + 0.3f);
    Noise(b, rng, 0.0f, length, 0.7f, {length * 0.5f, length * 0.2f, length * 0.25f}, Filter::BandPass, 400.0f, 1600.0f, 1.8f);
    Noise(b, rng, 0.0f, length, 0.35f, {length * 0.4f, length * 0.2f, length * 0.25f}, Filter::LowPass, 300.0f, 700.0f, 0.8f);
    Tremolo(b, 0.0f, length, 5.0f, 0.4f);
    Bubbles(b, rng, length * 0.3f, length * 0.7f, 35.0f, 0.2f, 300.0f, 1200.0f);
    Tone(b, 0.0f, length, 55.0f, 80.0f, 0.3f, {length * 0.4f, length * 0.3f, length * 0.3f}, Wave::Sine);
    FadeOut(b, 0.3f);
    Normalize(b, 0.68f);
    return b;
}

// A geyser: a hiss climbing to a burst, water raining back.
Buffer GeyserBurst(Rng& rng) {
    const float length = 1.0f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, 0.35f, 0.4f, {0.25f, 0.05f, 0.05f}, Filter::HighPass, 1500.0f, 4000.0f, 0.8f);
    Noise(b, rng, 0.3f, 0.6f, 0.75f, {0.005f, 0.06f, 0.2f}, Filter::BandPass, 2600.0f, 800.0f, 0.8f);
    Tone(b, 0.3f, 0.3f, 90.0f, 50.0f, 0.5f, {0.003f, 0.03f, 0.12f}, Wave::Sine);
    Crackle(b, rng, 0.45f, 0.5f, 120.0f, 0.2f, 0.01f, 4800.0f, 2000.0f);
    FadeOut(b, 0.2f);
    Normalize(b, 0.7f);
    return b;
}

// The conch is answered: a long horn-like call over a swelling tide.
Buffer TideAwaken(Rng& rng) {
    const float length = 3.0f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 1.6f, 196.0f, 196.0f, 0.38f, {0.25f, 1.0f, 0.4f}, Wave::Triangle, 4.5f, 0.012f);
    Tone(b, 0.0f, 1.6f, 293.0f, 293.0f, 0.16f, {0.3f, 1.0f, 0.4f}, Wave::Sine, 4.5f, 0.012f);
    Tone(b, 1.2f, 1.6f, 62.0f, 40.0f, 0.55f, {0.4f, 0.6f, 0.6f}, Wave::Saw, 3.0f, 0.04f);
    Noise(b, rng, 0.8f, 2.0f, 0.5f, {0.8f, 0.5f, 0.6f}, Filter::LowPass, 400.0f, 1800.0f, 0.7f);
    Bubbles(b, rng, 1.4f, 1.5f, 30.0f, 0.2f, 150.0f, 600.0f);
    LowPass(b, 5000.0f);
    Echo(b, 0.22f, 0.35f, 0.3f);
    FadeOut(b, 0.5f);
    Normalize(b, 0.74f);
    return b;
}
}  // namespace

// Afflictions (boss buff round): what the player hears when a boss move sticks.
// Poison: a wet, sizzling gulp.
Buffer PoisonHit(Rng& rng) {
    Buffer b = Make(0.55f);
    Tone(b, 0.0f, 0.18f, 360.0f, 150.0f, 0.45f, {0.003f, 0.04f, 0.1f}, Wave::Sine, 9.0f, 0.04f);
    Bubbles(b, rng, 0.02f, 0.4f, 26.0f, 0.24f, 380.0f, 1100.0f);
    Noise(b, rng, 0.05f, 0.45f, 0.22f, {0.02f, 0.1f, 0.3f}, Filter::BandPass, 3200.0f, 1800.0f, 1.1f);
    FadeOut(b, 0.12f);
    Normalize(b, 0.48f);
    return b;
}

// Stun: a heavy knock and a ringing daze.
Buffer StunHit(Rng& rng) {
    Buffer b = Make(0.9f);
    Tone(b, 0.0f, 0.16f, 160.0f, 70.0f, 0.6f, {0.001f, 0.03f, 0.1f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.12f, 0.4f, {0.001f, 0.02f, 0.08f}, Filter::LowPass, 900.0f, 300.0f, 0.8f);
    Tone(b, 0.08f, 0.75f, 1320.0f, 1180.0f, 0.12f, {0.01f, 0.2f, 0.5f}, Wave::Triangle, 7.0f, 0.02f);
    Tone(b, 0.12f, 0.7f, 1760.0f, 1580.0f, 0.08f, {0.01f, 0.2f, 0.45f}, Wave::Sine, 6.0f, 0.02f);
    FadeOut(b, 0.15f);
    Normalize(b, 0.5f);
    return b;
}

// Freeze: frost snaps shut around the target.
Buffer FreezeLock(Rng& rng) {
    Buffer b = Make(0.8f);
    Crackle(b, rng, 0.0f, 0.35f, 140.0f, 0.3f, 0.01f, 6200.0f, 0.5f);
    Noise(b, rng, 0.0f, 0.5f, 0.3f, {0.005f, 0.08f, 0.3f}, Filter::HighPass, 4200.0f, 2600.0f, 0.9f);
    Tone(b, 0.02f, 0.6f, 2400.0f, 2100.0f, 0.1f, {0.005f, 0.1f, 0.4f}, Wave::Sine);
    Tone(b, 0.0f, 0.1f, 220.0f, 120.0f, 0.35f, {0.001f, 0.02f, 0.06f}, Wave::Sine);
    FadeOut(b, 0.15f);
    Normalize(b, 0.5f);
    return b;
}

// Amber Armor breaks: a resin shell cracks and rains down.
Buffer AmberShatter(Rng& rng) {
    Buffer b = DuneImpact(rng, 150, 1.0f, true);
    Crackle(b, rng, 0.05f, 0.7f, 90.0f, 0.35f, 0.015f, 4800.0f, 0.6f);
    Tone(b, 0.0f, 0.9f, 880.0f, 620.0f, 0.12f, {0.005f, 0.2f, 0.6f}, Wave::Triangle);
    FadeOut(b, 0.2f);
    Normalize(b, 0.55f);
    return b;
}

// Gear equipped: a soft buckle click.
Buffer Equip(Rng& rng) {
    Buffer b = Make(0.3f);
    Noise(b, rng, 0.0f, 0.05f, 0.35f, {0.001f, 0.005f, 0.03f}, Filter::BandPass, 2600.0f, 2000.0f, 1.2f);
    Tone(b, 0.03f, 0.2f, 660.0f, 990.0f, 0.25f, {0.003f, 0.03f, 0.1f}, Wave::Triangle);
    FadeOut(b, 0.05f);
    Normalize(b, 0.4f);
    return b;
}

// Execution Cleaver (2026-12-05): a stack of Armor Crush = iron biting and grinding into plate (played at a
// rising pitch per stack); breaking the armour or a shield = a heavy plate shattering.
Buffer CrushStack(Rng& rng) {
    Buffer b = Make(0.5f);
    Tone(b, 0.0f, 0.12f, 140.0f, 70.0f, 0.55f, {0.001f, 0.02f, 0.08f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.22f, 0.45f, {0.001f, 0.03f, 0.15f}, Filter::BandPass, 1800.0f, 900.0f, 1.3f);
    Crackle(b, rng, 0.02f, 0.2f, 120.0f, 0.3f, 0.008f, 3200.0f, 0.5f);
    Tone(b, 0.01f, 0.4f, 620.0f, 560.0f, 0.12f, {0.002f, 0.05f, 0.3f}, Wave::Triangle, 11.0f, 0.03f);
    Tone(b, 0.01f, 0.35f, 1480.0f, 1390.0f, 0.06f, {0.002f, 0.04f, 0.25f}, Wave::Sine);
    FadeOut(b, 0.1f);
    Normalize(b, 0.5f);
    return b;
}

Buffer ArmorShatterSound(Rng& rng) {
    Buffer b = Make(1.3f);
    Tone(b, 0.0f, 0.25f, 110.0f, 45.0f, 0.7f, {0.001f, 0.03f, 0.18f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.5f, 0.5f, {0.001f, 0.05f, 0.35f}, Filter::LowPass, 2600.0f, 500.0f, 0.8f);
    Crackle(b, rng, 0.03f, 0.9f, 160.0f, 0.4f, 0.012f, 4200.0f, 0.55f);
    Crackle(b, rng, 0.25f, 0.9f, 60.0f, 0.25f, 0.02f, 2400.0f, 0.5f);  // pieces landing
    Tone(b, 0.0f, 1.0f, 980.0f, 760.0f, 0.12f, {0.002f, 0.1f, 0.8f}, Wave::Triangle, 6.0f, 0.02f);
    Tone(b, 0.0f, 0.9f, 1630.0f, 1320.0f, 0.07f, {0.002f, 0.1f, 0.7f}, Wave::Sine);
    FadeOut(b, 0.25f);
    Normalize(b, 0.6f);
    return b;
}

std::vector<SkillSoundRecipe> BossSoundRecipes() {
    std::vector<SkillSoundRecipe> list = {
        {"boss/sand_rattle", [](Rng& r, int) { return SandRattle(r, false); }, 2},
        {"boss/plate_chip", [](Rng& r, int) { return DuneImpact(r, 110, 0.38f, false); }, 2},
        {"boss/shell_collapse", [](Rng& r, int) { return SandRattle(r, true); }, 1},
        {"boss/solar_horn", [](Rng& r, int) { return BuriedSun(r, 2.1f, 86, true); }, 1},
        {"boss/solar_charge", [](Rng& r, int) { return BuriedSun(r, 0.8f, 122, true); }, 1},
        {"boss/amber_resonance", [](Rng& r, int) { return BuriedSun(r, 1.05f, 370, false); }, 1},
        {"boss/monolith_fall", [](Rng& r, int) { return DuneImpact(r, 37, 1.9f, false); }, 1},
        {"boss/solar_impact", [](Rng& r, int) { return DuneImpact(r, 59, 0.83f, false); }, 2},
        {"boss/dune_gust", [](Rng& r, int) { return DuneGust(r); }, 2},
        {"boss/thorn_snap", [](Rng& r, int) { return DuneImpact(r, 170, 0.48f, true); }, 2},
        {"boss/boar_roar", [](Rng& r, int) { return BoarRoar(r); }, 1},
        {"boss/snort", [](Rng& r, int) { return Snort(r); }, 1},
        {"boss/stomp", [](Rng& r, int) { return Stomp(r); }, 1},
        {"boss/charge", [](Rng& r, int) { return Charge(r); }, 1},
        {"boss/hooves", [](Rng& r, int) { return Hooves(r); }, 2},
        {"boss/gore", [](Rng& r, int) { return Gore(r); }, 1},
        {"boss/boar_hurt", [](Rng& r, int) { return BoarHurt(r); }, 1},
        {"boss/boar_die", [](Rng& r, int) { return BoarDie(r); }, 1},
        {"boss/quills", [](Rng& r, int) { return Quills(r); }, 1},
        {"boss/roots", [](Rng& r, int) { return Roots(r); }, 2},
        {"boss/slam", [](Rng& r, int) { return Slam(r); }, 1},
        {"boss/log", [](Rng& r, int) { return LogHit(r); }, 1},
        {"boss/creak", [](Rng& r, int) { return Creak(r); }, 2},
        {"boss/rumble", [](Rng& r, int) { return Rumble(r); }, 1},
        {"boss/treant_roar", [](Rng& r, int) { return TreantRoar(r); }, 1},
        {"boss/treant_hurt", [](Rng& r, int) { return TreantHurt(r); }, 1},
        {"boss/awaken", [](Rng& r, int) { return Awaken(r); }, 1},
        {"boss/crack", [](Rng& r, int) { return Crack(r); }, 1},
        {"boss/treant_die", [](Rng& r, int) { return TreantDie(r); }, 1},
        {"boss/hit", [](Rng& r, int) { return Hit(r); }, 1},
        {"boss/ice_crack", [](Rng& r, int) { return IceCrack(r); }, 2},
        {"boss/ice_shatter", [](Rng& r, int) { return IceShatter(r); }, 2},
        {"boss/snow_thud", [](Rng& r, int) { return SnowThud(r); }, 2},
        {"boss/snow_scoop", [](Rng& r, int) { return SnowScoop(r); }, 1},
        {"boss/snow_throw", [](Rng& r, int) { return SnowThrow(r); }, 1},
        {"boss/paws", [](Rng& r, int) { return Paws(r); }, 2},
        {"boss/wolf_snarl", [](Rng& r, int) { return WolfSnarl(r); }, 2},
        {"boss/wolf_howl", [](Rng& r, int) { return WolfHowl(r); }, 1},
        {"boss/wolf_lunge", [](Rng& r, int) { return WolfLunge(r); }, 1},
        {"boss/wolf_dig", [](Rng& r, int) { return WolfDig(r); }, 1},
        {"boss/snow_rumble", [](Rng& r, int) { return SnowRumble(r); }, 2},
        {"boss/wolf_erupt", [](Rng& r, int) { return WolfErupt(r); }, 1},
        {"boss/bite", [](Rng& r, int) { return Bite(r); }, 2},
        {"boss/wolf_hurt", [](Rng& r, int) { return WolfHurt(r); }, 1},
        {"boss/wolf_die", [](Rng& r, int) { return WolfDie(r); }, 1},
        {"boss/frost_wind", [](Rng& r, int) { return FrostWind(r); }, 1},
        {"boss/frost_awaken", [](Rng& r, int) { return FrostAwaken(r); }, 1},
        {"boss/dragon_roar", [](Rng& r, int) { return DragonRoar(r); }, 1},
        {"boss/dragon_growl", [](Rng& r, int) { return DragonGrowl(r); }, 2},
        {"boss/dragon_inhale", [](Rng& r, int) { return DragonInhale(r); }, 1},
        {"boss/frost_breath", [](Rng& r, int) { return FrostBreath(r); }, 1},
        {"boss/wings", [](Rng& r, int) { return Wings(r); }, 1},
        {"boss/dragon_dive", [](Rng& r, int) { return DragonDive(r); }, 1},
        {"boss/dragon_crash", [](Rng& r, int) { return DragonCrash(r); }, 1},
        {"boss/claw", [](Rng& r, int) { return Claw(r); }, 2},
        {"boss/tail", [](Rng& r, int) { return Tail(r); }, 1},
        {"boss/dragon_hurt", [](Rng& r, int) { return DragonHurt(r); }, 1},
        {"boss/dragon_die", [](Rng& r, int) { return DragonDie(r); }, 1},
        {"boss/dusk_howl", [](Rng& r, int) { return DuskHowl(r); }, 1},
        {"boss/dusk_growl", [](Rng& r, int) { return DuskGrowl(r); }, 2},
        {"boss/dusk_hurt", [](Rng& r, int) { return DuskHurt(r); }, 1},
        {"boss/dusk_die", [](Rng& r, int) { return DuskDie(r); }, 1},
        {"boss/shadow_sink", [](Rng& r, int) { return ShadowSink(r); }, 1},
        {"boss/shadow_rise", [](Rng& r, int) { return ShadowRise(r); }, 1},
        {"boss/rend", [](Rng& r, int) { return Rend(r); }, 2},
        {"boss/web_shoot", [](Rng& r, int) { return WebShoot(r); }, 1},
        {"boss/web_snare", [](Rng& r, int) { return WebSnare(r); }, 1},
        {"boss/shade_split", [](Rng& r, int) { return ShadeSplit(r); }, 1},
        {"boss/shade_pop", [](Rng& r, int) { return ShadePop(r); }, 2},
        {"boss/reveal", [](Rng& r, int) { return Reveal(r); }, 1},
        {"boss/king_roar", [](Rng& r, int) { return KingRoar(r); }, 1},
        {"boss/king_growl", [](Rng& r, int) { return KingGrowl(r); }, 2},
        {"boss/king_hurt", [](Rng& r, int) { return KingHurt(r); }, 1},
        {"boss/king_die", [](Rng& r, int) { return KingDie(r); }, 1},
        {"boss/fungal_awaken", [](Rng& r, int) { return FungalAwaken(r); }, 1},
        {"boss/spore_burst", [](Rng& r, int) { return SporeBurst(r); }, 2},
        {"boss/ring_grow", [](Rng& r, int) { return RingGrow(r); }, 1},
        {"boss/mycelium_rumble", [](Rng& r, int) { return MyceliumRumble(r); }, 1},
        {"boss/sprout", [](Rng& r, int) { return Sprout(r); }, 1},
        {"boss/nest_break", [](Rng& r, int) { return NestBreak(r); }, 1},
        {"boss/sporeling_pop", [](Rng& r, int) { return SporelingPop(r); }, 2},
        {"boss/sporeling_swell", [](Rng& r, int) { return SporelingSwell(r); }, 2},
        {"boss/lash", [](Rng& r, int) { return Lash(r); }, 2},
        {"boss/spore_spiral", [](Rng& r, int) { return SporeSpiral(r); }, 1},
        {"boss/ray_cry", [](Rng& r, int) { return RayCry(r, 1.1f, 920.0f, 520.0f, false); }, 2},
        {"boss/ray_hurt", [](Rng& r, int) { return RayCry(r, 0.45f, 1100.0f, 700.0f, true); }, 2},
        {"boss/ray_die", [](Rng& r, int) { return RayCry(r, 1.8f, 760.0f, 260.0f, true); }, 1},
        {"boss/wing_slap", [](Rng& r, int) { return WaterHit(r, 110.0f, 0.2f); }, 2},
        {"boss/wave_crash", [](Rng& r, int) { return Wash(r, 0.9f, 3200.0f, 60.0f, 1.0f); }, 2},
        {"boss/undertow", [](Rng& r, int) { return Whirl(r, 1.6f); }, 1},
        {"boss/breach", [](Rng& r, int) { return Wash(r, 0.7f, 2600.0f, 0.0f, 0.6f); }, 1},
        {"boss/splash_land", [](Rng& r, int) { return WaterHit(r, 70.0f, 1.0f); }, 2},
        {"boss/kraken_roar", [](Rng& r, int) { return KrakenVoice(r, 2.2f, 58.0f, 42.0f, 1.0f, 1.0f); }, 1},
        {"boss/kraken_growl", [](Rng& r, int) { return KrakenVoice(r, 0.9f, 72.0f, 60.0f, 0.6f, 0.6f); }, 2},
        {"boss/kraken_hurt", [](Rng& r, int) { return KrakenVoice(r, 0.6f, 110.0f, 70.0f, 0.4f, 1.0f); }, 2},
        {"boss/kraken_die", [](Rng& r, int) { return KrakenVoice(r, 3.2f, 64.0f, 30.0f, 1.5f, 0.8f); }, 1},
        {"boss/tentacle_rise", [](Rng& r, int) { return TentacleRise(r); }, 2},
        {"boss/tentacle_slam", [](Rng& r, int) { return TentacleSlam(r); }, 2},
        {"boss/tentacle_cut", [](Rng& r, int) { return TentacleCut(r); }, 2},
        {"boss/ink_spit", [](Rng& r, int) { return Ink(r, true); }, 1},
        {"boss/ink_splat", [](Rng& r, int) { return Ink(r, false); }, 2},
        {"boss/whirlpool", [](Rng& r, int) { return Whirl(r, 2.2f); }, 1},
        {"boss/geyser", [](Rng& r, int) { return GeyserBurst(r); }, 2},
        {"boss/tsunami", [](Rng& r, int) { return Wash(r, 2.0f, 2200.0f, 45.0f, 1.4f); }, 1},
        {"boss/tide_awaken", [](Rng& r, int) { return TideAwaken(r); }, 1},
        {"boss/poison_hit", [](Rng& r, int) { return PoisonHit(r); }, 2},
        {"boss/stun_hit", [](Rng& r, int) { return StunHit(r); }, 2},
        {"boss/freeze_lock", [](Rng& r, int) { return FreezeLock(r); }, 1},
        {"boss/amber_shatter", [](Rng& r, int) { return AmberShatter(r); }, 1},
        {"ui/equip", [](Rng& r, int) { return Equip(r); }, 1},
        {"item/crush_stack", [](Rng& r, int) { return CrushStack(r); }, 2},
        {"item/armor_shatter", [](Rng& r, int) { return ArmorShatterSound(r); }, 1},
    };
    for (auto& r : InfernoBossRecipes()) list.push_back(std::move(r));
    for (auto& r : CelestialRecipes()) list.push_back(std::move(r));
    for (auto& r : WeaponRecipes()) list.push_back(std::move(r));
    for (auto& r : ElemenStaffRecipes()) list.push_back(std::move(r));
    for (auto& r : EventRecipes()) list.push_back(std::move(r));
    return list;
}

void RegisterBossSounds(AudioSystem& audio) {
    for (const auto& r : BossSoundRecipes()) audio.RegisterRecipe(r.name, r.render, r.variations);
}

}  // namespace elymon
