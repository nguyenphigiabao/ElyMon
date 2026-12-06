// Phase 4G Inferno Highlands: original synthesized sounds of Cindermaw and the Infernal Dragon (roars, lava, volcanic
// rock, fire breath, wing beats, meteors). Built once at startup; a CC0 file at assets/audio/sfx/boss/<name>.wav|ogg
// replaces any of them (docs/AUDIO_ASSET_MANIFEST.md).
#include "systems/BossAudio.h"
#include "systems/SfxSynth.h"

namespace elymon {

using namespace sfx;

namespace {

// A huge throat: saw growl with a sub an octave down, rasping breath, a crackle of fire in the chest.
Buffer FireVoice(Rng& rng, float length, float f0, float f1, float rasp, float fire, float echo) {
    Buffer b = Make(length + 0.6f);
    Tone(b, 0.0f, length, f0, f1, 0.6f, {length * 0.12f, length * 0.45f, length * 0.3f}, Wave::Saw, 5.0f, 0.05f);
    Tone(b, 0.0f, length, f0 * 0.5f, f1 * 0.5f, 0.55f, {length * 0.18f, length * 0.45f, length * 0.35f}, Wave::Sine);
    Tone(b, 0.04f, length * 0.8f, f0 * 1.51f, f1 * 1.4f, 0.16f, {0.08f, length * 0.3f, length * 0.3f}, Wave::Square, 7.0f, 0.04f);
    Noise(b, rng, 0.0f, length, 0.45f * rasp, {length * 0.1f, length * 0.4f, length * 0.35f}, Filter::BandPass, 700.0f, 380.0f, 1.0f);
    if (fire > 0.0f) Crackle(b, rng, 0.0f, length + 0.3f, 70.0f * fire, 0.22f, 0.012f, 1800.0f, 900.0f);
    Tremolo(b, 0.0f, length, 27.0f, 0.3f * rasp);
    LowPass(b, 3000.0f);
    if (echo > 0.0f) Echo(b, 0.16f, 0.3f, echo);
    FadeOut(b, 0.35f);
    Normalize(b, 0.78f);
    return b;
}

// The ground splits and lava fountains: a boom, rock crunch, a gushing roar of fire.
Buffer LavaErupt(Rng& rng, float length, float size) {
    Buffer b = Make(length);
    Tone(b, 0.0f, 0.5f, 80.0f * (1.2f - 0.3f * size), 34.0f, 0.8f, {0.004f, 0.05f, 0.25f}, Wave::Sine);
    Crackle(b, rng, 0.0f, 0.35f, 120.0f, 0.4f, 0.015f, 900.0f, 600.0f);  // the crust breaking
    Noise(b, rng, 0.05f, length - 0.1f, 0.55f, {0.06f, 0.2f, length * 0.35f}, Filter::BandPass, 500.0f, 1500.0f, 0.7f);
    Bubbles(b, rng, 0.1f, length - 0.2f, 18.0f, 0.25f, 80.0f, 240.0f);
    Crackle(b, rng, 0.15f, length - 0.2f, 60.0f, 0.18f, 0.01f, 2400.0f, 1200.0f);  // fire crackle
    LowPass(b, 5000.0f);
    Echo(b, 0.12f, 0.25f, 0.2f);
    FadeOut(b, 0.3f);
    Normalize(b, 0.74f);
    return b;
}

// Volcanic rock cracking: a sharp split and tumbling chips.
Buffer RockCrack(Rng& rng) {
    Buffer b = Make(0.6f);
    Noise(b, rng, 0.0f, 0.06f, 0.8f, {0.001f, 0.01f, 0.03f}, Filter::HighPass, 1500.0f, 900.0f, 0.9f);
    Tone(b, 0.0f, 0.25f, 120.0f, 55.0f, 0.55f, {0.002f, 0.02f, 0.09f}, Wave::Sine);
    Crackle(b, rng, 0.03f, 0.45f, 50.0f, 0.4f, 0.02f, 1100.0f, 700.0f);
    FadeOut(b, 0.12f);
    Normalize(b, 0.66f);
    return b;
}

// A glowing coal: a spit, a whistling arc is left to the eye; this is the landing: thud, crumble, sizzle.
Buffer CoalLand(Rng& rng) {
    Buffer b = Make(0.55f);
    Tone(b, 0.0f, 0.18f, 160.0f, 70.0f, 0.45f, {0.002f, 0.02f, 0.06f}, Wave::Sine);
    Crackle(b, rng, 0.0f, 0.3f, 80.0f, 0.4f, 0.012f, 1600.0f, 900.0f);
    Noise(b, rng, 0.05f, 0.45f, 0.3f, {0.02f, 0.05f, 0.2f}, Filter::HighPass, 4000.0f, 6000.0f, 0.7f);
    FadeOut(b, 0.1f);
    Normalize(b, 0.55f);
    return b;
}

Buffer CoalSpit(Rng& rng) {
    Buffer b = Make(0.7f);
    Noise(b, rng, 0.0f, 0.3f, 0.6f, {0.01f, 0.05f, 0.12f}, Filter::BandPass, 900.0f, 2400.0f, 1.0f);
    Tone(b, 0.0f, 0.3f, 200.0f, 90.0f, 0.4f, {0.004f, 0.04f, 0.1f}, Wave::Saw, 10.0f, 0.05f);
    Crackle(b, rng, 0.05f, 0.6f, 90.0f, 0.3f, 0.01f, 2200.0f, 1200.0f);
    LowPass(b, 5000.0f);
    FadeOut(b, 0.15f);
    Normalize(b, 0.6f);
    return b;
}

// Claws gouging stone; heavy feet starting a run.
Buffer MagmaCharge(Rng& rng) {
    const float length = 1.1f;
    Buffer b = Make(length);
    float at = 0.0f;
    for (int i = 0; i < 6; ++i) {
        Tone(b, at, 0.16f, 95.0f, 40.0f, 0.65f, {0.002f, 0.02f, 0.07f}, Wave::Sine);
        Crackle(b, rng, at, 0.1f, 160.0f, 0.3f, 0.01f, 1300.0f, 600.0f);
        at += 0.17f - 0.014f * static_cast<float>(i);
    }
    Noise(b, rng, 0.0f, length, 0.3f, {0.3f, 0.3f, 0.3f}, Filter::LowPass, 300.0f, 1200.0f, 0.8f);  // the rush of heat
    FadeOut(b, 0.15f);
    Normalize(b, 0.7f);
    return b;
}

// Steam venting off overheated rock.
Buffer Sizzle(Rng& rng) {
    const float length = 1.4f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, length, 0.6f, {0.05f, 0.5f, 0.5f}, Filter::HighPass, 3500.0f, 2000.0f, 0.8f);
    Crackle(b, rng, 0.0f, length, 120.0f, 0.2f, 0.006f, 5000.0f, 2000.0f);
    Bubbles(b, rng, 0.1f, 0.8f, 10.0f, 0.15f, 120.0f, 300.0f);
    FadeOut(b, 0.4f);
    Normalize(b, 0.55f);
    return b;
}

// A ring of heat rolling out: a deep whoomp and the air roaring past.
Buffer HeatWave(Rng& rng) {
    const float length = 1.0f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 0.5f, 70.0f, 36.0f, 0.75f, {0.01f, 0.06f, 0.25f}, Wave::Sine);
    Noise(b, rng, 0.0f, length - 0.1f, 0.6f, {0.03f, 0.15f, 0.35f}, Filter::BandPass, 300.0f, 1600.0f, 0.6f);
    Crackle(b, rng, 0.05f, 0.7f, 70.0f, 0.2f, 0.012f, 2000.0f, 900.0f);
    LowPass(b, 4500.0f);
    FadeOut(b, 0.2f);
    Normalize(b, 0.7f);
    return b;
}

