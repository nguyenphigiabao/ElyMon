// Mythical Pets, QUAKE batch (owner spec 2026-12-11 "ĐỢT 4 – QUAKE", docs/MYTHICAL_PETS_DESIGN.md §16): the
// presentation of the Behemoth, the World Turtle and the Gargoyle. Visual only, own RNG (EffectsSystem).
// Theme: seismic power, mountain rock and the destruction of the ground itself. Strata crack open (cracks race out
// from the impact, staggered by distance), giant boulders burst up and fall back, stone pillars and plates of strata
// heave out of the ground, dust billows and is thrown outward as a shock front, rubble is left behind.
// Every skill plays in beats (EffectsSystem::SetEmitDelay): prepare (the ground trembles, pebbles hop, the cracks
// glow), cast (the stamp, the dive, the spirit), impact (the crash: fissure, flash, shake), aftermath (dust settling,
// rubble, rocks still rolling). Rock, pillars, plates, walls and shards are solids (cel shading + ink in the
// sprites); dust and the amber glow of seismic power are energy (flat tones + capped additive light, no ink).
// No rings: fronts are dust thrown outward at uneven angles and cracks that race out at uneven lengths.
// Sounds "quake/*" (systems/QuakeAudio.cpp): grinding stone, breaking strata, deep heavy impacts, quake rumble.
#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossVfx.h"
#include "systems/CombatSystem.h"
#include "systems/EffectsSystem.h"
#include "systems/MythicVfx.h"

namespace elymon::vfx {

using namespace elymon::math;

namespace {

constexpr Color kGlow{255, 172, 62, 255};     // seismic amber (the light in the cracks)
constexpr Color kGlowHi{255, 228, 156, 255};
constexpr Color kDust{204, 180, 146, 255};
constexpr Color kDustD{150, 124, 96, 255};
constexpr Color kDustDark{108, 88, 70, 255};
constexpr Color kCrystal{96, 214, 204, 255};  // mineral crystal (World Turtle, Behemoth armour)
constexpr Color kRubbleTint{170, 150, 128, 255};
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

// Seismic light: capped (never a white-out, owner rule after the Phoenix R).
void Light(EffectsSystem& fx, Vector2 at, float size, Color c, float life, float alpha = 0.7f, VfxLayer layer = VfxLayer::Over) {
    if (layer == VfxLayer::Top) layer = VfxLayer::Over;
    alpha *= 0.5f;
    size = std::min(size, 380.0f);
    VfxSpec s;
    s.sprite = VfxSprite::SoftGlow;
    s.blend = VfxBlend::Additive;
    s.layer = layer;
    s.color0 = s.color1 = s.color2 = c;
    s.alpha0 = alpha;
    s.alpha1 = alpha * 0.5f;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = 1.15f;
    s.speedMin = s.speedMax = 0.0f;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, 1);
}

void Still(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float rotationRad, float life, VfxLayer layer,
           float sizeEnd = 1.0f, float popIn = 0.2f, float alpha = 1.0f, bool mirror = false) {
    VfxSpec s;
    s.sprite = sprite;
    s.layer = layer;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{230, 220, 206, 255};
    s.alpha0 = s.alpha1 = alpha;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = sizeEnd;
    s.popIn = popIn;
    s.speedMin = s.speedMax = 0.0f;
    s.randomAngle = false;
    s.angle = rotationRad;
    s.direction = rotationRad;
    s.mirror = mirror;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, 1, rotationRad);
}

void Decal(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float rotation, float life, float alpha = 0.9f,
           Color color = WHITE) {
    VfxDecal d;
    d.sprite = sprite;
    d.position = at;
    d.size = size;
    d.rotation = rotation;
    d.color = color;
    d.alpha = alpha;
    d.life = d.maxLife = life;
    d.fadeIn = 0.08f;
    fx.Decal(d);
}

// Billowing dust (flat tones, no ink): rolls out from `at`, hangs, settles.
void Dust(EffectsSystem& fx, Vector2 at, float radius, int count, float speed = 60.0f, float life = 1.2f, Color tint = kDust,
          float direction = 0.0f, float spread = kTau, VfxLayer layer = VfxLayer::Over) {
    VfxSpec s;
    s.sprite = VfxSprite::DustCloud;
    s.layer = layer;
    s.color0 = tint;
    s.color1 = tint;
    s.color2 = kDustD;
    s.alpha0 = 0.0f;
    s.alpha1 = 0.72f;
    s.alpha2 = 0.0f;
    s.sizeMin = radius * 0.45f;
    s.sizeMax = radius * 0.8f;
    s.sizeEnd = 1.6f;
    s.speedMin = speed * 0.4f;
    s.speedMax = speed;
    s.direction = direction;
    s.spread = spread;
    s.drag = 2.4f;
    s.spawnRadius = radius * 0.35f;
    s.spinMin = -0.6f;
    s.spinMax = 0.6f;
    s.lifeMin = life * 0.7f;
    s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, count);
}

// A shock front of dust thrown outward from `at`: puffs at uneven angles and distances, the outer ones a beat later
// (reads as a wave travelling over the ground, never a ring).
void DustFront(EffectsSystem& fx, Vector2 at, float from, float to, int count, float life = 1.0f) {
    for (int i = 0; i < count; ++i) {
        const float a = kTau * (static_cast<float>(i) + Rnd(fx, 0.0f, 0.8f)) / static_cast<float>(count);
        const float d = Rnd(fx, from, to);
        const Beat b(fx, 0.12f * (d - from) / std::max(1.0f, to - from));
        const Vector2 p = Add(at, Scale(FromAngle(a), d));
        Dust(fx, p, Rnd(fx, 44.0f, 70.0f), 1, Rnd(fx, 110.0f, 220.0f), life * Rnd(fx, 0.8f, 1.2f), i % 3 == 0 ? kDustD : kDust, a, 0.35f);
    }
}

// Sharp stone shards (solid, inked) thrown out on arcs.
void Shards(EffectsSystem& fx, Vector2 at, int count, float speed, float direction = kUp, float spread = kTau, float size = 1.0f) {
    VfxSpec s;
    s.sprite = VfxSprite::RockShard;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{220, 210, 196, 255};
    s.alpha0 = s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.sizeMin = 7.0f * size;
    s.sizeMax = 15.0f * size;
    s.sizeEnd = 0.8f;
    s.speedMin = speed * 0.45f;
    s.speedMax = speed;
    s.direction = direction;
    s.spread = spread;
    s.gravity = 820.0f;
    s.drag = 1.0f;
    s.spinMin = -9.0f;
    s.spinMax = 9.0f;
    s.lifeMin = 0.45f;
    s.lifeMax = 0.8f;
    s.essential = true;
    fx.Emit(s, at, count);
}

// Mineral crystal glints (World Turtle, Behemoth).
void Crystals(EffectsSystem& fx, Vector2 at, int count, float speed) {
    VfxSpec s;
    s.sprite = VfxSprite::QuakeCrystal;
    s.layer = VfxLayer::Over;
    s.alpha0 = s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.sizeMin = 9.0f;
    s.sizeMax = 15.0f;
    s.speedMin = speed * 0.4f;
    s.speedMax = speed;
    s.direction = kUp;
    s.spread = 2.4f;
    s.gravity = 700.0f;
    s.drag = 1.2f;
    s.spinMin = -6.0f;
    s.spinMax = 6.0f;
    s.lifeMin = 0.5f;
    s.lifeMax = 0.8f;
    fx.Emit(s, at, count);
}

