#include "systems/WildlifeAudio.h"

#include <algorithm>

#include "systems/AudioSystem.h"
#include "systems/SfxSynth.h"

namespace elymon {

using namespace sfx;

namespace {

// A soft animal call: breathy huff shaped by a falling formant (pitch per species).
Buffer Call(Rng& rng, int variation) {
    const float length = 0.55f;
    Buffer b = Make(length);
    const float f = rng.Range(520.0f, 640.0f) * (variation == 0 ? 1.0f : 1.25f);
    Tone(b, 0.0f, 0.32f, f, f * 0.72f, 0.42f, {0.03f, 0.08f, 0.12f}, Wave::Triangle, 6.0f, 0.02f);
    Noise(b, rng, 0.0f, 0.36f, 0.22f, {0.02f, 0.06f, 0.12f}, Filter::BandPass, 1200.0f, 800.0f, 1.2f);
    if (variation == 1) Tone(b, 0.2f, 0.22f, f * 1.1f, f * 0.8f, 0.3f, {0.02f, 0.05f, 0.1f}, Wave::Triangle, 6.0f, 0.02f);
    Echo(b, 0.09f, 0.2f, 0.15f);
    FadeOut(b, 0.08f);
    Normalize(b, 0.4f);
    return b;
}

// Startled: a quick bright squeak with a puff of breath.
Buffer Alert(Rng& rng) {
    Buffer b = Make(0.3f);
    Tone(b, 0.0f, 0.16f, 900.0f, 1450.0f, 0.45f, {0.004f, 0.03f, 0.07f}, Wave::Triangle, 22.0f, 0.03f);
    Noise(b, rng, 0.0f, 0.12f, 0.25f, {0.003f, 0.01f, 0.05f}, Filter::HighPass, 2400.0f, 3200.0f, 0.7f);
    FadeOut(b, 0.05f);
    Normalize(b, 0.45f);
    return b;
}

// Threat: a low rolling growl.
Buffer Growl(Rng& rng) {
    const float length = 0.8f;
    Buffer b = Make(length);
    Tone(b, 0.0f, length, 105.0f, 92.0f, 0.5f, {0.08f, 0.35f, 0.25f}, Wave::Saw, 3.0f, 0.04f);
    Noise(b, rng, 0.0f, length, 0.35f, {0.08f, 0.35f, 0.25f}, Filter::LowPass, 520.0f, 380.0f, 1.4f);
    Tremolo(b, 0.0f, length, 26.0f, 0.55f);
    LowPass(b, 1400.0f);
    FadeOut(b, 0.12f);
    Normalize(b, 0.5f);
    return b;
}

// A snapping bite: a sharp click and a short jaw thud.
Buffer Bite(Rng& rng) {
    Buffer b = Make(0.25f);
    Noise(b, rng, 0.0f, 0.05f, 0.6f, {0.001f, 0.004f, 0.02f}, Filter::HighPass, 3000.0f, 1800.0f, 0.9f);
    Tone(b, 0.005f, 0.12f, 320.0f, 110.0f, 0.5f, {0.002f, 0.01f, 0.05f}, Wave::Sine);
    Crackle(b, rng, 0.0f, 0.06f, 120.0f, 0.25f, 0.006f, 2600.0f, 0.5f);
    FadeOut(b, 0.05f);
    Normalize(b, 0.55f);
    return b;
}

// A charge: a snort, then hooves drumming the ground.
Buffer Charge(Rng& rng) {
    const float length = 0.75f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, 0.22f, 0.45f, {0.01f, 0.05f, 0.08f}, Filter::BandPass, 1500.0f, 700.0f, 1.6f);
    for (int i = 0; i < 4; ++i) {
        const float at = 0.22f + 0.12f * static_cast<float>(i);
        Tone(b, at, 0.1f, 140.0f, 60.0f, 0.5f, {0.002f, 0.01f, 0.04f}, Wave::Sine);
        Noise(b, rng, at, 0.06f, 0.18f, {0.002f, 0.01f, 0.03f}, Filter::LowPass, 900.0f, 500.0f, 0.8f);
    }
    FadeOut(b, 0.08f);
    Normalize(b, 0.55f);
    return b;
}

// Hurt: a short yelp.
Buffer Hurt(Rng& rng) {
    Buffer b = Make(0.28f);
    Tone(b, 0.0f, 0.2f, 760.0f, 460.0f, 0.45f, {0.004f, 0.04f, 0.07f}, Wave::Triangle, 18.0f, 0.03f);
    Noise(b, rng, 0.0f, 0.1f, 0.18f, {0.003f, 0.01f, 0.05f}, Filter::BandPass, 1800.0f, 1200.0f, 1.0f);
    FadeOut(b, 0.05f);
    Normalize(b, 0.42f);
    return b;
}

// Defeated: a soft falling whimper and a puff (never gory).
Buffer Die(Rng& rng) {
    const float length = 0.8f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 0.5f, 520.0f, 220.0f, 0.4f, {0.01f, 0.1f, 0.18f}, Wave::Triangle, 7.0f, 0.03f);
    Noise(b, rng, 0.2f, 0.55f, 0.25f, {0.05f, 0.1f, 0.2f}, Filter::BandPass, 900.0f, 2400.0f, 0.8f);
    Echo(b, 0.11f, 0.25f, 0.2f);
    FadeOut(b, 0.15f);
    Normalize(b, 0.45f);
    return b;
}

