// Weapon Expansion (2026-12-15): original synthesized sounds of the seven Shop weapons - each its own swing / shot,
// charged attack, hit and blast. Steel whooshes and clangs for the blades, a heavy stone-and-brass boom for the
// Warhammer, a string thwack and ratchet for the Heavy Crossbow, shimmering magic for the Arcane Staff and glass for
// the Crystal Launcher. Heavy layers come from SfxHeavy so laptop speakers carry the weight. A file at
// assets/audio/sfx/weapon/<name>.wav replaces any of them. Not checked by ear.
#include "systems/BossAudio.h"
#include "systems/SfxHeavy.h"
#include "systems/SfxSynth.h"

namespace elymon {

using namespace sfx;

namespace {

Buffer Done(Buffer b, float peak, float fade = 0.12f) {
    LowPass(b, 5200.0f);
    FadeOut(b, fade);
    Normalize(b, peak);
    return b;
}

// Air cut by a moving blade / haft: a band of noise sweeping up then down.
void Whoosh(Buffer& b, Rng& rng, float start, float length, float f0, float f1, float volume, float q = 1.2f) {
    Noise(b, rng, start, length, volume, {length * 0.35f, 0.0f, length * 0.3f}, Filter::BandPass, f0, f1, q);
}

// Struck steel: a few inharmonic partials ringing out.
void Ring(Buffer& b, Rng& rng, float start, float f0, float volume, float length) {
    static constexpr float kRatio[4] = {1.0f, 2.76f, 5.40f, 8.93f};
    for (int i = 0; i < 4; ++i) {
        const float f = f0 * kRatio[i] * rng.Range(0.99f, 1.01f);
        Tone(b, start, length, f, f * 0.995f, volume / (1.0f + 0.9f * static_cast<float>(i)), {0.002f, 0.0f, length * (0.4f - 0.07f * i)});
    }
}

void Glass(Buffer& b, Rng& rng, float start, float volume, int count, float spread) {
    for (int i = 0; i < count; ++i) {
        const float f = rng.Range(1400.0f, 3200.0f);
        const float at = start + rng.Range(0.0f, spread);
        Tone(b, at, 0.35f, f, f, volume, {0.001f, 0.0f, 0.12f});
        Tone(b, at, 0.25f, f * 2.32f, f * 2.32f, volume * 0.4f, {0.001f, 0.0f, 0.08f});
    }
}

void Shimmer(Buffer& b, Rng& rng, float start, float length, float volume, float lo, float hi) {
    for (int i = 0; i < 7; ++i) {
        const float f = rng.Range(lo, hi);
        Tone(b, start + rng.Range(0.0f, length * 0.7f), length * 0.5f, f, f * 1.02f, volume, {0.01f, 0.0f, length * 0.2f}, Wave::Sine, 6.0f, 0.01f);
    }
}

// --- Greatsword ---------------------------------------------------------------------------------------------------
Buffer GreatswordSwing(Rng& r, bool charged) {
    Buffer b = Make(charged ? 0.9f : 0.6f);
    Whoosh(b, r, 0.0f, charged ? 0.55f : 0.38f, 260.0f, 1300.0f, 0.8f, 1.0f);
    Whoosh(b, r, 0.05f, 0.3f, 900.0f, 2600.0f, 0.3f, 1.4f);
    if (charged) {
        heavy::Thump(b, 0.12f, 0.45f, 140.0f, 90.0f, 0.18f);
        Ring(b, r, 0.08f, 420.0f, 0.18f, 0.7f);
    }
    return Done(b, 0.72f);
}

Buffer GreatswordHit(Rng& r) {
    Buffer b = Make(0.7f);
    heavy::Boom(b, r, 0.0f, 0.6f, 0.45f, 1.3f, 0.35f);
    Ring(b, r, 0.0f, r.Range(480.0f, 560.0f), 0.32f, 0.45f);
    Noise(b, r, 0.0f, 0.06f, 0.5f, {0.001f, 0.0f, 0.03f}, Filter::HighPass, 2500.0f, 1800.0f, 0.8f);
    return Done(b, 0.75f);
}

Buffer SwordWave(Rng& r) {
    Buffer b = Make(1.0f);
    Whoosh(b, r, 0.0f, 0.8f, 400.0f, 2200.0f, 0.7f, 2.0f);
    Tone(b, 0.0f, 0.7f, 900.0f, 300.0f, 0.2f, {0.02f, 0.1f, 0.3f}, Wave::Triangle);
    Shimmer(b, r, 0.05f, 0.6f, 0.08f, 1600.0f, 3000.0f);
    return Done(b, 0.7f, 0.25f);
}

// --- Dual Daggers ---------------------------------------------------------------------------------------------------
Buffer DaggerSwing(Rng& r, bool charged) {
    Buffer b = Make(charged ? 0.8f : 0.35f);
    const int n = charged ? 6 : 2;
    for (int i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) * (charged ? 0.08f : 0.085f);
        Whoosh(b, r, t, 0.12f, 1400.0f, 4200.0f, 0.6f, 1.6f);
    }
    if (charged) Whoosh(b, r, 0.0f, 0.5f, 600.0f, 1800.0f, 0.35f, 0.9f);
    return Done(b, 0.65f);
}

Buffer DaggerHit(Rng& r) {
    Buffer b = Make(0.3f);
    Noise(b, r, 0.0f, 0.07f, 0.7f, {0.001f, 0.0f, 0.03f}, Filter::HighPass, 3200.0f, 2400.0f, 1.0f);
    Tone(b, 0.0f, 0.12f, 900.0f, 500.0f, 0.25f, {0.001f, 0.0f, 0.04f}, Wave::Triangle);
    Ring(b, r, 0.0f, r.Range(1100.0f, 1400.0f), 0.12f, 0.2f);
    return Done(b, 0.6f);
}

// --- Warhammer --------------------------------------------------------------------------------------------------------
Buffer HammerSwing(Rng& r, bool charged) {
    Buffer b = Make(charged ? 1.0f : 0.7f);
    if (charged) Noise(b, r, 0.0f, 0.45f, 0.35f, {0.3f, 0.0f, 0.1f}, Filter::BandPass, 120.0f, 500.0f, 1.2f);  // the heave
    Whoosh(b, r, charged ? 0.35f : 0.18f, 0.4f, 180.0f, 700.0f, 0.8f, 0.9f);
    return Done(b, 0.6f);
}

Buffer HammerSlam(Rng& r, bool quake) {
    Buffer b = Make(quake ? 2.4f : 1.3f);
    heavy::Boom(b, r, 0.0f, 1.0f, quake ? 1.0f : 0.7f, 0.9f, 0.4f);
    heavy::Rocks(b, r, 0.04f, quake ? 1.4f : 0.7f, quake ? 26.0f : 14.0f, 0.4f);
    Ring(b, r, 0.0f, 220.0f, 0.18f, 0.5f);  // the brass head ringing
    if (quake) heavy::Rumble(b, r, 0.1f, 1.8f, 0.55f, 60.0f, 300.0f, 0.35f, true);
    return heavy::Finish(b, 0.8f, 0.3f, 1.6f);
}

Buffer HammerHit(Rng& r) {
    Buffer b = Make(0.5f);
    heavy::Thump(b, 0.0f, 0.8f, 150.0f, 80.0f, 0.12f);
    Noise(b, r, 0.0f, 0.1f, 0.4f, {0.001f, 0.0f, 0.05f}, Filter::LowPass, 1600.0f, 500.0f, 0.8f);
    return heavy::Finish(b, 0.72f, 0.1f, 1.3f);
}

// --- Spear -------------------------------------------------------------------------------------------------------------
Buffer SpearThrust(Rng& r, bool charged) {
    Buffer b = Make(charged ? 0.8f : 0.4f);
    Whoosh(b, r, 0.0f, charged ? 0.5f : 0.2f, 700.0f, 2800.0f, 0.75f, 1.8f);
    if (charged) {
        Noise(b, r, 0.0f, 0.6f, 0.3f, {0.05f, 0.2f, 0.2f}, Filter::BandPass, 300.0f, 900.0f, 0.8f);  // the run
        Ring(b, r, 0.05f, 760.0f, 0.12f, 0.4f);
    }
    return Done(b, 0.66f);
}

Buffer SpearHit(Rng& r) {
    Buffer b = Make(0.35f);
    Noise(b, r, 0.0f, 0.05f, 0.6f, {0.001f, 0.0f, 0.02f}, Filter::BandPass, 2600.0f, 1600.0f, 1.5f);
    heavy::Thump(b, 0.01f, 0.4f, 200.0f, 120.0f, 0.06f);
    Ring(b, r, 0.0f, 980.0f, 0.1f, 0.2f);
    return Done(b, 0.62f);
}

// --- Heavy Crossbow ---------------------------------------------------------------------------------------------------
Buffer CrossbowShot(Rng& r, bool charged) {
    Buffer b = Make(charged ? 0.9f : 0.6f);
    Noise(b, r, 0.0f, 0.05f, 0.8f, {0.001f, 0.0f, 0.02f}, Filter::BandPass, 1800.0f, 900.0f, 1.0f);  // the latch
    Tone(b, 0.0f, 0.35f, 150.0f, 95.0f, 0.6f, {0.001f, 0.0f, 0.1f}, Wave::Triangle);                  // the stock kick
    Tone(b, 0.005f, 0.4f, 330.0f, 320.0f, 0.3f, {0.001f, 0.0f, 0.12f}, Wave::Saw);                    // string twang
    Whoosh(b, r, 0.02f, 0.25f, 1200.0f, 3800.0f, 0.4f, 1.6f);
    if (charged) heavy::Boom(b, r, 0.0f, 0.5f, 0.45f, 1.4f, 0.3f);
    return Done(b, 0.72f);
}

Buffer CrossbowHit(Rng& r) {
    Buffer b = Make(0.45f);
    heavy::Thump(b, 0.0f, 0.7f, 170.0f, 110.0f, 0.08f);
    Noise(b, r, 0.0f, 0.06f, 0.5f, {0.001f, 0.0f, 0.03f}, Filter::BandPass, 1400.0f, 900.0f, 1.2f);
    return Done(b, 0.68f);
}

Buffer CrossbowReload(Rng& r) {
    Buffer b = Make(0.7f);
    Crackle(b, r, 0.0f, 0.55f, 22.0f, 0.5f, 0.012f, 1800.0f, 0.3f);   // the ratchet
    Noise(b, r, 0.0f, 0.55f, 0.15f, {0.05f, 0.3f, 0.1f}, Filter::BandPass, 500.0f, 800.0f, 2.5f);  // wood creak
    Noise(b, r, 0.56f, 0.05f, 0.6f, {0.001f, 0.0f, 0.02f}, Filter::BandPass, 2200.0f, 1500.0f, 1.0f);  // click into place
    return Done(b, 0.5f);
}

// --- Arcane Staff ----------------------------------------------------------------------------------------------------
Buffer StaffShot(Rng& r, bool charged) {
    Buffer b = Make(charged ? 1.0f : 0.6f);
    Tone(b, 0.0f, charged ? 0.6f : 0.35f, 380.0f, 820.0f, 0.4f, {0.01f, 0.05f, 0.15f}, Wave::Triangle, 7.0f, 0.02f);
    Whoosh(b, r, 0.0f, 0.3f, 600.0f, 2000.0f, 0.35f, 1.0f);
    Shimmer(b, r, 0.0f, charged ? 0.8f : 0.45f, 0.1f, 1200.0f, 2600.0f);
    if (charged) heavy::Thump(b, 0.0f, 0.4f, 120.0f, 80.0f, 0.2f);
    return Done(b, 0.66f, 0.2f);
}

Buffer StaffBoom(Rng& r, bool big) {
    Buffer b = Make(big ? 1.6f : 0.9f);
    heavy::Boom(b, r, 0.0f, 0.75f, big ? 0.8f : 0.5f, 1.3f, 0.25f);
    Tone(b, 0.0f, big ? 0.9f : 0.5f, 1200.0f, 260.0f, 0.3f, {0.005f, 0.0f, 0.25f}, Wave::Sine);
    Shimmer(b, r, 0.02f, big ? 1.2f : 0.7f, 0.12f, 900.0f, 2400.0f);
    if (big) Echo(b, 0.11f, 0.3f, 0.25f);
    return heavy::Finish(b, 0.78f, 0.25f, 1.2f);
}

Buffer StaffHit(Rng& r) {
    Buffer b = Make(0.35f);
    Shimmer(b, r, 0.0f, 0.3f, 0.2f, 1400.0f, 2800.0f);
    Noise(b, r, 0.0f, 0.05f, 0.3f, {0.001f, 0.0f, 0.02f}, Filter::HighPass, 3000.0f, 3000.0f, 0.8f);
    return Done(b, 0.55f);
}

// --- Crystal Launcher -------------------------------------------------------------------------------------------------
Buffer CrystalShot(Rng& r, bool charged) {
    Buffer b = Make(charged ? 1.0f : 0.7f);
    heavy::Thump(b, 0.0f, 0.8f, charged ? 110.0f : 140.0f, 70.0f, charged ? 0.22f : 0.15f);
    Noise(b, r, 0.0f, 0.25f, 0.45f, {0.005f, 0.0f, 0.1f}, Filter::BandPass, 800.0f, 300.0f, 0.8f);
    Glass(b, r, 0.02f, 0.1f, charged ? 6 : 3, 0.2f);
    return heavy::Finish(b, 0.76f, 0.2f, 1.3f);
}

Buffer CrystalBoom(Rng& r, bool big) {
    Buffer b = Make(big ? 2.0f : 1.3f);
    heavy::Boom(b, r, 0.0f, 1.0f, big ? 1.0f : 0.7f, 1.1f, 0.4f);
    Crackle(b, r, 0.0f, big ? 0.7f : 0.45f, 90.0f, 0.35f, 0.008f, 4000.0f, 0.5f);  // crystal shattering
    Glass(b, r, 0.02f, 0.12f, big ? 14 : 8, big ? 0.9f : 0.5f);
    heavy::Rocks(b, r, 0.05f, big ? 0.9f : 0.5f, 16.0f, 0.2f);
    return heavy::Finish(b, 0.8f, 0.3f, 1.4f);
}

Buffer CrystalHit(Rng& r) {
    Buffer b = Make(0.35f);
    Glass(b, r, 0.0f, 0.25f, 3, 0.05f);
    Noise(b, r, 0.0f, 0.04f, 0.4f, {0.001f, 0.0f, 0.02f}, Filter::HighPass, 3500.0f, 3500.0f, 0.8f);
    return Done(b, 0.55f);
}

// One crystal spark of the cluster going off (2026-12-21): a short firework pop, then a crackle of glass.
Buffer CrystalPop(Rng& r) {
    Buffer b = Make(0.75f);
    heavy::Thump(b, 0.0f, 0.45f, r.Range(150.0f, 210.0f), 90.0f, 0.08f);
    Noise(b, r, 0.0f, 0.05f, 0.7f, {0.001f, 0.0f, 0.03f}, Filter::HighPass, 1800.0f, 1800.0f, 0.8f);  // the crack
    Crackle(b, r, 0.06f, 0.5f, 70.0f, 0.3f, 0.006f, 5200.0f, 0.4f);                                // the glitter after
    Glass(b, r, 0.02f, 0.08f, 4, 0.35f);
    return heavy::Finish(b, 0.62f, 0.2f, 1.2f);
}

// --- Starfall Glaive (2026-12-22) ----------------------------------------------------------------------------------------
// Sharp air and a singing edge for the sweeps; crystal bells for the energy; the Nova gathers, then opens like thunder
// under glass.
void Bell(Buffer& b, float start, float f, float volume, float length) {
    Tone(b, start, length, f, f, volume, {0.003f, 0.0f, length * 0.35f});
    Tone(b, start, length * 0.7f, f * 2.0f, f * 2.0f, volume * 0.35f, {0.002f, 0.0f, length * 0.2f});
    Tone(b, start, length * 0.4f, f * 3.01f, f * 3.0f, volume * 0.18f, {0.001f, 0.0f, length * 0.1f});
}

Buffer GlaiveSwing(Rng& r) {
    Buffer b = Make(0.6f);
    Whoosh(b, r, 0.06f, 0.26f, 700.0f, 3600.0f, 0.8f, 1.5f);   // the edge
    Whoosh(b, r, 0.02f, 0.36f, 260.0f, 900.0f, 0.4f, 0.9f);    // the haft's weight behind it
    Tone(b, 0.1f, 0.4f, r.Range(1500.0f, 1650.0f), 1250.0f, 0.1f, {0.02f, 0.0f, 0.15f});
    return Done(b, 0.68f);
}

Buffer GlaiveHit(Rng& r) {
    Buffer b = Make(0.6f);
    heavy::Thump(b, 0.0f, 0.6f, 190.0f, 105.0f, 0.09f);
    Noise(b, r, 0.0f, 0.05f, 0.55f, {0.001f, 0.0f, 0.025f}, Filter::HighPass, 2600.0f, 2000.0f, 0.8f);
    Ring(b, r, 0.0f, r.Range(820.0f, 940.0f), 0.16f, 0.3f);
    Glass(b, r, 0.01f, 0.09f, 3, 0.07f);
    return Done(b, 0.74f);
}

Buffer GlaiveResonance(Rng& r) {  // full: a rising chord of crystal bells
    Buffer b = Make(1.3f);
    static constexpr float kNotes[4] = {587.0f, 880.0f, 1175.0f, 1760.0f};
    for (int i = 0; i < 4; ++i) Bell(b, 0.07f * static_cast<float>(i), kNotes[i], 0.32f, 0.95f);
    Shimmer(b, r, 0.15f, 0.8f, 0.05f, 1800.0f, 3200.0f);
    return Done(b, 0.62f, 0.3f);
}

Buffer GlaiveWave(Rng& r) {
    Buffer b = Make(1.1f);
    heavy::Thump(b, 0.0f, 0.55f, 150.0f, 85.0f, 0.16f);
    Whoosh(b, r, 0.0f, 0.75f, 2600.0f, 500.0f, 0.65f, 1.4f);   // rushing away
    Bell(b, 0.0f, 880.0f, 0.2f, 0.8f);
    Bell(b, 0.03f, 1320.0f, 0.13f, 0.7f);
    Glass(b, r, 0.04f, 0.05f, 6, 0.4f);
    return Done(b, 0.74f, 0.3f);
}

Buffer NovaGather(Rng& r) {  // 0.74 s until the burst: energy drawn in, three turns of the glaive ever faster
    Buffer b = Make(0.95f);
    Tone(b, 0.0f, 0.74f, 180.0f, 660.0f, 0.3f, {0.25f, 0.4f, 0.06f}, Wave::Triangle, 7.0f, 0.02f);
    Noise(b, r, 0.0f, 0.74f, 0.25f, {0.4f, 0.28f, 0.05f}, Filter::BandPass, 300.0f, 2600.0f, 1.2f);
    Whoosh(b, r, 0.2f, 0.28f, 400.0f, 1500.0f, 0.5f, 1.2f);
    Whoosh(b, r, 0.42f, 0.2f, 500.0f, 2200.0f, 0.6f, 1.3f);
    Whoosh(b, r, 0.57f, 0.16f, 700.0f, 3000.0f, 0.7f, 1.4f);
    for (int i = 0; i < 5; ++i) Bell(b, 0.08f + 0.13f * static_cast<float>(i), 587.0f * (1.0f + 0.25f * static_cast<float>(i)), 0.1f, 0.4f);
    return Done(b, 0.6f, 0.15f);
}

Buffer NovaBurst(Rng& r) {
    Buffer b = Make(2.4f);
    heavy::Boom(b, r, 0.0f, 1.0f, 1.0f, 1.0f, 0.4f);
    heavy::Rumble(b, r, 0.08f, 1.4f, 0.35f, 70.0f, 320.0f, 0.3f, true);
    Crackle(b, r, 0.0f, 0.6f, 80.0f, 0.3f, 0.008f, 4200.0f, 0.5f);  // the crystals breaking out
    Glass(b, r, 0.03f, 0.1f, 12, 0.7f);
    Whoosh(b, r, 0.0f, 0.7f, 1800.0f, 300.0f, 0.4f, 0.9f);
    static constexpr float kNotes[4] = {294.0f, 587.0f, 880.0f, 1175.0f};
    for (int i = 0; i < 4; ++i) Bell(b, 0.02f * static_cast<float>(i), kNotes[i], 0.2f, 1.8f);
    return heavy::Finish(b, 0.82f, 0.5f, 1.4f);
}

// --- Charge -------------------------------------------------------------------------------------------------------------
Buffer Charge(Rng& r) {
    Buffer b = Make(0.7f);
    Tone(b, 0.0f, 0.6f, 220.0f, 520.0f, 0.35f, {0.2f, 0.2f, 0.2f}, Wave::Triangle, 5.0f, 0.02f);
    Noise(b, r, 0.0f, 0.6f, 0.15f, {0.3f, 0.1f, 0.2f}, Filter::BandPass, 400.0f, 1600.0f, 1.2f);
    return Done(b, 0.45f, 0.2f);
}

Buffer ChargeReady(Rng& r) {
    Buffer b = Make(0.6f);
    Ring(b, r, 0.0f, 880.0f, 0.3f, 0.5f);
    Tone(b, 0.0f, 0.4f, 1320.0f, 1320.0f, 0.15f, {0.002f, 0.0f, 0.15f});
    return Done(b, 0.55f);
}

}  // namespace