// Embers of seismic glow (amber motes) escaping a crack.
void Glints(EffectsSystem& fx, Vector2 at, float radius, int count, Color tint = kGlow) {
    VfxSpec s;
    s.sprite = VfxSprite::SoftGlow;
    s.blend = VfxBlend::Additive;
    s.layer = VfxLayer::Over;
    s.color0 = kGlowHi;
    s.color1 = tint;
    s.color2 = tint;
    s.alpha0 = 0.0f;
    s.alpha1 = 0.75f;
    s.alpha2 = 0.0f;
    s.sizeMin = 4.0f;
    s.sizeMax = 8.0f;
    s.speedMin = 20.0f;
    s.speedMax = 70.0f;
    s.direction = kUp;
    s.spread = 1.4f;
    s.spawnRadius = radius;
    s.gravity = -30.0f;
    s.lifeMin = 0.4f;
    s.lifeMax = 0.8f;
    fx.Emit(s, at, count);
}

// Pebbles hopping on trembling ground (the build-up of every quake).
void Pebbles(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::Debris;
    s.layer = VfxLayer::Under;
    s.color0 = s.color1 = Color{196, 182, 164, 255};
    s.color2 = kDustD;
    s.alpha0 = s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.sizeMin = 3.0f;
    s.sizeMax = 6.0f;
    s.speedMin = 60.0f;
    s.speedMax = 140.0f;
    s.direction = kUp;
    s.spread = 0.8f;
    s.gravity = 900.0f;
    s.spawnRadius = radius;
    s.spinMin = -5.0f;
    s.spinMax = 5.0f;
    s.lifeMin = 0.22f;
    s.lifeMax = 0.34f;
    fx.Emit(s, at, count);
}

// One seismic crack racing out from `from` along `angle`: the crack opens in segments (each a beat later), light
// escapes along it, dust spurts where it splits, and a chunk heaves at its end.
void RacingCrack(EffectsSystem& fx, Vector2 from, float angle, float length, float life, bool chunk = true, float speed = 900.0f) {
    const int segs = std::max(2, static_cast<int>(length / 70.0f));
    float a = angle;
    Vector2 p = from;
    for (int i = 0; i < segs; ++i) {
        const float seg = length / static_cast<float>(segs);
        a += Rnd(fx, -0.32f, 0.32f);
        const Vector2 q = Add(p, Scale(FromAngle(a), seg));
        const Beat b(fx, (static_cast<float>(i) * seg) / speed);
        Decal(fx, VfxSprite::SeismicCrack, Lerp(p, q, 0.5f), seg * 0.32f, a, life, 0.85f, Color{196, 168, 140, 255});  // dimmed: the glow sits in the cracks, not on top
        if (fx.Extras() || i % 2 == 0) Light(fx, q, seg * 0.9f, kGlow, 0.35f, 0.4f, VfxLayer::Under);
        if (i % 2 == 1 || i == segs - 1) Dust(fx, q, 18.0f, 1, 40.0f, 0.9f, kDust, a + kPi * 0.5f, kTau);
        p = q;
    }
    if (chunk) {
        const Beat b(fx, length / speed);
        Shards(fx, p, fx.Extras() ? 5 : 3, 300.0f);
        Glints(fx, p, 8.0f, 3);
    }
}

// Cracks racing out of an impact at uneven angles and lengths.
void CrackBurst(EffectsSystem& fx, Vector2 at, float reach, int count, float life, float speed = 900.0f) {
    const float base = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < count; ++i) {
        const float a = base + kTau * static_cast<float>(i) / static_cast<float>(count) + Rnd(fx, -0.25f, 0.25f);
        RacingCrack(fx, at, a, reach * Rnd(fx, 0.55f, 1.0f), life, i % 2 == 0, speed);
    }
}

// A boulder bursting up out of the ground and falling back: the ground splits under it, it is flung up, it
// crashes down in a spray of shards and dust.
void BoulderBurst(EffectsSystem& fx, Vector2 at, float size, float rise = 1.0f) {
    Decal(fx, VfxSprite::QuakeFissure, at, size * 0.9f, Rnd(fx, 0.0f, kTau), 4.0f, 0.85f);
    Dust(fx, at, size * 0.6f, fx.Extras() ? 3 : 2, 120.0f, 1.0f);
    Shards(fx, at, fx.Extras() ? 6 : 4, 360.0f * rise, kUp, 1.6f);
    VfxSpec s;
    s.sprite = VfxSprite::QuakeBoulder;
    s.layer = VfxLayer::Over;
    s.alpha0 = s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.sizeMin = size * 0.9f;
    s.sizeMax = size * 1.1f;
    s.sizeEnd = 1.0f;
    s.popIn = 0.12f;
    s.speedMin = s.speedMax = 330.0f * rise;
    s.direction = kUp;
    s.spread = 0.25f;
    s.gravity = 1180.0f;
    s.drag = 0.4f;
    s.spinMin = -2.5f;
    s.spinMax = 2.5f;
    s.lifeMin = s.lifeMax = 0.56f;
    s.essential = true;
    fx.Emit(s, at, 1);
    fx.Sound("quake/boulder", at, 3, 0.7f, 0.06f);
    const Beat crash(fx, 0.5f);
    Shards(fx, at, fx.Extras() ? 9 : 6, 300.0f, kUp, 2.6f, 1.2f);
    Dust(fx, at, size * 0.7f, 2, 140.0f, 0.9f, kDustD);
    Decal(fx, VfxSprite::Rubble, at, size * 0.8f, Rnd(fx, 0.0f, kTau), 4.5f, 0.85f, kRubbleTint);
    fx.Sound("quake/impact", at, 2, 0.55f, 0.08f);
}

// A giant stone pillar erupting out of the ground (stays a moment, then sinks back and crumbles).
void Pillar(EffectsSystem& fx, Vector2 at, float height, float life, bool sound = true) {
    Decal(fx, VfxSprite::QuakeFissure, at, height * 0.3f, Rnd(fx, 0.0f, kTau), life + 2.0f, 0.85f);
    Still(fx, VfxSprite::StonePillar, at, height * 0.5f, Rnd(fx, -0.08f, 0.08f), life, VfxLayer::Over, 0.96f, 0.12f);
    Dust(fx, at, height * 0.3f, fx.Extras() ? 3 : 2, 150.0f, 1.0f);
    Shards(fx, Sub(at, Vector2{0.0f, height * 0.3f}), fx.Extras() ? 6 : 4, 380.0f, kUp, 1.8f);
    Light(fx, at, height * 0.6f, kGlow, 0.3f, 0.5f, VfxLayer::Under);
    if (sound) fx.Sound("quake/pillar", at, 3, 0.75f, 0.05f);
    const Beat end(fx, life * 0.85f);
    Shards(fx, Sub(at, Vector2{0.0f, height * 0.25f}), 3, 160.0f, kUp, 2.6f, 0.9f);
    Dust(fx, at, height * 0.25f, 1, 50.0f, 1.0f, kDustD);
}

