// Mythical Pets, TIDAL batch (owner spec 2026-12-10, docs/MYTHICAL_PETS_DESIGN.md): presentation of the
// Leviathan, the Kraken and the Hippocampus. Visual only, own RNG (EffectsSystem). Theme: giant waves,
// whirlpools, tides, water trails, water pressure, the deep sea.
// Every skill plays in beats (EffectsSystem::SetEmitDelay): prepare (water drawn in, the sea rises), cast (the
// spirit / the jaws / the arms), impact (pressure bursts, waves crash, shake), aftermath (foam, flood, swirls).
// Sea water, foam, spray and abyssal light are energy/liquid (flat tones + a thin capped additive glow, no
// ink); the Kraken's armoured arms and sea crystals are solids (inked sprites). Main shapes are `essential`.
// No rings: wave fronts are separate crests at uneven distances, whirlpools are spiral decals.
#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossVfx.h"
#include "systems/EffectsSystem.h"
#include "systems/MythicVfx.h"

namespace elymon::vfx {

using namespace elymon::math;

namespace {

constexpr Color kFoam{242, 253, 255, 255};
constexpr Color kSpray{191, 240, 255, 255};
constexpr Color kAqua{92, 200, 238, 255};
constexpr Color kSea{37, 136, 200, 255};
constexpr Color kDeep{22, 80, 142, 255};
constexpr Color kAbyss{46, 140, 255, 255};   // the Leviathan's deep sea-blue glow
constexpr Color kTurq{79, 230, 214, 255};    // the Hippocampus
constexpr Color kGlow{138, 246, 255, 255};
constexpr float kUp = -kPi * 0.5f;

float Rnd(EffectsSystem& fx, float lo, float hi) { return lo + (hi - lo) * fx.RandomUnit(); }

class Beat {
public:
    Beat(EffectsSystem& fx, float seconds) : fx_(fx), previous_(fx.EmitDelay()) { fx.SetEmitDelay(previous_ + seconds); }
    ~Beat() { fx_.SetEmitDelay(previous_); }
    Beat(const Beat&) = delete;
    Beat& operator=(const Beat&) = delete;

private:
    EffectsSystem& fx_;
    float previous_;
};

// Sea light: capped like the Magma heat light (never a white-out).
void Light(EffectsSystem& fx, Vector2 at, float size, Color c, float life, float alpha = 0.7f, VfxLayer layer = VfxLayer::Over) {
    if (layer == VfxLayer::Top) layer = VfxLayer::Over;
    alpha *= 0.55f;
    size = std::min(size, 400.0f);
    VfxSpec s;
    s.sprite = VfxSprite::SoftGlow;
    s.blend = VfxBlend::Additive;
    s.layer = layer;
    s.color0 = s.color1 = s.color2 = c;
    s.alpha0 = alpha;
    s.alpha1 = alpha * 0.55f;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = 1.25f;
    s.speedMin = s.speedMax = 0.0f;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, 1);
}

void Still(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float rotationRad, float life, VfxLayer layer,
           float sizeEnd = 1.05f, float popIn = 0.2f, float alpha = 1.0f, float spin = 0.0f) {
    VfxSpec s;
    s.sprite = sprite;
    s.layer = layer;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{210, 235, 250, 255};
    s.alpha0 = s.alpha1 = alpha;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = sizeEnd;
    s.popIn = popIn;
    s.speedMin = s.speedMax = 0.0f;
    s.randomAngle = false;
    s.angle = rotationRad;  // the sprite really turns (a still particle has no velocity to align to)
    s.direction = rotationRad;
    s.spinMin = s.spinMax = spin;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, 1, rotationRad);
}

// A sprite pointing +X moving along `angle` (wave crests, spirits charging, the spear).
void Facing(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float angle, float life, VfxLayer layer,
            float sizeEnd = 1.05f, float popIn = 0.2f, float alpha = 1.0f, float speed = 0.01f, float drag = 0.0f) {
    VfxSpec s;
    s.sprite = sprite;
    s.layer = layer;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{210, 235, 250, 255};
    s.alpha0 = s.alpha1 = alpha;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = sizeEnd;
    s.popIn = popIn;
    s.speedMin = s.speedMax = speed;
    s.spread = 0.0f;
    s.drag = drag;
    s.alignToVelocity = true;
    s.randomAngle = false;
    s.angle = angle;  // also faces `angle` when it barely moves (alignment needs some speed)
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, 1, angle);
}

void Decal(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float rotation, float life, float alpha = 0.9f) {
    VfxDecal d;
    d.sprite = sprite;
    d.position = at;
    d.size = size;
    d.rotation = rotation;
    d.color = WHITE;
    d.alpha = alpha;
    d.life = d.maxLife = life;
    d.fadeIn = 0.12f;
    fx.Decal(d);
}

// Drops of sea water thrown out and falling back (stretched along their flight).
void Drops(EffectsSystem& fx, Vector2 at, int count, float speed, float direction = kUp, float spread = kTau, float size = 6.0f,
           Color tint = kSpray) {
    VfxSpec d;
    d.sprite = VfxSprite::Droplet;
    d.layer = VfxLayer::Over;
    d.color0 = kFoam;
    d.color1 = tint;
    d.color2 = kAqua;
    d.alpha0 = d.alpha1 = 0.95f;
    d.alpha2 = 0.0f;
    d.sizeMin = size * 0.6f;
    d.sizeMax = size * 1.3f;
    d.sizeEnd = 0.6f;
    d.speedMin = speed * 0.4f;
    d.speedMax = speed;
    d.direction = direction;
    d.spread = spread;
    d.gravity = 760.0f;
    d.drag = 0.9f;
    d.alignToVelocity = true;
    d.stretch = 0.005f;
    d.lifeMin = 0.4f;
    d.lifeMax = 0.8f;
    d.essential = true;
    fx.Emit(d, at, count);
}

// Curls of rushing water swirling round a centre (tangential): a whirl, never a ring.
void Swirl(EffectsSystem& fx, Vector2 at, float radius, int count, float life = 0.8f, float spin = 1.0f, Color tint = kSpray,
           float inward = 0.0f) {
    VfxSpec s;
    s.sprite = VfxSprite::BlizzardCurl;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = tint;
    s.color2 = kAqua;
    s.alpha0 = 0.0f;
    s.alpha1 = 0.75f;
    s.alpha2 = 0.0f;
    s.sizeEnd = 1.2f;
    s.drag = 0.8f;
    s.alignToVelocity = true;
    s.lifeMin = life * 0.7f;
    s.lifeMax = life;
    for (int i = 0; i < count; ++i) {
        const float a = Rnd(fx, 0.0f, kTau);
        const float r = radius * Rnd(fx, 0.35f, 1.0f);
        const Vector2 p = Add(at, Scale(FromAngle(a), r));
        VfxSpec one = s;
        one.sizeMin = one.sizeMax = Rnd(fx, 0.16f, 0.26f) * radius + 14.0f;
        one.speedMin = one.speedMax = Rnd(fx, 140.0f, 260.0f) * std::min(1.6f, radius / 160.0f + 0.4f);
        one.direction = a + spin * (kPi * 0.5f + inward) + Rnd(fx, -0.2f, 0.2f);
        one.spread = 0.0f;
        fx.Emit(one, p, 1);
    }
}

// Water curls thrown out along a direction (a kick, a rush, a wave's spray).
void Gush(EffectsSystem& fx, Vector2 at, int count, float speed, float direction, float spread, float size, Color tint = kSpray) {
    VfxSpec s;
    s.sprite = VfxSprite::BlizzardCurl;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = tint;
    s.color2 = kAqua;
    s.alpha0 = 0.0f;
    s.alpha1 = 0.85f;
    s.alpha2 = 0.0f;
    s.sizeMin = size * 0.8f;
    s.sizeMax = size * 1.2f;
    s.sizeEnd = 1.3f;
    s.speedMin = speed * 0.6f;
    s.speedMax = speed;
    s.direction = direction;
    s.spread = spread;
    s.drag = 1.6f;
    s.alignToVelocity = true;
    s.lifeMin = 0.4f;
    s.lifeMax = 0.7f;
    fx.Emit(s, at, count);
}

// Ink-dark abyssal water (the Kraken).
void Abyss(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::Smoke;
    s.layer = VfxLayer::Under;
    s.color0 = Color{30, 50, 100, 255};
    s.color1 = Color{18, 30, 70, 255};
    s.color2 = Color{20, 40, 80, 255};
    s.alpha0 = 0.7f;
    s.alpha1 = 0.45f;
    s.alpha2 = 0.0f;
    s.sizeMin = radius * 0.35f;
    s.sizeMax = radius * 0.6f;
    s.sizeEnd = 1.8f;
    s.popIn = 0.1f;
    s.speedMin = radius * 0.3f;
    s.speedMax = radius * 1.0f;
    s.lifeMin = 0.6f;
    s.lifeMax = 1.1f;
    s.drag = 2.6f;
    s.spawnRadius = radius * 0.4f;
    fx.Emit(s, at, count);
}