// A sharp bite: jaws of rock clashing, fire puffing out.
Buffer CinderBite(Rng& rng) {
    Buffer b = Make(0.5f);
    Noise(b, rng, 0.0f, 0.05f, 0.7f, {0.001f, 0.01f, 0.03f}, Filter::BandPass, 1800.0f, 1200.0f, 1.4f);
    Tone(b, 0.0f, 0.2f, 150.0f, 70.0f, 0.55f, {0.002f, 0.02f, 0.08f}, Wave::Square);
    Noise(b, rng, 0.04f, 0.4f, 0.4f, {0.02f, 0.06f, 0.15f}, Filter::BandPass, 800.0f, 2000.0f, 0.7f);
    FadeOut(b, 0.1f);
    Normalize(b, 0.65f);
    return b;
}

// One huge leathery wing beat: a push of air and the membrane snapping taut.
Buffer WingFlap(Rng& rng) {
    const float length = 0.9f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, 0.5f, 0.75f, {0.12f, 0.06f, 0.18f}, Filter::LowPass, 250.0f, 900.0f, 0.7f);
    Tone(b, 0.12f, 0.35f, 60.0f, 38.0f, 0.6f, {0.01f, 0.05f, 0.15f}, Wave::Sine);
    Noise(b, rng, 0.14f, 0.12f, 0.3f, {0.002f, 0.02f, 0.05f}, Filter::BandPass, 600.0f, 400.0f, 1.2f);  // the snap
    Crackle(b, rng, 0.2f, 0.6f, 40.0f, 0.15f, 0.01f, 2000.0f, 900.0f);  // embers shaken off
    FadeOut(b, 0.2f);
    Normalize(b, 0.72f);
    return b;
}