// A plate of strata heaving up out of the ground at a slant (World Turtle), sinking back after `life`.
void StrataHeave(EffectsSystem& fx, Vector2 at, float size, float life, float tilt) {
    Decal(fx, VfxSprite::Rubble, at, size * 1.1f, Rnd(fx, 0.0f, kTau), life + 3.0f, 0.8f, kRubbleTint);
    Still(fx, VfxSprite::StrataPlate, at, size, tilt, life, VfxLayer::Over, 0.95f, 0.14f, 1.0f, fx.RandomUnit() < 0.5f);
    Dust(fx, at, size * 0.35f, 2, 120.0f, 1.0f);
    Shards(fx, at, fx.Extras() ? 5 : 3, 300.0f, kUp, 1.8f);
}

// The heart of every big impact: fissure + rubble + flash + dust + shards + shake.
void Crash(EffectsSystem& fx, Vector2 at, float radius, float shake, const char* sound) {
    Decal(fx, VfxSprite::QuakeFissure, at, radius * 0.75f, Rnd(fx, 0.0f, kTau), 6.0f, 0.95f);
    Decal(fx, VfxSprite::Rubble, at, radius * 0.55f, Rnd(fx, 0.0f, kTau), 6.0f, 0.85f, kRubbleTint);
    Light(fx, at, radius * 1.6f, kGlow, 0.35f, 0.8f, VfxLayer::Under);
    Light(fx, at, radius * 0.7f, kGlowHi, 0.2f, 0.7f);
    Dust(fx, at, radius * 0.5f, fx.Extras() ? 6 : 4, radius * 1.1f, 1.3f);
    Shards(fx, at, fx.Extras() ? 14 : 9, 420.0f + radius, kUp, kTau, 1.2f);
    bossvfx::Soil(fx, at, fx.Extras() ? 10 : 6, 320.0f);
    fx.Shake(shake);
    if (sound != nullptr) fx.Sound(sound, at, 5, 1.0f, 0.05f);
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// Personal hit marks
// ---------------------------------------------------------------------------------------------
void QuakeSignatureHit(EffectsSystem& fx, const std::string& petId, Vector2 at, float angle, float size, float power) {
    const float s = size * (0.8f + 0.3f * power);
    if (petId == "gargoyle") {  // stone talon rakes, chips flying
        Still(fx, VfxSprite::StoneTalon, at, s * 0.8f, angle + Rnd(fx, -0.4f, 0.4f), 0.4f, VfxLayer::Over, 1.05f, 0.08f);
        Shards(fx, at, 4, 260.0f, angle, 1.4f, 0.8f);
        return;
    }
    if (petId == "world_turtle") {  // the ground cracks under the blow, mineral glints
        Decal(fx, VfxSprite::SeismicCrack, at, s * 0.45f, angle + Rnd(fx, -0.5f, 0.5f), 2.5f, 0.85f);
        Crystals(fx, at, 2, 200.0f);
        Dust(fx, at, s * 0.5f, 1, 50.0f, 0.8f);
        return;
    }
    // Behemoth: a crushing blow, a star of cracks
    Decal(fx, VfxSprite::QuakeFissure, at, s * 0.7f, Rnd(fx, 0.0f, kTau), 2.5f, 0.8f);
    Shards(fx, at, 4, 280.0f);
    Dust(fx, at, s * 0.5f, 1, 60.0f, 0.8f);
}

// ---------------------------------------------------------------------------------------------
// Basic attacks
// ---------------------------------------------------------------------------------------------
void QuakeStrike(EffectsSystem& fx, const std::string& style, Vector2 from, Vector2 to, float petRadius, bool empowered) {
    const float angle = std::atan2(to.y - from.y, to.x - from.x);
    if (style == "q_claw") {  // Gargoyle: stone talons rake, chips fly; Statue's Vigil: it strikes like a falling statue
        const float swing = fx.RandomUnit() < 0.5f ? 0.45f : -0.45f;
        Still(fx, VfxSprite::StoneTalon, to, petRadius * (empowered ? 1.1f : 0.8f), angle + swing, 0.32f, VfxLayer::Over, 1.05f, 0.06f);
        Shards(fx, to, fx.Extras() ? 6 : 4, 300.0f, angle, 1.3f, 0.8f);
        Dust(fx, to, petRadius * 0.3f, 1, 40.0f, 0.6f);
        fx.Sound("quake/claw", to, 2, 0.65f, 0.04f);
        if (empowered) {
            const Beat b(fx, 0.04f);
            Crash(fx, to, petRadius * 1.1f, 0.14f, nullptr);
            CrackBurst(fx, to, petRadius * 1.6f, 4, 2.5f);
            fx.Sound("quake/impact", to, 3, 0.85f, 0.04f);
        }
        return;
    }
    if (style == "q_jaw") {  // World Turtle: a stone beak crushes down, the ground cracks under the target
        Decal(fx, VfxSprite::SeismicCrack, to, petRadius * 0.5f, angle + Rnd(fx, -0.4f, 0.4f), 2.5f, 0.85f);
        Shards(fx, to, fx.Extras() ? 5 : 3, 260.0f);
        Crystals(fx, to, 1, 180.0f);
        Dust(fx, to, petRadius * 0.4f, 2, 50.0f, 0.8f);
        Light(fx, to, petRadius * 1.0f, kGlow, 0.16f, 0.35f);
        fx.Sound("quake/jaw", to, 2, 0.7f, 0.04f);
        return;
    }
    // Behemoth: stone-capped tusks smash down; the blow splits the ground and clips what stands beside the target
    Decal(fx, VfxSprite::QuakeFissure, to, petRadius * 0.7f, Rnd(fx, 0.0f, kTau), 2.8f, 0.85f);
    Shards(fx, to, fx.Extras() ? 7 : 4, 320.0f, angle, 1.6f);
    Dust(fx, to, petRadius * 0.5f, 2, 80.0f, 0.9f);
    Light(fx, to, petRadius * 1.2f, kGlow, 0.16f, 0.35f);
    fx.Sound("quake/tusk", to, 2, 0.75f, 0.04f);
    fx.Shake(0.05f);
}

void QuakeShot(EffectsSystem& fx, const std::string& style, Vector2 at, float angle) {
    (void)style;
    Shards(fx, at, 3, 200.0f, angle, 0.8f, 0.8f);
}

void QuakeCast(EffectsSystem& fx, const std::string& style, Vector2 at, float angle, float petRadius) {
    (void)style;
    Dust(fx, at, petRadius * 0.6f, 2, 80.0f, 0.8f, kDust, angle, 1.2f);
    Pebbles(fx, at, petRadius, 4);
    fx.Sound("quake/grind", at, 3, 0.55f, 0.1f);
}

// ---------------------------------------------------------------------------------------------
// Tectonic Stomp (World Turtle Q): one pillar-like foot stamps down, cracks race ahead through the fan
// ---------------------------------------------------------------------------------------------
void QuakeCone(EffectsSystem& fx, const std::string& style, Vector2 origin, float angle, float spread, float range) {
    (void)style;
    const Vector2 dir = FromAngle(angle);
    const Vector2 foot = Add(origin, Scale(dir, 40.0f));
    // Lift: pebbles hop, dust lifts under the raised foot.
    Pebbles(fx, foot, 30.0f, 6);
    fx.Sound("quake/roar_turtle", origin, 3, 0.6f, 0.3f);
    const Beat stamp(fx, 0.16f);
    Crash(fx, foot, 70.0f, 0.3f, "quake/stomp");
    // The ground splits: 3-4 cracks race ahead, slabs of strata heave up along them, a boulder bursts at each end.
    const int cracks = fx.Extras() ? 4 : 3;
    for (int i = 0; i < cracks; ++i) {
        const float rel = cracks == 1 ? 0.0f : (static_cast<float>(i) / static_cast<float>(cracks - 1) - 0.5f);
        const float a = angle + rel * spread * 0.85f + Rnd(fx, -0.05f, 0.05f);
        const float reach = range * Rnd(fx, 0.8f, 1.0f);
        RacingCrack(fx, foot, a, reach, 4.0f, false, 1100.0f);
        const int slabs = 2 + (fx.Extras() ? 1 : 0);
        for (int k = 0; k < slabs; ++k) {
            const float t = (static_cast<float>(k) + 0.7f) / static_cast<float>(slabs + 0.4f);
            const Beat b(fx, t * reach / 1100.0f);
            const Vector2 p = Add(foot, Scale(FromAngle(a + Rnd(fx, -0.08f, 0.08f)), reach * t));
            StrataHeave(fx, p, Rnd(fx, 28.0f, 38.0f), 0.9f, Rnd(fx, -0.3f, 0.3f));
            if (k == 0) fx.Sound("quake/crack", p, 3, 0.75f, 0.05f);
        }
        const Beat end(fx, reach / 1100.0f);
        BoulderBurst(fx, Add(foot, Scale(FromAngle(a), reach)), 34.0f, 0.8f);
    }
    DustFront(fx, foot, 40.0f, range * 0.6f, fx.Extras() ? 10 : 6, 1.1f);
    fx.Sound("quake/rumble", Add(origin, Scale(dir, range * 0.5f)), 3, 0.75f, 0.2f);
}

// ---------------------------------------------------------------------------------------------
// Titan Slam (Behemoth Q): rears up and stamps; a quake tears out through the ground all round
// ---------------------------------------------------------------------------------------------
void QuakePulse(EffectsSystem& fx, const std::string& style, Vector2 at, float radius) {
    (void)style;
    // Rear up: the forelegs leave the ground, dust lifts, the ground already trembles.
    Pebbles(fx, at, radius * 0.4f, fx.Extras() ? 10 : 6);
    Dust(fx, at, 40.0f, 2, 40.0f, 0.8f, kDust, kUp, 1.4f, VfxLayer::Under);
    fx.Sound("quake/roar_behemoth", at, 4, 0.75f, 0.4f);
    const Beat stamp(fx, 0.22f);
    Crash(fx, at, radius * 0.45f, 0.42f, "quake/slam");
    CrackBurst(fx, at, radius * 1.05f, fx.Extras() ? 9 : 6, 4.5f, 1000.0f);
    DustFront(fx, at, radius * 0.3f, radius * 1.05f, fx.Extras() ? 16 : 10, 1.2f);
    // Rocks heave at uneven distances as the quake passes under them.
    const int rocks = fx.Extras() ? 6 : 4;
    for (int i = 0; i < rocks; ++i) {
        const float a = Rnd(fx, 0.0f, kTau);
        const float d = radius * Rnd(fx, 0.45f, 0.95f);
        const Beat b(fx, d / 1000.0f);
        BoulderBurst(fx, Add(at, Scale(FromAngle(a), d)), Rnd(fx, 30.0f, 44.0f), 0.7f);
    }
    fx.Sound("quake/rumble", at, 3, 0.8f, 0.2f);
}

// ---------------------------------------------------------------------------------------------
// Continental Collapse (World Turtle R) and Earthen Wings (Gargoyle F)
// ---------------------------------------------------------------------------------------------
void QuakeNova(EffectsSystem& fx, const std::string& style, Vector2 at, float radius) {
    if (style == "q_wings") {
        // Earthen Wings: the stone wings spread and beat down; a whirl of dust and sharp shards blasts out.
        fx.Sound("quake/wing", at, 4, 0.95f, 0.2f);
        Dust(fx, at, 50.0f, 3, 60.0f, 0.9f, kDust, kUp, 2.0f);
        const Beat beat(fx, 0.12f);
        fx.Shake(0.22f);
        Light(fx, at, radius * 0.9f, kGlow, 0.25f, 0.5f, VfxLayer::Under);
        DustFront(fx, at, 30.0f, radius, fx.Extras() ? 18 : 12, 1.4f);
        for (int i = 0; i < (fx.Extras() ? 10 : 7); ++i) {
            const float a = kTau * static_cast<float>(i) / (fx.Extras() ? 10.0f : 7.0f) + Rnd(fx, -0.2f, 0.2f);
            const Beat b(fx, Rnd(fx, 0.0f, 0.08f));
            Shards(fx, Add(at, Scale(FromAngle(a), 30.0f)), 3, radius * 2.0f, a, 0.35f, 1.1f);
        }
        CrackBurst(fx, at, radius * 0.5f, 5, 3.0f);
        fx.Sound("quake/shard", at, 3, 0.8f, 0.1f);
        return;
    }
    // Continental Collapse: the mountain on its back releases everything it stored. The spirit rears out of it,
    // three bands of strata plates heave up outward, cracks split the whole field, dust rolls out.
    Crash(fx, at, radius * 0.4f, 0.7f, "quake/collapse");
    Still(fx, VfxSprite::TurtleSpirit, Sub(at, Vector2{0.0f, radius * 0.25f}), std::min(radius * 0.42f, 170.0f), 0.0f, 1.3f, VfxLayer::Under,
          1.12f, 0.18f, 0.62f);
    Light(fx, at, radius * 1.4f, kGlow, 0.6f, 0.6f, VfxLayer::Under);
    CrackBurst(fx, at, radius * 1.05f, fx.Extras() ? 12 : 8, 6.0f, 800.0f);
    for (int band = 0; band < 3; ++band) {
        const float d0 = radius * (0.32f + 0.25f * static_cast<float>(band));
        const int n = 5 + band * 2 + (fx.Extras() ? band : 0);
        const Beat b(fx, 0.1f + 0.16f * static_cast<float>(band));
        for (int i = 0; i < n; ++i) {
            const float a = kTau * (static_cast<float>(i) + Rnd(fx, 0.0f, 0.7f)) / static_cast<float>(n);
            const float d = d0 * Rnd(fx, 0.85f, 1.15f);
            const Beat e(fx, Rnd(fx, 0.0f, 0.07f));
            StrataHeave(fx, Add(at, Scale(FromAngle(a), d)), Rnd(fx, 40.0f, 58.0f) * (1.0f + 0.15f * static_cast<float>(band)), 1.5f,
                        Rnd(fx, -0.35f, 0.35f));
        }
        fx.Sound("quake/crack", Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), d0)), 4, 0.9f, 0.05f);
        fx.Shake(0.3f);
    }
    {
        const Beat b(fx, 0.18f);
        DustFront(fx, at, radius * 0.3f, radius * 1.1f, fx.Extras() ? 22 : 14, 1.6f);
    }
    {
        const Beat b(fx, 0.6f);
        fx.Sound("quake/rumble", at, 4, 1.0f, 0.2f);
        DustFront(fx, at, radius * 0.6f, radius * 1.15f, fx.Extras() ? 12 : 8, 1.8f);
    }
}