// One wave crest rolling out along `angle` from `at`.
void Crest(EffectsSystem& fx, Vector2 at, float angle, float size, float distance, float life, bool foam = true) {
    Facing(fx, VfxSprite::TidalWave, at, size, angle, life, VfxLayer::Over, 1.15f, 0.15f, 1.0f, distance / life, 0.4f);
    if (foam) {
        const Beat b(fx, life * 0.6f);
        bossvfx::Foam(fx, Add(at, Scale(FromAngle(angle), distance * 0.9f)), size * 0.5f, 2);
    }
}

// A tsunami rolling outward (no ring): separate crests at uneven angles, starts and sizes, spray behind them.
void Tsunami(EffectsSystem& fx, Vector2 at, float from, float to, float life, float size) {
    // Crests in loose groups with gaps between them, set off at different times from different distances, so
    // they read as waves breaking outward and never close into a circle.
    const int n = fx.Extras() ? 9 : 6;
    const float phase = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < n; ++i) {
        const float a = phase + kTau * static_cast<float>(i) / static_cast<float>(n) + Rnd(fx, -0.42f, 0.42f);
        const float start = from * Rnd(fx, 0.3f, 1.15f);
        const Beat b(fx, life * 0.45f * fx.RandomUnit());
        Crest(fx, Add(at, Scale(FromAngle(a), start)), a, size * Rnd(fx, 0.65f, 1.25f), std::max(20.0f, (to - start) * Rnd(fx, 0.55f, 1.0f)), life);
        Drops(fx, Add(at, Scale(FromAngle(a), start + (to - start) * 0.4f)), 3, 300.0f, a - 0.4f, 0.8f, 6.0f);
    }
}

// The heart of a water-pressure explosion: the crown of water, drops, spray, foam, soaked ground.
void PressureBlast(EffectsSystem& fx, Vector2 at, float radius, float shake, const char* sound = "tidal/pressure", bool light = false) {
    Still(fx, VfxSprite::PressureBurst, Add(at, {0.0f, radius * 0.12f}), radius * 0.75f, 0.0f, light ? 0.45f : 0.6f, VfxLayer::Over, 1.15f, 0.12f);
    Light(fx, at, radius * 1.2f, kGlow, 0.35f, light ? 0.4f : 0.6f);
    Drops(fx, at, fx.Extras() ? 18 : 10, radius * 3.4f + 120.0f, kUp, 2.4f, 5.0f + radius * 0.02f);
    Drops(fx, at, fx.Extras() ? 10 : 6, radius * 2.4f + 80.0f, kUp, kTau, 4.0f);
    bossvfx::Splash(fx, at, radius * 0.5f, light ? 6 : 10);
    if (!light) Swirl(fx, at, radius * 0.8f, fx.Extras() ? 6 : 3, 0.6f);
    bossvfx::Foam(fx, at, radius * 0.7f, light ? 2 : 4);
    Decal(fx, VfxSprite::WetGround, at, radius * 0.9f, Rnd(fx, 0.0f, kTau), 3.5f, 0.8f);
    if (shake > 0.0f) fx.Shake(shake);
    if (sound != nullptr) fx.Sound(sound, at, 4, 0.85f, 0.05f);
}

// A giant armoured arm bursts out of the water and slams down toward `target` (lying across the ground).
void ArmSlam(EffectsSystem& fx, Vector2 foot, Vector2 target, float size, float rise, bool sound) {
    const float a = std::atan2(target.y - foot.y, target.x - foot.x);
    // Rise: the arm rears out of a boil of water, leaning back.
    Still(fx, VfxSprite::KrakenArm, foot, size, Rnd(fx, -0.18f, 0.18f) - 0.25f * std::cos(a), rise + 0.04f, VfxLayer::Over, 1.0f, 0.45f);
    bossvfx::Splash(fx, foot, size * 0.25f, 5);
    Decal(fx, VfxSprite::WetGround, foot, size * 0.45f, Rnd(fx, 0.0f, kTau), rise + 2.4f, 0.8f);
    if (sound) fx.Sound("tidal/tentacle_rise", foot, 3, 0.6f, 0.08f);
    const Beat b(fx, rise);
    // Slam: the arm lies across the ground along a, water explodes along its length.
    Still(fx, VfxSprite::KrakenArm, foot, size, a + kPi * 0.5f, 0.55f, VfxLayer::Over, 1.0f, 0.05f);
    const float len = size * 1.6f;
    for (int k = 1; k <= 3; ++k) {
        const Vector2 p = Add(foot, Scale(FromAngle(a), len * static_cast<float>(k) / 3.6f));
        bossvfx::Splash(fx, p, size * 0.2f, 4, a + kPi * 0.5f * (k % 2 ? 1.0f : -1.0f), 2.0f);
    }
    const Vector2 tip = Add(foot, Scale(FromAngle(a), len * 0.85f));
    Drops(fx, tip, fx.Extras() ? 10 : 6, 340.0f, kUp, 2.6f, 6.0f);
    Decal(fx, VfxSprite::WetGround, tip, size * 0.6f, Rnd(fx, 0.0f, kTau), 3.0f, 0.85f);
    if (sound) fx.Sound("tidal/tentacle_slam", tip, 4, 0.85f, 0.06f);
}


// --- Tsunami Breaker (Hippocampus R, reworked 2026-12-10 for more force) -------------------------
float g_breakerAngle = 0.0f;  // direction of the last Tsunami Breaker (visual only: the landing faces it)

// A side-view spirit (its sprite faces +X) charging along `angle`, kept upright: mirrored when it heads left.
void SpiritCharge(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float angle, float life, VfxLayer layer, float speed,
                  float alpha, float sizeEnd = 1.1f, float popIn = 0.15f, float drag = 0.2f) {
    const bool left = std::cos(angle) < 0.0f;
    VfxSpec s;
    s.sprite = sprite;
    s.layer = layer;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{210, 235, 250, 255};
    s.alpha0 = s.alpha1 = alpha;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = sizeEnd;
    s.popIn = popIn;
    s.speedMin = s.speedMax = speed;
    s.spread = 0.0f;
    s.drag = drag;
    s.randomAngle = false;
    s.mirror = left;
    s.angle = left ? angle - kPi : angle;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, 1, angle);
}

// A fan of sea water bursting out of the ground (the wide fan of jets, never one tall column), raining back.
void SeaGeyser(EffectsSystem& fx, Vector2 at, float height, float hold, bool sound) {
    Still(fx, VfxSprite::Geyser, at, height * 0.66f, Rnd(fx, -0.08f, 0.08f), hold, VfxLayer::Over, 1.08f, 0.25f, 0.95f);
    Decal(fx, VfxSprite::WetGround, at, height * 0.5f, Rnd(fx, 0.0f, kTau), 3.5f, 0.85f);
    Drops(fx, Sub(at, Vector2{0.0f, height * 0.45f}), fx.Extras() ? 9 : 5, height * 2.6f, kUp, 2.6f, 5.5f, kTurq);
    bossvfx::Splash(fx, at, height * 0.22f, 4);
    if (sound) fx.Sound("tidal/geyser", at, 3, 0.75f, 0.04f);
    const Beat b(fx, hold * 0.65f);
    Drops(fx, Sub(at, Vector2{0.0f, height * 0.3f}), fx.Extras() ? 7 : 4, height * 2.0f, kUp, kTau, 5.0f);
    bossvfx::Foam(fx, at, height * 0.3f, 2);
}

// Chips of sea crystal blown out of the impact, spinning and falling.
void CrystalShards(EffectsSystem& fx, Vector2 at, int count, float speed) {
    VfxSpec s;
    s.sprite = VfxSprite::SeaCrystal;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{170, 230, 245, 255};
    s.alpha0 = s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.sizeMin = 7.0f;
    s.sizeMax = 15.0f;
    s.sizeEnd = 0.7f;
    s.speedMin = speed * 0.35f;
    s.speedMax = speed;
    s.spread = kTau;
    s.gravity = 620.0f;
    s.drag = 0.7f;
    s.spinMin = 4.0f;
    s.spinMax = 10.0f;
    s.lifeMin = 0.6f;
    s.lifeMax = 1.0f;
    fx.Emit(s, at, count);
}

// Low sea mist drifting over the ground after the crash.
void SeaMist(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::Smoke;
    s.layer = VfxLayer::Under;
    s.color0 = Color{214, 246, 252, 255};
    s.color1 = Color{160, 226, 240, 255};
    s.color2 = Color{120, 200, 228, 255};
    s.alpha0 = 0.0f;
    s.alpha1 = 0.34f;
    s.alpha2 = 0.0f;
    s.sizeMin = radius * 0.28f;
    s.sizeMax = radius * 0.45f;
    s.sizeEnd = 1.7f;
    s.speedMin = 15.0f;
    s.speedMax = 60.0f;
    s.drag = 0.8f;
    s.lifeMin = 1.2f;
    s.lifeMax = 1.9f;
    s.spawnRadius = radius * 0.8f;
    fx.Emit(s, at, count);
}

