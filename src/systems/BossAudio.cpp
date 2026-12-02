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

// A boss blow lands on someone.
Buffer Hit(Rng& rng) {
    Buffer b = Make(0.35f);
    Tone(b, 0.0f, 0.22f, 150.0f, 52.0f, 0.8f, {0.002f, 0.02f, 0.08f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.14f, 0.45f, {0.002f, 0.02f, 0.05f}, Filter::LowPass, 1900.0f, 600.0f, 0.8f);
    FadeOut(b, 0.06f);
    Normalize(b, 0.65f);
    return b;
}

}  // namespace

std::vector<SkillSoundRecipe> BossSoundRecipes() {
    return {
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
    };
}

void RegisterBossSounds(AudioSystem& audio) {
    for (const auto& r : BossSoundRecipes()) audio.RegisterRecipe(r.name, r.render, r.variations);
}

}  // namespace elymon