std::vector<SkillSoundRecipe> WeaponRecipes() {
    return {
        {"weapon/greatsword_swing", [](Rng& r, int) { return GreatswordSwing(r, false); }, 3},
        {"weapon/greatsword_charged", [](Rng& r, int) { return GreatswordSwing(r, true); }, 1},
        {"weapon/greatsword_hit", [](Rng& r, int) { return GreatswordHit(r); }, 3},
        {"weapon/greatsword_wave", [](Rng& r, int) { return SwordWave(r); }, 1},
        {"weapon/dagger_swing", [](Rng& r, int) { return DaggerSwing(r, false); }, 3},
        {"weapon/dagger_charged", [](Rng& r, int) { return DaggerSwing(r, true); }, 1},
        {"weapon/dagger_hit", [](Rng& r, int) { return DaggerHit(r); }, 4},
        {"weapon/hammer_swing", [](Rng& r, int) { return HammerSwing(r, false); }, 2},
        {"weapon/hammer_charged", [](Rng& r, int) { return HammerSwing(r, true); }, 1},
        {"weapon/hammer_slam", [](Rng& r, int) { return HammerSlam(r, false); }, 2},
        {"weapon/hammer_quake", [](Rng& r, int) { return HammerSlam(r, true); }, 1},
        {"weapon/hammer_hit", [](Rng& r, int) { return HammerHit(r); }, 3},
        {"weapon/spear_swing", [](Rng& r, int) { return SpearThrust(r, false); }, 3},
        {"weapon/spear_charged", [](Rng& r, int) { return SpearThrust(r, true); }, 1},
        {"weapon/spear_hit", [](Rng& r, int) { return SpearHit(r); }, 3},
        {"weapon/crossbow_shot", [](Rng& r, int) { return CrossbowShot(r, false); }, 2},
        {"weapon/crossbow_charged", [](Rng& r, int) { return CrossbowShot(r, true); }, 1},
        {"weapon/crossbow_hit", [](Rng& r, int) { return CrossbowHit(r); }, 3},
        {"weapon/crossbow_reload", [](Rng& r, int) { return CrossbowReload(r); }, 1},
        {"weapon/staff_shot", [](Rng& r, int) { return StaffShot(r, false); }, 2},
        {"weapon/staff_charged", [](Rng& r, int) { return StaffShot(r, true); }, 1},
        {"weapon/staff_boom", [](Rng& r, int) { return StaffBoom(r, false); }, 2},
        {"weapon/staff_boom_big", [](Rng& r, int) { return StaffBoom(r, true); }, 1},
        {"weapon/staff_hit", [](Rng& r, int) { return StaffHit(r); }, 3},
        {"weapon/crystal_shot", [](Rng& r, int) { return CrystalShot(r, false); }, 2},
        {"weapon/crystal_charged", [](Rng& r, int) { return CrystalShot(r, true); }, 1},
        {"weapon/crystal_boom", [](Rng& r, int) { return CrystalBoom(r, false); }, 2},
        {"weapon/crystal_boom_big", [](Rng& r, int) { return CrystalBoom(r, true); }, 1},
        {"weapon/crystal_hit", [](Rng& r, int) { return CrystalHit(r); }, 3},
        {"weapon/crystal_pop", [](Rng& r, int) { return CrystalPop(r); }, 4},
        {"weapon/glaive_swing", [](Rng& r, int) { return GlaiveSwing(r); }, 3},
        {"weapon/glaive_hit", [](Rng& r, int) { return GlaiveHit(r); }, 3},
        {"weapon/glaive_resonance", [](Rng& r, int) { return GlaiveResonance(r); }, 1},
        {"weapon/glaive_wave", [](Rng& r, int) { return GlaiveWave(r); }, 1},
        {"weapon/glaive_charged", [](Rng& r, int) { return NovaGather(r); }, 1},
        {"weapon/glaive_nova", [](Rng& r, int) { return NovaBurst(r); }, 1},
        {"weapon/charge", [](Rng& r, int) { return Charge(r); }, 1},
        {"weapon/charge_ready", [](Rng& r, int) { return ChargeReady(r); }, 1},
    };
}

}  // namespace elymon
