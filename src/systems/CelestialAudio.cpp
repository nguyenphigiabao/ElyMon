// Celestial Crystal System (2026-12-13): original synthesized sounds of the crystals and their guardians. What is left of
// glass here belongs to the crystal itself (its light going out, a Celestial's own body breaking when it dies) and to the
// player's Celestial armour. Everything a Celestial does sounds like its element since 2026-12-27 (owner: no breaking
// crystal in its moves): celestialvfx::Sfx, mostly sets already in the game, plus the Shadow and Solar sounds and the six
// voices below - no oscillator above ~400 Hz, nothing that rings (TestCelestialSounds). A CC0 file at
// assets/audio/sfx/celestial/<name> replaces any of them. Not checked by ear.
#include <utility>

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

Buffer Ward(Rng& rng) {
    Buffer b = Make(1.2f);
    for (int i = 0; i < 6; ++i) Chime(b, rng, 0.05f * static_cast<float>(i), rng.Range(500.0f, 900.0f), 0.18f, 0.6f);
    heavy::Thump(b, 0.3f, 0.5f, 160.0f, 110.0f, 0.2f);
    Tone(b, 0.3f, 0.6f, 330.0f, 330.0f, 0.2f, {0.02f, 0.2f, 0.3f}, Wave::Triangle);
    return Finish(b, 0.6f, 0.3f);
}

// ---- Voices (2026-12-27): something huge and hollow roaring, and its element in its throat ----
enum class Throat { Wood, Snow, Dark, Sun, Water, Fire };
Buffer Roar(Rng& rng, Throat kind) {
    constexpr float kLong = 1.7f;
    const bool deep = kind == Throat::Dark || kind == Throat::Fire || kind == Throat::Wood;
    const float f0 = deep ? 78.0f : 98.0f, f1 = f0 * 0.7f;
    Buffer b = Make(kLong + 0.5f);
    Tone(b, 0.0f, kLong, f0, f1, 0.55f, {0.16f, 0.6f, 0.4f}, Wave::Saw, 5.0f, 0.05f);
    Tone(b, 0.0f, kLong, f0 * 1.51f, f1 * 1.47f, 0.34f, {0.2f, 0.5f, 0.4f}, Wave::Saw, 7.0f, 0.06f);
    LowPass(b, 620.0f);
    heavy::Roar(b, rng, 0.0f, kLong, 0.75f, 110.0f, 620.0f, 0.14f);
    Tremolo(b, 0.0f, kLong, 23.0f, 0.4f);  // the rasp
    heavy::Rumble(b, rng, 0.0f, kLong + 0.3f, 0.35f, 70.0f, 300.0f, 0.4f, false);
    switch (kind) {
        case Throat::Wood:  // trunks bending, leaves shaken
            Crackle(b, rng, 0.05f, 1.3f, 26.0f, 0.5f, 0.03f, 420.0f, 0.5f);
            Noise(b, rng, 0.1f, 1.6f, 0.22f, {0.3f, 0.5f, 0.4f}, Filter::BandPass, 2300.0f, 1500.0f, 0.6f);
            break;
        case Throat::Snow:  // a blizzard behind it
            heavy::Roar(b, rng, 0.05f, 1.9f, 0.6f, 500.0f, 1900.0f, 0.4f);
            break;
        case Throat::Dark:  // breath, close to the ear
            Noise(b, rng, 0.1f, 1.8f, 0.5f, {0.5f, 0.4f, 0.4f}, Filter::BandPass, 700.0f, 1300.0f, 0.9f);
            break;
        case Throat::Sun:  // hot air rising
            heavy::Roar(b, rng, 0.0f, 1.8f, 0.55f, 260.0f, 1300.0f, 0.5f);
            Crackle(b, rng, 0.2f, 1.2f, 30.0f, 0.25f, 0.012f, 1300.0f, 0.5f);
            break;
        case Throat::Water:  // under the surface
            Bubbles(b, rng, 0.05f, 1.6f, 26.0f, 0.4f, 130.0f, 420.0f);
            Noise(b, rng, 0.2f, 1.7f, 0.45f, {0.4f, 0.5f, 0.4f}, Filter::LowPass, 900.0f, 400.0f, 0.7f);
            break;
        case Throat::Fire:  // lava in the throat
            heavy::Glugs(b, rng, 0.1f, 1.4f, 9.0f, 0.5f);
            heavy::Roar(b, rng, 0.1f, 1.8f, 0.5f, 200.0f, 1100.0f, 0.3f);
            Crackle(b, rng, 0.2f, 1.5f, 40.0f, 0.3f, 0.014f, 1400.0f, 0.5f);
            break;
    }
    return heavy::Finish(std::move(b), 0.82f, 0.4f, 1.7f);
}