// Player blow landing on fur: a soft padded thump.
Buffer Hit(Rng& rng) {
    Buffer b = Make(0.2f);
    Tone(b, 0.0f, 0.12f, 170.0f, 70.0f, 0.6f, {0.002f, 0.01f, 0.05f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.08f, 0.3f, {0.002f, 0.01f, 0.03f}, Filter::LowPass, 1400.0f, 600.0f, 0.8f);
    FadeOut(b, 0.04f);
    Normalize(b, 0.55f);
    return b;
}

// Spit: a wet pop and a short hiss of embers.
Buffer Spit(Rng& rng) {
    Buffer b = Make(0.4f);
    Tone(b, 0.0f, 0.08f, 420.0f, 180.0f, 0.5f, {0.002f, 0.01f, 0.04f}, Wave::Sine);
    Noise(b, rng, 0.02f, 0.3f, 0.35f, {0.005f, 0.04f, 0.12f}, Filter::HighPass, 2400.0f, 4200.0f, 0.7f);
    Crackle(b, rng, 0.05f, 0.3f, 50.0f, 0.2f, 0.008f, 3000.0f, 0.5f);
    FadeOut(b, 0.06f);
    Normalize(b, 0.5f);
    return b;
}

// Web: a soft silky "thwip".
Buffer Web(Rng& rng) {
    Buffer b = Make(0.3f);
    Noise(b, rng, 0.0f, 0.22f, 0.45f, {0.004f, 0.03f, 0.08f}, Filter::BandPass, 3200.0f, 1400.0f, 1.8f);
    Tone(b, 0.0f, 0.12f, 1300.0f, 700.0f, 0.18f, {0.003f, 0.02f, 0.05f}, Wave::Sine);
    FadeOut(b, 0.05f);
    Normalize(b, 0.42f);
    return b;
}

// Bow draw: a short wooden creak as the string comes back.
Buffer BowDraw(Rng& rng) {
    const float length = 0.45f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, length, 0.35f, {0.05f, 0.25f, 0.12f}, Filter::BandPass, 500.0f, 900.0f, 3.5f);
    Tremolo(b, 0.0f, length, 38.0f, 0.6f);
    Tone(b, 0.0f, length, 170.0f, 230.0f, 0.12f, {0.06f, 0.25f, 0.12f}, Wave::Saw);
    LowPass(b, 2200.0f);
    FadeOut(b, 0.06f);
    Normalize(b, 0.35f);
    return b;
}