// ---------------------------------------------------------------------------------------------
// Zones: Worldbreaker (a storm of boulders), Earth Guardian (walls)
// ---------------------------------------------------------------------------------------------
void QuakeZoneStart(EffectsSystem& fx, const std::string& style, Vector2 at, float radius, float duration) {
    if (style == "q_guardian") {
        // Earth Guardian: the turtle stamps and walls of stone burst up in a ring round it, one after another.
        Crash(fx, at, 60.0f, 0.3f, "quake/stomp");
        const int walls = std::max(8, static_cast<int>(kTau * radius / 70.0f));
        for (int i = 0; i < walls; ++i) {
            const float a = kTau * static_cast<float>(i) / static_cast<float>(walls);
            const Vector2 p = Add(at, Scale(FromAngle(a), radius));
            const Beat b(fx, 0.03f * static_cast<float>(i % (walls / 2)));
            Dust(fx, p, 26.0f, 1, 110.0f, 1.0f, kDust, a, 0.8f);
            Shards(fx, p, 2, 280.0f, kUp, 1.4f);
            if (i % 3 == 0) fx.Sound("quake/wall", p, 3, 0.7f, 0.04f);
        }
        fx.SoundLoop("quake/grind_loop", at, duration, 2, 0.35f);
        return;
    }
    // Worldbreaker: the Behemoth's spirit rises over it, one great stamp, and the quake rolls on for its duration.
    Still(fx, VfxSprite::BehemothSpirit, Sub(at, Vector2{0.0f, radius * 0.2f}), std::min(radius * 0.42f, 170.0f), 0.0f, 1.2f,
          VfxLayer::Under, 1.1f, 0.18f, 0.62f);
    Crash(fx, at, radius * 0.4f, 0.6f, "quake/slam");
    CrackBurst(fx, at, radius, fx.Extras() ? 10 : 7, duration + 2.0f, 900.0f);
    DustFront(fx, at, radius * 0.3f, radius, fx.Extras() ? 16 : 10, 1.4f);
    fx.Sound("quake/roar_behemoth", at, 4, 0.9f, 0.3f);
    fx.SoundLoop("quake/rumble_loop", at, duration, 3, 0.7f);
}

