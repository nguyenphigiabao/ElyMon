#include "systems/BeastAudio.h"

#include "systems/AudioSystem.h"
#include "systems/SfxSynth.h"

// Base Pet Expansion (2026-12-06): original synthesized body sounds for the 24 new Base Pets
// (BeastVfx plays them; the element layer reuses the approved element banks). Heavy beasts get
// low, long impacts; small ones short bright clicks. CC0 files in assets/audio/sfx/beast/ can
// replace any name. These are untested by ear.
namespace elymon {

using namespace sfx;

namespace {

Buffer Claw(Rng& rng, int v) {
    Buffer b = Make(0.28f);
    const float f = v == 0 ? 4200.0f : 3600.0f;
    for (int i = 0; i < 3; ++i) {
        Noise(b, rng, 0.03f * static_cast<float>(i), 0.09f, 0.45f, {0.002f, 0.01f, 0.04f}, Filter::BandPass, f, f * 0.5f, 1.6f);
    }
    Tone(b, 0.0f, 0.08f, 260.0f, 140.0f, 0.25f, {0.002f, 0.01f, 0.04f}, Wave::Triangle);
    FadeOut(b, 0.05f);
    Normalize(b, 0.55f);
    return b;
}

Buffer Maul(Rng& rng, int) {
    Buffer b = Make(0.45f);
    Noise(b, rng, 0.0f, 0.16f, 0.5f, {0.003f, 0.02f, 0.08f}, Filter::BandPass, 2600.0f, 900.0f, 1.2f);
    Tone(b, 0.01f, 0.32f, 120.0f, 52.0f, 0.7f, {0.002f, 0.03f, 0.14f}, Wave::Sine);
    Noise(b, rng, 0.02f, 0.3f, 0.35f, {0.005f, 0.03f, 0.12f}, Filter::LowPass, 420.0f, 180.0f, 1.0f);
    FadeOut(b, 0.1f);
    Normalize(b, 0.7f);
    return b;
}

Buffer Bite(Rng& rng, int v) {
    Buffer b = Make(0.24f);
    Noise(b, rng, 0.0f, 0.04f, 0.6f, {0.001f, 0.004f, 0.02f}, Filter::HighPass, 3200.0f, 2000.0f, 0.9f);
    Tone(b, 0.004f, 0.12f, v == 0 ? 340.0f : 280.0f, 100.0f, 0.55f, {0.002f, 0.01f, 0.05f}, Wave::Sine);
    Noise(b, rng, 0.06f, 0.05f, 0.4f, {0.001f, 0.004f, 0.02f}, Filter::HighPass, 2800.0f, 1800.0f, 0.9f);
    Crackle(b, rng, 0.0f, 0.08f, 120.0f, 0.22f, 0.006f, 2400.0f, 0.5f);
    FadeOut(b, 0.05f);
    Normalize(b, 0.6f);
    return b;
}

Buffer Gore(Rng& rng, int) {
    Buffer b = Make(0.5f);
    Noise(b, rng, 0.0f, 0.18f, 0.4f, {0.01f, 0.05f, 0.08f}, Filter::BandPass, 900.0f, 2600.0f, 1.0f);  // whoosh in
    Tone(b, 0.12f, 0.34f, 110.0f, 44.0f, 0.8f, {0.002f, 0.04f, 0.16f}, Wave::Sine);
    Noise(b, rng, 0.12f, 0.25f, 0.5f, {0.002f, 0.03f, 0.1f}, Filter::LowPass, 700.0f, 200.0f, 1.2f);
    Crackle(b, rng, 0.12f, 0.12f, 90.0f, 0.3f, 0.008f, 1600.0f, 0.5f);
    FadeOut(b, 0.1f);
    Normalize(b, 0.75f);
    return b;
}

Buffer Stomp(Rng& rng, int v) {
    const float length = 0.75f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 0.6f, v == 0 ? 72.0f : 64.0f, 34.0f, 0.95f, {0.002f, 0.06f, 0.24f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.5f, 0.55f, {0.003f, 0.05f, 0.2f}, Filter::LowPass, 520.0f, 140.0f, 1.3f);
    Crackle(b, rng, 0.03f, 0.3f, 70.0f, 0.3f, 0.01f, 900.0f, 0.5f);
    Echo(b, 0.11f, 0.25f, 0.2f);
    FadeOut(b, 0.16f);
    Normalize(b, 0.8f);
    return b;
}

Buffer Tail(Rng& rng, int) {
    Buffer b = Make(0.4f);
    Noise(b, rng, 0.0f, 0.22f, 0.45f, {0.02f, 0.06f, 0.08f}, Filter::BandPass, 600.0f, 2200.0f, 1.3f);
    Tone(b, 0.18f, 0.2f, 160.0f, 70.0f, 0.6f, {0.002f, 0.02f, 0.08f}, Wave::Sine);
    Noise(b, rng, 0.18f, 0.06f, 0.4f, {0.001f, 0.005f, 0.03f}, Filter::HighPass, 2500.0f, 1500.0f, 0.9f);
    FadeOut(b, 0.08f);
    Normalize(b, 0.65f);
    return b;
}

Buffer Pincer(Rng& rng, int v) {
    Buffer b = Make(0.22f);
    Noise(b, rng, 0.0f, 0.03f, 0.7f, {0.001f, 0.003f, 0.015f}, Filter::BandPass, v == 0 ? 3800.0f : 3200.0f, 2600.0f, 2.2f);
    Tone(b, 0.003f, 0.06f, 1800.0f, 1200.0f, 0.3f, {0.001f, 0.005f, 0.02f}, Wave::Square);
    Tone(b, 0.01f, 0.1f, 220.0f, 120.0f, 0.4f, {0.002f, 0.01f, 0.04f}, Wave::Sine);
    FadeOut(b, 0.04f);
    Normalize(b, 0.55f);
    return b;
}

Buffer Sting(Rng& rng, int) {
    Buffer b = Make(0.3f);
    Noise(b, rng, 0.0f, 0.1f, 0.35f, {0.01f, 0.02f, 0.04f}, Filter::BandPass, 1800.0f, 5200.0f, 2.0f);
    Tone(b, 0.08f, 0.14f, 1400.0f, 600.0f, 0.35f, {0.001f, 0.01f, 0.05f}, Wave::Triangle);
    Noise(b, rng, 0.08f, 0.04f, 0.5f, {0.001f, 0.003f, 0.02f}, Filter::HighPass, 3600.0f, 2500.0f, 0.9f);
    FadeOut(b, 0.06f);
    Normalize(b, 0.55f);
    return b;
}

Buffer Roar(Rng& rng, int v) {
    const float length = 1.1f;
    Buffer b = Make(length);
    const float f = v == 0 ? 92.0f : 78.0f;
    Tone(b, 0.0f, length, f, f * 0.75f, 0.6f, {0.08f, 0.45f, 0.3f}, Wave::Saw, 4.0f, 0.05f);
    Tone(b, 0.0f, length, f * 2.02f, f * 1.5f, 0.3f, {0.08f, 0.45f, 0.3f}, Wave::Saw, 5.0f, 0.04f);
    Noise(b, rng, 0.0f, length, 0.45f, {0.06f, 0.45f, 0.3f}, Filter::BandPass, 700.0f, 420.0f, 1.0f);
    Tremolo(b, 0.0f, length, 22.0f, 0.4f);
    LowPass(b, 2200.0f);
    Echo(b, 0.13f, 0.25f, 0.2f);
    FadeOut(b, 0.2f);
    Normalize(b, 0.7f);
    return b;
}

Buffer Howl(Rng&, int v) {
    const float length = 1.3f;
    Buffer b = Make(length);
    const float f = v == 0 ? 430.0f : 380.0f;
    Tone(b, 0.0f, 0.4f, f * 0.8f, f * 1.15f, 0.4f, {0.1f, 0.25f, 0.2f}, Wave::Triangle, 5.0f, 0.02f);
    Tone(b, 0.3f, 0.9f, f * 1.15f, f * 0.9f, 0.45f, {0.05f, 0.5f, 0.35f}, Wave::Triangle, 5.5f, 0.025f);
    Tone(b, 0.3f, 0.9f, f * 2.3f, f * 1.8f, 0.12f, {0.05f, 0.5f, 0.35f}, Wave::Sine, 5.5f, 0.025f);
    Echo(b, 0.2f, 0.35f, 0.3f);
    FadeOut(b, 0.3f);
    Normalize(b, 0.55f);
    return b;
}

Buffer Trumpet(Rng& rng, int) {
    const float length = 1.0f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 0.8f, 330.0f, 420.0f, 0.5f, {0.04f, 0.4f, 0.25f}, Wave::Saw, 6.0f, 0.03f);
    Tone(b, 0.0f, 0.8f, 660.0f, 840.0f, 0.25f, {0.04f, 0.4f, 0.25f}, Wave::Square, 6.0f, 0.03f);
    Noise(b, rng, 0.0f, 0.8f, 0.2f, {0.04f, 0.4f, 0.25f}, Filter::BandPass, 1400.0f, 1800.0f, 1.2f);
    LowPass(b, 3200.0f);
    Echo(b, 0.16f, 0.3f, 0.25f);
    FadeOut(b, 0.2f);
    Normalize(b, 0.6f);
    return b;
}

Buffer Screech(Rng& rng, int v) {
    Buffer b = Make(0.6f);
    const float f = v == 0 ? 2100.0f : 1800.0f;
    Tone(b, 0.0f, 0.45f, f, f * 0.7f, 0.4f, {0.01f, 0.15f, 0.15f}, Wave::Saw, 28.0f, 0.04f);
    Noise(b, rng, 0.0f, 0.45f, 0.25f, {0.01f, 0.15f, 0.15f}, Filter::BandPass, 3400.0f, 2400.0f, 1.6f);
    LowPass(b, 5200.0f);
    Echo(b, 0.1f, 0.2f, 0.15f);
    FadeOut(b, 0.12f);
    Normalize(b, 0.5f);
    return b;
}

Buffer Croak(Rng& rng, int v) {
    Buffer b = Make(0.4f);
    const float f = v == 0 ? 240.0f : 300.0f;
    Tone(b, 0.0f, 0.12f, f, f * 0.8f, 0.5f, {0.005f, 0.04f, 0.05f}, Wave::Square, 40.0f, 0.1f);
    Tone(b, 0.16f, 0.14f, f * 1.1f, f * 0.85f, 0.5f, {0.005f, 0.05f, 0.05f}, Wave::Square, 40.0f, 0.1f);
    Bubbles(b, rng, 0.0f, 0.3f, 10.0f, 0.15f, 600.0f, 1400.0f);
    LowPass(b, 1800.0f);
    FadeOut(b, 0.08f);
    Normalize(b, 0.5f);
    return b;
}

Buffer Hiss(Rng& rng, int) {
    Buffer b = Make(0.6f);
    Noise(b, rng, 0.0f, 0.55f, 0.5f, {0.03f, 0.25f, 0.15f}, Filter::HighPass, 3800.0f, 4600.0f, 0.8f);
    Tremolo(b, 0.0f, 0.55f, 14.0f, 0.25f);
    FadeOut(b, 0.12f);
    Normalize(b, 0.42f);
    return b;
}

Buffer Ink(Rng& rng, int) {
    Buffer b = Make(0.55f);
    Noise(b, rng, 0.0f, 0.4f, 0.4f, {0.01f, 0.1f, 0.15f}, Filter::LowPass, 1600.0f, 500.0f, 1.0f);
    Bubbles(b, rng, 0.02f, 0.35f, 26.0f, 0.3f, 220.0f, 700.0f);
    Tone(b, 0.0f, 0.12f, 180.0f, 90.0f, 0.3f, {0.005f, 0.02f, 0.06f}, Wave::Sine);
    FadeOut(b, 0.12f);
    Normalize(b, 0.5f);
    return b;
}

Buffer Web(Rng& rng, int) {
    Buffer b = Make(0.4f);
    Noise(b, rng, 0.0f, 0.3f, 0.35f, {0.01f, 0.08f, 0.12f}, Filter::BandPass, 5200.0f, 2600.0f, 2.0f);
    Tone(b, 0.0f, 0.22f, 900.0f, 1500.0f, 0.18f, {0.01f, 0.05f, 0.08f}, Wave::Triangle);
    FadeOut(b, 0.1f);
    Normalize(b, 0.42f);
    return b;
}

Buffer Spit(Rng& rng, int) {
    Buffer b = Make(0.32f);
    Noise(b, rng, 0.0f, 0.1f, 0.6f, {0.002f, 0.02f, 0.04f}, Filter::BandPass, 2400.0f, 1200.0f, 1.2f);
    Bubbles(b, rng, 0.04f, 0.18f, 18.0f, 0.25f, 500.0f, 1300.0f);
    FadeOut(b, 0.06f);
    Normalize(b, 0.48f);
    return b;
}

Buffer Shock(Rng& rng, int) {
    Buffer b = Make(0.4f);
    Crackle(b, rng, 0.0f, 0.3f, 320.0f, 0.5f, 0.003f, 4200.0f, 0.6f);
    Tone(b, 0.0f, 0.3f, 120.0f, 118.0f, 0.35f, {0.005f, 0.2f, 0.08f}, Wave::Square);
    Tremolo(b, 0.0f, 0.3f, 60.0f, 0.6f);
    FadeOut(b, 0.08f);
    Normalize(b, 0.5f);
    return b;
}

Buffer Shell(Rng& rng, int) {
    Buffer b = Make(0.45f);
    Tone(b, 0.0f, 0.3f, 210.0f, 160.0f, 0.5f, {0.002f, 0.02f, 0.12f}, Wave::Triangle);
    Tone(b, 0.0f, 0.25f, 640.0f, 520.0f, 0.2f, {0.002f, 0.01f, 0.08f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.06f, 0.4f, {0.001f, 0.005f, 0.03f}, Filter::BandPass, 1800.0f, 1200.0f, 1.2f);
    Echo(b, 0.07f, 0.2f, 0.15f);
    FadeOut(b, 0.1f);
    Normalize(b, 0.55f);
    return b;
}

Buffer Dig(Rng& rng, int) {
    Buffer b = Make(0.6f);
    for (int i = 0; i < 4; ++i) {
        Noise(b, rng, 0.11f * static_cast<float>(i), 0.12f, 0.45f, {0.003f, 0.03f, 0.05f}, Filter::LowPass, 1100.0f, 400.0f, 1.0f);
    }
    Crackle(b, rng, 0.0f, 0.5f, 90.0f, 0.25f, 0.008f, 1200.0f, 0.5f);
    FadeOut(b, 0.1f);
    Normalize(b, 0.55f);
    return b;
}

Buffer Tentacle(Rng& rng, int) {
    Buffer b = Make(0.45f);
    Noise(b, rng, 0.0f, 0.25f, 0.4f, {0.01f, 0.06f, 0.1f}, Filter::BandPass, 800.0f, 1800.0f, 1.2f);
    Bubbles(b, rng, 0.15f, 0.2f, 20.0f, 0.3f, 300.0f, 800.0f);
    Tone(b, 0.18f, 0.16f, 160.0f, 80.0f, 0.45f, {0.002f, 0.02f, 0.06f}, Wave::Sine);
    FadeOut(b, 0.08f);
    Normalize(b, 0.55f);
    return b;
}

Buffer Leap(Rng& rng, int) {
    Buffer b = Make(0.4f);
    Noise(b, rng, 0.0f, 0.3f, 0.4f, {0.02f, 0.05f, 0.12f}, Filter::BandPass, 700.0f, 2600.0f, 1.2f);
    Tone(b, 0.0f, 0.08f, 140.0f, 90.0f, 0.4f, {0.002f, 0.01f, 0.04f}, Wave::Sine);
    FadeOut(b, 0.1f);
    Normalize(b, 0.5f);
    return b;
}

Buffer Aurora(Rng& rng, int) {
    const float length = 1.2f;
    Buffer b = Make(length);
    const float chord[] = {587.33f, 739.99f, 880.0f, 1174.66f};
    for (int i = 0; i < 4; ++i) {
        Tone(b, 0.06f * static_cast<float>(i), 0.9f, chord[i], chord[i] * 1.01f, 0.2f, {0.08f, 0.3f, 0.35f}, Wave::Sine, 4.0f, 0.01f);
    }
    Noise(b, rng, 0.0f, 1.0f, 0.12f, {0.2f, 0.3f, 0.4f}, Filter::BandPass, 5000.0f, 7000.0f, 1.6f);
    Echo(b, 0.18f, 0.35f, 0.3f);
    FadeOut(b, 0.3f);
    Normalize(b, 0.45f);
    return b;
}

Buffer Whoosh(Rng& rng, int v) {
    Buffer b = Make(0.3f);
    Noise(b, rng, 0.0f, 0.26f, 0.5f, {0.04f, 0.05f, 0.08f}, Filter::BandPass, v == 0 ? 800.0f : 1000.0f, 3000.0f, 1.4f);
    FadeOut(b, 0.08f);
    Normalize(b, 0.42f);
    return b;
}

Buffer ImpactHeavy(Rng& rng, int) {
    const float length = 0.9f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 0.7f, 64.0f, 30.0f, 1.0f, {0.001f, 0.06f, 0.3f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.4f, 0.6f, {0.001f, 0.03f, 0.15f}, Filter::LowPass, 900.0f, 160.0f, 1.2f);
    Crackle(b, rng, 0.01f, 0.35f, 80.0f, 0.3f, 0.01f, 800.0f, 0.5f);
    Echo(b, 0.12f, 0.28f, 0.22f);
    FadeOut(b, 0.2f);
    Normalize(b, 0.85f);
    return b;
}

Buffer ImpactLight(Rng& rng, int) {
    Buffer b = Make(0.2f);
    Noise(b, rng, 0.0f, 0.06f, 0.5f, {0.001f, 0.01f, 0.03f}, Filter::BandPass, 1800.0f, 900.0f, 1.0f);
    Tone(b, 0.0f, 0.1f, 220.0f, 120.0f, 0.4f, {0.001f, 0.01f, 0.04f}, Wave::Sine);
    FadeOut(b, 0.04f);
    Normalize(b, 0.5f);
    return b;
}

Buffer ChargeRun(Rng& rng, int) {
    const float length = 0.7f;
    Buffer b = Make(length);
    for (int i = 0; i < 6; ++i) {  // hooves / paws drumming
        const float t = 0.1f * static_cast<float>(i);
        Tone(b, t, 0.08f, 110.0f, 60.0f, 0.55f, {0.001f, 0.01f, 0.04f}, Wave::Sine);
        Noise(b, rng, t, 0.05f, 0.3f, {0.001f, 0.01f, 0.03f}, Filter::LowPass, 900.0f, 400.0f, 1.0f);
    }
    Noise(b, rng, 0.0f, length, 0.15f, {0.05f, 0.4f, 0.2f}, Filter::BandPass, 900.0f, 1600.0f, 1.0f);
    FadeOut(b, 0.12f);
    Normalize(b, 0.6f);
    return b;
}

Buffer Land(Rng& rng, int) {
    Buffer b = Make(0.6f);
    Tone(b, 0.0f, 0.45f, 90.0f, 40.0f, 0.85f, {0.001f, 0.04f, 0.18f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.35f, 0.5f, {0.001f, 0.03f, 0.12f}, Filter::LowPass, 1200.0f, 250.0f, 1.0f);
    FadeOut(b, 0.14f);
    Normalize(b, 0.75f);
    return b;
}

Buffer Buff(Rng& rng, int) {
    Buffer b = Make(0.7f);
    Tone(b, 0.0f, 0.5f, 392.0f, 784.0f, 0.3f, {0.02f, 0.1f, 0.2f}, Wave::Triangle);
    Tone(b, 0.08f, 0.45f, 587.33f, 1174.66f, 0.2f, {0.02f, 0.1f, 0.2f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.5f, 0.12f, {0.05f, 0.1f, 0.2f}, Filter::BandPass, 3000.0f, 6000.0f, 1.4f);
    FadeOut(b, 0.15f);
    Normalize(b, 0.45f);
    return b;
}

Buffer Heal(Rng&, int) {
    Buffer b = Make(0.8f);
    const float notes[] = {523.25f, 659.25f, 783.99f};
    for (int i = 0; i < 3; ++i) {
        Tone(b, 0.07f * static_cast<float>(i), 0.5f, notes[i], notes[i], 0.25f, {0.01f, 0.08f, 0.22f}, Wave::Sine);
    }
    Echo(b, 0.12f, 0.25f, 0.2f);
    FadeOut(b, 0.2f);
    Normalize(b, 0.42f);
    return b;
}

Buffer ShieldUp(Rng& rng, int) {
    Buffer b = Make(0.55f);
    Tone(b, 0.0f, 0.4f, 300.0f, 520.0f, 0.3f, {0.01f, 0.08f, 0.16f}, Wave::Triangle);
    Tone(b, 0.0f, 0.4f, 900.0f, 1040.0f, 0.12f, {0.01f, 0.08f, 0.16f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.3f, 0.12f, {0.02f, 0.05f, 0.12f}, Filter::BandPass, 2400.0f, 3600.0f, 1.4f);
    FadeOut(b, 0.12f);
    Normalize(b, 0.45f);
    return b;
}

Buffer ChargeUp(Rng& rng, int) {
    Buffer b = Make(0.6f);
    Tone(b, 0.0f, 0.55f, 140.0f, 420.0f, 0.4f, {0.1f, 0.3f, 0.12f}, Wave::Saw, 9.0f, 0.03f);
    Noise(b, rng, 0.0f, 0.55f, 0.25f, {0.15f, 0.25f, 0.12f}, Filter::BandPass, 600.0f, 2600.0f, 1.2f);
    LowPass(b, 2600.0f);
    FadeOut(b, 0.08f);
    Normalize(b, 0.5f);
    return b;
}

}  // namespace

std::vector<SkillSoundRecipe> BeastSoundRecipes() {
    return {
        {"beast/claw", [](Rng& r, int v) { return Claw(r, v); }, 2},
        {"beast/maul", [](Rng& r, int v) { return Maul(r, v); }, 2},
        {"beast/bite", [](Rng& r, int v) { return Bite(r, v); }, 2},
        {"beast/gore", [](Rng& r, int v) { return Gore(r, v); }, 2},
        {"beast/stomp", [](Rng& r, int v) { return Stomp(r, v); }, 2},
        {"beast/tail", [](Rng& r, int v) { return Tail(r, v); }, 2},
        {"beast/pincer", [](Rng& r, int v) { return Pincer(r, v); }, 2},
        {"beast/sting", [](Rng& r, int v) { return Sting(r, v); }, 2},
        {"beast/roar", [](Rng& r, int v) { return Roar(r, v); }, 2},
        {"beast/howl", [](Rng& r, int v) { return Howl(r, v); }, 2},
        {"beast/trumpet", [](Rng& r, int v) { return Trumpet(r, v); }, 1},
        {"beast/screech", [](Rng& r, int v) { return Screech(r, v); }, 2},
        {"beast/croak", [](Rng& r, int v) { return Croak(r, v); }, 2},
        {"beast/hiss", [](Rng& r, int v) { return Hiss(r, v); }, 1},
        {"beast/ink", [](Rng& r, int v) { return Ink(r, v); }, 2},
        {"beast/web", [](Rng& r, int v) { return Web(r, v); }, 2},
        {"beast/spit", [](Rng& r, int v) { return Spit(r, v); }, 2},
        {"beast/shock", [](Rng& r, int v) { return Shock(r, v); }, 2},
        {"beast/shell", [](Rng& r, int v) { return Shell(r, v); }, 2},
        {"beast/dig", [](Rng& r, int v) { return Dig(r, v); }, 1},
        {"beast/tentacle", [](Rng& r, int v) { return Tentacle(r, v); }, 2},
        {"beast/leap", [](Rng& r, int v) { return Leap(r, v); }, 2},
        {"beast/aurora", [](Rng& r, int v) { return Aurora(r, v); }, 1},
        {"beast/whoosh", [](Rng& r, int v) { return Whoosh(r, v); }, 2},
        {"beast/impact_heavy", [](Rng& r, int v) { return ImpactHeavy(r, v); }, 2},
        {"beast/impact_light", [](Rng& r, int v) { return ImpactLight(r, v); }, 2},
        {"beast/charge_run", [](Rng& r, int v) { return ChargeRun(r, v); }, 1},
        {"beast/land", [](Rng& r, int v) { return Land(r, v); }, 2},
        {"beast/buff", [](Rng& r, int v) { return Buff(r, v); }, 1},
        {"beast/heal", [](Rng& r, int v) { return Heal(r, v); }, 1},
        {"beast/shield", [](Rng& r, int v) { return ShieldUp(r, v); }, 1},
        {"beast/charge_up", [](Rng& r, int v) { return ChargeUp(r, v); }, 1},
    };
}

void RegisterBeastSounds(AudioSystem& audio) {
    for (const auto& r : BeastSoundRecipes()) audio.RegisterRecipe(r.name, r.render, r.variations);
}

}  // namespace elymon