// The Infernal Breath: a roaring jet of flame (long, swells, rumbles, crackles), then a tail-off.
Buffer FireBreathSound(Rng& rng) {
    const float length = 2.2f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, length - 0.2f, 0.8f, {0.15f, 1.4f, 0.4f}, Filter::BandPass, 600.0f, 900.0f, 0.5f);
    Noise(b, rng, 0.0f, length - 0.2f, 0.35f, {0.2f, 1.4f, 0.4f}, Filter::HighPass, 3000.0f, 2500.0f, 0.6f);
    Tone(b, 0.0f, length - 0.3f, 55.0f, 48.0f, 0.5f, {0.2f, 1.3f, 0.4f}, Wave::Saw, 3.0f, 0.04f);
    Crackle(b, rng, 0.1f, length - 0.3f, 110.0f, 0.3f, 0.01f, 1800.0f, 1200.0f);
    Tremolo(b, 0.0f, length, 13.0f, 0.18f);
    LowPass(b, 6000.0f);
    FadeOut(b, 0.4f);
    Normalize(b, 0.8f);
    return b;
}

// A meteor falling: a whistle dropping in pitch with a growing rush.
Buffer MeteorFall(Rng& rng) {
    const float length = 1.0f;
    Buffer b = Make(length);
    Tone(b, 0.0f, length - 0.1f, 1400.0f, 380.0f, 0.22f, {0.3f, 0.4f, 0.2f}, Wave::Sine, 6.0f, 0.01f);
    Noise(b, rng, 0.0f, length - 0.05f, 0.5f, {0.6f, 0.2f, 0.1f}, Filter::BandPass, 2500.0f, 600.0f, 0.9f);
    FadeOut(b, 0.08f);
    Normalize(b, 0.55f);
    return b;
}

// A meteor strikes: a deep boom, a crack of splitting rock, fire roaring up and debris raining down.
Buffer MeteorImpact(Rng& rng) {
    const float length = 1.5f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 0.8f, 70.0f, 26.0f, 0.95f, {0.002f, 0.06f, 0.4f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.12f, 0.9f, {0.001f, 0.02f, 0.06f}, Filter::LowPass, 2500.0f, 800.0f, 0.7f);
    Crackle(b, rng, 0.02f, 0.9f, 70.0f, 0.4f, 0.02f, 900.0f, 600.0f);
    Noise(b, rng, 0.05f, 1.2f, 0.45f, {0.05f, 0.2f, 0.5f}, Filter::BandPass, 700.0f, 300.0f, 0.6f);
    Crackle(b, rng, 0.1f, 1.2f, 50.0f, 0.18f, 0.01f, 2400.0f, 1200.0f);
    LowPass(b, 5000.0f);
    Echo(b, 0.18f, 0.3f, 0.25f);
    FadeOut(b, 0.35f);
    Normalize(b, 0.85f);
    return b;
}