// The water thrown up comes back down over the area: drops falling and small splashes where they land.
void SprayRainFall(EffectsSystem& fx, Vector2 at, float radius, int count, float span) {
    for (int i = 0; i < count; ++i) {
        const float a = Rnd(fx, 0.0f, kTau);
        const Vector2 p = Add(at, Scale(FromAngle(a), radius * std::sqrt(fx.RandomUnit())));
        const Beat b(fx, span * fx.RandomUnit());
        Drops(fx, Sub(p, Vector2{0.0f, 110.0f}), 1, 240.0f, kPi * 0.5f, 0.15f, 5.5f);
        const Beat c(fx, 0.3f);
        bossvfx::Splash(fx, p, 7.0f, 2);
    }
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// Personal hit marks
// ---------------------------------------------------------------------------------------------
void TidalSignatureHit(EffectsSystem& fx, const std::string& petId, Vector2 at, float angle, float size, float power) {
    const float s = size * (0.8f + 0.3f * power);
    if (petId == "leviathan") {  // the jaws close: water slammed out sideways, a dark-blue glint
        bossvfx::Splash(fx, at, s * 0.5f, 6, angle, 1.6f);
        Drops(fx, at, 5, 260.0f, angle, 1.4f, 5.0f);
        Light(fx, at, s * 1.4f, kAbyss, 0.25f, 0.5f);
        Decal(fx, VfxSprite::WetGround, at, s * 0.9f, Rnd(fx, 0.0f, kTau), 2.0f, 0.7f);
        fx.Sound("tidal/fang_hit", at, 2, 0.6f, 0.05f);
    } else if (petId == "kraken") {  // the abyssal orb bursts in dark water and bubbles
        Abyss(fx, at, s * 0.8f, 2);
        bossvfx::Splash(fx, at, s * 0.4f, 5);
        bossvfx::Bubbles(fx, at, s * 0.5f, 4);
        Light(fx, at, s * 1.3f, kAbyss, 0.25f, 0.45f);
        fx.Sound("tidal/orb_hit", at, 2, 0.6f, 0.05f);
    } else {  // Hippocampus: a hoof of the tide, splashing seawater and sea-crystal chips
        Drops(fx, at, 5, 260.0f, angle, 1.4f, 5.0f, kTurq);
        bossvfx::Splash(fx, at, s * 0.4f, 4, angle, 1.4f);
        Still(fx, VfxSprite::SeaCrystal, at, s * 0.3f, Rnd(fx, 0.0f, kTau), 0.35f, VfxLayer::Over, 0.7f, 0.1f);
        Light(fx, at, s * 1.2f, kTurq, 0.22f, 0.5f);
        fx.Sound("tidal/hoof_hit", at, 2, 0.55f, 0.05f);
    }
}

// ---------------------------------------------------------------------------------------------
// Basic attacks
// ---------------------------------------------------------------------------------------------
void TidalStrike(EffectsSystem& fx, const std::string& style, Vector2 from, Vector2 to, float petRadius, bool empowered) {
    const float angle = std::atan2(to.y - from.y, to.x - from.x);
    if (style == "t_hoof") {
        // Hippocampus: the forelegs rise (anticipation is the rig) and the hooves stamp seawater out.
        Drops(fx, to, empowered ? 12 : 7, 300.0f, angle, 1.6f, 5.0f, kTurq);
        Gush(fx, to, empowered ? 4 : 2, 260.0f, angle, 0.8f, 22.0f, kTurq);
        Decal(fx, VfxSprite::WetGround, to, petRadius * 0.6f, angle, 2.0f, 0.8f);
        Light(fx, to, petRadius * 1.0f, kTurq, 0.24f, 0.5f);
        fx.Sound("tidal/hoof", to, 2, 0.75f, 0.06f);
        if (empowered) {  // Riptide: a wave crashes through the target
            Crest(fx, Sub(to, Scale(FromAngle(angle), petRadius * 0.6f)), angle, petRadius * 1.1f, petRadius * 1.6f, 0.35f);
            PressureBlast(fx, to, petRadius * 1.0f, 0.12f, "tidal/wave", true);
        }
        return;
    }
    // Leviathan: the jaws snap shut, the water they drag along slams out sideways.
    const Vector2 side = FromAngle(angle + kPi * 0.5f);
    for (float sg : {-1.0f, 1.0f}) bossvfx::Splash(fx, Add(to, Scale(side, sg * petRadius * 0.3f)), petRadius * 0.2f, 4, angle + sg * 1.2f, 0.9f);
    Drops(fx, to, empowered ? 12 : 6, 300.0f, angle, 1.8f, 6.0f);
    Decal(fx, VfxSprite::WetGround, to, petRadius * 0.7f, angle, 2.2f, 0.85f);
    Light(fx, to, petRadius * 1.1f, kAbyss, 0.26f, 0.5f);
    fx.Sound("tidal/fang", to, 2, 0.8f, 0.06f);
    if (empowered) {  // Crushing Depths: the pressure of the deep bursts round the prey
        const Beat b(fx, 0.05f);
        PressureBlast(fx, to, petRadius * 1.2f, 0.16f, "tidal/pressure");
    }
}

void TidalShot(EffectsSystem& fx, const std::string& style, Vector2 at, float angle) {
    (void)style;
    // Kraken: dark abyssal water spat from under the mantle, bubbles.
    Light(fx, at, 30.0f, kAbyss, 0.22f, 0.6f);
    Drops(fx, at, 3, 160.0f, angle, 0.7f, 4.0f);
    bossvfx::Bubbles(fx, at, 10.0f, 2);
    fx.Sound("tidal/orb_shot", at, 1, 0.6f, 0.05f);
}

void TidalTentacleSlam(EffectsSystem& fx, Vector2 at, float delay) {
    // Kraken Crushing Grip (every third orb): an arm bursts up beside the target and slams it.
    const Beat b(fx, std::max(0.0f, delay - 0.2f));
    const float a = Rnd(fx, 0.0f, kTau);
    ArmSlam(fx, Add(at, Scale(FromAngle(a), 70.0f)), at, 56.0f, 0.2f, true);
    const Beat c(fx, 0.2f);
    fx.Shake(0.08f);
}

void TidalTravel(EffectsSystem& fx, Vector2 at, Vector2 velocity, float radius, int kind, float dt, float& accumulator) {
    const float back = std::atan2(-velocity.y, -velocity.x);
    VfxSpec s;  // a wake of water streaming behind
    s.sprite = VfxSprite::Droplet;
    s.layer = VfxLayer::Over;
    s.color0 = kFoam;
    s.color1 = kind == 1 ? kSpray : Color{90, 120, 190, 255};
    s.color2 = kind == 1 ? kAqua : Color{40, 60, 120, 255};
    s.alpha0 = 0.9f;
    s.alpha1 = 0.6f;
    s.alpha2 = 0.0f;
    s.sizeMin = radius * 0.25f;
    s.sizeMax = radius * 0.45f;
    s.sizeEnd = 0.6f;
    s.speedMin = 40.0f;
    s.speedMax = 120.0f;
    s.direction = back;
    s.spread = 0.9f;
    s.gravity = 300.0f;
    s.alignToVelocity = true;
    s.stretch = 0.004f;
    s.lifeMin = 0.2f;
    s.lifeMax = 0.4f;
    s.spawnRadius = radius * 0.4f;
    fx.EmitRate(s, at, kind == 1 ? 70.0f : 35.0f, dt, accumulator);
    if (kind == 1 && fx.RandomUnit() < dt * 14.0f) Gush(fx, at, 1, 120.0f, back, 0.5f, radius * 1.1f);
    if (kind == 0 && fx.RandomUnit() < dt * 10.0f) bossvfx::Bubbles(fx, at, radius * 0.6f, 1);
}

// ---------------------------------------------------------------------------------------------
// Projectile skill: Hippocampus Tidal Spear (cast beat; the spear flies as a projectile)
// ---------------------------------------------------------------------------------------------
void TidalCast(EffectsSystem& fx, const std::string& style, Vector2 at, float angle, float petRadius) {
    (void)style;
    // Prepare: seawater is drawn in and compressed in front of the chest; cast: it leaves with a crack.
    const Vector2 chest = Add(at, Scale(FromAngle(angle), petRadius * 0.5f));
    Light(fx, chest, petRadius * 1.4f, kTurq, 0.35f, 0.75f);
    for (int i = 0; i < 6; ++i) {
        const float a = angle + Rnd(fx, -1.8f, 1.8f);
        const Vector2 p = Add(chest, Scale(FromAngle(a), petRadius * 1.3f));
        Drops(fx, p, 1, 240.0f, a + kPi, 0.2f, 4.0f, kTurq);
    }
    {
        const Beat b(fx, 0.06f);
        Gush(fx, chest, 3, 460.0f, angle, 0.22f, 26.0f, kTurq);
        bossvfx::Splash(fx, chest, 14.0f, 5, angle, 0.7f);
    }
    fx.Sound("tidal/spear_form", at, 3, 0.7f, 0.05f);
    fx.Sound("tidal/spear_throw", at, 3, 0.85f, 0.05f);
}

// ---------------------------------------------------------------------------------------------
// Cone: Leviathan Tidal Surge
// ---------------------------------------------------------------------------------------------
void TidalCone(EffectsSystem& fx, const std::string& style, Vector2 origin, float angle, float spread, float range) {
    (void)style;
    // Prepare: the Leviathan rears and water heaves up in front; cast: a great wave rolls out across the fan,
    // crests side by side at uneven distances; impact: spray, foam and soaked ground where it breaks.
    fx.Sound("tidal/roar", origin, 3, 0.6f, 0.15f);
    fx.Sound("tidal/wave_big", origin, 4, 0.95f, 0.05f);
    Light(fx, Add(origin, Scale(FromAngle(angle), range * 0.2f)), range * 0.5f, kAbyss, 0.4f, 0.4f);
    const int crests = std::max(4, static_cast<int>(spread * 3.2f));
    for (int i = 0; i < crests; ++i) {
        const float t = crests == 1 ? 0.5f : static_cast<float>(i) / static_cast<float>(crests - 1);
        const float a = angle + (t - 0.5f) * spread * 0.9f + Rnd(fx, -0.05f, 0.05f);
        const Beat b(fx, 0.03f * std::fabs(t - 0.5f) * 4.0f + Rnd(fx, 0.0f, 0.04f));
        Crest(fx, Add(origin, Scale(FromAngle(a), range * 0.18f)), a, range * Rnd(fx, 0.24f, 0.32f), range * 0.75f, 0.42f);
    }
    for (int i = 0; i < 2; ++i) {  // a second, smaller swell follows
        const Beat b(fx, 0.16f + 0.05f * static_cast<float>(i));
        Crest(fx, Add(origin, Scale(FromAngle(angle + (i ? 0.25f : -0.25f) * spread), range * 0.15f)), angle + (i ? 0.2f : -0.2f) * spread,
              range * 0.2f, range * 0.6f, 0.4f, false);
    }
    for (int i = 0; i < 8; ++i) {  // where it breaks: spray, foam, soaked ground
        const float a = angle + Rnd(fx, -0.5f, 0.5f) * spread;
        const float d = range * Rnd(fx, 0.45f, 0.98f);
        const Vector2 p = Add(origin, Scale(FromAngle(a), d));
        const Beat b(fx, 0.12f + d / range * 0.25f);
        bossvfx::Splash(fx, p, 18.0f, 4, a, 1.2f);
        Decal(fx, VfxSprite::WetGround, p, Rnd(fx, 34.0f, 54.0f), Rnd(fx, 0.0f, kTau), 3.0f, 0.85f);
    }
    {
        const Beat b(fx, 0.3f);
        bossvfx::Foam(fx, Add(origin, Scale(FromAngle(angle), range * 0.75f)), range * 0.3f, fx.Extras() ? 8 : 5);
        fx.Sound("tidal/wave", Add(origin, Scale(FromAngle(angle), range * 0.8f)), 3, 0.7f, 0.08f);
        fx.Shake(0.2f);
    }
}

// ---------------------------------------------------------------------------------------------
// Self pulse: Hippocampus Whirlpool Kick
// ---------------------------------------------------------------------------------------------
void TidalPulse(EffectsSystem& fx, const std::string& style, Vector2 at, float radius) {
    (void)style;
    // It rears (rig), spins on its tail: a whirlpool opens under it and the kick flings water outward.
    Still(fx, VfxSprite::Whirlpool, at, radius * 0.55f, Rnd(fx, 0.0f, kTau), 0.75f, VfxLayer::Under, 1.25f, 0.2f, 0.85f, -7.0f);
    Swirl(fx, at, radius * 0.6f, fx.Extras() ? 12 : 7, 0.5f, -1.0f, kTurq);
    fx.Sound("tidal/whirl", at, 3, 0.8f, 0.05f);
    fx.Sound("tidal/kick", at, 4, 0.9f, 0.05f);
    {
        const Beat b(fx, 0.12f);
        const int n = fx.Extras() ? 10 : 7;
        const float phase = Rnd(fx, 0.0f, kTau);
        for (int i = 0; i < n; ++i) {  // water flung out in curling jets (the spin direction)
            const float a = phase + kTau * static_cast<float>(i) / static_cast<float>(n) + Rnd(fx, -0.2f, 0.2f);
            Gush(fx, Add(at, Scale(FromAngle(a), radius * 0.3f)), 1, radius * 2.4f, a - 0.5f, 0.2f, 30.0f, kTurq);
            Drops(fx, Add(at, Scale(FromAngle(a), radius * 0.5f)), 2, radius * 2.2f, a - 0.4f, 0.4f, 5.0f, kTurq);
        }
        Light(fx, at, radius * 0.9f, kTurq, 0.35f, 0.5f);
        fx.Shake(0.18f);
    }
    {
        const Beat b(fx, 0.25f);
        for (int i = 0; i < 4; ++i) {
            const float a = Rnd(fx, 0.0f, kTau);
            const Vector2 p = Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.6f, 0.95f)));
            bossvfx::Splash(fx, p, 16.0f, 4, a, 1.0f);
            Decal(fx, VfxSprite::WetGround, p, Rnd(fx, 30.0f, 46.0f), a, 2.6f, 0.8f);
        }
        bossvfx::Foam(fx, at, radius * 0.7f, 5);
    }
}