void QuakeStrikeFall(EffectsSystem& fx, Vector2 at, float size, int style) {
    if (style == quake_zone::kPillars) {  // Colossus Awakening: a giant stone pillar erupts under the target
        Pillar(fx, at, 230.0f * size, 1.3f);
        RacingCrack(fx, at, Rnd(fx, 0.0f, kTau), 90.0f * size, 3.0f, false);
        fx.Shake(0.12f);
        return;
    }
    // Worldbreaker: a giant boulder bursts up under the target and crashes back down
    Pebbles(fx, at, 30.0f, 4);
    const Beat b(fx, 0.08f);
    BoulderBurst(fx, at, 58.0f * size, 1.15f);
    fx.Shake(0.1f);
}

void QuakeCollapse(EffectsSystem& fx, Vector2 at, float radius, int style) {
    if (style == quake_zone::kShell) {
        // Fortress Shell: the turtle bursts out of its shell; the stored force is a shock front of dust and stone.
        Crash(fx, at, radius * 0.4f, 0.4f, "quake/shell_burst");
        DustFront(fx, at, radius * 0.25f, radius * 1.05f, fx.Extras() ? 16 : 10, 1.2f);
        CrackBurst(fx, at, radius * 0.9f, fx.Extras() ? 8 : 6, 3.5f, 1100.0f);
        Crystals(fx, at, fx.Extras() ? 8 : 5, 320.0f);
        Glints(fx, at, radius * 0.3f, 8);
        return;
    }
    // Worldbreaker: everything that rose collapses at once in one great seismic blast.
    Crash(fx, at, radius * 0.5f, 0.85f, "quake/collapse");
    Light(fx, at, radius * 1.5f, kGlow, 0.5f, 0.7f, VfxLayer::Under);
    CrackBurst(fx, at, radius * 1.1f, fx.Extras() ? 12 : 8, 6.0f, 1300.0f);
    for (int wave = 0; wave < 3; ++wave) {
        const Beat b(fx, 0.12f * static_cast<float>(wave));
        DustFront(fx, at, radius * (0.2f + 0.3f * static_cast<float>(wave)), radius * (0.6f + 0.3f * static_cast<float>(wave)),
                  fx.Extras() ? 12 : 8, 1.5f);
    }
    const int rubble = fx.Extras() ? 10 : 6;
    for (int i = 0; i < rubble; ++i) {
        const Vector2 p = Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * std::sqrt(fx.RandomUnit()) * 0.9f));
        const Beat b(fx, Rnd(fx, 0.0f, 0.25f));
        Decal(fx, VfxSprite::Rubble, p, Rnd(fx, 30.0f, 54.0f), Rnd(fx, 0.0f, kTau), 5.0f, 0.85f, kRubbleTint);
        Shards(fx, p, 4, 360.0f, kUp, 2.0f, 1.2f);
    }
    {
        const Beat b(fx, 0.35f);
        fx.Sound("quake/rumble", at, 4, 0.9f, 0.2f);
    }
}

