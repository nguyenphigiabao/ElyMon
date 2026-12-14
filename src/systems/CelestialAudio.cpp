// Celestial Crystal System (2026-12-13): original synthesized sounds of the crystals and their guardians - glassy
// chimes with inharmonic partials, crystal cracking and shattering, resonant hums, heavy crystal impacts (the heavy
// layers of SfxHeavy so laptop speakers still carry the weight). A CC0 file at assets/audio/sfx/celestial/<name>
// replaces any of them. Not checked by ear.
#include "systems/BossAudio.h"
#include "systems/SfxHeavy.h"
#include "systems/SfxSynth.h"

namespace elymon {

using namespace sfx;

namespace {

// A struck crystal: a few inharmonic partials ringing out (bell-like), a glassy tick on top.
void Chime(Buffer& b, Rng& rng, float start, float f0, float volume, float ring) {
    static constexpr float kRatio[5] = {1.0f, 2.32f, 3.17f, 4.41f, 5.93f};
    for (int i = 0; i < 5; ++i) {
        const float f = f0 * kRatio[i] * rng.Range(0.995f, 1.005f);
        Tone(b, start, ring * (1.0f - 0.12f * static_cast<float>(i)), f, f, volume / (1.0f + 0.7f * static_cast<float>(i)),
             {0.002f, 0.0f, ring * (0.45f - 0.06f * static_cast<float>(i))}, Wave::Sine);
    }
    Noise(b, rng, start, 0.03f, volume * 0.4f, {0.001f, 0.0f, 0.01f}, Filter::HighPass, 5000.0f, 5000.0f, 0.8f);
}

// Crystal breaking: a hard snap, glass splinters tinkling down.
void Crack(Buffer& b, Rng& rng, float start, float volume, float length) {
    Noise(b, rng, start, 0.05f, volume, {0.001f, 0.005f, 0.02f}, Filter::HighPass, 2200.0f, 1400.0f, 1.0f);
    Tone(b, start, 0.2f, 240.0f, 120.0f, volume * 0.5f, {0.002f, 0.0f, 0.06f}, Wave::Sine);
    Crackle(b, rng, start + 0.02f, length, 70.0f, volume * 0.35f, 0.008f, 4200.0f, 0.5f);
    for (int i = 0; i < 6; ++i) Chime(b, rng, start + rng.Range(0.03f, length * 0.8f), rng.Range(900.0f, 2400.0f), volume * 0.12f, 0.35f);
}

Buffer Finish(Buffer b, float peak, float fade = 0.15f) {
    LowPass(b, 5200.0f);  // the state-variable filter goes unstable much higher
    FadeOut(b, fade);
    Normalize(b, peak);
    return b;
}

// The guardian's voice: a deep resonant hum sliding, glassy overtones, a rumble under it.
Buffer Voice(Rng& rng, float length, float f0, float f1, float glass, float weight) {
    Buffer b = Make(length + 0.5f);
    Tone(b, 0.0f, length, f0, f1, 0.55f, {length * 0.15f, length * 0.4f, length * 0.3f}, Wave::Triangle, 4.0f, 0.02f);
    Tone(b, 0.0f, length, f0 * 1.5f, f1 * 1.5f, 0.25f, {length * 0.2f, length * 0.35f, length * 0.3f}, Wave::Saw, 6.0f, 0.03f);
    Tone(b, 0.0f, length, f0 * 2.32f, f1 * 2.32f, 0.18f * glass, {length * 0.2f, length * 0.3f, length * 0.3f}, Wave::Sine, 5.0f, 0.01f);
    Noise(b, rng, 0.0f, length, 0.25f, {length * 0.1f, length * 0.4f, length * 0.3f}, Filter::BandPass, 600.0f, 300.0f, 1.2f);
    if (weight > 0.0f) heavy::Rumble(b, rng, 0.0f, length, 0.35f * weight, 70.0f, 320.0f, 0.4f, false);
    for (int i = 0; i < 3; ++i) Chime(b, rng, rng.Range(0.0f, length * 0.6f), rng.Range(700.0f, 1400.0f), 0.1f * glass, 0.6f);
    Echo(b, 0.13f, 0.3f, 0.25f);
    return Finish(b, 0.78f, 0.35f);
}

// A crystal blade swinging through the air and biting.
Buffer Slash(Rng& rng, bool heavyHit) {
    Buffer b = Make(heavyHit ? 1.0f : 0.6f);
    Noise(b, rng, 0.0f, 0.22f, 0.5f, {0.06f, 0.02f, 0.06f}, Filter::BandPass, 900.0f, 3200.0f, 1.4f);
    Chime(b, rng, 0.12f, rng.Range(560.0f, 760.0f), 0.35f, 0.5f);
    if (heavyHit) {
        heavy::Boom(b, rng, 0.1f, 0.8f, 0.55f, 1.2f, 0.25f);
        Crack(b, rng, 0.12f, 0.45f, 0.4f);
    } else {
        Noise(b, rng, 0.12f, 0.05f, 0.4f, {0.001f, 0.0f, 0.02f}, Filter::HighPass, 2500.0f, 2500.0f, 0.8f);
    }
    return Finish(b, 0.7f);
}

Buffer Impact(Rng& rng, float size, float glass) {
    Buffer b = Make(0.8f + size);
    heavy::Boom(b, rng, 0.0f, 0.9f, 0.4f + 0.5f * size, 1.1f, 0.3f);
    Crack(b, rng, 0.0f, 0.6f * glass, 0.3f + 0.4f * size);
    heavy::Rocks(b, rng, 0.05f, 0.5f + 0.4f * size, 18.0f, 0.25f);
    return Finish(b, 0.78f, 0.25f);
}

// A spire tearing out of the ground: a grinding rise ending in a ringing tip.
Buffer SpireRise(Rng& rng, float size) {
    Buffer b = Make(0.9f);
    Noise(b, rng, 0.0f, 0.25f, 0.5f, {0.02f, 0.05f, 0.08f}, Filter::BandPass, 300.0f, 1400.0f, 1.0f);
    heavy::Thump(b, 0.0f, 0.6f * size, 110.0f, 70.0f, 0.18f);
    Crackle(b, rng, 0.0f, 0.3f, 90.0f, 0.3f, 0.01f, 2600.0f, 0.5f);
    Chime(b, rng, 0.18f, rng.Range(820.0f, 1100.0f), 0.3f, 0.6f);
    return Finish(b, 0.66f);
}

Buffer Beam(Rng& rng) {
    Buffer b = Make(1.0f);
    Tone(b, 0.0f, 0.6f, 1400.0f, 900.0f, 0.25f, {0.01f, 0.2f, 0.2f}, Wave::Sine, 14.0f, 0.03f);
    Tone(b, 0.0f, 0.6f, 700.0f, 450.0f, 0.3f, {0.01f, 0.2f, 0.2f}, Wave::Triangle, 9.0f, 0.03f);
    Noise(b, rng, 0.0f, 0.5f, 0.4f, {0.01f, 0.15f, 0.2f}, Filter::BandPass, 2600.0f, 1200.0f, 1.3f);
    Crackle(b, rng, 0.05f, 0.6f, 80.0f, 0.25f, 0.006f, 4500.0f, 0.5f);
    heavy::Thump(b, 0.0f, 0.35f, 140.0f, 90.0f, 0.15f);
    return Finish(b, 0.66f);
}

Buffer Awaken(Rng& rng) {
    // The crystal hums louder and higher, cracks, bursts; a low voice answers.
    Buffer b = Make(2.6f);
    Tone(b, 0.0f, 0.9f, 300.0f, 620.0f, 0.3f, {0.5f, 0.2f, 0.2f}, Wave::Sine, 7.0f, 0.04f);
    Tone(b, 0.0f, 0.9f, 450.0f, 930.0f, 0.18f, {0.5f, 0.2f, 0.2f}, Wave::Triangle, 7.0f, 0.04f);
    Crackle(b, rng, 0.4f, 0.5f, 50.0f, 0.25f, 0.01f, 3800.0f, 0.5f);
    heavy::Boom(b, rng, 0.85f, 1.0f, 0.9f, 1.05f, 0.35f);
    Crack(b, rng, 0.85f, 0.7f, 0.9f);
    heavy::Rocks(b, rng, 0.9f, 1.0f, 22.0f, 0.3f);
    for (int i = 0; i < 5; ++i) Chime(b, rng, 0.9f + 0.12f * static_cast<float>(i), rng.Range(600.0f, 1600.0f), 0.2f, 1.0f);
    Echo(b, 0.17f, 0.3f, 0.25f);
    return Finish(b, 0.82f, 0.4f);
}

Buffer Charge(Rng& rng) {
    Buffer b = Make(0.9f);
    Tone(b, 0.0f, 0.7f, 380.0f, 760.0f, 0.3f, {0.3f, 0.2f, 0.2f}, Wave::Sine, 8.0f, 0.05f);
    Tone(b, 0.0f, 0.7f, 570.0f, 1140.0f, 0.15f, {0.3f, 0.2f, 0.2f}, Wave::Sine, 8.0f, 0.05f);
    Noise(b, rng, 0.0f, 0.7f, 0.15f, {0.3f, 0.2f, 0.15f}, Filter::BandPass, 1500.0f, 3500.0f, 1.2f);
    return Finish(b, 0.5f);
}

Buffer Fizzle(Rng& rng) {
    Buffer b = Make(1.4f);
    Tone(b, 0.0f, 1.0f, 700.0f, 260.0f, 0.3f, {0.05f, 0.2f, 0.4f}, Wave::Sine, 5.0f, 0.03f);
    Noise(b, rng, 0.0f, 0.9f, 0.18f, {0.05f, 0.2f, 0.3f}, Filter::BandPass, 2000.0f, 600.0f, 1.0f);
    Chime(b, rng, 0.25f, 520.0f, 0.15f, 0.8f);
    return Finish(b, 0.48f, 0.3f);
}

Buffer Dissolve(Rng& rng) {
    Buffer b = Make(1.8f);
    for (int i = 0; i < 9; ++i) Chime(b, rng, 0.1f * static_cast<float>(i), 900.0f + 120.0f * static_cast<float>(i), 0.14f, 0.7f);
    Noise(b, rng, 0.0f, 1.3f, 0.2f, {0.2f, 0.3f, 0.4f}, Filter::BandPass, 1800.0f, 5000.0f, 1.0f);
    Echo(b, 0.15f, 0.35f, 0.3f);
    return Finish(b, 0.5f, 0.4f);
}

Buffer Shatter(Rng& rng, bool big) {
    Buffer b = Make(big ? 2.4f : 1.4f);
    if (big) heavy::Boom(b, rng, 0.0f, 1.0f, 1.0f, 0.95f, 0.4f);
    else heavy::Boom(b, rng, 0.0f, 0.7f, 0.5f, 1.2f, 0.3f);
    Crack(b, rng, 0.0f, 0.8f, big ? 1.4f : 0.8f);
    heavy::Rocks(b, rng, 0.08f, big ? 1.6f : 0.9f, 26.0f, 0.3f);
    for (int i = 0; i < (big ? 10 : 5); ++i) Chime(b, rng, rng.Range(0.05f, big ? 1.6f : 0.9f), rng.Range(800.0f, 2600.0f), 0.13f, 0.5f);
    Echo(b, 0.14f, 0.3f, 0.2f);
    return Finish(b, 0.82f, 0.35f);
}

Buffer DeathCrack(Rng& rng) {
    Buffer b = Make(1.4f);
    Crack(b, rng, 0.0f, 0.6f, 0.9f);
    Tone(b, 0.0f, 1.0f, 180.0f, 70.0f, 0.4f, {0.02f, 0.3f, 0.4f}, Wave::Triangle, 5.0f, 0.04f);
    return Finish(b, 0.7f, 0.3f);
}

Buffer Heal(Rng& rng) {
    Buffer b = Make(1.6f);
    static constexpr float kNotes[4] = {523.0f, 659.0f, 784.0f, 1047.0f};
    for (int i = 0; i < 4; ++i) Chime(b, rng, 0.1f * static_cast<float>(i), kNotes[i], 0.22f, 1.0f);
    Noise(b, rng, 0.0f, 1.0f, 0.12f, {0.2f, 0.3f, 0.4f}, Filter::BandPass, 3000.0f, 6000.0f, 1.0f);
    Echo(b, 0.16f, 0.35f, 0.3f);
    return Finish(b, 0.55f, 0.4f);
}

Buffer Ward(Rng& rng) {
    Buffer b = Make(1.2f);
    for (int i = 0; i < 6; ++i) Chime(b, rng, 0.05f * static_cast<float>(i), rng.Range(500.0f, 900.0f), 0.18f, 0.6f);
    heavy::Thump(b, 0.3f, 0.5f, 160.0f, 110.0f, 0.2f);
    Tone(b, 0.3f, 0.6f, 330.0f, 330.0f, 0.2f, {0.02f, 0.2f, 0.3f}, Wave::Triangle);
    return Finish(b, 0.6f, 0.3f);
}

Buffer Blink(Rng& rng) {
    Buffer b = Make(0.6f);
    Tone(b, 0.0f, 0.25f, 1600.0f, 400.0f, 0.3f, {0.005f, 0.05f, 0.08f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.25f, 0.35f, {0.01f, 0.05f, 0.08f}, Filter::BandPass, 4000.0f, 900.0f, 1.2f);
    Chime(b, rng, 0.05f, 1200.0f, 0.12f, 0.4f);
    return Finish(b, 0.55f);
}

Buffer ShardThrow(Rng& rng) {
    Buffer b = Make(0.5f);
    Noise(b, rng, 0.0f, 0.18f, 0.4f, {0.01f, 0.03f, 0.06f}, Filter::BandPass, 1800.0f, 4200.0f, 1.5f);
    Chime(b, rng, 0.0f, rng.Range(1100.0f, 1500.0f), 0.2f, 0.3f);
    return Finish(b, 0.5f);
}

Buffer ShardBreak(Rng& rng) {
    Buffer b = Make(0.5f);
    Crack(b, rng, 0.0f, 0.4f, 0.25f);
    return Finish(b, 0.48f);
}

Buffer Elite(Rng& rng) {
    // The Ancient's signature: a choir-like chord of crystal over a gathering rumble.
    Buffer b = Make(2.2f);
    static constexpr float kChord[4] = {220.0f, 277.0f, 330.0f, 440.0f};
    for (float f : kChord) Tone(b, 0.0f, 1.6f, f, f * 1.02f, 0.16f, {0.4f, 0.6f, 0.4f}, Wave::Triangle, 5.0f, 0.02f);
    heavy::Rumble(b, rng, 0.0f, 1.8f, 0.45f, 60.0f, 260.0f, 0.35f, true);
    for (int i = 0; i < 6; ++i) Chime(b, rng, 0.2f * static_cast<float>(i), rng.Range(700.0f, 1700.0f), 0.14f, 0.9f);
    Echo(b, 0.18f, 0.35f, 0.25f);
    return Finish(b, 0.8f, 0.4f);
}

}  // namespace

std::vector<SkillSoundRecipe> CelestialRecipes() {
    return {
        {"celestial/roar", [](Rng& r, int) { return Voice(r, 1.4f, 110.0f, 82.0f, 1.0f, 1.0f); }, 2},
        {"celestial/hurt", [](Rng& r, int) { return Voice(r, 0.4f, 180.0f, 130.0f, 0.8f, 0.0f); }, 3},
        {"celestial/crack", [](Rng& r, int) { return DeathCrack(r); }, 2},
        {"celestial/shatter", [](Rng& r, int) { return Shatter(r, false); }, 2},
        {"celestial/shatter_big", [](Rng& r, int) { return Shatter(r, true); }, 1},
        {"celestial/slash", [](Rng& r, int) { return Slash(r, false); }, 3},
        {"celestial/smash", [](Rng& r, int) { return Slash(r, true); }, 2},
        {"celestial/burst", [](Rng& r, int) { return Impact(r, 0.6f, 1.0f); }, 2},
        {"celestial/spire", [](Rng& r, int) { return SpireRise(r, 0.8f); }, 3},
        {"celestial/beam", [](Rng& r, int) { return Beam(r); }, 2},
        {"celestial/ring", [](Rng& r, int) { return Impact(r, 0.8f, 0.8f); }, 2},
        {"celestial/star", [](Rng& r, int) { return Impact(r, 1.0f, 1.0f); }, 2},
        {"celestial/shard", [](Rng& r, int) { return ShardBreak(r); }, 3},
        {"celestial/shard_throw", [](Rng& r, int) { return ShardThrow(r); }, 3},
        {"celestial/awaken", [](Rng& r, int) { return Awaken(r); }, 1},
        {"celestial/charge", [](Rng& r, int) { return Charge(r); }, 2},
        {"celestial/fizzle", [](Rng& r, int) { return Fizzle(r); }, 1},
        {"celestial/dissolve", [](Rng& r, int) { return Dissolve(r); }, 1},
        {"celestial/heal", [](Rng& r, int) { return Heal(r); }, 1},
        {"celestial/ward", [](Rng& r, int) { return Ward(r); }, 1},
        {"celestial/blink", [](Rng& r, int) { return Blink(r); }, 2},
        {"celestial/elite", [](Rng& r, int) { return Elite(r); }, 1},
    };
}

}  // namespace elymon
