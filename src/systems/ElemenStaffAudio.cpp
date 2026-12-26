#include <algorithm>
#include <utility>

#include "systems/BossAudio.h"
#include "systems/SfxFracture.h"
#include "systems/SfxHeavy.h"

// ElemenStaff, Fire / Ice / Water (owner 2026-12-26: "the Arcane Staff's ting ting must all go; fire burns and
// scorches, ice is biting cold and cracks, water gurgles and bubbles"). Rule for this file: nothing that chimes - no
// steady note above ~700 Hz, only noise, splinters, low booms and bubbles whose pitch keeps moving (guarded by
// TestElemenStaffSounds). The other elements reuse their own existing sounds (ElemenSfx in core/WeaponActions.cpp).
// Files in assets/audio/sfx/elemen/<name>.wav|ogg replace any recipe. Untested by ear.
namespace elymon {

using namespace sfx;
namespace hv = sfx::heavy;

namespace {

// --- Fire ---
// Burning air: a turbulent low body and the hot breath over it.
void Flame(Buffer& b, Rng& rng, float start, float length, float volume, float attack) {
    hv::Roar(b, rng, start, length, volume, 110.0f, 700.0f, attack);
    hv::Roar(b, rng, start, length, volume * 0.4f, 700.0f, 2400.0f, attack);
}
// Wood and embers: small dry ticks and a few fat pops (dull on purpose: bright crackle reads as electricity).
void Embers(Buffer& b, Rng& rng, float start, float length, float density, float volume) {
    Crackle(b, rng, start, length, density, volume, 0.012f, 1500.0f, 0.5f);
    Crackle(b, rng, start, length, density * 0.22f, volume * 1.5f, 0.03f, 620.0f, 0.4f);
}
// Something scorched: a hot hiss dying away.
void Sizzle(Buffer& b, Rng& rng, float start, float length, float volume) {
    Noise(b, rng, start, length, volume, {0.012f, length * 0.15f, length * 0.3f}, Filter::BandPass, 3400.0f, 1700.0f, 0.6f);
    Crackle(b, rng, start, length * 0.8f, 110.0f, volume * 0.7f, 0.007f, 2300.0f, 0.4f);
}

// --- Ice ---
// Biting cold air: a dry rush with no whistle in it.
void ColdWind(Buffer& b, Rng& rng, float start, float length, float volume, float from, float to, float attack) {
    Buffer air = Make(length);
    Noise(air, rng, 0.0f, length, 1.0f, {attack, length * 0.25f, length * 0.3f}, Filter::BandPass, from, to, 0.8f);
    LowPass(air, 3200.0f);  // the hiss above it would sound like static
    hv::PeakTo(air, volume);
    hv::MixIn(b, start, air, 1.0f);
}
// Thick ice breaking: the crack, the dull knock of the block under it ("cắc", not only "xẹt").
void ThickCrack(Buffer& b, Rng& rng, float at, float gain) {
    SlabCrack(b, rng, at, gain);
    const float f = rng.Range(240.0f, 420.0f);
    hv::Thump(b, at, gain * 0.55f, f, f * 0.6f, 0.035f, 0.6f);
    Noise(b, rng, at, 0.09f, gain * 0.7f, {0.001f, 0.004f, 0.02f}, Filter::BandPass, 1100.0f, 650.0f, 0.8f);
}
// The weight of a slab giving way under the cracks.
void SlabThud(Buffer& b, Rng& rng, float start, float volume, float size) { hv::Boom(b, rng, start, volume, size, 1.25f, 0.45f); }

// --- Water ---
// "Ọc": one gulp of air through water - a round bubble whose pitch opens upwards, with the wet push behind it.
void Gulp(Buffer& b, Rng& rng, float start, float volume, float f0) {
    const float length = rng.Range(0.085f, 0.12f), top = f0 * rng.Range(1.9f, 2.4f);
    Tone(b, start, length, f0, top, volume, {0.008f, 0.02f, length * 0.4f});
    Tone(b, start, length * 0.8f, f0 * 2.0f, top * 2.0f, volume * 0.28f, {0.006f, 0.01f, length * 0.25f});
    Noise(b, rng, start, length, volume * 0.35f, {0.006f, 0.01f, 0.03f}, Filter::LowPass, 900.0f, 350.0f, 0.8f);
}
// "Ọc ọc ọc": gulps following each other, `step` seconds apart at first and `stepEnd` at the end.
void Gurgle(Buffer& b, Rng& rng, float start, float length, float step, float stepEnd, float volume, float f0) {
    for (float t = 0.0f; t < length;) {
        const float k = t / length;
        Gulp(b, rng, start + t, volume * rng.Range(0.65f, 1.0f), f0 * rng.Range(0.8f, 1.35f));
        t += std::max(0.05f, (step + (stepEnd - step) * k) * rng.Range(0.75f, 1.25f));
    }
}
void Splash(Buffer& b, Rng& rng, float start, float volume, float size) {
    Noise(b, rng, start, 0.5f * size, volume, {0.004f, 0.02f, 0.1f * size}, Filter::LowPass, 2400.0f, 420.0f, 0.7f);
    Bubbles(b, rng, start + 0.04f, 0.45f * size, 34.0f, volume * 0.3f, 300.0f, 800.0f);
}

Buffer Done(Buffer b, float peak, float fade, float drive = 1.5f) { return hv::Finish(std::move(b), peak, fade, drive, 45.0f); }
Buffer Loop(Buffer b, float peak) {
    hv::HighPass(b, 45.0f);
    hv::Drive(b, 1.3f);
    MakeLoopable(b, 0.5f);
    Normalize(b, peak);
    return b;
}
Buffer Cracked(Buffer b, float peak, float fade) {
    FinishFracture(b, peak);
    FadeOut(b, fade);
    return b;
}

}  // namespace

std::vector<SkillSoundRecipe> ElemenStaffRecipes() {
    return {
        {"elemen/fire_shot", [](Rng& r, int) {  // "phừng": a flame thrown off the staff
             Buffer b = Make(0.55f);
             Noise(b, r, 0.0f, 0.3f, 1.0f, {0.018f, 0.02f, 0.07f}, Filter::LowPass, 1500.0f, 300.0f, 0.8f);
             Flame(b, r, 0.02f, 0.5f, 0.6f, 0.04f);
             Embers(b, r, 0.05f, 0.4f, 40.0f, 0.35f);
             return Done(std::move(b), 0.72f, 0.12f, 2.0f);
         }, 3},
        {"elemen/fire_burst", [](Rng& r, int) {  // it catches: a low thud, flames leaping up, skin and grass scorched
             Buffer b = Make(1.1f);
             hv::Boom(b, r, 0.0f, 0.8f, 0.4f, 1.2f, 0.5f);
             Flame(b, r, 0.0f, 0.95f, 0.75f, 0.03f);
             Sizzle(b, r, 0.02f, 0.5f, 0.4f);
             Embers(b, r, 0.08f, 0.9f, 48.0f, 0.45f);
             return Done(std::move(b), 0.75f, 0.25f, 1.7f);
         }, 3},
        {"elemen/fire_charge", [](Rng& r, int) {  // fire drawn in: the roar grows, embers thicken
             Buffer b = Make(1.15f);
             Flame(b, r, 0.0f, 1.6f, 0.8f, 1.0f);
             Embers(b, r, 0.1f, 0.5f, 20.0f, 0.25f);
             Embers(b, r, 0.55f, 0.55f, 60.0f, 0.4f);
             return Done(std::move(b), 0.48f, 0.15f);
         }, 2},
        {"elemen/fire_ready", [](Rng& r, int) {  // a flame flares up
             Buffer b = Make(0.6f);
             Noise(b, r, 0.0f, 0.35f, 1.0f, {0.03f, 0.03f, 0.09f}, Filter::BandPass, 260.0f, 900.0f, 0.7f);
             Flame(b, r, 0.0f, 0.55f, 0.6f, 0.05f);
             Embers(b, r, 0.03f, 0.45f, 70.0f, 0.5f);
             return Done(std::move(b), 0.62f, 0.15f);
         }, 2},
        {"elemen/fire_release", [](Rng& r, int) {  // a big ball of fire leaves the staff
             Buffer b = Make(0.95f);
             hv::Boom(b, r, 0.0f, 0.55f, 0.35f, 1.1f, 0.4f);
             Noise(b, r, 0.0f, 0.6f, 1.0f, {0.05f, 0.05f, 0.14f}, Filter::BandPass, 300.0f, 1100.0f, 0.6f);
             Flame(b, r, 0.02f, 0.9f, 0.7f, 0.06f);
             Embers(b, r, 0.1f, 0.7f, 45.0f, 0.35f);
             return Done(std::move(b), 0.68f, 0.2f);
         }, 2},
        {"elemen/fire_blast", [](Rng& r, int) {  // the ground goes up: two blasts, a wall of flame, burning debris
             Buffer b = Make(2.4f);
             hv::Boom(b, r, 0.0f, 1.0f, 1.1f, 1.0f, 0.4f);
             hv::Boom(b, r, 0.17f, 0.7f, 0.7f, 1.1f, 0.3f);
             Flame(b, r, 0.02f, 2.2f, 0.75f, 0.06f);
             Sizzle(b, r, 0.05f, 1.0f, 0.35f);
             Embers(b, r, 0.15f, 2.0f, 60.0f, 0.4f);
             hv::Rocks(b, r, 0.3f, 1.4f, 8.0f, 0.25f);
             return Done(std::move(b), 0.92f, 0.5f, 1.9f);
         }, 2},
        {"elemen/fire_field", [](Rng& r, int) {  // loop: the ground burns on
             Buffer b = Make(3.5f);
             Flame(b, r, 0.0f, 5.6f, 0.7f, 0.0f);  // longer than the buffer: its fade-out stays outside the loop
             Embers(b, r, 0.0f, 3.45f, 26.0f, 0.55f);
             return Loop(std::move(b), 0.5f);
         }, 1},

        {"elemen/ice_shot", [](Rng& r, int) {  // a dry snap and a breath of freezing air
             Buffer b = Make(0.5f);
             ThickCrack(b, r, 0.0f, 0.6f);
             ColdWind(b, r, 0.01f, 0.45f, 0.75f, 1900.0f, 700.0f, 0.025f);
             Fragments(b, r, 0.04f, 0.3f, 12, 0.22f);
             return Cracked(std::move(b), 0.66f, 0.12f);
         }, 3},
        {"elemen/ice_burst", [](Rng& r, int) {  // a slab cracks through and falls to pieces
             Buffer b = Make(1.0f);
             SlabThud(b, r, 0.0f, 0.7f, 0.35f);
             ThickCrack(b, r, 0.0f, 1.0f);
             ThickCrack(b, r, r.Range(0.05f, 0.08f), 0.75f);
             ThickCrack(b, r, r.Range(0.14f, 0.2f), 0.55f);
             Fragments(b, r, 0.06f, 0.75f, 50, 0.42f);
             ColdWind(b, r, 0.03f, 0.9f, 0.5f, 1700.0f, 600.0f, 0.06f);
             return Cracked(std::move(b), 0.82f, 0.2f);
         }, 3},
        {"elemen/ice_charge", [](Rng& r, int) {  // the cold closes in, the ice creaks faster and faster
             Buffer b = Make(1.15f);
             ColdWind(b, r, 0.0f, 1.15f, 0.8f, 420.0f, 1500.0f, 0.95f);
             float at = 0.12f, gap = 0.22f;
             while (at < 1.05f) {
                 ThickCrack(b, r, at, 0.16f + 0.34f * at);
                 at += gap * r.Range(0.8f, 1.2f);
                 gap *= 0.82f;
             }
             Fragments(b, r, 0.5f, 0.6f, 22, 0.2f);
             return Cracked(std::move(b), 0.55f, 0.12f);
         }, 2},
        {"elemen/ice_ready", [](Rng& r, int) {  // frozen solid: one hard crack running through the block
             Buffer b = Make(0.6f);
             SlabThud(b, r, 0.0f, 0.6f, 0.25f);
             ThickCrack(b, r, 0.0f, 1.0f);
             ThickCrack(b, r, r.Range(0.07f, 0.1f), 0.6f);
             Fragments(b, r, 0.03f, 0.42f, 28, 0.36f);
             ColdWind(b, r, 0.0f, 0.55f, 0.45f, 1500.0f, 700.0f, 0.02f);
             return Cracked(std::move(b), 0.68f, 0.12f);
         }, 2},
        {"elemen/ice_release", [](Rng& r, int) {  // a gust of blizzard torn loose
             Buffer b = Make(0.95f);
             ThickCrack(b, r, 0.0f, 0.9f);
             ColdWind(b, r, 0.0f, 0.95f, 1.1f, 1800.0f, 520.0f, 0.05f);
             Noise(b, r, 0.0f, 0.7f, 0.6f, {0.05f, 0.08f, 0.18f}, Filter::LowPass, 600.0f, 240.0f, 0.7f);
             Fragments(b, r, 0.05f, 0.6f, 26, 0.26f);
             return Cracked(std::move(b), 0.74f, 0.2f);
         }, 2},
        {"elemen/ice_blast", [](Rng& r, int) {  // the frozen ground bursts, the cracks run out, the cold howls over it
             Buffer b = Make(2.2f);
             SlabThud(b, r, 0.0f, 1.0f, 0.9f);
             SlabThud(b, r, 0.2f, 0.5f, 0.5f);
             ThickCrack(b, r, 0.0f, 1.4f);
             for (float at : {0.06f, 0.15f, 0.27f, 0.42f, 0.62f, 0.88f}) ThickCrack(b, r, at + r.Range(0.0f, 0.03f), 1.1f - 0.8f * at);
             Fragments(b, r, 0.03f, 0.4f, 52, 0.62f);
             Fragments(b, r, 0.3f, 1.4f, 80, 0.38f);
             ColdWind(b, r, 0.1f, 2.05f, 0.75f, 1300.0f, 480.0f, 0.2f);
             return Cracked(std::move(b), 0.92f, 0.45f);
         }, 2},
        {"elemen/ice_field", [](Rng& r, int) {  // loop: freezing air over ice that keeps creaking
             Buffer b = Make(3.5f);
             Noise(b, r, 0.0f, 3.5f, 0.5f, {0.0f, 3.5f, 0.2f}, Filter::BandPass, 750.0f, 750.0f, 0.8f);
             LowPass(b, 2600.0f);
             Tremolo(b, 0.0f, 3.5f, 0.9f, 0.45f);
             for (float at = 0.15f; at < 2.9f; at += r.Range(0.25f, 0.6f)) ThickCrack(b, r, at, r.Range(0.25f, 0.55f));
             Fragments(b, r, 0.0f, 3.4f, 40, 0.18f);
             return Loop(std::move(b), 0.7f);
         }, 1},

        {"elemen/water_shot", [](Rng& r, int) {  // "ọc ọc": a ball of water pushed out
             Buffer b = Make(0.55f);
             Splash(b, r, 0.0f, 0.45f, 0.6f);
             Gurgle(b, r, 0.02f, 0.28f, 0.1f, 0.1f, 0.9f, 210.0f);
             return Done(std::move(b), 0.62f, 0.12f);
         }, 3},
        {"elemen/water_burst", [](Rng& r, int) {  // it bursts: a heavy splash, air gulping up, bubbles popping
             Buffer b = Make(1.1f);
             hv::Boom(b, r, 0.0f, 0.4f, 0.3f, 1.2f, 0.4f);
             Splash(b, r, 0.0f, 0.95f, 1.0f);
             Gurgle(b, r, 0.09f, 0.65f, 0.11f, 0.17f, 0.8f, 200.0f);
             Bubbles(b, r, 0.2f, 0.75f, 22.0f, 0.28f, 320.0f, 760.0f);
             return Done(std::move(b), 0.75f, 0.2f);
         }, 3},
        {"elemen/water_charge", [](Rng& r, int) {  // water coming to the boil: slow gulps, then faster and faster
             Buffer b = Make(1.15f);
             Noise(b, r, 0.0f, 1.15f, 0.45f, {0.95f, 0.1f, 0.1f}, Filter::LowPass, 260.0f, 900.0f, 0.8f);
             Gurgle(b, r, 0.0f, 1.02f, 0.2f, 0.075f, 0.75f, 190.0f);
             Bubbles(b, r, 0.45f, 0.6f, 32.0f, 0.25f, 300.0f, 700.0f);
             return Done(std::move(b), 0.42f, 0.1f);
         }, 2},
        {"elemen/water_ready", [](Rng& r, int) {  // one fat bubble breaks the surface
             Buffer b = Make(0.6f);
             Gulp(b, r, 0.0f, 1.0f, 130.0f);
             Gulp(b, r, 0.1f, 0.85f, 180.0f);
             Splash(b, r, 0.12f, 0.4f, 0.6f);
             Bubbles(b, r, 0.14f, 0.32f, 40.0f, 0.35f, 300.0f, 800.0f);
             return Done(std::move(b), 0.42f, 0.12f);
         }, 2},
        {"elemen/water_release", [](Rng& r, int) {  // a gush, gurgling all the way
             Buffer b = Make(0.95f);
             Noise(b, r, 0.0f, 0.8f, 0.8f, {0.05f, 0.12f, 0.18f}, Filter::BandPass, 420.0f, 1100.0f, 0.6f);
             Splash(b, r, 0.0f, 0.5f, 0.9f);
             Gurgle(b, r, 0.04f, 0.6f, 0.09f, 0.12f, 0.85f, 180.0f);
             return Done(std::move(b), 0.6f, 0.2f);
         }, 2},
        {"elemen/water_blast", [](Rng& r, int) {  // a whirlpool tears open: the mass of water falls, then drains "ọc ọc ọc"
             Buffer b = Make(2.4f);
             hv::Boom(b, r, 0.0f, 0.85f, 0.8f, 1.05f, 0.35f);
             Splash(b, r, 0.0f, 1.0f, 1.9f);
             hv::Roar(b, r, 0.05f, 2.1f, 0.45f, 180.0f, 1100.0f, 0.15f);
             Gurgle(b, r, 0.2f, 1.8f, 0.1f, 0.2f, 0.95f, 165.0f);
             Bubbles(b, r, 0.25f, 1.7f, 26.0f, 0.28f, 300.0f, 800.0f);
             return Done(std::move(b), 0.92f, 0.45f, 1.7f);
         }, 2},
        {"elemen/water_field", [](Rng& r, int) {  // loop: the whirlpool swallowing water and air
             Buffer b = Make(3.5f);
             Noise(b, r, 0.0f, 3.5f, 0.45f, {0.0f, 3.5f, 0.2f}, Filter::BandPass, 420.0f, 420.0f, 0.7f);
             Tremolo(b, 0.0f, 3.5f, 1.6f, 0.5f);
             Gurgle(b, r, 0.0f, 3.35f, 0.21f, 0.21f, 0.75f, 185.0f);
             Bubbles(b, r, 0.0f, 3.4f, 13.0f, 0.24f, 300.0f, 760.0f);
             return Loop(std::move(b), 0.5f);
         }, 1},
    };
}

}  // namespace elymon