// ---------------------------------------------------------------------------------------------
// Nova: Leviathan Wrath of the Deep
// ---------------------------------------------------------------------------------------------
void TidalNova(EffectsSystem& fx, const std::string& style, Vector2 at, float radius) {
    (void)style;
    // Cast: the colossal column (risen during the charge) collapses; impact: the deep bursts out under it and
    // a tsunami rolls over the whole area in crests; aftermath: the area is flooded (the zone keeps it).
    Still(fx, VfxSprite::WaterSpout, Add(at, {0.0f, 20.0f}), radius * 0.5f, 0.0f, 0.4f, VfxLayer::Over, 0.6f, 0.0f, 0.95f);
    Still(fx, VfxSprite::LeviathanSpirit, Add(at, {0.0f, -radius * 0.35f}), radius * 0.36f, 0.0f, 0.9f, VfxLayer::Top, 1.25f, 0.2f, 0.85f);
    fx.Sound("tidal/roar", at, 5, 1.0f, 0.1f);
    PressureBlast(fx, at, radius * 0.45f, 0.45f, "tidal/pressure");
    Drops(fx, at, fx.Extras() ? 30 : 18, 700.0f, kUp, 1.4f, 8.0f);  // the column falling back as rain
    {
        const Beat b(fx, 0.08f);
        // owner 2026-12-13: the rolling surge lasts a little longer (crests 0.55 -> 1.0 s, a third surge)
        Tsunami(fx, at, radius * 0.22f, radius * 1.15f, 1.0f, radius * 0.24f);
        fx.Sound("tidal/tsunami", at, 5, 1.0f, 0.1f);
        fx.Shake(0.5f);
    }
    {
        const Beat b(fx, 0.38f);  // a second, lower surge behind the first
        Tsunami(fx, at, radius * 0.15f, radius * 0.95f, 0.95f, radius * 0.18f);
        Swirl(fx, at, radius * 0.9f, fx.Extras() ? 14 : 8, 0.9f);
        fx.Sound("tidal/wave_big", at, 4, 0.8f, 0.1f);
    }
    {
        const Beat b(fx, 0.8f);  // and a third swell still rolling out as the flood settles
        Tsunami(fx, at, radius * 0.3f, radius * 1.05f, 0.9f, radius * 0.15f);
        Swirl(fx, at, radius * 0.8f, fx.Extras() ? 10 : 6, 1.0f);
        fx.Sound("tidal/wave", at, 3, 0.7f, 0.1f);
    }
    for (int i = 0; i < 10; ++i) {  // the flood settles: soaked ground, foam lines
        const float a = Rnd(fx, 0.0f, kTau);
        const float d = radius * std::sqrt(Rnd(fx, 0.05f, 1.0f)) * 0.95f;
        const Beat b(fx, 0.2f + d / radius * 0.4f);
        const Vector2 p = Add(at, Scale(FromAngle(a), d));
        Decal(fx, VfxSprite::WetGround, p, Rnd(fx, 50.0f, 80.0f), a, 5.0f, 0.85f);
        bossvfx::Splash(fx, p, 20.0f, 4, a, 1.2f);
    }
    {
        const Beat b(fx, 0.6f);
        bossvfx::Foam(fx, at, radius * 0.8f, fx.Extras() ? 12 : 7);
        fx.Sound("tidal/wave_big", at, 4, 0.7f, 0.15f);
    }
    fx.SoundLoop("tidal/surf_loop", at, 4.0f, 3, 0.5f);
}