void QuakeFieldTick(EffectsSystem& fx, Vector2 at, float radius, float fade, int style, bool small, float dt, float& accumulator) {
    if (fade <= 0.0f) return;
    if (style == quake_zone::kHidden) return;
    if (style == quake_zone::kRuins) {
        // The ruins settle: grit trickles off the standing rock, a little dust drifts, now and then a stone shifts.
        accumulator += dt;
        if (accumulator < 0.18f) return;
        accumulator = 0.0f;
        const Vector2 p = Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * std::sqrt(fx.RandomUnit()) * 0.9f));
        if (fx.RandomUnit() < 0.6f) Pebbles(fx, p, 14.0f, 1);
        if (fx.RandomUnit() < 0.35f) Dust(fx, p, 18.0f, 1, 20.0f, 1.4f, kDustD, 0.0f, kTau, VfxLayer::Under);
        if (fx.RandomUnit() < 0.05f) fx.Sound("quake/rubble", p, 1, 0.3f, 0.3f);
        return;
    }
    accumulator += dt;
    const float every = style == quake_zone::kWalls ? 0.12f : style == quake_zone::kDustWhirl ? 0.05f : small ? 0.3f : 0.09f;
    if (accumulator < every) return;
    accumulator = 0.0f;
    const Vector2 p = Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * std::sqrt(fx.RandomUnit()) * 0.92f));
    switch (style) {
        case quake_zone::kFortress: {  // jagged rock grinding round the Behemoth: chips and grit at the edge
            const float a = Rnd(fx, 0.0f, kTau);
            const Vector2 edge = Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.55f, 0.95f)));
            Shards(fx, edge, 1, 180.0f, a + kPi * 0.5f, 0.6f, 0.7f);
            if (fx.RandomUnit() < 0.35f) Dust(fx, edge, 16.0f, 1, 30.0f, 0.7f, kDustD, a, 0.5f, VfxLayer::Under);
            if (fx.RandomUnit() < 0.08f) fx.Sound("quake/grind", at, 1, 0.35f, 0.5f);
            break;
        }
        case quake_zone::kShell: {  // the stored force: glints rising off the shell, grit settling, a tremor
            Glints(fx, at, radius * 0.25f, 1);
            if (fx.RandomUnit() < 0.3f) Pebbles(fx, p, 12.0f, 1);
            if (fx.RandomUnit() < 0.05f) fx.Shake(0.05f);
            break;
        }
        case quake_zone::kWalls: {  // grit trickling from the walls; when they crumble at the end, rock falls
            const float a = Rnd(fx, 0.0f, kTau);
            const Vector2 w = Add(at, Scale(FromAngle(a), radius));
            if (fade < 0.95f) {
                Shards(fx, w, 2, 220.0f, kUp, 2.0f);
                Dust(fx, w, 22.0f, 1, 60.0f, 0.9f, kDustD);
                if (fx.RandomUnit() < 0.3f) fx.Sound("quake/rubble", w, 2, 0.5f, 0.15f);
            } else if (fx.RandomUnit() < 0.35f) {
                Pebbles(fx, w, 10.0f, 1);
            }
            break;
        }
        case quake_zone::kBroken: {  // the broken battlefield keeps grinding: plates shift, dust, grit
            if (fx.RandomUnit() < 0.14f) StrataHeave(fx, p, Rnd(fx, 22.0f, 32.0f), 0.8f, Rnd(fx, -0.3f, 0.3f));
            else if (fx.RandomUnit() < 0.5f) Dust(fx, p, 22.0f, 1, 30.0f, 1.0f, kDustD, 0.0f, kTau, VfxLayer::Under);
            else Pebbles(fx, p, 16.0f, 2);
            if (fx.RandomUnit() < 0.04f) fx.Sound("quake/grind", p, 1, 0.4f, 0.4f);
            break;
        }
        case quake_zone::kDustWhirl: {  // a whirl of dust and stone shards circling the spot
            const float a = Rnd(fx, 0.0f, kTau);
            const float d = radius * Rnd(fx, 0.3f, 0.95f);
            const Vector2 q = Add(at, Scale(FromAngle(a), d));
            const float tangent = a + kPi * 0.5f;
            Dust(fx, q, 24.0f, 1, 160.0f, 0.8f, fx.RandomUnit() < 0.4f ? kDustD : kDust, tangent, 0.3f);
            if (fx.RandomUnit() < 0.5f) Shards(fx, q, 1, 260.0f, tangent, 0.3f, 0.8f);
            break;
        }
        case quake_zone::kPillars: {  // around the landing: grit raining, dust
            if (fx.RandomUnit() < 0.5f) Dust(fx, p, 20.0f, 1, 30.0f, 0.9f, kDustD, 0.0f, kTau, VfxLayer::Under);
            break;
        }
        default: {  // Worldbreaker quake ground: everything trembles, pebbles hop, the cracks glow
            Pebbles(fx, p, 20.0f, 2);
            if (fx.RandomUnit() < 0.3f) Dust(fx, p, 22.0f, 1, 30.0f, 0.9f, kDustD, 0.0f, kTau, VfxLayer::Under);
            if (fx.RandomUnit() < 0.25f) Glints(fx, p, 10.0f, 1);
            if (fx.RandomUnit() < 0.06f) fx.Shake(0.06f);
            break;
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Stone Talons (Gargoyle Q): swoops onto the prey and rakes it with both talons
// ---------------------------------------------------------------------------------------------
void QuakeBite(EffectsSystem& fx, const std::string& style, Vector2 from, Vector2 to, float targetRadius) {
    (void)style;
    const float angle = std::atan2(to.y - from.y, to.x - from.x);
    // The swoop: a wing beat of dust where it took off, grit streaming along the way.
    fx.Sound("quake/wing", from, 3, 0.7f, 0.1f);
    Dust(fx, from, 30.0f, 2, 90.0f, 0.8f, kDust, angle + kPi, 1.0f);
    for (int i = 1; i < 5; ++i) Dust(fx, Lerp(from, to, static_cast<float>(i) / 5.0f), 16.0f, 1, 20.0f, 0.5f, kDustD);
    const float s = std::max(36.0f, targetRadius * 1.4f);
    Still(fx, VfxSprite::StoneTalon, to, s * 0.8f, angle - 0.4f, 0.42f, VfxLayer::Over, 1.05f, 0.06f);
    Shards(fx, to, fx.Extras() ? 12 : 8, 380.0f, kUp, kTau, 1.1f);
    Dust(fx, to, s * 0.5f, 2, 90.0f, 0.9f);
    Light(fx, to, s * 1.6f, kGlow, 0.2f, 0.45f);
    fx.Sound("quake/claw", to, 3, 0.85f, 0.03f);
    fx.Sound("quake/shard", to, 2, 0.6f, 0.06f);
    fx.Shake(0.1f);
}

void QuakeFollowUp(EffectsSystem& fx, const std::string& style, int index, Vector2 from, Vector2 to, float targetRadius) {
    (void)style;
    (void)index;
    const float angle = std::atan2(to.y - from.y, to.x - from.x);
    const float s = std::max(36.0f, targetRadius * 1.5f);
    // The second talon: the other side, harder; the stone torn off bursts over the enemies around it.
    Still(fx, VfxSprite::StoneTalon, to, s * 0.9f, angle + 0.45f, 0.45f, VfxLayer::Over, 1.05f, 0.06f, 1.0f, true);
    Decal(fx, VfxSprite::QuakeFissure, to, s * 0.8f, Rnd(fx, 0.0f, kTau), 3.0f, 0.85f);
    Shards(fx, to, fx.Extras() ? 16 : 10, 460.0f, kUp, kTau, 1.2f);
    DustFront(fx, to, 20.0f, 90.0f, 6, 0.9f);
    Light(fx, to, s * 2.0f, kGlow, 0.25f, 0.5f);
    fx.Sound("quake/claw", to, 3, 0.95f, 0.02f);
    fx.Sound("quake/impact", to, 3, 0.7f, 0.05f);
    fx.Shake(0.16f);
}

// ---------------------------------------------------------------------------------------------
// Dashes: Mountain Charge (Behemoth E), Ruinous Dive (Gargoyle E), Colossus Awakening (Gargoyle R)
// ---------------------------------------------------------------------------------------------
void QuakeDashStart(EffectsSystem& fx, const std::string& style, Vector2 at, float angle, bool leap) {
    (void)leap;
    if (style == "q_charge") {  // the Behemoth lowers its tusks and goes: the ground under it cracks, dust kicked back
        Crash(fx, at, 50.0f, 0.2f, nullptr);
        Dust(fx, at, 50.0f, fx.Extras() ? 5 : 3, 160.0f, 1.0f, kDust, angle + kPi, 1.1f);
        fx.Sound("quake/charge", at, 4, 0.95f, 0.2f);
        fx.Sound("quake/roar_behemoth", at, 3, 0.6f, 0.3f);
        return;
    }
    // The Gargoyle beats its stone wings and climbs: a downblast of dust and grit.
    const bool ult = style == "q_colossus";
    Dust(fx, at, ult ? 80.0f : 50.0f, fx.Extras() ? 6 : 4, ult ? 240.0f : 170.0f, 1.0f);
    Shards(fx, at, ult ? 8 : 4, 240.0f, kUp, kTau, 0.8f);
    Pebbles(fx, at, 40.0f, 6);
    fx.Sound("quake/wing", at, 4, ult ? 1.0f : 0.85f, 0.1f);
    fx.Sound("quake/dive_wind", at, 3, ult ? 0.9f : 0.75f, 0.1f);
    if (ult) fx.Shake(0.18f);
}

void QuakeDashStep(EffectsSystem& fx, const std::string& style, Vector2 at, float angle, bool leap, float dt, float& accumulator) {
    accumulator += dt;
    const float every = leap ? 0.05f : 0.06f;
    if (accumulator < every) return;
    accumulator = 0.0f;
    const Vector2 back = Sub(at, Scale(FromAngle(angle), 30.0f));
    if (style == "q_charge") {
        // A landslide on legs: the ground splits under each stride, rock bursts aside, dust rolls behind.
        const Vector2 side = FromAngle(angle + kPi * 0.5f);
        Decal(fx, VfxSprite::SeismicCrack, back, Rnd(fx, 22.0f, 32.0f), angle + Rnd(fx, -0.4f, 0.4f), 3.5f, 0.85f);
        Dust(fx, back, 30.0f, 1, 90.0f, 1.0f, kDust, angle + kPi, 1.2f);
        const float sg = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
        Shards(fx, Add(at, Scale(side, sg * 30.0f)), fx.Extras() ? 3 : 2, 300.0f, angle + sg * 1.2f, 0.6f);
        if (fx.RandomUnit() < 0.3f) {  // rock smashed aside in its way
            const Vector2 rock = Add(Add(at, Scale(FromAngle(angle), 40.0f)), Scale(side, sg * 46.0f));
            Decal(fx, VfxSprite::Rubble, rock, Rnd(fx, 24.0f, 36.0f), Rnd(fx, 0.0f, kTau), 4.0f, 0.8f, kRubbleTint);
            Shards(fx, rock, 4, 320.0f, angle + sg * 0.9f, 0.8f, 1.1f);
            fx.Sound("quake/rubble", rock, 2, 0.55f, 0.1f);
        }
        if (fx.RandomUnit() < 0.25f) fx.Shake(0.06f);
        return;
    }
    // Gargoyle in the air: grit streams off its wings, a shadow of dust beneath.
    const bool ult = style == "q_colossus";
    Dust(fx, back, ult ? 22.0f : 16.0f, 1, 30.0f, 0.7f, kDustD);
    if (fx.RandomUnit() < 0.5f) Shards(fx, at, 1, 100.0f, angle + kPi, 1.0f, 0.7f);
    if (ult) Glints(fx, at, 20.0f, 1);
}

void QuakeDashHit(EffectsSystem& fx, const std::string& style, Vector2 at) {
    (void)style;  // an enemy hurled aside by the charge
    Shards(fx, at, fx.Extras() ? 6 : 4, 340.0f);
    Dust(fx, at, 30.0f, 2, 120.0f, 0.9f);
    Decal(fx, VfxSprite::QuakeFissure, at, 36.0f, Rnd(fx, 0.0f, kTau), 3.0f, 0.8f);
    fx.Sound("quake/impact", at, 3, 0.8f, 0.04f);
    fx.Shake(0.08f);
}

void QuakeImpact(EffectsSystem& fx, const std::string& style, Vector2 at, float radius) {
    if (style == "q_charge") {  // the end of the charge splits the ground ahead
        Crash(fx, at, radius * 0.55f, 0.35f, "quake/slam");
        CrackBurst(fx, at, radius * 1.2f, fx.Extras() ? 6 : 4, 4.0f);
        DustFront(fx, at, radius * 0.3f, radius, fx.Extras() ? 10 : 6, 1.1f);
        return;
    }
    if (style == "q_colossus") {
        // Colossus Awakening: the Gargoyle comes down with colossal force. Its spirit crashes with it, the ground
        // shatters, a shock front of dust and a storm of rock burst out; the pillars follow (zone strikes).
        Still(fx, VfxSprite::GargoyleSpirit, Sub(at, Vector2{0.0f, radius * 0.3f}), std::min(radius * 0.48f, 180.0f), 0.0f, 0.9f,
              VfxLayer::Over, 1.12f, 0.12f, 0.66f);
        Crash(fx, at, radius * 0.6f, 0.85f, "quake/dive_crash");
        fx.Sound("quake/collapse", at, 5, 0.9f, 0.05f);
        Light(fx, at, radius * 1.6f, kGlow, 0.5f, 0.75f, VfxLayer::Under);
        CrackBurst(fx, at, radius * 1.3f, fx.Extras() ? 12 : 8, 6.0f, 1200.0f);
        for (int wave = 0; wave < 3; ++wave) {
            const Beat b(fx, 0.1f * static_cast<float>(wave));
            DustFront(fx, at, radius * (0.25f + 0.3f * static_cast<float>(wave)), radius * (0.6f + 0.35f * static_cast<float>(wave)),
                      fx.Extras() ? 12 : 8, 1.4f);
        }
        const int boulders = fx.Extras() ? 7 : 5;
        for (int i = 0; i < boulders; ++i) {  // rock thrown out of the crater
            const float a = kTau * (static_cast<float>(i) + Rnd(fx, 0.0f, 0.6f)) / static_cast<float>(boulders);
            const Beat b(fx, Rnd(fx, 0.05f, 0.2f));
            BoulderBurst(fx, Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.5f, 0.9f))), Rnd(fx, 38.0f, 56.0f), 0.9f);
        }
        Shards(fx, at, fx.Extras() ? 24 : 16, 620.0f, kUp, kTau, 1.4f);
        {
            const Beat b(fx, 0.4f);
            fx.Sound("quake/rumble", at, 4, 1.0f, 0.2f);
        }
        return;
    }
    // Ruinous Dive: it dives straight into the ground: a seismic crash and a shock front.
    Crash(fx, at, radius * 0.5f, 0.45f, "quake/dive_crash");
    CrackBurst(fx, at, radius * 1.05f, fx.Extras() ? 8 : 6, 4.5f, 1100.0f);
    DustFront(fx, at, radius * 0.3f, radius * 1.05f, fx.Extras() ? 14 : 9, 1.2f);
    const Beat b(fx, 0.25f);
    fx.Sound("quake/rumble", at, 3, 0.7f, 0.2f);
}