// Bow release: a plucked string twang and a short whoosh.
Buffer BowShoot(Rng& rng) {
    Buffer b = Make(0.5f);
    Tone(b, 0.0f, 0.35f, 196.0f, 188.0f, 0.45f, {0.001f, 0.01f, 0.09f}, Wave::Triangle, 9.0f, 0.01f);
    Tone(b, 0.0f, 0.2f, 392.0f, 380.0f, 0.18f, {0.001f, 0.005f, 0.05f}, Wave::Saw);
    Noise(b, rng, 0.02f, 0.3f, 0.3f, {0.01f, 0.05f, 0.12f}, Filter::BandPass, 2800.0f, 900.0f, 1.0f);
    FadeOut(b, 0.08f);
    Normalize(b, 0.5f);
    return b;
}

// Arrow impact: a dull thunk with a wooden click.
Buffer BowHit(Rng& rng) {
    Buffer b = Make(0.22f);
    Tone(b, 0.0f, 0.12f, 210.0f, 90.0f, 0.55f, {0.001f, 0.01f, 0.04f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.05f, 0.4f, {0.001f, 0.005f, 0.02f}, Filter::HighPass, 2600.0f, 1800.0f, 0.8f);
    FadeOut(b, 0.04f);
    Normalize(b, 0.5f);
    return b;
}

// Gold: two bright pings.
Buffer Coin(Rng& rng) {
    (void)rng;
    Buffer b = Make(0.45f);
    Tone(b, 0.0f, 0.12f, 1568.0f, 1568.0f, 0.35f, {0.002f, 0.02f, 0.06f}, Wave::Triangle);
    Tone(b, 0.07f, 0.3f, 2093.0f, 2093.0f, 0.35f, {0.002f, 0.03f, 0.12f}, Wave::Triangle);
    Tone(b, 0.07f, 0.3f, 4186.0f, 4186.0f, 0.08f, {0.002f, 0.02f, 0.08f}, Wave::Sine);
    FadeOut(b, 0.08f);
    Normalize(b, 0.4f);
    return b;
}

// UI sounds (2026-12-22): one family, soft round "pops" (a sine that slides fast) with a tiny glassy sparkle on top.
// Click: ~95 ms, one rising bubble pop. Three close voicings so repeated clicks do not sound machine-made.
Buffer UiClick(int variation) {
    const float k = variation == 0 ? 1.0f : variation == 1 ? 1.06f : 0.95f;
    Buffer b = Make(0.095f);
    Tone(b, 0.0f, 0.06f, 430.0f * k, 1010.0f * k, 0.6f, {0.003f, 0.012f, 0.016f});
    Tone(b, 0.0f, 0.05f, 215.0f * k, 330.0f * k, 0.28f, {0.003f, 0.008f, 0.014f});  // soft body
    Tone(b, 0.018f, 0.07f, 2350.0f * k, 2640.0f * k, 0.12f, {0.003f, 0.004f, 0.018f});
    FadeOut(b, 0.02f);
    Normalize(b, 0.5f);
    return b;
}

// Confirm: ~200 ms, two pops a fifth apart, the second brighter, then a two-note sparkle.
Buffer UiConfirm() {
    Buffer b = Make(0.2f);
    Tone(b, 0.0f, 0.06f, 470.0f, 1047.0f, 0.5f, {0.003f, 0.014f, 0.016f});
    Tone(b, 0.0f, 0.05f, 235.0f, 350.0f, 0.24f, {0.003f, 0.008f, 0.014f});
    Tone(b, 0.055f, 0.1f, 780.0f, 1568.0f, 0.5f, {0.003f, 0.018f, 0.026f});
    Tone(b, 0.07f, 0.12f, 3136.0f, 3136.0f, 0.1f, {0.004f, 0.006f, 0.032f});
    Tone(b, 0.095f, 0.1f, 4186.0f, 4186.0f, 0.06f, {0.004f, 0.006f, 0.03f});
    FadeOut(b, 0.04f);
    Normalize(b, 0.55f);
    return b;
}

// Back: ~90 ms, the click turned round: a falling pop with a breath of air instead of the sparkle.
Buffer UiBack(Rng& rng) {
    Buffer b = Make(0.09f);
    Tone(b, 0.0f, 0.07f, 820.0f, 390.0f, 0.55f, {0.004f, 0.012f, 0.018f});
    Tone(b, 0.0f, 0.05f, 320.0f, 200.0f, 0.22f, {0.004f, 0.008f, 0.014f});
    Noise(b, rng, 0.0f, 0.07f, 0.05f, {0.008f, 0.01f, 0.018f}, Filter::BandPass, 2200.0f, 900.0f, 0.9f);
    FadeOut(b, 0.025f);
    Normalize(b, 0.45f);
    return b;
}

// Player Death (2026-12-17): ~1.8 s, low and falling. A soft cinematic hit, then a dark low brass line sinks
// D - Bb - G (minor, ending on a sagging G) over a low swell; a short tail of room, no long lament.
Buffer PlayerDeath(Rng& rng) {
    const float length = 1.85f;
    Buffer b = Make(length);
    // The hit: a low body thump with a muffled noise burst.
    Tone(b, 0.0f, 0.5f, 110.0f, 52.0f, 0.55f, {0.004f, 0.02f, 0.16f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.35f, 0.35f, {0.003f, 0.01f, 0.09f}, Filter::LowPass, 900.0f, 180.0f, 0.7f);
    // The line: saw "brass" an octave plus its lower octave, low-passed afterwards so it stays warm.
    Buffer line = Make(length);
    const float notes[3] = {293.66f, 233.08f, 196.0f};
    const float at[3] = {0.08f, 0.42f, 0.78f};
    const float len[3] = {0.42f, 0.42f, 1.0f};
    for (int i = 0; i < 3; ++i) {
        const float sag = i == 2 ? 0.93f : 1.0f;  // the last note sinks a little
        Tone(line, at[i], len[i], notes[i], notes[i] * sag, 0.32f, {0.05f, 0.12f, i == 2 ? 0.5f : 0.16f}, Wave::Saw, 4.5f, 0.004f);
        Tone(line, at[i], len[i], notes[i] * 0.5f, notes[i] * 0.5f * sag, 0.28f, {0.06f, 0.12f, i == 2 ? 0.55f : 0.18f}, Wave::Triangle);
    }
    LowPass(line, 1500.0f);
    for (std::size_t i = 0; i < b.size(); ++i) b[i] += line[i];
    // A dark swell under the line, falling away.
    Noise(b, rng, 0.05f, 1.6f, 0.12f, {0.35f, 0.2f, 0.45f}, Filter::LowPass, 700.0f, 160.0f, 0.6f);
    Echo(b, 0.17f, 0.32f, 0.26f);
    FadeOut(b, 0.35f);
    Normalize(b, 0.62f);
    return b;
}

// Pet Death (2026-12-17): ~1.6 s, soft and a little sad, magical: three glassy bell strikes falling A - F - D
// high up, a breath of air, and its light dissolving into sparkles that thin out. Nothing low: never the
// player's sound.
void Bell(Buffer& b, float start, float freq, float volume, float ring) {
    // Inharmonic partials of a small bell; the high ones die first.
    const float ratio[4] = {1.0f, 2.76f, 5.40f, 8.93f};
    const float gain[4] = {1.0f, 0.45f, 0.22f, 0.1f};
    for (int k = 0; k < 4; ++k) {
        const float tau = ring / (1.0f + 1.6f * static_cast<float>(k));
        Tone(b, start, std::min(ring * 3.0f, Duration(b) - start), freq * ratio[k], freq * ratio[k], volume * gain[k],
             {0.002f, 0.0f, tau}, Wave::Sine);
    }
}

Buffer PetDeath(Rng& rng) {
    const float length = 1.65f;
    Buffer b = Make(length);
    Bell(b, 0.0f, 880.0f, 0.34f, 0.42f);
    Bell(b, 0.2f, 698.46f, 0.32f, 0.46f);
    Bell(b, 0.42f, 587.33f, 0.36f, 0.7f);
    // A soft airy sigh as the light leaves.
    Noise(b, rng, 0.05f, 1.1f, 0.12f, {0.25f, 0.1f, 0.35f}, Filter::BandPass, 2600.0f, 900.0f, 1.1f);
    // Sparkles dissolving: bright grains, thinning out.
    Crackle(b, rng, 0.25f, 0.5f, 26.0f, 0.07f, 0.02f, 6200.0f, 1800.0f);
    Crackle(b, rng, 0.75f, 0.6f, 10.0f, 0.05f, 0.02f, 7000.0f, 1500.0f);
    Echo(b, 0.21f, 0.38f, 0.32f);
    FadeOut(b, 0.3f);
    Normalize(b, 0.5f);
    return b;
}

// Respawn: a soft rising chime with a little shimmer.
Buffer Respawn(Rng& rng) {
    const float length = 1.6f;
    Buffer b = Make(length);
    const float notes[3] = {523.3f, 659.3f, 784.0f};
    for (int i = 0; i < 3; ++i) {
        Tone(b, 0.12f * static_cast<float>(i), 0.9f, notes[i], notes[i], 0.28f, {0.01f, 0.1f, 0.35f}, Wave::Triangle);
    }
    Noise(b, rng, 0.1f, 1.0f, 0.1f, {0.2f, 0.2f, 0.4f}, Filter::BandPass, 3000.0f, 6000.0f, 1.2f);
    Echo(b, 0.15f, 0.3f, 0.25f);
    FadeOut(b, 0.3f);
    Normalize(b, 0.45f);
    return b;
}

Buffer TameIndicator(Rng&) {
    Buffer b = Make(0.32f);
    Tone(b, 0.0f, 0.24f, 660.0f, 880.0f, 0.3f, {0.01f, 0.05f, 0.14f}, Wave::Triangle);
    FadeOut(b, 0.08f);
    Normalize(b, 0.3f);
    return b;
}

Buffer TameFeed(Rng& rng) {
    Buffer b = Make(0.38f);
    Noise(b, rng, 0.0f, 0.12f, 0.35f, {0.005f, 0.02f, 0.04f}, Filter::BandPass, 1400.0f, 900.0f, 1.2f);
    Tone(b, 0.05f, 0.28f, 523.25f, 659.25f, 0.35f, {0.01f, 0.05f, 0.14f}, Wave::Triangle);
    FadeOut(b, 0.08f);
    Normalize(b, 0.45f);
    return b;
}

Buffer TameWrong(Rng&) {
    Buffer b = Make(0.28f);
    Tone(b, 0.0f, 0.2f, 220.0f, 150.0f, 0.4f, {0.005f, 0.03f, 0.1f}, Wave::Triangle);
    FadeOut(b, 0.06f);
    Normalize(b, 0.38f);
    return b;
}

Buffer TameMilestone(Rng&) {
    Buffer b = Make(0.55f);
    Tone(b, 0.0f, 0.25f, 587.33f, 587.33f, 0.3f, {0.01f, 0.05f, 0.12f}, Wave::Triangle);
    Tone(b, 0.1f, 0.35f, 880.0f, 880.0f, 0.35f, {0.01f, 0.06f, 0.18f}, Wave::Triangle);
    FadeOut(b, 0.12f);
    Normalize(b, 0.48f);
    return b;
}

Buffer TameBond(Rng& rng) {
    Buffer b = Make(1.3f);
    const float chord[] = {523.25f, 659.25f, 783.99f, 1046.5f};
    for (int i = 0; i < 4; ++i) {
        Tone(b, 0.08f * static_cast<float>(i), 0.95f, chord[i], chord[i], 0.26f, {0.02f, 0.12f, 0.4f}, Wave::Triangle);
    }
    Noise(b, rng, 0.05f, 1.0f, 0.14f, {0.15f, 0.25f, 0.45f}, Filter::BandPass, 3400.0f, 6400.0f, 1.4f);
    Echo(b, 0.16f, 0.32f, 0.28f);
    FadeOut(b, 0.28f);
    Normalize(b, 0.55f);
    return b;
}

// Pet swap (4F): the old pet dissolves - a falling airy shimmer drawn towards the player.
Buffer PetRecall(Rng& rng) {
    Buffer b = Make(0.6f);
    Noise(b, rng, 0.0f, 0.5f, 0.3f, {0.02f, 0.12f, 0.2f}, Filter::BandPass, 5200.0f, 1300.0f, 1.5f);
    Tone(b, 0.0f, 0.4f, 988.0f, 494.0f, 0.26f, {0.01f, 0.08f, 0.18f}, Wave::Triangle, 9.0f, 0.015f);
    Echo(b, 0.08f, 0.22f, 0.18f);
    FadeOut(b, 0.12f);
    Normalize(b, 0.42f);
    return b;
}

// ...and the new one rises: a soft whoosh into two bright rising notes.
Buffer PetSummon(Rng& rng) {
    Buffer b = Make(0.95f);
    Noise(b, rng, 0.0f, 0.45f, 0.28f, {0.18f, 0.08f, 0.18f}, Filter::BandPass, 900.0f, 4600.0f, 1.3f);
    Tone(b, 0.16f, 0.4f, 587.33f, 587.33f, 0.28f, {0.01f, 0.08f, 0.2f}, Wave::Triangle);
    Tone(b, 0.28f, 0.6f, 880.0f, 880.0f, 0.32f, {0.01f, 0.1f, 0.3f}, Wave::Triangle);
    Tone(b, 0.28f, 0.3f, 146.8f, 110.0f, 0.3f, {0.005f, 0.03f, 0.12f}, Wave::Sine);
    Echo(b, 0.12f, 0.25f, 0.22f);
    FadeOut(b, 0.2f);
    Normalize(b, 0.5f);
    return b;
}

}  // namespace

std::vector<SkillSoundRecipe> WildlifeSoundRecipes() {
    return {
        {"wild/call", [](Rng& rng, int v) { return Call(rng, v); }, 2},
        {"wild/alert", [](Rng& rng, int) { return Alert(rng); }, 1},
        {"wild/growl", [](Rng& rng, int) { return Growl(rng); }, 1},
        {"wild/bite", [](Rng& rng, int) { return Bite(rng); }, 2},
        {"wild/charge", [](Rng& rng, int) { return Charge(rng); }, 1},
        {"wild/hurt", [](Rng& rng, int) { return Hurt(rng); }, 2},
        {"wild/die", [](Rng& rng, int) { return Die(rng); }, 1},
        {"wild/hit", [](Rng& rng, int) { return Hit(rng); }, 2},
        {"wild/spit", [](Rng& rng, int) { return Spit(rng); }, 2},
        {"wild/web", [](Rng& rng, int) { return Web(rng); }, 2},
        {"bow/draw", [](Rng& rng, int) { return BowDraw(rng); }, 1},
        {"bow/shoot", [](Rng& rng, int) { return BowShoot(rng); }, 2},
        {"bow/hit", [](Rng& rng, int) { return BowHit(rng); }, 2},
        {"ui/coin", [](Rng& rng, int) { return Coin(rng); }, 1},
        {"ui/click", [](Rng&, int variation) { return UiClick(variation); }, 3},
        {"ui/confirm", [](Rng&, int) { return UiConfirm(); }, 1},
        {"ui/back", [](Rng& rng, int) { return UiBack(rng); }, 1},
        {"player/death", [](Rng& rng, int) { return PlayerDeath(rng); }, 1},
        {"pet/death", [](Rng& rng, int) { return PetDeath(rng); }, 1},
        {"ui/respawn", [](Rng& rng, int) { return Respawn(rng); }, 1},
        {"tame/indicator", [](Rng& rng, int) { return TameIndicator(rng); }, 1},
        {"tame/feed", [](Rng& rng, int) { return TameFeed(rng); }, 2},
        {"tame/wrong", [](Rng& rng, int) { return TameWrong(rng); }, 1},
        {"tame/milestone", [](Rng& rng, int) { return TameMilestone(rng); }, 1},
        {"tame/bond", [](Rng& rng, int) { return TameBond(rng); }, 1},
        {"pet/recall", [](Rng& rng, int) { return PetRecall(rng); }, 1},
        {"pet/summon", [](Rng& rng, int) { return PetSummon(rng); }, 1},
    };
}

void RegisterWildlifeSounds(AudioSystem& audio) {
    for (const auto& r : WildlifeSoundRecipes()) audio.RegisterRecipe(r.name, r.render, r.variations);
}

}  // namespace elymon