// ---------------------------------------------------------------------------------------------
// Ground zones: Leviathan Maelstrom, Kraken Crushing Tentacles, Tidal Prison, Kraken's Wrath
// ---------------------------------------------------------------------------------------------
void TidalZoneStart(EffectsSystem& fx, const std::string& style, Vector2 at, float radius, float duration) {
    if (style == "t_maelstrom") {
        // The sea opens: a huge whirlpool spins up, water curls race inward, the abyss glows in its eye.
        Still(fx, VfxSprite::Whirlpool, at, radius * 0.2f, Rnd(fx, 0.0f, kTau), 0.4f, VfxLayer::Under, 4.0f, 0.0f, 0.9f, -5.0f);
        PressureBlast(fx, at, radius * 0.4f, 0.15f, "tidal/whirl", true);
        Swirl(fx, at, radius, fx.Extras() ? 16 : 10, 0.9f, -1.0f, kSpray, 0.35f);
        Light(fx, at, radius * 0.8f, kAbyss, 0.6f, 0.4f, VfxLayer::Under);
        fx.Sound("tidal/roar", at, 3, 0.5f, 0.2f);
        fx.SoundLoop("tidal/whirl_loop", at, duration, 3, 0.6f);
        return;
    }
    if (style == "t_prison") {
        // A whirlpool opens and the arms rise one by one round its edge, leaning in (they stay: the zone).
        Still(fx, VfxSprite::Whirlpool, at, radius * 0.3f, Rnd(fx, 0.0f, kTau), 0.4f, VfxLayer::Under, 3.0f, 0.0f, 0.85f, -4.0f);
        Swirl(fx, at, radius, fx.Extras() ? 12 : 7, 0.9f, -1.0f, kSpray, 0.3f);
        Abyss(fx, at, radius * 0.6f, 3);
        fx.Sound("tidal/growl", at, 4, 0.8f, 0.15f);
        fx.Sound("tidal/whirl", at, 3, 0.8f, 0.05f);
        const int arms = 6;
        const float phase = Rnd(fx, 0.0f, kTau);
        for (int i = 0; i < arms; ++i) {
            const float a = phase + kTau * static_cast<float>(i) / static_cast<float>(arms);
            const Vector2 foot = Add(at, Scale(FromAngle(a), radius * 0.95f));
            const Beat b(fx, 0.06f * static_cast<float>(i));
            // leaning in toward the centre (the sprite's up points at the middle, tilted)
            Still(fx, VfxSprite::KrakenArm, foot, radius * 0.38f, (a + kPi) + kPi * 0.5f + 0.9f * (i % 2 ? 1.0f : -1.0f) * 0.4f,
                  duration, VfxLayer::Over, 1.0f, 0.08f);
            bossvfx::Splash(fx, foot, 18.0f, 5);
            Decal(fx, VfxSprite::WetGround, foot, radius * 0.28f, a, duration + 1.0f, 0.8f);
            if (i % 2 == 0) fx.Sound("tidal/tentacle_rise", foot, 3, 0.55f, 0.1f);
        }
        fx.SoundLoop("tidal/whirl_loop", at, duration, 3, 0.5f);
        return;
    }
    if (style == "t_kraken") {
        // Kraken's Wrath: the sea floods the battlefield, the Kraken itself looms up in it; the arms follow
        // (zone strikes, TidalStrikeFall).
        Still(fx, VfxSprite::KrakenSpirit, Add(at, {0.0f, -radius * 0.2f}), radius * 0.45f, 0.0f, 1.1f, VfxLayer::Under, 1.15f, 0.25f, 0.7f);
        Light(fx, at, radius * 1.0f, kDeep, 0.9f, 0.4f, VfxLayer::Under);
        Swirl(fx, at, radius, fx.Extras() ? 16 : 10, 1.0f, 1.0f);
        Tsunami(fx, at, radius * 0.1f, radius * 0.95f, 0.6f, radius * 0.18f);
        for (int i = 0; i < 6; ++i) {
            const float a = Rnd(fx, 0.0f, kTau);
            Decal(fx, VfxSprite::WetGround, Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.1f, 0.8f))), Rnd(fx, 60.0f, 90.0f), a, duration + 1.0f, 0.8f);
        }
        fx.Sound("tidal/growl", at, 5, 1.0f, 0.1f);
        fx.Sound("tidal/wave_big", at, 4, 0.85f, 0.1f);
        fx.SoundLoop("tidal/sea_loop", at, duration, 3, 0.55f);
        fx.Shake(0.3f);
        return;
    }
    // Crushing Tentacles: the water boils, then arms burst up round the spot and slam in one after another.
    Abyss(fx, at, radius * 0.6f, 3);
    bossvfx::Bubbles(fx, at, radius * 0.6f, fx.Extras() ? 10 : 6);
    Decal(fx, VfxSprite::WetGround, at, radius * 0.9f, Rnd(fx, 0.0f, kTau), duration + 1.5f, 0.85f);
    fx.Sound("tidal/growl", at, 3, 0.6f, 0.2f);
    const int arms = 5;
    const float phase = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < arms; ++i) {
        const float a = phase + kTau * static_cast<float>(i) / static_cast<float>(arms) + Rnd(fx, -0.2f, 0.2f);
        const Vector2 foot = Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.8f, 1.0f)));
        const Beat b(fx, 0.07f * static_cast<float>(i));
        ArmSlam(fx, foot, Add(at, Scale(FromAngle(a + kPi), radius * 0.2f)), radius * 0.42f, 0.16f, i % 2 == 0);
        const Beat c(fx, 0.16f);
        fx.Shake(0.1f);
    }
    {
        const Beat b(fx, 0.5f);
        PressureBlast(fx, at, radius * 0.6f, 0.2f, "tidal/pressure", true);
    }
    fx.SoundLoop("tidal/surf_loop", at, duration, 2, 0.35f);
}

void TidalStrikeFall(EffectsSystem& fx, Vector2 at, float size) {
    // Kraken's Wrath: a giant arm rears out of the flood beside the target and pounds it.
    const float a = Rnd(fx, 0.0f, kTau);
    const Vector2 foot = Add(at, Scale(FromAngle(a), 80.0f * size));
    ArmSlam(fx, foot, at, 70.0f * size, 0.22f, size >= 1.0f || fx.RandomUnit() < 0.4f);
    const Beat b(fx, 0.22f);
    Crest(fx, at, a + kPi + Rnd(fx, -0.4f, 0.4f), 40.0f * size, 90.0f * size, 0.35f, false);
    Crest(fx, at, a + Rnd(fx, -0.4f, 0.4f), 34.0f * size, 70.0f * size, 0.35f, false);
    Light(fx, at, 90.0f * size, kGlow, 0.25f, 0.45f);
    if (size >= 1.0f || fx.RandomUnit() < 0.35f) fx.Shake(0.12f);
}

void TidalFieldTick(EffectsSystem& fx, Vector2 at, float radius, float fade, int style, bool small, float dt, float& accumulator) {
    if (fade <= 0.01f) return;
    const float area = small ? 0.5f : std::clamp(radius / 120.0f, 0.6f, 2.6f);
    accumulator += dt;
    if (accumulator < 0.06f) return;
    const float step = accumulator;
    accumulator = 0.0f;
    const float k = step * area * fade;
    if (style == 1 || style == 2) {  // whirlpools: water curls racing round and in, bubbles from the eye
        if (fx.RandomUnit() < k * 9.0f) Swirl(fx, at, radius * 0.95f, 1, 0.7f, -1.0f, kSpray, 0.35f);
        if (fx.RandomUnit() < k * 4.0f) bossvfx::Bubbles(fx, at, radius * 0.25f, 1);
        if (fx.RandomUnit() < k * 3.0f) bossvfx::Foam(fx, at, radius * 0.8f, 1);
        if (style == 2 && fx.RandomUnit() < k * 1.5f) Abyss(fx, at, radius * 0.5f, 1);
        return;
    }
    if (style == 3) {  // churned water after the slams
        if (fx.RandomUnit() < k * 4.0f) bossvfx::Bubbles(fx, at, radius * 0.7f, 1);
        if (fx.RandomUnit() < k * 3.0f) bossvfx::Foam(fx, at, radius * 0.7f, 1);
        return;
    }
    // Flood (Wrath of the Deep) and the storm sea (Kraken's Wrath): foam drifting, swells, spray.
    if (fx.RandomUnit() < k * 4.0f) bossvfx::Foam(fx, at, radius * 0.85f, 1);
    if (fx.RandomUnit() < k * 2.2f) Swirl(fx, at, radius * 0.85f, 1, 0.8f, 1.0f);
    if (fx.RandomUnit() < k * 1.4f) {
        const float a = Rnd(fx, 0.0f, kTau);
        const Vector2 p = Add(at, Scale(FromAngle(a), radius * std::sqrt(fx.RandomUnit()) * 0.8f));
        // the Wrath of the Deep flood (style 4) keeps swells rolling a little longer and bigger (owner 2026-12-13)
        const bool flood = style == 4;
        Crest(fx, p, Rnd(fx, 0.0f, kTau), (radius * 0.1f + 14.0f) * (flood ? 1.3f : 1.0f), radius * (flood ? 0.35f : 0.25f),
              flood ? 0.9f : 0.5f, flood);
    }
    if (fx.RandomUnit() < k * 1.6f) {
        const Vector2 p = Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * std::sqrt(fx.RandomUnit()) * 0.85f));
        bossvfx::Splash(fx, p, 10.0f, 3);
    }
}

