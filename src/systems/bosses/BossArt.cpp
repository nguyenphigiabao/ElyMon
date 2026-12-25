#include "systems/BossArt.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"

namespace elymon::bossvfx {
using namespace art;

VfxRamp BossRamp(const std::string& id) {
    static constexpr const char* kIds[] = {"brambleback", "ancient_treant", "rimefang", "frostwing_dragon", "duskweaver", "mycelium_king",
                                           "sandscar_scorpion", "thorn_colossus", "reefbreaker", "abyssal_kraken", "cindermaw", "infernal_dragon"};
    for (int i = 0; i < 12; ++i) {
        if (id == kIds[i]) return static_cast<R>(static_cast<int>(R::BossBriar) + i);
    }
    return R::White;
}

void StrikeArt(EffectsSystem& fx, const BossStrike& s, const std::string& bossId) {
    const R ramp = BossRamp(bossId);
    if (ramp == R::White || (s.damage <= 0.0f && s.look != StrikeLook::LavaFlood)) return;  // a warning, or a Celestial (CelestialVfx)
    static constexpr void (*kBiomes[])(EffectsSystem&, const BossStrike&, R) = {Verdant, Tundra, Shadows, Dunes, Coast, Inferno};
    kBiomes[(static_cast<int>(ramp) - static_cast<int>(R::BossBriar)) / 2](fx, s, ramp);
}

void Roar(EffectsSystem& fx, Vector2 at, float radius, VfxRamp ramp) {
    fx.Shake(0.55f);
    Front(fx, at, radius * 3.1f, ramp, {0.6f, 0.3f, 0.7f, 0.4f, 0.8f, 1}, 0.0f, 0.0f, 0.3f);
    for (int i = 0; i < 14; ++i) {
        const float a = kTau * (static_cast<float>(i) + Rnd(fx, -0.3f, 0.3f)) / 14.0f;
        Beat beat(fx, Rnd(fx, 0.0f, 0.16f));
        Streak(fx, At(at, a, radius * 1.15f), At(at, a, radius * Rnd(fx, 2.0f, 3.1f)), radius * Rnd(fx, 0.05f, 0.1f), ramp, {0.34f, 0.4f, 0.85f, 0.2f, 0.5f, 2});
    }
    Beat beat(fx, 0.12f);
    Front(fx, at, radius * 2.4f, R::Dust, {0.7f, 0.0f, 0.4f, 0.0f, 0.8f, 1}, 0.0f, 0.0f, 0.45f);
}

// Sandscar's surge: the wave of sand on its way down the lane (it breaks when the strike lands).
void WarnTick(EffectsSystem& fx, const BossStrike& s, const std::string& bossId, float dt) {
    if (s.look != StrikeLook::SandLane || s.damage <= 0.0f || s.delay <= 0.0f || !Chance(fx, 55.0f, dt)) return;
    const float t = Clamp(1.0f - s.delay / std::max(0.01f, s.delayTotal), 0.0f, 1.0f), side = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
    const R ramp = BossRamp(bossId);
    const Vector2 head = At(s.position, s.angle, s.length * std::pow(t, 1.3f));
    Jet(fx, At(head, s.angle + side * kPi * 0.5f, s.half * Rnd(fx, 0.0f, 0.45f)), s.angle + side * Rnd(fx, 0.2f, 1.0f), s.half * Rnd(fx, 0.8f, 1.2f), s.half * 0.42f, ramp, {0.34f, 0.0f, 0.95f, 0.0f, 0.65f, 1}, 0.4f);
    Cloud(fx, At(head, s.angle + side * kPi * 0.5f, s.half * Rnd(fx, 0.2f, 0.8f)), s.half * Rnd(fx, 0.3f, 0.5f), fx.RandomUnit() < 0.3f ? R::Dust : ramp, {Rnd(fx, 0.5f, 0.9f), 0.0f, 0.7f, 0.0f, 0.65f, 1}, Scale(FromAngle(s.angle + side * 1.2f), 70.0f));
    Drift(fx, S::Spark, head, 2, {3.2f, 320.0f, s.angle, 1.6f, 200.0f, 1.6f, 0.4f, s.half * 0.5f, 0.0f, RampTone(ramp, 2), false, 2});
}

float ShotLift(const BossShot& s) {
    float top = 0.0f;
    switch (s.look) {
        case BossShot::Look::Log: top = 190.0f; break;
        case BossShot::Look::Snowball: top = 170.0f; break;
        case BossShot::Look::SporePod: top = 210.0f; break;
        case BossShot::Look::Venom: top = 150.0f; break;
        case BossShot::Look::Ink: top = 200.0f; break;
        case BossShot::Look::Coal: top = 230.0f; break;
        default: break;
    }
    return top * std::sin(kPi * Clamp(s.age / std::max(0.01f, s.life), 0.0f, 1.0f));
}

void ShotTick(EffectsSystem& fx, const BossShot& s, const std::string& bossId, float dt) {
    if (s.age < 0.0f) return;
    const R ramp = BossRamp(bossId);
    if (ramp == R::White) return;
    const Vector2 at{s.position.x, s.position.y - ShotLift(s)};
    const float back = std::atan2(-s.velocity.y, -s.velocity.x);
    switch (s.look) {
        case BossShot::Look::Log:
            if (Chance(fx, 26.0f, dt)) Leaves(fx, at, 26.0f, 1);
            if (Chance(fx, 14.0f, dt)) Throw(fx, at, 1, Matter::Clod, R::BoarMud, {5.0f, 60.0f, 40.0f, 0.0f, kTau, 20.0f, 0.8f});
            break;
        case BossShot::Look::Quill:
            if (Chance(fx, 16.0f, dt)) Drift(fx, S::Spark, at, 1, {2.6f, 40.0f, back, 0.8f, 0.0f, 2.0f, 0.3f, 4.0f, 0.0f, RampTone(ramp, 2), false, 1});
            break;
        case BossShot::Look::Leaf:
            if (Chance(fx, 20.0f, dt)) Streak(fx, At(at, back, 74.0f), at, 6.0f, ramp, {0.2f, 0.5f, 0.7f, 0.1f, 0.4f, 1});
            break;
        case BossShot::Look::Snowball:
            if (Chance(fx, 40.0f, dt)) Drift(fx, S::IceSnow, at, 1, {4.6f, 30.0f, 0.0f, kTau, 40.0f, 1.0f, 0.8f, 20.0f, 2.0f});
            if (Chance(fx, 18.0f, dt)) Cloud(fx, at, 24.0f, R::Snow, {0.5f, 0.1f, 0.6f, 0.0f, 0.6f, 1});
            break;
        case BossShot::Look::Icicle:
            if (Chance(fx, 30.0f, dt)) Streak(fx, {at.x, at.y - 130.0f}, at, 8.0f, ramp, {0.22f, 0.5f, 0.6f, 0.1f, 0.4f, 2});
            break;
        case BossShot::Look::Web:
            if (Chance(fx, 24.0f, dt)) Haze(fx, at, 26.0f, 1, ramp, 0.5f);
            break;
        case BossShot::Look::SporePod:
        case BossShot::Look::Spore:
            if (Chance(fx, 26.0f, dt)) Motes(fx, at, 10.0f, 1, ramp, 3.4f, 20.0f);
            if (s.look == BossShot::Look::SporePod && Chance(fx, 14.0f, dt)) Cloud(fx, at, 20.0f, ramp, {0.6f, 0.15f, 0.5f, 0.0f, 0.6f, 1});
            break;
        case BossShot::Look::Venom:
        case BossShot::Look::Spray:
            if (Chance(fx, 30.0f, dt)) Throw(fx, at, 1, Matter::Slime, R::TarantulaLime, {3.4f, 30.0f, 20.0f, 0.0f, kTau, 6.0f, 0.5f});
            break;
        case BossShot::Look::Ink:
            if (Chance(fx, 34.0f, dt)) Throw(fx, at, 1, Matter::Slime, R::OctoInk, {4.4f, 34.0f, 20.0f, 0.0f, kTau, 8.0f, 0.6f});
            break;
        case BossShot::Look::Coal:
            if (Chance(fx, 34.0f, dt)) Throw(fx, at, 1, Matter::Ember, ramp, {3.0f, 40.0f, 30.0f, 0.0f, kTau, 8.0f, 0.6f});
            if (Chance(fx, 16.0f, dt)) Cloud(fx, at, 20.0f, R::Smoke, {0.6f, 0.0f, 0.5f, 0.0f, 0.6f, 1}, {0.0f, -20.0f});
            break;
        case BossShot::Look::Meteor:
            if (Chance(fx, 26.0f, dt)) Cloud(fx, at, s.radius * 1.6f, R::Smoke, {0.8f, 0.0f, 0.55f, 0.0f, 0.6f, 1}, {0.0f, -30.0f});
            if (Chance(fx, 40.0f, dt)) Throw(fx, at, 1, Matter::Ember, ramp, {4.0f, 90.0f, 40.0f, 0.0f, kTau, 14.0f, 0.7f});
            break;
        default: break;
    }
}

VfxRamp PatchRamp(BossPatch::Look look) {
    switch (look) {
        case BossPatch::Look::Ice:
        case BossPatch::Look::Frost: return R::BossFrostwing;
        case BossPatch::Look::Gloom: return R::BossDusk;
        case BossPatch::Look::Spores: return R::BossSpore;
        case BossPatch::Look::Ink: return R::OctoInk;
        case BossPatch::Look::Lava: return R::BossCinder;
        case BossPatch::Look::Bramble: break;
    }
    return R::BossBriar;
}

// The mark itself is drawn by the renderer (one still tone; lava as crust); here the live bits that tell it hurts.
void PatchTick(EffectsSystem& fx, const BossPatch& p, float dt) {
    if (p.age > p.life - 0.5f) return;
    const R ramp = PatchRamp(p.look);
    const Vector2 at = Around(fx, p.position, p.radius * 0.85f);
    switch (p.look) {
        case BossPatch::Look::Bramble:
            if (Chance(fx, 1.6f, dt)) Leaves(fx, at, 8.0f, 1);
            break;
        case BossPatch::Look::Frost:
            if (Chance(fx, 5.0f, dt)) Drift(fx, S::Star4, at, 1, {8.0f, 6.0f, 0.0f, kTau, -8.0f, 1.0f, 0.6f, 0.0f, 0.5f, RampTone(ramp, 3), true, 1});
            if (Chance(fx, 3.0f, dt)) Drift(fx, S::IceSnow, at, 1, {4.4f, 16.0f, 0.0f, kTau, -10.0f, 0.8f, 1.2f, 4.0f, 1.6f});
            break;
        case BossPatch::Look::Ice: {  // light runs over it, cold smokes off it and creeps along the ground
            const Vector2 far = Around(fx, p.position, p.Reach() * 0.95f);
            if (Chance(fx, 26.0f, dt)) Drift(fx, S::Star4, far, 1, {12.0f, 5.0f, 0.0f, kTau, -8.0f, 1.0f, 0.6f, 0.0f, 0.5f, RampTone(ramp, 3), true, 1});
            if (Chance(fx, 14.0f, dt)) Drift(fx, S::IceSnow, far, 1, {4.6f, 22.0f, 0.0f, kTau, -14.0f, 0.8f, 1.4f, 6.0f, 1.6f});
            if (Chance(fx, 7.0f, dt)) Cloud(fx, far, Rnd(fx, 46.0f, 84.0f), R::Snow, {Rnd(fx, 1.4f, 2.0f), 0.05f, 0.30f, 0.0f, 0.6f, 1}, {Rnd(fx, -26.0f, 26.0f), -12.0f});
            break;
        }
        case BossPatch::Look::Gloom:  // the dark breathes out of the ground
            if (Chance(fx, 5.0f, dt)) Cloud(fx, at, Rnd(fx, 20.0f, 34.0f), ramp, {1.2f, 0.0f, 0.6f, 0.0f, 0.7f, 1}, {Rnd(fx, -8.0f, 8.0f), -22.0f});
            if (Chance(fx, 3.0f, dt)) Motes(fx, at, 4.0f, 1, ramp, 3.0f, 50.0f);
            break;
        case BossPatch::Look::Spores:  // a bank of spores hangs over it
            if (Chance(fx, 6.0f, dt)) Cloud(fx, at, Rnd(fx, 28.0f, 44.0f), fx.RandomUnit() < 0.8f ? ramp : R::TarantulaLime, {1.6f, 0.1f, 0.42f, 0.0f, 0.65f, 1}, {Rnd(fx, -14.0f, 14.0f), -9.0f});
            if (Chance(fx, 7.0f, dt)) Motes(fx, at, 4.0f, 1, ramp, 3.6f, 34.0f);
            break;
        case BossPatch::Look::Ink:
            if (Chance(fx, 4.0f, dt)) Drift(fx, S::Bubble1, at, 1, {5.0f, 5.0f, kUp, 1.0f, -18.0f, 0.6f, 0.9f, 2.0f, 0.0f, RampTone(ramp, 1), false, 1});
            break;
        case BossPatch::Look::Lava:  // small flames stand in it and sparks go up
            if (Chance(fx, 6.0f, dt)) {
                const float tall = Rnd(fx, 26.0f, 46.0f);
                Jet(fx, at, kUp + Rnd(fx, -0.2f, 0.2f), tall, tall * 0.24f, ramp, {Rnd(fx, 0.5f, 0.8f), 0.6f, 1.0f, 0.3f, 0.65f, 1}, 0.45f);
            }
            if (Chance(fx, 5.0f, dt)) Motes(fx, at, 4.0f, 1, ramp, 3.0f, 90.0f);
            break;
    }
}
}  // namespace elymon::bossvfx