// ---- Shadow: air torn, air sucked in, a dull weight, whispering ----
void Whisper(Buffer& b, Rng& rng, float start, float length, float volume) {
    Buffer s = Make(length);
    Noise(s, rng, 0.0f, length, 1.0f, {length * 0.4f, length * 0.2f, length * 0.2f}, Filter::BandPass, 1500.0f, 900.0f, 0.9f);
    Tremolo(s, 0.0f, length, 11.0f, 0.7f);
    heavy::PeakTo(s, volume);
    heavy::MixIn(b, start, s, 1.0f);
}
// Drawn in, louder and louder, then gone.
void Inward(Buffer& b, Rng& rng, float start, float length, float volume) {
    Noise(b, rng, start, length, volume, {length * 0.92f, 0.0f, 0.012f}, Filter::BandPass, 260.0f, 1000.0f, 0.8f);
}
Buffer ShadowCut(Rng& rng) {
    Buffer b = Make(0.6f);
    Noise(b, rng, 0.0f, 0.3f, 1.0f, {0.035f, 0.01f, 0.06f}, Filter::BandPass, 1700.0f, 260.0f, 0.9f);
    heavy::Thump(b, 0.05f, 0.55f, 130.0f, 62.0f, 0.09f);
    Whisper(b, rng, 0.08f, 0.45f, 0.25f);
    return heavy::Finish(std::move(b), 0.68f, 0.15f, 1.5f);
}
Buffer ShadowBurst(Rng& rng) {
    Buffer b = Make(1.2f);
    Inward(b, rng, 0.0f, 0.09f, 0.7f);
    heavy::Boom(b, rng, 0.09f, 0.95f, 0.5f, 0.85f, 0.2f);
    heavy::Roar(b, rng, 0.1f, 0.8f, 0.5f, 90.0f, 500.0f, 0.02f);
    Whisper(b, rng, 0.2f, 0.9f, 0.3f);
    return heavy::Finish(std::move(b), 0.76f, 0.25f, 1.7f);
}
Buffer ShadowGrasp(Rng& rng) {  // something comes up out of the dark and closes
    Buffer b = Make(0.9f);
    Noise(b, rng, 0.0f, 0.45f, 0.9f, {0.16f, 0.05f, 0.09f}, Filter::BandPass, 190.0f, 900.0f, 0.9f);
    heavy::Thump(b, 0.2f, 0.8f, 88.0f, 58.0f, 0.16f);
    Whisper(b, rng, 0.15f, 0.7f, 0.4f);
    return heavy::Finish(std::move(b), 0.66f, 0.2f, 1.5f);
}
Buffer ShadowCharge(Rng& rng) {
    Buffer b = Make(1.1f);
    Inward(b, rng, 0.0f, 0.9f, 0.55f);
    heavy::Rumble(b, rng, 0.0f, 1.0f, 0.6f, 60.0f, 260.0f, 0.3f, false);
    Whisper(b, rng, 0.1f, 0.9f, 0.45f);
    return heavy::Finish(std::move(b), 0.52f, 0.15f, 1.3f);
}
Buffer ShadowBlast(Rng& rng) {
    Buffer b = Make(2.1f);
    Inward(b, rng, 0.0f, 0.16f, 0.8f);
    heavy::Boom(b, rng, 0.16f, 1.0f, 1.1f, 0.8f, 0.25f);
    heavy::Boom(b, rng, 0.36f, 0.6f, 0.7f, 0.75f, 0.1f);
    heavy::Roar(b, rng, 0.17f, 1.7f, 0.6f, 80.0f, 520.0f, 0.03f);
    Whisper(b, rng, 0.4f, 1.6f, 0.35f);
    return heavy::Finish(std::move(b), 0.88f, 0.45f, 1.8f);
}