void TidalCollapse(EffectsSystem& fx, Vector2 at, float radius) {
    // Maelstrom: the whirlpool collapses on itself and the water pressure bursts out of its eye.
    Still(fx, VfxSprite::WaterSpout, Add(at, {0.0f, 10.0f}), radius * 0.45f, 0.0f, 0.55f, VfxLayer::Over, 1.0f, 0.15f, 0.95f);
    PressureBlast(fx, at, radius * 0.7f, 0.3f, "tidal/collapse");
    Light(fx, at, radius * 1.1f, kAbyss, 0.4f, 0.6f);
    {
        const Beat b(fx, 0.08f);
        Tsunami(fx, at, radius * 0.2f, radius * 1.0f, 0.4f, radius * 0.2f);
    }
}

// ---------------------------------------------------------------------------------------------
// Targeted: Leviathan Abyssal Bite, Kraken Abyssal Grasp
// ---------------------------------------------------------------------------------------------
void TidalBite(EffectsSystem& fx, const std::string& style, Vector2 from, Vector2 to, float targetRadius) {
    const float angle = std::atan2(to.y - from.y, to.x - from.x);
    if (style == "t_grasp") {
        // A giant arm shoots out from under the Kraken, coils round the prey and drags it back.
        const float dist = std::max(80.0f, Distance(from, to));
        const Vector2 foot = Add(from, Scale(FromAngle(angle), 20.0f));
        Still(fx, VfxSprite::KrakenArm, foot, dist / 1.5f, angle + kPi * 0.5f, 0.55f, VfxLayer::Over, 0.55f, 0.18f);
        Abyss(fx, from, 40.0f, 2);
        fx.Sound("tidal/tentacle_rise", from, 3, 0.7f, 0.06f);
        const Beat b(fx, 0.12f);
        Swirl(fx, to, std::max(40.0f, targetRadius * 1.6f), 5, 0.45f, 1.0f, kSpray);
        bossvfx::Splash(fx, to, targetRadius * 0.6f, 6);
        Drops(fx, to, 6, 260.0f, angle + kPi, 1.2f, 5.0f);
        Light(fx, to, targetRadius * 2.0f, kAbyss, 0.3f, 0.5f);
        fx.Sound("tidal/grasp", to, 4, 0.9f, 0.05f);
        for (int k = 1; k <= 4; ++k) {  // water torn up along the drag
            const Beat c(fx, 0.04f * static_cast<float>(k));
            const Vector2 p = Add(to, Scale(FromAngle(angle + kPi), dist * 0.15f * static_cast<float>(k)));
            bossvfx::Splash(fx, p, 12.0f, 3, angle + kPi, 1.0f);
            Decal(fx, VfxSprite::WetGround, p, 30.0f, angle, 2.2f, 0.75f);
        }
        fx.Shake(0.1f);
        return;
    }
    // Abyssal Bite: the abyssal head lunges (the spirit snaps over the prey), the jaws slam shut and the water
    // pressure explodes round the target.
    Facing(fx, VfxSprite::LeviathanSpirit, Sub(to, Scale(FromAngle(angle), targetRadius * 0.6f)), std::max(46.0f, targetRadius * 1.5f),
           angle - kPi * 0.5f, 0.3f, VfxLayer::Over, 0.8f, 0.3f, 0.85f);
    fx.Sound("tidal/roar", from, 3, 0.55f, 0.2f);
    const Beat b(fx, 0.1f);
    fx.Sound("tidal/jaw_snap", to, 4, 0.9f, 0.04f);
    PressureBlast(fx, to, std::max(80.0f, targetRadius * 2.4f), 0.22f, "tidal/pressure");
    const Beat c(fx, 0.05f);
    Tsunami(fx, to, targetRadius * 0.8f, targetRadius * 0.8f + 120.0f, 0.3f, 34.0f);
}

// ---------------------------------------------------------------------------------------------
// Dashes: Hippocampus Oceanic Rush, Tsunami Breaker
// ---------------------------------------------------------------------------------------------
void TidalDashStart(EffectsSystem& fx, const std::string& style, Vector2 at, float angle, bool leap) {
    (void)leap;
    if (style == "t_breaker") {
        g_breakerAngle = angle;
        const Vector2 dir = FromAngle(angle);
        const Vector2 side{-dir.y, dir.x};
        // Take-off: the hooves smash the ground and the sea bursts up under them.
        PressureBlast(fx, at, 70.0f, 0.3f, "tidal/breaker_leap", true);
        Light(fx, at, 200.0f, kTurq, 0.5f, 0.6f);
        Drops(fx, at, fx.Extras() ? 22 : 14, 520.0f, kUp, 2.0f, 7.0f, kTurq);
        Gush(fx, at, 6, 380.0f, angle + kPi, 1.4f, 40.0f, kTurq);
        // The giant wave rears up behind it: a wall of crests across the path that rolls forward with the charge.
        const int n = fx.Extras() ? 7 : 5;
        for (int i = 0; i < n; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(n - 1) - 0.5f;
            const Vector2 p = Add(Sub(at, Scale(dir, 70.0f + 30.0f * std::fabs(t))), Scale(side, t * 300.0f + Rnd(fx, -15.0f, 15.0f)));
            const Beat b(fx, 0.03f * std::fabs(t) * 2.0f);
            Facing(fx, VfxSprite::TidalWave, p, 120.0f * (1.0f - 0.55f * std::fabs(t)) * Rnd(fx, 0.9f, 1.1f), angle + Rnd(fx, -0.08f, 0.08f), 0.55f,
                   VfxLayer::Over, 1.25f, 0.2f, 1.0f, 950.0f * Rnd(fx, 0.85f, 1.0f), 0.5f);
        }
        // Fans of sea water explode behind the wall; mist off the crest.
        for (int k = 0; k < 3; ++k) {
            const Beat b(fx, 0.04f * static_cast<float>(k));
            SeaGeyser(fx, Add(Sub(at, Scale(dir, 95.0f + Rnd(fx, -25.0f, 35.0f))), Scale(side, static_cast<float>(k - 1) * 135.0f + Rnd(fx, -20.0f, 20.0f))),
                      (k == 1 ? 155.0f : 110.0f) * Rnd(fx, 0.9f, 1.1f), 0.45f, k == 1);
        }
        SeaMist(fx, Sub(at, Scale(dir, 60.0f)), 120.0f, 4);
        // The spirit of the sea warhorse bursts out of the wave ahead of the charge.
        SpiritCharge(fx, VfxSprite::HippocampusSpirit, Sub(at, Scale(dir, 20.0f)), 110.0f, angle, 0.5f, VfxLayer::Top, 1250.0f, 0.9f);
        fx.Shake(0.3f);
        fx.Sound("tidal/neigh", at, 4, 0.95f, 0.1f);
        fx.Sound("tidal/breaker_wall", at, 5, 1.0f, 0.1f);
        return;
    }
    // Oceanic Rush: the hooves dig in, seawater bursts up and wraps round the body.
    Swirl(fx, at, 50.0f, 5, 0.4f, 1.0f, kTurq);
    bossvfx::Splash(fx, at, 18.0f, 6, angle + kPi, 1.2f);
    Light(fx, at, 70.0f, kTurq, 0.3f, 0.55f);
    fx.Sound("tidal/rush", at, 3, 0.9f, 0.05f);
}