// ---------------------------------------------------------------------------------------------
// Ultimate wind-ups: Worldbreaker, Continental Collapse, Colossus Awakening
// ---------------------------------------------------------------------------------------------
void QuakeChargeStart(EffectsSystem& fx, const std::string& style, Vector2 at) {
    if (style == "q_colossus") {
        fx.Sound("quake/gargoyle_shriek", at, 4, 0.9f, 0.4f);
        Dust(fx, at, 50.0f, 3, 80.0f, 1.0f, kDust, kUp, 1.6f);
    } else if (style == "q_collapse") {
        fx.Sound("quake/roar_turtle", at, 4, 0.95f, 0.4f);
        Crystals(fx, at, 4, 200.0f);
    } else {
        fx.Sound("quake/roar_behemoth", at, 4, 1.0f, 0.4f);
    }
    fx.Sound("quake/grind", at, 3, 0.7f, 0.2f);
    Light(fx, at, 90.0f, kGlow, 0.5f, 0.5f, VfxLayer::Under);
}

void QuakeCharge(EffectsSystem& fx, const std::string& style, Vector2 at, float radius, float progress, float dt, float& accumulator) {
    accumulator += dt;
    if (accumulator < 0.06f) return;
    accumulator = 0.0f;
    // The ground trembles harder and harder: pebbles hop, cracks glow open, dust lifts; the Gargoyle draws rock up
    // into itself.
    const float a = Rnd(fx, 0.0f, kTau);
    const Vector2 p = Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.8f, 1.8f)));
    Pebbles(fx, p, 20.0f, 2);
    if (fx.RandomUnit() < 0.25f + 0.4f * progress) {
        Decal(fx, VfxSprite::SeismicCrack, Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.9f, 1.6f))), Rnd(fx, 18.0f, 28.0f), a, 2.0f, 0.75f);
    }
    if (style == "q_colossus") {
        VfxSpec s;  // rock drawn up toward the Gargoyle
        s.sprite = VfxSprite::RockShard;
        s.layer = VfxLayer::Over;
        s.alpha0 = 0.0f;
        s.alpha1 = 1.0f;
        s.alpha2 = 0.0f;
        s.sizeMin = 7.0f;
        s.sizeMax = 12.0f;
        s.speedMin = s.speedMax = radius * 2.2f;
        s.direction = a + kPi;
        s.spread = 0.2f;
        s.drag = 0.5f;
        s.spinMin = -4.0f;
        s.spinMax = 4.0f;
        s.lifeMin = s.lifeMax = 0.4f;
        fx.Emit(s, Add(at, Scale(FromAngle(a), radius * 1.6f)), 1);
    } else if (style == "q_collapse") {
        Glints(fx, at, radius * 0.5f, 1);
        if (fx.RandomUnit() < 0.3f) Crystals(fx, at, 1, 150.0f);
    } else {
        Dust(fx, p, 18.0f, 1, 30.0f, 0.8f, kDustD, kUp, 1.4f, VfxLayer::Under);
    }
    Glints(fx, at, radius * 0.4f, 1);
    if (fx.RandomUnit() < 0.35f) fx.Shake(0.04f + 0.12f * progress);
}