// ---- Solar: heat let loose - soft-edged, warm, with a dry scorch on what it touches ----
void Scorch(Buffer& b, Rng& rng, float start, float length, float volume) {
    Noise(b, rng, start, length, volume, {0.02f, length * 0.2f, length * 0.3f}, Filter::BandPass, 2300.0f, 1300.0f, 0.6f);
    Crackle(b, rng, start, length * 0.8f, 55.0f, volume * 0.6f, 0.012f, 1500.0f, 0.5f);
}
Buffer SolarFlare(Rng& rng) {
    Buffer b = Make(0.8f);
    Noise(b, rng, 0.0f, 0.4f, 1.0f, {0.03f, 0.03f, 0.10f}, Filter::BandPass, 300.0f, 850.0f, 0.7f);
    heavy::Thump(b, 0.02f, 0.6f, 150.0f, 84.0f, 0.1f);
    Scorch(b, rng, 0.05f, 0.6f, 0.35f);
    return heavy::Finish(std::move(b), 0.7f, 0.18f, 1.5f);
}
Buffer SolarRay(Rng& rng) {  // a beam of heat passing over
    Buffer b = Make(1.0f);
    heavy::Roar(b, rng, 0.0f, 0.75f, 0.9f, 220.0f, 1200.0f, 0.05f);
    Tone(b, 0.0f, 0.6f, 92.0f, 74.0f, 0.4f, {0.04f, 0.2f, 0.15f}, Wave::Triangle);
    Scorch(b, rng, 0.1f, 0.8f, 0.4f);
    return heavy::Finish(std::move(b), 0.68f, 0.2f, 1.5f);
}
Buffer SolarBless(Rng& rng) {  // warmth settling on someone: a slow breath, no scorch
    Buffer b = Make(1.5f);
    heavy::Roar(b, rng, 0.0f, 1.3f, 0.7f, 180.0f, 900.0f, 0.5f);
    Tone(b, 0.0f, 1.3f, 98.0f, 131.0f, 0.3f, {0.5f, 0.3f, 0.3f}, Wave::Triangle, 4.0f, 0.02f);
    Tone(b, 0.1f, 1.2f, 147.0f, 196.0f, 0.2f, {0.5f, 0.3f, 0.3f}, Wave::Triangle, 4.0f, 0.02f);
    return heavy::Finish(std::move(b), 0.6f, 0.4f, 1.2f);
}
Buffer SolarBlast(Rng& rng) {
    Buffer b = Make(2.0f);
    heavy::Boom(b, rng, 0.0f, 1.0f, 1.0f, 1.1f, 0.35f);
    heavy::Roar(b, rng, 0.0f, 1.7f, 0.8f, 160.0f, 1300.0f, 0.04f);
    Scorch(b, rng, 0.05f, 1.3f, 0.4f);
    heavy::Rocks(b, rng, 0.2f, 1.2f, 9.0f, 0.2f);
    return heavy::Finish(std::move(b), 0.88f, 0.45f, 1.8f);
}

}  // namespace

std::vector<SkillSoundRecipe> CelestialRecipes() {
    return {
        {"celestial/roar_verdant", [](Rng& r, int) { return Roar(r, Throat::Wood); }, 2},
        {"celestial/roar_glacial", [](Rng& r, int) { return Roar(r, Throat::Snow); }, 2},
        {"celestial/roar_shadow", [](Rng& r, int) { return Roar(r, Throat::Dark); }, 2},
        {"celestial/roar_solar", [](Rng& r, int) { return Roar(r, Throat::Sun); }, 2},
        {"celestial/roar_tidal", [](Rng& r, int) { return Roar(r, Throat::Water); }, 2},
        {"celestial/roar_magma", [](Rng& r, int) { return Roar(r, Throat::Fire); }, 2},
        {"celestial/shadow_cut", [](Rng& r, int) { return ShadowCut(r); }, 3},
        {"celestial/shadow_burst", [](Rng& r, int) { return ShadowBurst(r); }, 2},
        {"celestial/shadow_grasp", [](Rng& r, int) { return ShadowGrasp(r); }, 3},
        {"celestial/shadow_charge", [](Rng& r, int) { return ShadowCharge(r); }, 2},
        {"celestial/shadow_blast", [](Rng& r, int) { return ShadowBlast(r); }, 2},
        {"celestial/solar_flare", [](Rng& r, int) { return SolarFlare(r); }, 3},
        {"celestial/solar_ray", [](Rng& r, int) { return SolarRay(r); }, 2},
        {"celestial/solar_bless", [](Rng& r, int) { return SolarBless(r); }, 1},
        {"celestial/solar_blast", [](Rng& r, int) { return SolarBlast(r); }, 2},
        {"celestial/hurt", [](Rng& r, int) { return Voice(r, 0.4f, 180.0f, 130.0f, 0.8f, 0.0f); }, 3},
        {"celestial/crack", [](Rng& r, int) { return DeathCrack(r); }, 2},
        {"celestial/shatter", [](Rng& r, int) { return Shatter(r, false); }, 2},
        {"celestial/shatter_big", [](Rng& r, int) { return Shatter(r, true); }, 1},
        {"celestial/fizzle", [](Rng& r, int) { return Fizzle(r); }, 1},
        {"celestial/dissolve", [](Rng& r, int) { return Dissolve(r); }, 1},
        {"celestial/ward", [](Rng& r, int) { return Ward(r); }, 1},
    };
}

}  // namespace elymon