void TidalDashStep(EffectsSystem& fx, const std::string& style, Vector2 at, float angle, bool leap, float dt, float& accumulator) {
    (void)leap;
    accumulator += dt;
    const float back = angle + kPi;
    const bool breaker = style == "t_breaker";
    if (accumulator < (breaker ? 0.03f : 0.04f)) return;
    accumulator = 0.0f;
    if (breaker) {
        // The wave rides with it: the sea parts round the charge in crests flung to both sides, a heavy wake, after-
        // images of the spirit, glowing wet ground and sea-crystal chips.
        const Vector2 dir = FromAngle(angle);
        const Vector2 side{-dir.y, dir.x};
        for (float sg : {-1.0f, 1.0f}) {
            Facing(fx, VfxSprite::TidalWave, Add(Sub(at, Scale(dir, 20.0f)), Scale(side, sg * 55.0f)), 58.0f * Rnd(fx, 0.85f, 1.15f),
                   angle + sg * 1.22f, 0.4f, VfxLayer::Over, 1.2f, 0.15f, 0.95f, 260.0f, 1.0f);
        }
        Gush(fx, at, 3, 220.0f, back, 0.7f, 34.0f, kTurq);
        Drops(fx, at, 4, 300.0f, back, 1.8f, 6.0f, kTurq);
        Swirl(fx, at, 56.0f, 1, 0.35f, 1.0f, kSpray);
        if (fx.RandomUnit() < 0.5f) SpiritCharge(fx, VfxSprite::HippocampusSpirit, at, 72.0f, angle, 0.24f, VfxLayer::Over, 120.0f, 0.35f, 1.0f, 0.0f);
        Light(fx, at, 75.0f, kTurq, 0.25f, 0.45f);
        Decal(fx, VfxSprite::WetGround, at, 54.0f, Rnd(fx, 0.0f, kTau), 3.2f, 0.8f);
        bossvfx::Foam(fx, at, 30.0f, 2);
        if (fx.RandomUnit() < 0.4f) CrystalShards(fx, at, 2, 240.0f);
        if (fx.RandomUnit() < 0.3f) fx.Sound("tidal/splash", at, 2, 0.45f, 0.08f);
        return;
    }
    // A whirl of water wrapped round the charge and a wake thrown out behind; glowing wet hoof prints.
    Gush(fx, at, 1, 160.0f, back, 0.5f, 24.0f, kTurq);
    Drops(fx, at, 2, 200.0f, back, 1.4f, 5.0f, kTurq);
    Swirl(fx, at, 36.0f, 1, 0.3f, 1.0f, kSpray);
    Decal(fx, VfxSprite::WetGround, at, 30.0f, Rnd(fx, 0.0f, kTau), 2.6f, 0.75f);
    if (fx.RandomUnit() < 0.25f) fx.Sound("tidal/hoof", at, 1, 0.4f, 0.15f);
}

void TidalDashHit(EffectsSystem& fx, const std::string& style, Vector2 at) {
    (void)style;
    bossvfx::Splash(fx, at, 20.0f, 6);
    Drops(fx, at, 4, 240.0f, kUp, kTau, 5.0f, kTurq);
    Light(fx, at, 50.0f, kTurq, 0.22f, 0.5f);
    fx.Sound("tidal/hoof_hit", at, 3, 0.8f, 0.05f);
}

void TidalImpact(EffectsSystem& fx, const std::string& style, Vector2 at, float radius) {
    if (style == "t_breaker") {
        // Tsunami Breaker crashes down (reworked 2026-12-10): the whole tsunami it rode slams onto the spot.
        const float R = radius;
        const float a = g_breakerAngle;
        const Vector2 dir = FromAngle(a);
        const Vector2 side{-dir.y, dir.x};
        // 1. The slam: a flash of sea light, the pressure blast, the spirit rearing over the crater, a whirlpool
        //    torn into the ground, the whole area soaked.
        Light(fx, at, R * 1.4f, kGlow, 0.45f, 0.8f);
        Light(fx, at, R * 0.6f, WHITE, 0.16f, 0.6f);
        PressureBlast(fx, at, R * 0.7f, 0.75f, "tidal/breaker_impact");
        SpiritCharge(fx, VfxSprite::HippocampusSpirit, Add(Sub(at, Scale(dir, R * 0.12f)), Vector2{0.0f, -R * 0.22f}), R * 0.55f, a, 0.6f,
                     VfxLayer::Top, 60.0f, 0.85f, 1.15f, 0.1f, 1.5f);
        Still(fx, VfxSprite::Whirlpool, at, R * 0.55f, Rnd(fx, 0.0f, kTau), 1.6f, VfxLayer::Under, 1.4f, 0.15f, 0.85f, -5.0f);
        Decal(fx, VfxSprite::WetGround, at, R * 1.05f, Rnd(fx, 0.0f, kTau), 5.0f, 0.85f);
        for (int i = 0; i < 5; ++i) {
            const float b = Rnd(fx, 0.0f, kTau);
            Decal(fx, VfxSprite::WetGround, Add(at, Scale(FromAngle(b), R * Rnd(fx, 0.5f, 0.95f))), R * Rnd(fx, 0.35f, 0.5f), b, 4.5f, 0.8f);
        }
        CrystalShards(fx, at, fx.Extras() ? 18 : 10, R * 2.2f);
        Drops(fx, at, fx.Extras() ? 24 : 14, R * 3.2f, kUp, 2.4f, 7.0f, kTurq);
        fx.Sound("tidal/tsunami", at, 5, 0.9f, 0.1f);
        // 2. The wall of water it rode crashes down past the landing point, crests rolling on ahead.
        {
            const Beat b(fx, 0.04f);
            const int n = fx.Extras() ? 6 : 4;
            for (int i = 0; i < n; ++i) {
                const float t = static_cast<float>(i) / static_cast<float>(n - 1) - 0.5f;
                const Vector2 p = Add(Sub(at, Scale(dir, R * 0.45f)), Scale(side, t * R * 1.6f));
                Facing(fx, VfxSprite::TidalWave, p, R * 0.38f * Rnd(fx, 0.85f, 1.1f), a + Rnd(fx, -0.15f, 0.15f), 0.5f, VfxLayer::Over, 1.3f, 0.1f,
                       1.0f, R * 2.4f, 0.6f);
                bossvfx::Foam(fx, Add(at, Scale(side, t * R * 1.4f)), R * 0.2f, 2);
            }
        }
        // 3. Fans of sea water erupt one after another, spiralling out from the crater.
        const int geysers = fx.Extras() ? 12 : 8;
        const float phase = Rnd(fx, 0.0f, kTau);
        for (int i = 0; i < geysers; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(geysers - 1);
            const Vector2 p = Add(at, Scale(FromAngle(phase + 2.4f * static_cast<float>(i)), R * (0.42f + 0.62f * t) * Rnd(fx, 0.92f, 1.05f)));
            const Beat b(fx, 0.08f + 0.05f * static_cast<float>(i));
            SeaGeyser(fx, p, R * (0.46f - 0.14f * t) * Rnd(fx, 0.85f, 1.1f), 0.45f, i % 3 == 0);
            if (i % 4 == 0) fx.Shake(0.12f);
        }
        // 4. Two tsunami waves roll out of it (crests at uneven angles and starts, never a ring).
        {
            const Beat b(fx, 0.1f);
            // owner 2026-12-13: the rolling waves last a little longer (crests 0.5 -> 1.0 s, a third wave)
            Tsunami(fx, at, R * 0.2f, R * 1.3f, 1.0f, R * 0.3f);
            fx.Sound("tidal/wave_big", at, 4, 0.9f, 0.05f);
        }
        {
            const Beat b(fx, 0.5f);
            Tsunami(fx, at, R * 0.5f, R * 1.6f, 1.05f, R * 0.22f);
            fx.Sound("tidal/wave", at, 3, 0.7f, 0.05f);
        }
        {
            const Beat b(fx, 0.95f);
            Tsunami(fx, at, R * 0.4f, R * 1.4f, 0.95f, R * 0.18f);
            fx.Sound("tidal/wave", at, 3, 0.6f, 0.1f);
        }
        // 5. Mist drifts over the flooded ground; the sea thrown up rains back down.
        {
            const Beat b(fx, 0.2f);
            SeaMist(fx, at, R, fx.Extras() ? 8 : 5);
        }
        {
            const Beat b(fx, 0.55f);
            SprayRainFall(fx, at, R, fx.Extras() ? 36 : 22, 0.9f);
            fx.Sound("tidal/spray_rain", at, 3, 0.7f, 0.1f);
        }
        // 6. Aftershock: the water rushes back into the crater and bursts once more.
        {
            const Beat b(fx, 0.75f);
            PressureBlast(fx, at, R * 0.4f, 0.3f, "tidal/collapse", true);
            Swirl(fx, at, R * 0.9f, fx.Extras() ? 8 : 5, 0.9f, -1.0f, kSpray, 0.4f);
        }
        return;
    }
    PressureBlast(fx, at, radius * 0.5f, 0.15f, "tidal/splash", true);
}