// ---------------------------------------------------------------------------------------------
// Stone Fortress (Behemoth F) and Fortress Shell (World Turtle E)
// ---------------------------------------------------------------------------------------------
void QuakeBuff(EffectsSystem& fx, const std::string& style, Vector2 at, float radius) {
    if (style == "q_shell") {
        // Fortress Shell: the head and legs draw in, the shell grinds shut, the mountain on its back glows.
        fx.Sound("quake/shell", at, 4, 0.9f, 0.2f);
        Dust(fx, at, radius * 0.5f, fx.Extras() ? 4 : 3, 90.0f, 1.0f);
        Pebbles(fx, at, radius * 0.6f, 6);
        Crystals(fx, at, 4, 220.0f);
        Light(fx, at, radius * 1.4f, kGlow, 0.6f, 0.55f, VfxLayer::Under);
        fx.Shake(0.12f);
        return;
    }
    // Stone Fortress: plates of rock grow out of the Behemoth's armour and lock into a fortress.
    fx.Sound("quake/fortress", at, 4, 0.95f, 0.2f);
    const int plates = fx.Extras() ? 8 : 6;
    for (int i = 0; i < plates; ++i) {
        const float a = kTau * (static_cast<float>(i) + Rnd(fx, 0.0f, 0.5f)) / static_cast<float>(plates);
        const Beat b(fx, 0.04f * static_cast<float>(i));
        const Vector2 p = Add(at, Scale(FromAngle(a), radius * 0.7f));
        Shards(fx, p, 2, 200.0f, a, 0.8f, 1.1f);
        Dust(fx, p, 22.0f, 1, 60.0f, 0.8f, kDustD, a, 0.6f);
    }
    Light(fx, at, radius * 1.3f, kGlow, 0.5f, 0.5f, VfxLayer::Under);
    CrackBurst(fx, at, radius * 0.9f, 5, 3.0f);
    fx.Shake(0.15f);
}

// ---------------------------------------------------------------------------------------------
// Evolution and the always-on aura
// ---------------------------------------------------------------------------------------------
void QuakeEvolution(EffectsSystem& fx, Vector2 at, float radius) {
    fx.Sound("quake/evolve", at, 5, 1.0f, 0.5f);
    Crash(fx, at, radius * 0.8f, 0.5f, "quake/slam");
    CrackBurst(fx, at, radius * 3.0f, 9, 5.0f, 900.0f);
    DustFront(fx, at, radius * 0.6f, radius * 2.8f, 14, 1.5f);
    for (int i = 0; i < 7; ++i) {
        const Beat b(fx, 0.25f + 0.06f * static_cast<float>(i));
        const float a = kTau * static_cast<float>(i) / 7.0f + 0.3f;
        Pillar(fx, Add(at, Scale(FromAngle(a), radius * 2.3f)), radius * 1.6f, 1.1f, i % 3 == 0);
    }
    Crystals(fx, at, 10, 300.0f);
}

void QuakeAuraTick(EffectsSystem& fx, const std::string& petId, Vector2 at, float radius, float facing, float moving,
                   float intensity, float dt, float& accumulator, float& soundTimer) {
    accumulator += dt * intensity;
    soundTimer -= dt;
    const Vector2 fwd = FromAngle(facing);
    const Vector2 side{-fwd.y, fwd.x};
    const bool gargoyle = petId == "gargoyle";
    // Heavy footfalls: every step shakes dust up and leaves a little crack (the Gargoyle walks lighter, wings shed grit).
    if (moving > 0.3f && soundTimer <= 0.0f) {
        soundTimer = gargoyle ? 0.36f : 0.44f;
        const float sg = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
        const Vector2 foot = Add(at, Add(Scale(fwd, radius * Rnd(fx, -0.4f, 0.5f)), Scale(side, sg * radius * 0.45f)));
        fx.Sound("quake/step", foot, 1, gargoyle ? 0.35f : 0.5f, 0.2f);
        Dust(fx, foot, gargoyle ? 16.0f : 24.0f, 1, 40.0f, 0.9f, kDust, 0.0f, kTau, VfxLayer::Under);
        if (!gargoyle) {
            Decal(fx, VfxSprite::SeismicCrack, foot, radius * 0.3f, facing + Rnd(fx, -1.0f, 1.0f), 1.6f, 0.55f);
            Pebbles(fx, foot, 12.0f, 2);
        }
    }
    if (accumulator < 0.14f) return;
    accumulator = 0.0f;
    // Dust that keeps lifting off the body / the wings, and seismic glints escaping the cracks.
    const Vector2 p = Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * Rnd(fx, 0.5f, 1.1f)));
    if (fx.RandomUnit() < 0.45f) Dust(fx, p, gargoyle ? 14.0f : 18.0f, 1, 18.0f, 1.0f, kDust, kUp, 1.2f, VfxLayer::Under);
    if (fx.RandomUnit() < 0.35f) Glints(fx, Add(at, Scale(fwd, -radius * 0.2f)), radius * 0.5f, 1);
    if (petId == "world_turtle" && fx.RandomUnit() < 0.12f) Crystals(fx, at, 1, 90.0f);
    if (gargoyle && fx.RandomUnit() < 0.3f) {
        Shards(fx, Add(at, Scale(side, (fx.RandomUnit() < 0.5f ? -1.0f : 1.0f) * radius * 0.9f)), 1, 40.0f, kUp, 1.0f, 0.6f);
    }
}

}  // namespace elymon::vfx