// Tail sweep: a huge whoosh and stone spikes raking the ground.
Buffer TailSweep(Rng& rng) {
    const float length = 0.9f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, 0.55f, 0.7f, {0.18f, 0.05f, 0.2f}, Filter::BandPass, 300.0f, 1400.0f, 0.9f);
    Tone(b, 0.25f, 0.4f, 90.0f, 40.0f, 0.6f, {0.004f, 0.04f, 0.18f}, Wave::Sine);
    Crackle(b, rng, 0.25f, 0.5f, 90.0f, 0.35f, 0.02f, 1000.0f, 700.0f);
    FadeOut(b, 0.15f);
    Normalize(b, 0.72f);
    return b;
}

// Dragon claws: a heavy swipe and stone gouged.
Buffer DragonClaw(Rng& rng) {
    Buffer b = Make(0.65f);
    Noise(b, rng, 0.0f, 0.25f, 0.6f, {0.06f, 0.04f, 0.1f}, Filter::BandPass, 600.0f, 2600.0f, 1.0f);
    Tone(b, 0.12f, 0.35f, 110.0f, 44.0f, 0.75f, {0.003f, 0.03f, 0.15f}, Wave::Sine);
    Crackle(b, rng, 0.12f, 0.35f, 110.0f, 0.4f, 0.015f, 1300.0f, 700.0f);
    FadeOut(b, 0.12f);
    Normalize(b, 0.72f);
    return b;
}

// Lava Dominion: the arena rumbles, splits, and lava wells up everywhere at once.
Buffer Dominion(Rng& rng) {
    const float length = 2.4f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 1.4f, 42.0f, 30.0f, 0.75f, {0.4f, 0.6f, 0.4f}, Wave::Saw, 2.0f, 0.05f);
    Noise(b, rng, 0.0f, length - 0.2f, 0.5f, {0.6f, 0.8f, 0.6f}, Filter::LowPass, 200.0f, 1200.0f, 0.7f);
    Crackle(b, rng, 0.6f, 1.2f, 90.0f, 0.35f, 0.02f, 900.0f, 600.0f);
    Bubbles(b, rng, 0.8f, 1.5f, 22.0f, 0.3f, 60.0f, 200.0f);
    LowPass(b, 4000.0f);
    Echo(b, 0.2f, 0.3f, 0.25f);
    FadeOut(b, 0.5f);
    Normalize(b, 0.8f);
    return b;
}

// The core laid bare: a deep throb and a bright ringing hum.
Buffer CorePulse(Rng& rng) {
    const float length = 1.3f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 0.5f, 60.0f, 45.0f, 0.7f, {0.01f, 0.1f, 0.25f}, Wave::Sine);
    Tone(b, 0.05f, 1.1f, 520.0f, 500.0f, 0.22f, {0.05f, 0.3f, 0.5f}, Wave::Triangle, 5.0f, 0.02f);
    Tone(b, 0.05f, 1.1f, 780.0f, 760.0f, 0.1f, {0.05f, 0.3f, 0.5f}, Wave::Sine, 5.0f, 0.02f);
    Crackle(b, rng, 0.0f, 1.0f, 60.0f, 0.2f, 0.01f, 2200.0f, 1000.0f);
    FadeOut(b, 0.3f);
    Normalize(b, 0.68f);
    return b;
}

// The Inferno Heart is accepted: a heartbeat in the earth, rising rumble, an eruption.
Buffer InfernoAwaken(Rng& rng) {
    const float length = 3.2f;
    Buffer b = Make(length);
    for (int i = 0; i < 4; ++i) {  // heartbeats, quickening
        const float at = 0.1f + 0.62f * static_cast<float>(i) - 0.06f * static_cast<float>(i * i);
        Tone(b, at, 0.18f, 62.0f, 40.0f, 0.75f, {0.005f, 0.03f, 0.1f}, Wave::Sine);
        Tone(b, at + 0.18f, 0.16f, 58.0f, 38.0f, 0.55f, {0.005f, 0.03f, 0.08f}, Wave::Sine);
    }
    Noise(b, rng, 0.4f, 2.4f, 0.5f, {1.2f, 0.6f, 0.5f}, Filter::LowPass, 150.0f, 900.0f, 0.7f);
    Crackle(b, rng, 2.0f, 1.0f, 100.0f, 0.4f, 0.02f, 900.0f, 600.0f);
    Bubbles(b, rng, 2.0f, 1.0f, 26.0f, 0.3f, 70.0f, 220.0f);
    LowPass(b, 4000.0f);
    Echo(b, 0.24f, 0.35f, 0.3f);
    FadeOut(b, 0.5f);
    Normalize(b, 0.78f);
    return b;
}

