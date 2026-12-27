// Dynamic World Events: the four sounds of their own (2026-12-27). Everything else reuses the bank.
// Files in assets/audio/sfx/event/<name>.wav|ogg replace any recipe. Untested by ear.
#include <utility>

#include "systems/BossAudio.h"
#include "systems/SfxHeavy.h"

namespace elymon {

using namespace sfx;
namespace hv = sfx::heavy;

namespace {

// Something begins, far off: a low swell, then two soft horn notes a fifth apart.
Buffer Start(Rng& rng) {
    Buffer b = Make(2.4f);
    hv::Rumble(b, rng, 0.0f, 1.6f, 0.45f, 60.0f, 260.0f, 0.45f);
    const float notes[2] = {146.8f, 220.0f};
    for (int i = 0; i < 2; ++i) {
        const float t = 0.35f + 0.42f * static_cast<float>(i);
        Tone(b, t, 1.3f, notes[i], notes[i], 0.42f, {0.09f, 0.18f, 0.34f}, Wave::Triangle, 4.6f, 0.006f);
        Tone(b, t, 1.2f, notes[i] * 2.0f, notes[i] * 2.0f, 0.16f, {0.12f, 0.12f, 0.28f});
        Tone(b, t, 1.2f, notes[i] * 3.0f, notes[i] * 3.0f, 0.06f, {0.14f, 0.08f, 0.2f});
    }
    Echo(b, 0.17f, 0.3f, 0.22f);
    return hv::Finish(std::move(b), 0.8f, 0.4f, 1.2f);
}

// Done: the same two notes answered by the octave, warm, a breath of air over it.
Buffer Complete(Rng& rng) {
    Buffer b = Make(2.0f);
    const float notes[3] = {220.0f, 293.7f, 440.0f};
    for (int i = 0; i < 3; ++i) {
        const float t = 0.02f + 0.15f * static_cast<float>(i), tail = i == 2 ? 0.5f : 0.22f;
        Tone(b, t, 1.4f, notes[i], notes[i], 0.4f, {0.012f, 0.06f, tail}, Wave::Triangle);
        Tone(b, t, 1.2f, notes[i] * 2.0f, notes[i] * 2.0f, 0.14f, {0.012f, 0.04f, tail * 0.7f});
        hv::Thump(b, t, 0.22f, notes[i] * 0.5f, notes[i] * 0.45f, 0.09f);
    }
    Noise(b, rng, 0.3f, 0.9f, 0.10f, {0.15f, 0.1f, 0.25f}, Filter::BandPass, 1800.0f, 3000.0f, 0.6f);
    Echo(b, 0.13f, 0.28f, 0.2f);
    return hv::Finish(std::move(b), 0.8f, 0.35f, 1.15f);
}

// A burning stone coming down (0.85 s): the air torn open, louder and lower all the way, crackling.
Buffer MeteorFall(Rng& rng) {
    Buffer b = Make(1.0f);
    Noise(b, rng, 0.0f, 0.95f, 0.75f, {0.75f, 0.08f, 0.05f}, Filter::BandPass, 1500.0f, 380.0f, 0.8f);
    Noise(b, rng, 0.0f, 0.95f, 0.4f, {0.8f, 0.06f, 0.05f}, Filter::LowPass, 900.0f, 260.0f, 0.8f);
    hv::Roar(b, rng, 0.1f, 0.85f, 0.6f, 90.0f, 480.0f, 0.65f);
    Crackle(b, rng, 0.2f, 0.7f, 70.0f, 0.22f, 0.012f, 900.0f, 0.5f);
    return hv::Finish(std::move(b), 0.7f, 0.08f, 1.5f);
}

// It hits: one great boom with a second one inside it, earth and stones coming down, embers hissing out.
Buffer MeteorHit(Rng& rng) {
    Buffer b = Make(2.6f);
    hv::Boom(b, rng, 0.0f, 1.0f, 1.15f, 0.9f, 0.45f);
    hv::Boom(b, rng, 0.11f, 0.6f, 0.9f, 0.75f, 0.2f);
    hv::Roar(b, rng, 0.02f, 0.9f, 0.4f, 110.0f, 700.0f, 0.02f);
    hv::Rumble(b, rng, 0.2f, 2.0f, 0.45f, 60.0f, 320.0f, 0.3f);
    hv::Rocks(b, rng, 0.28f, 1.3f, 20.0f, 0.42f);
    Noise(b, rng, 0.5f, 1.4f, 0.12f, {0.1f, 0.2f, 0.4f}, Filter::BandPass, 2600.0f, 1500.0f, 0.6f);
    return hv::Finish(std::move(b), 0.92f, 0.5f, 2.0f);
}

}  // namespace

std::vector<SkillSoundRecipe> EventRecipes() {
    return {
        {"event/start", [](Rng& r, int) { return Start(r); }, 1},
        {"event/complete", [](Rng& r, int) { return Complete(r); }, 1},
        {"event/meteor_fall", [](Rng& r, int) { return MeteorFall(r); }, 2},
        {"event/meteor_hit", [](Rng& r, int) { return MeteorHit(r); }, 3},
    };
}

}  // namespace elymon
