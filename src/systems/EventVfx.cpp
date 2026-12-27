// Dynamic World Events: effects (2026-12-27). Owner's rules for effects hold here too: the ground really breaks, bursts
// with depth, no concentric rings, nothing liquid lying on the ground, no spikes.
#include "systems/EventVfx.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossArt.h"
#include "systems/CelestialVfx.h"
#include "systems/EffectsSystem.h"
#include "systems/VfxKit.h"

namespace elymon::eventvfx {

using namespace elymon::math;
using namespace elymon::vfx::kit;
using S = VfxSprite;
using R = VfxRamp;

namespace {
constexpr float kUp = -kPi * 0.5f;
bool Chance(EffectsSystem& fx, float perSecond, float dt) { return fx.RandomUnit() < perSecond * dt; }
}  // namespace

Vector2 MeteorAt(const EventPiece& piece) {
    const float u = Clamp((piece.timer - kGlowSeconds) / kFallSeconds, 0.0f, 1.0f);
    const float high = 1.0f - std::pow(u, 1.35f);
    return {piece.at.x - 640.0f * high, piece.at.y - 1150.0f * high};
}

void Omen(EffectsSystem& fx, const WorldEvent& e, float dt) {
    if (e.kind == WorldEventKind::MeteorShower && Chance(fx, 7.0f, dt)) {
        // Specks already come down over the place.
        const Vector2 p = Around(fx, e.at, 640.0f);
        Streak(fx, {p.x - 90.0f, p.y - 160.0f}, p, 5.0f, R::LionSun, {0.35f, 0.9f, 0.9f, 0.4f, 0.2f, 3});
        Beat beat(fx, 0.2f);
        Motes(fx, p, 6.0f, 3, R::FoxFire, 2.6f, 60.0f);
    }
    if (e.kind == WorldEventKind::CrystalSurge) {
        for (const EventPiece& p : e.pieces) {
            if (Chance(fx, 0.7f, dt)) bossvfx::art::CelestialSeep(fx, p.at, 60.0f, 34.0f, celestialvfx::Ramp(e.biome));
        }
        if (Chance(fx, 0.4f, dt)) fx.Sound("quake/rubble", e.at, 3, 0.4f, 1.0f);
    }
}

void Falling(EffectsSystem& fx, const EventPiece& piece, float dt) {
    if (piece.timer < kGlowSeconds) {
        if (Chance(fx, 16.0f, dt)) Motes(fx, piece.at, 70.0f, 1, R::FoxFire, 3.0f, 70.0f);
        return;
    }
    const Vector2 p = MeteorAt(piece);
    const float back = std::atan2(-1150.0f, -640.0f);
    if (Chance(fx, 45.0f, dt)) Drift(fx, S::SoftGlow, p, 1, {9.0f, 160.0f, back, 0.6f, 40.0f, 2.0f, 0.7f, 16.0f, 0.0f, RampTone(R::FoxFire, 2), true, 3});
    if (Chance(fx, 38.0f, dt)) Cloud(fx, p, Rnd(fx, 24.0f, 44.0f), R::Smoke, {1.0f, 0.0f, 0.5f, 0.0f, 0.6f, 3}, {-26.0f, -34.0f});
}

void Impact(EffectsSystem& fx, Vector2 at, bool star, float distance) {
    const R fire = star ? R::LionSun : R::ChimeraMagma, hot = star ? R::Sunlight : R::FoxFire;
    const float r = star ? 150.0f : 118.0f;
    const Vector2 body{at.x, at.y - r * 0.25f};
    // The blow: a white heart, two bodies of fire, the pressure running out torn.
    Flash(fx, body, r * 1.7f, hot, 0.22f);
    Blast(fx, body, r * 1.25f, fire, {0.65f, 0.4f, 1.0f, 1.0f, 0.55f, 2}, 0.6f);
    Front(fx, at, r * 2.5f, R::Dust, {0.7f, 0.0f, 0.7f, 0.0f, 0.75f, 1}, 0.0f, 0.0f, 0.32f, 0.2f);
    Geyser(fx, at, r * 2.7f, fire, 9, 1.7f, {0.65f, 0.45f, 1.0f, 0.7f, 0.6f, 2});
    // Real ground, thrown up and lying open, still hot in the cracks.
    Ground hole;
    hole.force = star ? 1.5f : 1.25f;
    hole.life = 9.0f;
    hole.light = Alpha(fire, 2, 0.95f);
    hole.coat = Alpha(R::Smoke, 0, 0.45f);
    Shatter(fx, at, r * 0.95f, hole);
    Throw(fx, at, 12, Matter::Stone, R::ChimeraMagma, {r * 0.12f, r * 2.6f, r * 4.2f, 0.0f, kTau, r * 0.3f, 1.9f, true, S::VolcanicRock});
    Throw(fx, at, 20, Matter::Clod, R::Dust, {r * 0.065f, r * 3.0f, r * 4.6f, 0.0f, kTau, r * 0.4f, 1.8f});
    Drift(fx, S::SoftGlow, at, 34, {6.0f, r * 3.4f, 0.0f, kTau, -70.0f, 2.0f, 1.1f, r * 0.4f, 0.0f, RampTone(fire, 2), true, 2});
    {
        Beat beat(fx, 0.09f);  // the second breath: what the hole held comes out after the blow
        Blast(fx, {body.x, body.y - r * 0.35f}, r * 0.95f, hot, {0.6f, 0.6f, 0.95f, 0.8f, 0.5f, 2}, 0.35f);
        Drift(fx, S::Star4, body, star ? 14 : 6, {14.0f, 170.0f, 0.0f, kTau, -20.0f, 2.2f, 0.7f, r * 0.4f, 0.7f, RampTone(hot, 3), true, 2});
    }
    for (int i = 0; i < 6; ++i) {
        const float a = kTau * (static_cast<float>(i) + Rnd(fx, -0.3f, 0.3f)) / 6.0f;
        Beat beat(fx, 0.12f + 0.05f * static_cast<float>(i));
        Cloud(fx, At(at, a, r * 0.8f), r * Rnd(fx, 0.55f, 0.85f), R::Smoke, {1.5f, 0.0f, 0.55f, 0.0f, 0.6f, 2}, {std::cos(a) * 46.0f, std::sin(a) * 30.0f - 30.0f});
    }
    for (int i = 0; i < 9; ++i) {  // small fires round the rim for a moment
        const float tall = Rnd(fx, 24.0f, 44.0f);
        Beat beat(fx, Rnd(fx, 0.2f, 1.6f));
        Jet(fx, Around(fx, at, r * 0.95f, r * 0.5f), kUp + Rnd(fx, -0.25f, 0.25f), tall, tall * 0.28f, fire, {Rnd(fx, 0.45f, 0.75f), 0.55f, 1.0f, 0.2f, 0.65f, 1}, 0.45f);
    }
    fx.Shake((star ? 0.6f : 0.45f) * Clamp(1.0f - distance / 1500.0f, 0.0f, 1.0f));
    fx.Sound("event/meteor_hit", at, 5, star ? 1.0f : 0.85f);
}

void Smoulder(EffectsSystem& fx, Vector2 at, bool star, float dt) {
    if (Chance(fx, 1.6f, dt)) Cloud(fx, {at.x, at.y - 16.0f}, 13.0f, R::Smoke, {1.6f, 0.0f, 0.4f, 0.0f, 0.5f, 2}, {8.0f, -44.0f});
    if (Chance(fx, star ? 7.0f : 3.5f, dt)) Motes(fx, at, 20.0f, 1, star ? R::Sunlight : R::FoxFire, 2.8f, 60.0f);
}

void Taken(EffectsSystem& fx, Vector2 at, VfxRamp ramp) {
    Flash(fx, at, 62.0f, ramp, 0.22f);
    Motes(fx, at, 18.0f, 14, ramp, 3.6f, 150.0f);
    Drift(fx, S::Star4, at, 7, {12.0f, 120.0f, kUp, 2.6f, -30.0f, 2.2f, 0.6f, 12.0f, 0.7f, RampTone(ramp, 3), true, 2});
    fx.Sound("ui/coin", at, 5, 0.5f);
}

void Rise(EffectsSystem& fx, const std::vector<Vector2>& spots, Biome biome) {
    const R ramp = celestialvfx::Ramp(biome);
    for (std::size_t i = 0; i < spots.size(); ++i) {
        Beat beat(fx, 0.35f * static_cast<float>(i));
        Ground hole;
        hole.force = 1.1f;
        hole.life = 8.0f;
        hole.light = Alpha(ramp, 2, 0.8f);
        Shatter(fx, spots[i], 92.0f, hole);
        bossvfx::art::CelestialBirth(fx, spots[i], 40.0f, ramp);
        Throw(fx, spots[i], 10, Matter::Clod, R::Dust, {7.0f, 210.0f, 340.0f, 0.0f, kTau, 24.0f, 1.6f});
        fx.Shake(0.16f);
        fx.Sound("quake/rubble", spots[i], 5, 0.8f);
        fx.Sound(celestialvfx::Sfx(biome).breach, spots[i], 5, 0.7f * celestialvfx::Sfx(biome).level);
    }
}

void Pillar(EffectsSystem& fx, const WorldEvent& e, float dt) {
    if (Chance(fx, 12.0f, dt)) Motes(fx, e.at, 150.0f, 1, celestialvfx::Ramp(e.biome), 4.0f, 170.0f);
}

void HerdDust(EffectsSystem& fx, const WorldEvent& e, float dt) {
    if (e.biome == Biome::AzureCoast || !Chance(fx, 2.2f, dt)) return;
    Cloud(fx, Around(fx, e.at, 170.0f), Rnd(fx, 20.0f, 34.0f), e.biome == Biome::FrozenTundra ? R::Snow : R::Dust, {1.3f, 0.0f, 0.22f, 0.0f, 0.6f, 1}, {0.0f, -14.0f});
}

void StormAir(EffectsSystem& fx, Biome biome, Vector2 around, float dt, float& due) {
    static constexpr float kRate[4] = {14.0f, 28.0f, 46.0f, 64.0f};  // VFX Quality
    due += kRate[std::clamp(fx.Quality(), 0, 3)] * dt;
    const R ramp = celestialvfx::Ramp(biome);
    if (biome != Biome::ShadowWoods && Chance(fx, 1.1f, dt)) {
        // A gust runs across the screen: a loose bundle of long strokes, each a little further on than the last.
        const R wind = biome == Biome::GoldenDunes ? R::Dust : biome == Biome::AzureCoast ? R::Foam : biome == Biome::InfernoHighlands ? R::Smoke : ramp;
        const float way = biome == Biome::FrozenTundra ? 0.36f : biome == Biome::AzureCoast ? 0.2f : 0.06f;
        const Vector2 from{around.x - 900.0f, around.y + Rnd(fx, -520.0f, 380.0f)};
        for (int step = 0; step < 8; ++step) {
            for (int i = 0; i < 3; ++i) {
                const Vector2 p = Add(At(from, way, 230.0f * static_cast<float>(step) + Rnd(fx, -80.0f, 80.0f)), {0.0f, Rnd(fx, -90.0f, 90.0f)});
                const float bend = way + Rnd(fx, -0.07f, 0.07f);
                Beat beat(fx, 0.075f * static_cast<float>(step) + Rnd(fx, 0.0f, 0.05f));
                if (i == 0) Cloud(fx, p, Rnd(fx, 70.0f, 120.0f), wind, {1.0f, 0.0f, 0.36f, 0.0f, 0.75f, 3}, Scale(FromAngle(way), 520.0f));
                else Streak(fx, p, At(p, bend, Rnd(fx, 240.0f, 420.0f)), Rnd(fx, 6.0f, 11.0f), i == 1 ? wind : ramp, {0.42f, 0.1f, 0.62f, 0.0f, 0.5f, 3});
            }
        }
    }
    for (; due >= 1.0f; due -= 1.0f) {
        const Vector2 p{around.x + Rnd(fx, -960.0f, 820.0f), around.y + Rnd(fx, -540.0f, 540.0f)};
        const float dice = fx.RandomUnit();
        switch (biome) {
            case Biome::FrozenTundra:
                if (dice < 0.1f) Cloud(fx, p, Rnd(fx, 60.0f, 110.0f), ramp, {1.3f, 0.0f, 0.34f, 0.0f, 0.7f, 3}, {430.0f, 150.0f});
                else if (dice < 0.3f) Streak(fx, p, {p.x + Rnd(fx, 120.0f, 240.0f), p.y + Rnd(fx, 40.0f, 80.0f)}, 5.0f, ramp, {0.5f, 0.2f, 0.7f, 0.0f, 0.45f, 3});
                else Drift(fx, dice < 0.85f ? S::IceSnow : S::IceShard, p, 1, {Rnd(fx, 5.0f, 9.0f), 420.0f, 0.35f, 0.3f, 30.0f, 0.3f, 1.4f, 0.0f, 3.0f, WHITE, false, 3});
                break;
            case Biome::ShadowWoods:
                if (dice < 0.25f) Cloud(fx, p, Rnd(fx, 40.0f, 80.0f), ramp, {2.2f, 0.0f, 0.22f, 0.0f, 0.6f, 3}, {34.0f, -10.0f});
                else Drift(fx, S::SoftGlow, p, 1, {Rnd(fx, 5.0f, 10.0f), 46.0f, kUp, 2.4f, -16.0f, 0.4f, 2.2f, 0.0f, 0.0f, RampTone(ramp, 2), true, 3});
                break;
            case Biome::GoldenDunes:
                if (dice < 0.4f) Cloud(fx, p, Rnd(fx, 70.0f, 130.0f), R::Dust, {1.4f, 0.0f, 0.42f, 0.0f, 0.75f, 3}, {460.0f, 40.0f});
                else Streak(fx, p, {p.x + Rnd(fx, 130.0f, 280.0f), p.y + 18.0f}, 5.0f, dice < 0.7f ? R::Dust : R::LionSun, {0.5f, 0.2f, 0.75f, 0.0f, 0.45f, 3});
                break;
            case Biome::AzureCoast:
                if (dice < 0.3f) Cloud(fx, p, Rnd(fx, 50.0f, 100.0f), R::Foam, {1.1f, 0.0f, 0.36f, 0.0f, 0.7f, 3}, {420.0f, 70.0f});
                else Streak(fx, p, {p.x + Rnd(fx, 100.0f, 200.0f), p.y + 34.0f}, 5.0f, ramp, {0.35f, 0.3f, 0.75f, 0.0f, 0.3f, 3});
                break;
            case Biome::InfernoHighlands:
                if (dice < 0.08f) Cloud(fx, p, Rnd(fx, 60.0f, 120.0f), R::Smoke, {1.8f, 0.0f, 0.34f, 0.0f, 0.7f, 3}, {170.0f, -30.0f});
                else if (dice < 0.3f) Drift(fx, S::Dust, p, 1, {Rnd(fx, 5.0f, 9.0f), 90.0f, 0.8f, 0.8f, 30.0f, 0.4f, 1.8f, 0.0f, 1.0f, Color{86, 72, 74, 255}, false, 3});
                else Drift(fx, S::SoftGlow, p, 1, {Rnd(fx, 5.0f, 9.0f), 120.0f, kUp + 0.7f, 0.9f, -50.0f, 0.5f, 1.6f, 0.0f, 0.0f, RampTone(ramp, 2), true, 3});
                break;
            default:
                if (dice < 0.2f) Streak(fx, p, {p.x + Rnd(fx, 140.0f, 260.0f), p.y + Rnd(fx, 10.0f, 60.0f)}, 5.0f, ramp, {0.55f, 0.2f, 0.6f, 0.0f, 0.45f, 3});
                else Drift(fx, S::Leaf, p, 1, {Rnd(fx, 7.0f, 11.0f), 380.0f, 0.2f, 0.5f, 20.0f, 0.3f, 1.4f, 0.0f, 5.0f, WHITE, false, 3});
                break;
        }
    }
}

void StormStrike(EffectsSystem& fx, Biome biome, Vector2 at) {
    const R ramp = celestialvfx::Ramp(biome);
    const celestialvfx::Sounds& sfx = celestialvfx::Sfx(biome);
    if (biome == Biome::VerdantForest || biome == Biome::AzureCoast) {
        SkyBolt(fx, at, 130.0f, biome == Biome::VerdantForest ? R::StaffNature : R::EelPlasma, 0.9f);
        fx.Sound("thunder/strike", at, 4, 0.7f, 0.4f);
    } else {
        fx.Sound(sfx.breach, at, 4, 0.55f * sfx.level, 0.4f);
    }
    bossvfx::art::CelestialBirth(fx, at, 44.0f, ramp);
}

void MoteTrail(EffectsSystem& fx, const EventPiece& piece, Biome biome, float dt) {
    if (Chance(fx, 11.0f, dt)) Motes(fx, piece.Drift(), 9.0f, 1, celestialvfx::Ramp(biome), 3.0f, 36.0f);
}

}  // namespace elymon::eventvfx