// Burn catching on the player: a soft whoomph and crackle.
Buffer BurnHit(Rng& rng) {
    Buffer b = Make(0.5f);
    Noise(b, rng, 0.0f, 0.35f, 0.5f, {0.02f, 0.05f, 0.15f}, Filter::BandPass, 500.0f, 1500.0f, 0.8f);
    Crackle(b, rng, 0.02f, 0.4f, 90.0f, 0.3f, 0.008f, 2200.0f, 1000.0f);
    FadeOut(b, 0.1f);
    Normalize(b, 0.48f);
    return b;
}

}  // namespace

std::vector<SkillSoundRecipe> InfernoBossRecipes() {
    return {
        {"boss/cinder_roar", [](Rng& r, int) { return FireVoice(r, 1.4f, 118.0f, 78.0f, 1.0f, 0.6f, 0.22f); }, 1},
        {"boss/cinder_growl", [](Rng& r, int) { return FireVoice(r, 0.6f, 130.0f, 100.0f, 0.8f, 0.4f, 0.0f); }, 2},
        {"boss/cinder_hurt", [](Rng& r, int) { return FireVoice(r, 0.45f, 190.0f, 120.0f, 0.9f, 0.2f, 0.0f); }, 2},
        {"boss/cinder_die", [](Rng& r, int) { return FireVoice(r, 2.0f, 120.0f, 50.0f, 1.0f, 1.0f, 0.3f); }, 1},
        {"boss/cinder_bite", [](Rng& r, int) { return CinderBite(r); }, 2},
        {"boss/coal_spit", [](Rng& r, int) { return CoalSpit(r); }, 2},
        {"boss/coal_land", [](Rng& r, int) { return CoalLand(r); }, 3},
        {"boss/magma_charge", [](Rng& r, int) { return MagmaCharge(r); }, 1},
        {"boss/lava_erupt", [](Rng& r, int) { return LavaErupt(r, 1.3f, 0.6f); }, 2},
        {"boss/rock_crack", [](Rng& r, int) { return RockCrack(r); }, 3},
        {"boss/sizzle", [](Rng& r, int) { return Sizzle(r); }, 1},
        {"boss/heat_wave", [](Rng& r, int) { return HeatWave(r); }, 2},
        {"boss/infernal_roar", [](Rng& r, int) { return FireVoice(r, 2.6f, 62.0f, 44.0f, 1.0f, 1.0f, 0.32f); }, 1},
        {"boss/infernal_growl", [](Rng& r, int) { return FireVoice(r, 1.0f, 74.0f, 60.0f, 0.8f, 0.6f, 0.15f); }, 2},
        {"boss/infernal_hurt", [](Rng& r, int) { return FireVoice(r, 0.6f, 120.0f, 76.0f, 0.9f, 0.3f, 0.0f); }, 2},
        {"boss/infernal_die", [](Rng& r, int) { return FireVoice(r, 3.6f, 70.0f, 26.0f, 1.0f, 1.2f, 0.35f); }, 1},
        {"boss/wing_flap", [](Rng& r, int) { return WingFlap(r); }, 2},
        {"boss/fire_breath", [](Rng& r, int) { return FireBreathSound(r); }, 1},
        {"boss/meteor_fall", [](Rng& r, int) { return MeteorFall(r); }, 2},
        {"boss/meteor_impact", [](Rng& r, int) { return MeteorImpact(r); }, 3},
        {"boss/tail_sweep", [](Rng& r, int) { return TailSweep(r); }, 1},
        {"boss/dragon_claw", [](Rng& r, int) { return DragonClaw(r); }, 2},
        {"boss/lava_dominion", [](Rng& r, int) { return Dominion(r); }, 1},
        {"boss/core_pulse", [](Rng& r, int) { return CorePulse(r); }, 1},
        {"boss/inferno_awaken", [](Rng& r, int) { return InfernoAwaken(r); }, 1},
        {"boss/burn_hit", [](Rng& r, int) { return BurnHit(r); }, 2},
    };
}

}  // namespace elymon