// ---------------------------------------------------------------------------------------------
// Ultimate wind-ups
// ---------------------------------------------------------------------------------------------
void TidalChargeStart(EffectsSystem& fx, const std::string& style, Vector2 at) {
    fx.Sound("tidal/gather", at, 5, 0.9f, 0.15f);
    if (style == "t_wrath") {
        // The colossal water column rises round the Leviathan (it collapses into the tsunami on release).
        Still(fx, VfxSprite::WaterSpout, Add(at, {0.0f, 24.0f}), 150.0f, 0.0f, 0.84f, VfxLayer::Over, 1.25f, 0.55f, 0.95f);
        fx.Sound("tidal/column", at, 5, 1.0f, 0.05f);
        fx.Sound("tidal/roar", at, 4, 0.8f, 0.1f);
    } else if (style == "t_kraken") {
        fx.Sound("tidal/growl", at, 4, 0.8f, 0.15f);
    } else {  // Tsunami Breaker: the Hippocampus rears, the sea drains toward its hooves in a whirl
        fx.Sound("tidal/neigh", at, 4, 0.9f, 0.15f);
        Still(fx, VfxSprite::Whirlpool, at, 110.0f, 0.0f, 0.75f, VfxLayer::Under, 1.3f, 0.3f, 0.8f, -6.0f);
        Decal(fx, VfxSprite::WetGround, at, 120.0f, Rnd(fx, 0.0f, kTau), 2.5f, 0.85f);
        Light(fx, at, 150.0f, kTurq, 0.7f, 0.55f, VfxLayer::Under);
        bossvfx::Splash(fx, at, 30.0f, 8);
        SeaMist(fx, at, 90.0f, 3);
    }
}

void TidalCharge(EffectsSystem& fx, const std::string& style, Vector2 at, float radius, float progress, float dt, float& accumulator) {
    accumulator += dt;
    if (accumulator < 0.05f) return;
    accumulator = 0.0f;
    if (style == "t_wrath") {  // the sea is drawn in toward the column, the ground drains
        for (int i = 0; i < 2; ++i) {
            const float a = Rnd(fx, 0.0f, kTau);
            const Vector2 p = Add(at, Scale(FromAngle(a), radius * (0.9f - 0.5f * progress)));
            Gush(fx, p, 1, 260.0f, a + kPi + 0.5f, 0.1f, 26.0f);
        }
        Drops(fx, Add(at, {0.0f, -60.0f}), 2, 300.0f, kUp, 1.0f, 6.0f);
        if (fx.RandomUnit() < 0.35f) fx.Shake(0.05f + 0.12f * progress);
        return;
    }
    if (style == "t_kraken") {  // the water boils over the target area: bubbles, dark swirls
        bossvfx::Bubbles(fx, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * Rnd(fx, 0.0f, 0.8f))), 30.0f, 2);
        if (fx.RandomUnit() < 0.4f) Swirl(fx, at, radius * 0.8f, 1, 0.6f);
        if (fx.RandomUnit() < 0.25f) Abyss(fx, at, radius * 0.5f, 1);
        return;
    }
    // Tsunami Breaker: the sea is drawn in from all round toward the hooves, rising spray, hoof stamps that
    // splash, the ground shaking harder as the leap nears.
    for (int i = 0; i < 2; ++i) {
        const float a = Rnd(fx, 0.0f, kTau);
        const Vector2 p = Add(at, Scale(FromAngle(a), 220.0f - 150.0f * progress));
        Gush(fx, p, 1, 300.0f, a + kPi + 0.4f, 0.1f, 28.0f, kTurq);
    }
    Swirl(fx, at, 60.0f + 40.0f * progress, 1, 0.4f, 1.0f, kTurq, 0.3f);
    Drops(fx, at, 2, 200.0f + 160.0f * progress, kUp, 1.2f, 5.0f, kTurq);
    if (fx.RandomUnit() < 0.3f) {
        const Vector2 hoof = Add(at, Vector2{Rnd(fx, -30.0f, 30.0f), Rnd(fx, -24.0f, 24.0f)});
        bossvfx::Splash(fx, hoof, 16.0f, 4);
        Decal(fx, VfxSprite::WetGround, hoof, 30.0f, Rnd(fx, 0.0f, kTau), 2.0f, 0.8f);
        fx.Sound("tidal/hoof", hoof, 2, 0.6f, 0.1f);
    }
    if (fx.RandomUnit() < 0.3f) Light(fx, at, 80.0f + 70.0f * progress, kTurq, 0.2f, 0.4f);
    if (fx.RandomUnit() < 0.35f) fx.Shake(0.04f + 0.1f * progress);
}

// ---------------------------------------------------------------------------------------------
// Evolution and the always-on aura
// ---------------------------------------------------------------------------------------------
void TidalEvolution(EffectsSystem& fx, Vector2 at, float radius) {
    fx.Sound("tidal/evolve", at, 5, 1.0f, 0.5f);
    Light(fx, at, radius * 2.0f, kAbyss, 1.2f, 0.5f, VfxLayer::Under);
    Still(fx, VfxSprite::Whirlpool, at, radius * 1.2f, 0.0f, 1.2f, VfxLayer::Under, 1.6f, 0.2f, 0.85f, -4.0f);
    Swirl(fx, at, radius * 2.2f, fx.Extras() ? 20 : 12, 1.2f, -1.0f, kSpray, 0.3f);
    {
        const Beat b(fx, 0.25f);
        Still(fx, VfxSprite::WaterSpout, Add(at, {0.0f, 10.0f}), radius * 1.6f, 0.0f, 0.8f, VfxLayer::Top, 1.0f, 0.3f, 0.9f);
        PressureBlast(fx, at, radius * 1.2f, 0.5f, "tidal/pressure");
    }
    {
        const Beat b(fx, 0.45f);
        Tsunami(fx, at, radius * 0.5f, radius * 3.0f, 0.6f, radius * 0.6f);
        fx.Sound("tidal/wave_big", at, 4, 0.9f, 0.1f);
    }
}

void TidalAuraTick(EffectsSystem& fx, const std::string& petId, Vector2 at, float radius, float facing, float moving,
                   float intensity, float dt, float& accumulator, float& soundTimer) {
    accumulator += dt * intensity;
    soundTimer -= dt;
    const Vector2 fwd = FromAngle(facing);
    const Vector2 side{-fwd.y, fwd.x};
    const bool kraken = petId == "kraken";
    const bool hippo = petId == "hippocampus";
    // Movement: the Leviathan's coils slosh through water, the Kraken's arms squelch, the Hippocampus' hooves
    // leave prints of glowing water.
    if (moving > 0.3f && soundTimer <= 0.0f) {
        soundTimer = hippo ? 0.26f : (kraken ? 0.42f : 0.5f);
        fx.Sound(hippo ? "tidal/hoof" : (kraken ? "tidal/squelch" : "tidal/slither"), at, 1, hippo ? 0.3f : 0.4f, 0.2f);
        const float sg = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
        const Vector2 foot = Add(at, Add(Scale(fwd, radius * Rnd(fx, -0.3f, 0.4f)), Scale(side, sg * radius * 0.3f)));
        Decal(fx, VfxSprite::WetGround, foot, radius * (hippo ? 0.22f : 0.34f), facing, 1.4f, 0.65f);
        if (hippo) Light(fx, foot, radius * 0.35f, kTurq, 0.5f, 0.45f, VfxLayer::Under);
        else bossvfx::Splash(fx, foot, radius * 0.12f, 2);
    }
    if (accumulator < 0.05f) return;
    accumulator = 0.0f;
    const Color tint = hippo ? kTurq : kSpray;
    // Water streams coiling round the body (tangential curls), droplets and bubbles floating up off it.
    if (fx.RandomUnit() < 0.28f) Swirl(fx, at, radius * 1.1f, 1, 0.7f, kraken ? -1.0f : 1.0f, tint);
    if (fx.RandomUnit() < 0.3f) {
        const Vector2 p = Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * Rnd(fx, 0.5f, 1.0f)));
        Drops(fx, p, 1, 90.0f, kUp, 1.0f, 4.0f, tint);
    }
    if (fx.RandomUnit() < 0.18f) bossvfx::Bubbles(fx, at, radius * 0.7f, 1);
    if (petId == "leviathan" && fx.RandomUnit() < 0.25f) {  // deep-blue energy running along the spine
        const Vector2 p = Add(at, Scale(fwd, radius * Rnd(fx, -0.9f, 0.6f)));
        Light(fx, p, radius * 0.3f, kAbyss, 0.4f, 0.6f);
    }
    if (kraken && fx.RandomUnit() < 0.12f) Abyss(fx, Sub(at, Scale(fwd, radius * 0.3f)), radius * 0.4f, 1);
    if (hippo && moving > 0.3f && fx.RandomUnit() < 0.4f) {  // droplets trailing the charge, a spray off the tail
        Drops(fx, Sub(at, Scale(fwd, radius * 0.9f)), 1, 120.0f, facing + kPi, 0.7f, 4.0f, kTurq);
    }
}

}  // namespace elymon::vfx
