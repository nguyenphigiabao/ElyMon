// Mythical Pets, VENOM batch (owner spec 2026-12-13 "ĐỢT 6 – VENOM", docs/MYTHICAL_PETS_DESIGN.md §18): the
// presentation of the Hydra, the Basilisk and the Manticore. Visual only, own RNG (EffectsSystem).
// Theme: deadly venom, corrosion, toxins, destruction from within. Toxic mist and clouds, corrosive liquid that
// eats into the ground, streams of venom spreading wide, venom building up on the target.
// Every skill plays in beats (EffectsSystem::SetEmitDelay): prepare (venom gathers, hisses), strike (bite, spit,
// gaze, sting), impact (splash, burst of gas, the ground corroding) and aftermath (pools bubbling, fumes rising,
// the ground scarred). Mist, clouds, liquid and the glow of venom are energy (flat tones, a dark violet rim, a thin
// capped additive glow, no ink); spikes, fangs, the serpent heads and the stinger are solids (cel + ink in the
// sprites). No rings: fronts are splashes and gas thrown outward at uneven angles and distances.
// The poison ticks of a Venom pet (VenomPoisonTick, every 0.5 s per victim) are seen and heard on the victim and get
// fiercer with the stacks: a hiss of acid, then crunching corrosion, then at full strength a surge of fumes.
// Sounds "venom/*" (systems/VenomAudio.cpp).
#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/CombatSystem.h"
#include "systems/EffectsSystem.h"
#include "systems/MythicVfx.h"

namespace elymon::vfx {

using namespace elymon::math;

namespace {

constexpr Color kTox{132, 214, 64, 255};      // acid green
constexpr Color kToxHi{214, 255, 140, 255};
constexpr Color kToxD{58, 116, 24, 255};
constexpr Color kVio{150, 70, 214, 255};      // venom violet
constexpr Color kVioD{70, 26, 110, 255};
constexpr Color kVioDark{38, 14, 56, 255};
constexpr Color kGaze{120, 255, 120, 255};    // the Basilisk's stare
constexpr Color kBlood{200, 48, 40, 255};
constexpr Color kStone{168, 160, 150, 255};
constexpr float kUp = -kPi * 0.5f;
constexpr float kDown = kPi * 0.5f;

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

// The glow of venom: capped (never a white-out).
void Light(EffectsSystem& fx, Vector2 at, float size, Color c, float life, float alpha = 0.6f, VfxLayer layer = VfxLayer::Over) {
    if (layer == VfxLayer::Top) layer = VfxLayer::Over;
    alpha *= 0.5f;
    size = std::min(size, 360.0f);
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
    s.color2 = Color{220, 210, 226, 255};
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

// A sprite flung along `angle` (a serpent head lunging, a spike falling).
void Fling(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float angle, float speed, float life,
           VfxLayer layer = VfxLayer::Over, float sizeEnd = 1.0f) {
    VfxSpec s;
    s.sprite = sprite;
    s.layer = layer;
    s.color0 = s.color1 = s.color2 = WHITE;
    s.alpha0 = 0.0f;
    s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = sizeEnd;
    s.speedMin = s.speedMax = speed;
    s.direction = angle;
    s.spread = 0.0f;
    s.drag = 0.0f;
    s.randomAngle = false;
    s.alignToVelocity = true;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, 1, angle);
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

// Toxic gas (flat violet tones with sickly green lights): billows out from `at`, hangs, thins.
void Gas(EffectsSystem& fx, Vector2 at, float radius, int count, float speed = 50.0f, float life = 1.4f,
         float direction = 0.0f, float spread = kTau, VfxLayer layer = VfxLayer::Over, float alpha = 0.7f) {
    VfxSpec s;
    s.sprite = VfxSprite::ToxicCloud;
    s.layer = layer;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{170, 150, 190, 255};
    s.alpha0 = 0.0f;
    s.alpha1 = alpha;
    s.alpha2 = 0.0f;
    s.sizeMin = radius * 0.45f;
    s.sizeMax = radius * 0.8f;
    s.sizeEnd = 1.55f;
    s.speedMin = speed * 0.4f;
    s.speedMax = speed;
    s.direction = direction;
    s.spread = spread;
    s.drag = 2.2f;
    s.spawnRadius = radius * 0.35f;
    s.spinMin = -0.5f;
    s.spinMax = 0.5f;
    s.lifeMin = life * 0.7f;
    s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, count);
}

// Thin toxic mist (tinted wisps low over the ground).
void Mist(EffectsSystem& fx, Vector2 at, float radius, int count, Color tint = kTox, float life = 1.2f, float rise = 18.0f) {
    VfxSpec s;
    s.sprite = VfxSprite::Mist;
    s.layer = VfxLayer::Under;
    s.color0 = s.color1 = tint;
    s.color2 = kVioD;
    s.alpha0 = 0.0f;
    s.alpha1 = 0.45f;
    s.alpha2 = 0.0f;
    s.sizeMin = radius * 0.4f;
    s.sizeMax = radius * 0.7f;
    s.sizeEnd = 1.5f;
    s.speedMin = rise * 0.4f;
    s.speedMax = rise;
    s.direction = kUp;
    s.spread = 1.6f;
    s.spawnRadius = radius * 0.5f;
    s.drag = 1.2f;
    s.lifeMin = life * 0.7f;
    s.lifeMax = life;
    fx.Emit(s, at, count);
}

// Drops of venom thrown on arcs (they fall back).
void Drops(EffectsSystem& fx, Vector2 at, int count, float speed, float direction = kUp, float spread = kTau, float size = 1.0f) {
    VfxSpec s;
    s.sprite = VfxSprite::VenomDrop;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = s.color2 = WHITE;
    s.alpha0 = s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.sizeMin = 5.0f * size;
    s.sizeMax = 10.0f * size;
    s.sizeEnd = 0.6f;
    s.speedMin = speed * 0.4f;
    s.speedMax = speed;
    s.direction = direction;
    s.spread = spread;
    s.gravity = 760.0f;
    s.drag = 0.8f;
    s.alignToVelocity = true;
    s.lifeMin = 0.35f;
    s.lifeMax = 0.6f;
    fx.Emit(s, at, count);
}

// Acid bubbles swelling and popping.
void Bubbles(EffectsSystem& fx, Vector2 at, float radius, int count, float size = 1.0f, float life = 0.6f) {
    VfxSpec s;
    s.sprite = VfxSprite::Bubble1;
    s.frames = 3;
    s.playOnce = true;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = s.color2 = WHITE;
    s.alpha0 = 0.9f;
    s.alpha1 = 1.0f;
    s.alpha2 = 0.8f;
    s.sizeMin = 4.0f * size;
    s.sizeMax = 9.0f * size;
    s.popIn = 0.15f;
    s.speedMin = 4.0f;
    s.speedMax = 14.0f;
    s.direction = kUp;
    s.spread = 0.8f;
    s.gravity = -12.0f;
    s.drag = 1.0f;
    s.spawnRadius = radius;
    s.lifeMin = life * 0.8f;
    s.lifeMax = life;
    fx.Emit(s, at, count);
}

// Motes of glowing venom drifting up.
void Motes(EffectsSystem& fx, Vector2 at, float radius, int count, Color tint = kTox, float rise = 50.0f) {
    VfxSpec s;
    s.sprite = VfxSprite::SoftGlow;
    s.blend = VfxBlend::Additive;
    s.layer = VfxLayer::Over;
    s.color0 = kToxHi;
    s.color1 = s.color2 = tint;
    s.alpha0 = 0.0f;
    s.alpha1 = 0.7f;
    s.alpha2 = 0.0f;
    s.sizeMin = 4.0f;
    s.sizeMax = 8.0f;
    s.speedMin = rise * 0.4f;
    s.speedMax = rise;
    s.direction = kUp;
    s.spread = 1.4f;
    s.spawnRadius = radius;
    s.gravity = -20.0f;
    s.lifeMin = 0.5f;
    s.lifeMax = 0.9f;
    fx.Emit(s, at, count);
}

// Stone dust and chips (the Basilisk's stare turning flesh to stone).
void StoneChips(EffectsSystem& fx, Vector2 at, int count, float speed) {
    VfxSpec s;
    s.sprite = VfxSprite::Debris;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = kStone;
    s.color2 = Color{120, 112, 104, 255};
    s.alpha0 = s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.sizeMin = 3.0f;
    s.sizeMax = 7.0f;
    s.speedMin = speed * 0.4f;
    s.speedMax = speed;
    s.direction = kUp;
    s.spread = 2.4f;
    s.gravity = 800.0f;
    s.spinMin = -6.0f;
    s.spinMax = 6.0f;
    s.lifeMin = 0.35f;
    s.lifeMax = 0.6f;
    fx.Emit(s, at, count);
}

// A splat of venom hitting the ground or a body: the splash mark, drops flung out, a puff of gas, bubbles.
void Splat(EffectsSystem& fx, Vector2 at, float size, float life = 2.5f) {
    Decal(fx, VfxSprite::VenomSplash, at, size, Rnd(fx, 0.0f, kTau), life, 0.92f);
    Drops(fx, at, fx.Extras() ? 8 : 5, 240.0f + size * 2.0f, kUp, kTau, 0.8f + size / 140.0f);
    Gas(fx, at, size * 0.6f, 1, 40.0f, 1.0f, 0.0f, kTau, VfxLayer::Over, 0.55f);
    Bubbles(fx, at, size * 0.4f, fx.Extras() ? 4 : 2);
}

// Ground eaten by acid, still glowing where it eats.
void Corrode(EffectsSystem& fx, Vector2 at, float size, float life) {
    Decal(fx, VfxSprite::CorrodeMark, at, size, Rnd(fx, 0.0f, kTau), life, 0.85f);
}

// A front of venom thrown outward from `at`: splashes at uneven angles and distances, the outer ones a beat later
// (reads as a wave of venom spreading over the ground, never a ring).
void SplashFront(EffectsSystem& fx, Vector2 at, float from, float to, int count, float life = 3.0f, float speed = 700.0f) {
    for (int i = 0; i < count; ++i) {
        const float a = kTau * (static_cast<float>(i) + Rnd(fx, 0.0f, 0.8f)) / static_cast<float>(count);
        const float d = Rnd(fx, from, to);
        const Beat b(fx, d / speed);
        const Vector2 p = Add(at, Scale(FromAngle(a), d));
        Decal(fx, VfxSprite::VenomSplash, p, Rnd(fx, 34.0f, 58.0f), a, life * Rnd(fx, 0.7f, 1.0f), 0.85f);
        if (i % 2 == 0) Gas(fx, p, 44.0f, 1, 50.0f, 1.2f, a, 0.5f);
        if (i % 3 == 0) Drops(fx, p, 3, 200.0f);
    }
}

// A torrent of venom crashing down from above onto `at` (Eternal Venom): the glob falls, then the splash.
void Torrent(EffectsSystem& fx, Vector2 at, float size, bool sound) {
    const float fall = 0.14f;
    Fling(fx, VfxSprite::VenomGlob, Sub(at, Vector2{0.0f, 260.0f}), size * 0.55f, kDown, 260.0f / fall, fall);
    const Beat b(fx, fall);
    Splat(fx, at, size, 3.0f);
    Light(fx, at, size * 1.4f, kTox, 0.3f, 0.45f, VfxLayer::Under);
    if (sound) fx.Sound("venom/torrent", at, 2, 0.6f, 0.08f);
}

// A serpent head striking along `angle` at `to` (Hydra bites), with the fang mark left behind.
void HeadStrike(EffectsSystem& fx, Vector2 to, float angle, float size, float life = 0.22f) {
    const Vector2 start = Sub(to, Scale(FromAngle(angle), size * 1.1f));
    Fling(fx, VfxSprite::SerpentHead, start, size, angle, size * 0.9f / life, life, VfxLayer::Over, 1.05f);
    const Beat b(fx, life * 0.8f);
    Decal(fx, VfxSprite::FangMark, to, size * 0.45f, angle + kPi * 0.5f, 2.0f, 0.9f);
    Drops(fx, to, fx.Extras() ? 5 : 3, 220.0f, angle, 1.4f);
}

// A giant venom spike raining down and driving into the ground (Plague Execution).
void SpikeFall(EffectsSystem& fx, Vector2 at, float height, bool sound) {
    const float fall = 0.16f;
    const float tilt = Rnd(fx, -0.25f, 0.25f);
    Fling(fx, VfxSprite::VenomSpike, Sub(at, Vector2{std::sin(tilt) * 320.0f, 320.0f}), height * 0.55f, kDown - tilt, 320.0f / fall, fall);
    const Beat b(fx, fall);
    Still(fx, VfxSprite::PlagueSpike, at, height, tilt, 2.6f, VfxLayer::Over, 0.98f, 0.08f);
    Splat(fx, at, height * 0.55f, 3.5f);
    Corrode(fx, at, height * 0.6f, 4.0f);
    if (sound) fx.Sound("venom/spike_land", at, 3, 0.75f, 0.05f);
    fx.Shake(0.06f);
}

// The heart of every big venom blast: corroded ground, a big splash, gas, glow, shake.
void Blast(EffectsSystem& fx, Vector2 at, float radius, float shake, const char* sound) {
    Corrode(fx, at, radius * 1.3f, 7.0f);
    Decal(fx, VfxSprite::VenomSplash, at, radius * 0.9f, Rnd(fx, 0.0f, kTau), 4.0f, 0.95f);
    Light(fx, at, radius * 1.6f, kTox, 0.45f, 0.6f, VfxLayer::Under);
    Light(fx, at, radius * 0.8f, kVio, 0.35f, 0.5f);
    Gas(fx, at, radius * 0.6f, fx.Extras() ? 7 : 5, radius * 1.2f, 1.6f);
    Drops(fx, at, fx.Extras() ? 16 : 10, 420.0f + radius, kUp, kTau, 1.3f);
    Bubbles(fx, at, radius * 0.5f, fx.Extras() ? 8 : 5, 1.4f);
    fx.Shake(shake);
    if (sound != nullptr) fx.Sound(sound, at, 5, 1.0f, 0.05f);
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// Signature hit (projectiles of the pet, passives)
// ---------------------------------------------------------------------------------------------
void VenomSignatureHit(EffectsSystem& fx, const std::string& petId, Vector2 at, float angle, float size, float power) {
    const float s = size * (0.8f + 0.3f * power);
    if (petId == "manticore") {  // a venom-laced rake
        Still(fx, VfxSprite::VenomRake, at, s * 0.8f, angle + Rnd(fx, -0.4f, 0.4f), 0.4f, VfxLayer::Over, 1.05f, 0.08f);
        Drops(fx, at, 3, 200.0f, angle, 1.2f);
        return;
    }
    if (petId == "basilisk") {  // the stare's mark: corrosion and a glint of green
        Corrode(fx, at, s * 0.7f, 2.5f);
        Motes(fx, at, s * 0.3f, 2, kGaze);
        return;
    }
    Decal(fx, VfxSprite::FangMark, at, s * 0.5f, angle + kPi * 0.5f, 2.0f, 0.9f);  // Hydra: a fang mark
    Drops(fx, at, 3, 200.0f, angle, 1.4f);
}

// ---------------------------------------------------------------------------------------------
// Basic attacks
// ---------------------------------------------------------------------------------------------
void VenomStrike(EffectsSystem& fx, const std::string& style, Vector2 from, Vector2 to, float petRadius, bool empowered) {
    const float angle = std::atan2(to.y - from.y, to.x - from.x);
    if (style == "v_claw") {  // Manticore: lion claws rake; Scorpion's Sting: the tail whips in over the shoulder
        const float swing = fx.RandomUnit() < 0.5f ? 0.45f : -0.45f;
        Still(fx, VfxSprite::VenomRake, to, petRadius * (empowered ? 1.0f : 0.8f), angle + swing, 0.34f, VfxLayer::Over, 1.05f, 0.06f);
        Drops(fx, to, fx.Extras() ? 5 : 3, 240.0f, angle, 1.3f);
        fx.Sound("venom/claw", to, 2, 0.65f, 0.04f);
        if (empowered) {
            const Beat b(fx, 0.06f);
            Fling(fx, VfxSprite::MantiStinger, Sub(to, Scale(FromAngle(angle), petRadius * 0.9f)), petRadius * 0.9f, angle, petRadius * 6.0f, 0.16f);
            const Beat hit(fx, 0.14f);
            Splat(fx, to, petRadius * 1.2f);
            Light(fx, to, petRadius * 1.6f, kVio, 0.25f, 0.5f);
            fx.Sound("venom/sting", to, 3, 0.85f, 0.04f);
            fx.Shake(0.06f);
        }
        return;
    }
    if (style == "v_strike") {  // Basilisk: a heavy-jawed bite; Baleful Venom: the eyes flare, flesh greys and cracks
        HeadStrike(fx, to, angle, petRadius * 0.9f, 0.18f);
        fx.Sound("venom/bite", to, 2, 0.7f, 0.04f);
        if (empowered) {
            const Beat b(fx, 0.1f);
            Still(fx, VfxSprite::GazeEye, Sub(to, Vector2{0.0f, petRadius * 1.3f}), petRadius * 0.7f, 0.0f, 0.45f, VfxLayer::Top, 1.15f, 0.12f, 0.9f);
            Corrode(fx, to, petRadius * 1.2f, 3.0f);
            StoneChips(fx, to, 5, 200.0f);
            Mist(fx, to, petRadius, 2, kGaze);
            fx.Sound("venom/gaze", to, 3, 0.55f, 0.06f);
        }
        return;
    }
    // Hydra: one of the heads strikes (the heads take turns); venom splashes round the bite.
    HeadStrike(fx, to, angle + Rnd(fx, -0.35f, 0.35f), petRadius * 0.85f);
    {
        const Beat b(fx, 0.16f);
        Decal(fx, VfxSprite::VenomSplash, to, petRadius * 1.1f, Rnd(fx, 0.0f, kTau), 1.8f, 0.7f);
        Bubbles(fx, to, petRadius * 0.4f, 2);
    }
    fx.Sound("venom/bite", to, 2, 0.7f, 0.04f);
    if (fx.RandomUnit() < 0.35f) fx.Sound("venom/hiss", from, 1, 0.4f, 0.4f);
}

void VenomShot(EffectsSystem& fx, const std::string& style, Vector2 at, float angle) {
    (void)style;
    Drops(fx, at, 3, 220.0f, angle, 0.8f);
}

void VenomCast(EffectsSystem& fx, const std::string& style, Vector2 at, float angle, float petRadius) {
    if (style == "v_spikes") {  // the scorpion tail whips forward and looses a fan of spikes
        Drops(fx, at, 6, 260.0f, angle, 1.2f);
        Gas(fx, at, petRadius * 0.6f, 2, 80.0f, 0.9f, angle, 1.0f);
        fx.Sound("venom/tail_whoosh", at, 3, 0.8f, 0.1f);
        fx.Sound("venom/spike", at, 3, 0.8f, 0.06f);
        return;
    }
    if (style == "v_spit") {  // the heads spray venom
        Mist(fx, at, petRadius, 3);
        Drops(fx, at, fx.Extras() ? 10 : 6, 320.0f, angle, 1.2f);
        Gas(fx, at, petRadius * 0.6f, 2, 90.0f, 0.9f, angle, 0.9f);
        fx.Sound("venom/spit", at, 3, 0.85f, 0.08f);
        fx.Sound("venom/hiss_many", at, 2, 0.5f, 0.3f);
        return;
    }
    Gas(fx, at, petRadius * 0.6f, 2, 60.0f, 0.9f, angle, 1.2f);
    fx.Sound("venom/hiss", at, 2, 0.6f, 0.2f);
}

// A fan of venom (no Venom skill is a cone at the moment; kept for completeness): a stream of gas and drops.
void VenomCone(EffectsSystem& fx, const std::string& style, Vector2 origin, float angle, float spread, float range) {
    (void)style;
    const int n = fx.Extras() ? 9 : 6;
    for (int i = 0; i < n; ++i) {
        const float a = angle + spread * (static_cast<float>(i) / static_cast<float>(n - 1) - 0.5f);
        const float d = range * Rnd(fx, 0.5f, 0.95f);
        const Beat b(fx, d / 900.0f);
        const Vector2 p = Add(origin, Scale(FromAngle(a), d));
        Gas(fx, p, 50.0f, 1, 60.0f, 1.2f, a, 0.5f);
        Decal(fx, VfxSprite::VenomSplash, p, Rnd(fx, 30.0f, 50.0f), a, 2.5f, 0.85f);
    }
    fx.Sound("venom/spit", origin, 3, 0.8f, 0.1f);
}

void VenomPulse(EffectsSystem& fx, const std::string& style, Vector2 at, float radius) {
    (void)style;
    SplashFront(fx, at, radius * 0.3f, radius * 0.9f, fx.Extras() ? 10 : 7);
    Gas(fx, at, radius * 0.5f, 3, radius, 1.2f);
    fx.Sound("venom/burst", at, 4, 0.8f, 0.1f);
}

// ---------------------------------------------------------------------------------------------
// Corrosive Tail (Basilisk F): the tail slams down, acid splashes out in a wave, the ground corrodes
// ---------------------------------------------------------------------------------------------
void VenomNova(EffectsSystem& fx, const std::string& style, Vector2 at, float radius) {
    (void)style;
    fx.Sound("venom/tail_slam", at, 5, 1.0f, 0.1f);
    fx.Sound("venom/hiss_low", at, 3, 0.6f, 0.3f);
    {
        const Beat b(fx, 0.12f);  // the slam lands
        Blast(fx, at, radius * 0.45f, 0.22f, nullptr);
        SplashFront(fx, at, radius * 0.3f, radius * 0.95f, fx.Extras() ? 14 : 10, 4.0f, 650.0f);
        for (int i = 0; i < (fx.Extras() ? 6 : 4); ++i) {
            const float a = Rnd(fx, 0.0f, kTau);
            const Vector2 p = Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.35f, 0.85f)));
            const Beat c(fx, 0.15f + 0.1f * static_cast<float>(i));
            Corrode(fx, p, Rnd(fx, 50.0f, 80.0f), 4.5f);
            Mist(fx, p, 40.0f, 1);
        }
    }
    {
        const Beat b(fx, 0.5f);  // the acid starts to eat
        fx.Sound("venom/sizzle", at, 3, 0.7f, 0.2f);
    }
}

// ---------------------------------------------------------------------------------------------
// Eternal Venom (Hydra R) and Death Stare (Basilisk R): the storm zones
// ---------------------------------------------------------------------------------------------
void VenomZoneStart(EffectsSystem& fx, const std::string& style, Vector2 at, float radius, float duration) {
    if (style == "v_stare") {
        // The Basilisk lets loose everything in its eyes: a vast eye opens over the field, the ground corrodes and
        // greys, everyone inside is pressed down.
        fx.Sound("venom/stare", at, 5, 1.0f, 0.3f);
        fx.SoundLoop("venom/sizzle_loop", at, duration, 3, 0.55f);
        Still(fx, VfxSprite::BasiliskSpirit, Sub(at, Vector2{0.0f, radius * 0.3f}), std::min(radius * 0.45f, 175.0f), 0.0f, 1.4f, VfxLayer::Top, 1.1f, 0.15f, 0.62f);
        Still(fx, VfxSprite::GazeEye, Sub(at, Vector2{0.0f, radius * 0.1f}), std::min(radius * 0.3f, 110.0f), 0.0f, 0.9f, VfxLayer::Top, 1.25f, 0.1f, 0.6f);
        Light(fx, at, radius * 1.5f, kGaze, 0.6f, 0.6f, VfxLayer::Under);
        Corrode(fx, at, radius * 1.6f, duration + 2.0f);
        {
            const Beat b(fx, 0.12f);
            StoneChips(fx, at, fx.Extras() ? 16 : 10, 360.0f);
            Mist(fx, at, radius, fx.Extras() ? 8 : 5, kGaze, 1.6f, 6.0f);
            fx.Shake(0.35f);
        }
        return;
    }
    if (style == "v_eternal") {
        // Every head vomits venom at once: a vast flood falls over the area and a toxic storm rises out of it.
        fx.Sound("venom/burst_big", at, 5, 1.0f, 0.3f);
        fx.Sound("venom/hiss_many", at, 4, 0.9f, 0.3f);
        fx.SoundLoop("venom/storm_loop", at, duration, 4, 0.75f);
        Still(fx, VfxSprite::HydraSpirit, Sub(at, Vector2{0.0f, radius * 0.3f}), std::min(radius * 0.4f, 160.0f), 0.0f, 1.5f, VfxLayer::Top, 1.08f, 0.15f, 0.5f);
        const int torrents = fx.Extras() ? 10 : 7;
        for (int i = 0; i < torrents; ++i) {
            const float a = kTau * (static_cast<float>(i) + Rnd(fx, 0.0f, 0.7f)) / static_cast<float>(torrents);
            const float d = radius * std::sqrt(Rnd(fx, 0.05f, 0.85f));
            const Beat b(fx, 0.04f * static_cast<float>(i));
            Torrent(fx, Add(at, Scale(FromAngle(a), d)), Rnd(fx, 70.0f, 100.0f), i % 3 == 0);
        }
        const Beat b(fx, 0.25f);
        Blast(fx, at, radius * 0.5f, 0.4f, nullptr);
        Gas(fx, at, radius * 0.7f, fx.Extras() ? 10 : 7, radius * 0.9f, 2.0f);
        return;
    }
    Gas(fx, at, radius * 0.6f, 4, radius * 0.6f, 1.4f);
    fx.Sound("venom/burst", at, 4, 0.8f, 0.2f);
}

// One strike of a storm zone (Eternal Venom torrents, Death Stare pulses, Plague spikes).
void VenomStrikeFall(EffectsSystem& fx, Vector2 at, float size, int style) {
    if (style == venom_zone::kSpikes) {
        SpikeFall(fx, at, std::max(110.0f, size * 1.4f), true);
        return;
    }
    if (style == venom_zone::kStare) {
        // The stare bears down on a spot: a lance of green light, stone dust bursting, the ground corroding.
        fx.Bolt(Sub(at, Vector2{0.0f, 300.0f}), at, Color{60, 140, 50, 200}, 10.0f, 0.18f);
        fx.Bolt(Sub(at, Vector2{0.0f, 300.0f}), at, kGaze, 4.0f, 0.15f);
        Light(fx, at, size * 1.3f, kGaze, 0.3f, 0.55f, VfxLayer::Under);
        Corrode(fx, at, size * 1.1f, 3.5f);
        StoneChips(fx, at, fx.Extras() ? 7 : 4, 260.0f);
        Mist(fx, at, size * 0.6f, 1, kGaze);
        fx.Sound("venom/gaze", at, 2, 0.5f, 0.12f);
        return;
    }
    Torrent(fx, at, std::max(70.0f, size), true);
    Gas(fx, at, size * 0.6f, 1, 60.0f, 1.4f);
}

// The end of a zone: the venom erupts one last time.
void VenomBurst(EffectsSystem& fx, Vector2 at, float radius, int style) {
    if (style == venom_zone::kStorm || style == venom_zone::kStare) {
        const bool stare = style == venom_zone::kStare;
        fx.Sound("venom/burst_big", at, 5, 1.0f, 0.3f);
        if (stare) fx.Sound("venom/stare", at, 4, 0.7f, 0.3f);
        Blast(fx, at, radius * 0.55f, stare ? 0.5f : 0.45f, nullptr);
        SplashFront(fx, at, radius * 0.25f, radius * 1.05f, fx.Extras() ? 18 : 12, 4.5f, 800.0f);
        for (int i = 0; i < (fx.Extras() ? 8 : 5); ++i) {
            const float a = Rnd(fx, 0.0f, kTau);
            const Beat b(fx, 0.08f * static_cast<float>(i));
            const Vector2 p = Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.2f, 0.8f)));
            Gas(fx, p, 70.0f, 2, 120.0f, 1.8f, kUp, 1.6f);
            Bubbles(fx, p, 30.0f, 3, 1.5f);
        }
        if (stare) {
            Still(fx, VfxSprite::GazeEye, Sub(at, Vector2{0.0f, radius * 0.1f}), std::min(radius * 0.3f, 110.0f), 0.0f, 0.6f, VfxLayer::Top, 1.5f, 0.08f, 0.65f);
            StoneChips(fx, at, fx.Extras() ? 18 : 12, 460.0f);
        }
        return;
    }
    Blast(fx, at, radius * 0.6f, 0.15f, "venom/burst");
}

// ---------------------------------------------------------------------------------------------
// Venom Bite (Hydra Q), Petrifying Gaze (Basilisk Q), Venom Claw (Manticore Q)
// ---------------------------------------------------------------------------------------------
void VenomBite(EffectsSystem& fx, const std::string& style, Vector2 from, Vector2 to, float targetRadius) {
    const float angle = std::atan2(to.y - from.y, to.x - from.x);
    if (style == "v_gaze") {
        // The Basilisk fixes its eyes on the prey: a beam of toxic light, the prey crusts grey from within.
        const Vector2 eye = Add(from, Scale(FromAngle(angle), 30.0f));
        fx.Sound("venom/gaze", to, 4, 0.95f, 0.1f);
        Still(fx, VfxSprite::GazeEye, Sub(from, Vector2{0.0f, 70.0f}), 46.0f, 0.0f, 0.55f, VfxLayer::Top, 1.2f, 0.12f, 0.9f);
        fx.Bolt(eye, to, Color{50, 120, 40, 200}, 12.0f, 0.4f);
        fx.Bolt(eye, to, kGaze, 5.0f, 0.36f);
        fx.Bolt(eye, to, kToxHi, 2.0f, 0.3f);
        Light(fx, to, targetRadius * 3.0f, kGaze, 0.45f, 0.6f);
        {
            const Beat b(fx, 0.08f);
            StoneChips(fx, to, fx.Extras() ? 10 : 6, 240.0f);
            Corrode(fx, to, targetRadius * 2.6f, 3.0f);
            Mist(fx, to, targetRadius * 1.4f, 3, kGaze);
            Motes(fx, to, targetRadius, 4, kGaze, 30.0f);
        }
        fx.Shake(0.1f);
        return;
    }
    if (style == "v_rake") {
        // The Manticore springs and rakes: the first slash, venom bleeding into the wound.
        Still(fx, VfxSprite::VenomRake, to, std::max(50.0f, targetRadius * 2.0f), angle + 0.5f, 0.36f, VfxLayer::Over, 1.05f, 0.06f);
        Drops(fx, to, fx.Extras() ? 6 : 4, 260.0f, angle, 1.4f);
        fx.Sound("venom/triple_rake", to, 4, 0.9f, 0.1f);
        fx.Sound("venom/roar", from, 3, 0.55f, 0.4f);
        return;
    }
    // Hydra Venom Bite: one head lunges far out and sinks its fangs in, venom pumped in.
    HeadStrike(fx, to, angle, std::max(56.0f, targetRadius * 2.0f), 0.2f);
    {
        const Beat b(fx, 0.18f);
        Splat(fx, to, targetRadius * 1.6f);
        Light(fx, to, targetRadius * 2.4f, kTox, 0.3f, 0.5f);
        fx.Sound("venom/inject", to, 3, 0.8f, 0.06f);
    }
    fx.Sound("venom/bite", to, 4, 0.9f, 0.05f);
    fx.Sound("venom/hiss", from, 2, 0.6f, 0.2f);
}

void VenomFollowUp(EffectsSystem& fx, const std::string& style, int index, Vector2 from, Vector2 to, float targetRadius) {
    const float angle = std::atan2(to.y - from.y, to.x - from.x);
    if (style == "v_rake") {
        const float swing = index % 2 == 1 ? -0.5f : 0.5f;
        Still(fx, VfxSprite::VenomRake, to, std::max(50.0f, targetRadius * 2.0f) * (1.0f + 0.1f * static_cast<float>(index)), angle + swing,
              0.36f, VfxLayer::Over, 1.05f, 0.06f, 1.0f, index % 2 == 1);
        Drops(fx, to, 4, 260.0f, angle + swing, 1.2f);
        if (index >= 2) {
            Splat(fx, to, targetRadius * 1.6f);
            fx.Shake(0.08f);
        }
        fx.Sound("venom/claw", to, 3, 0.8f, 0.03f);
        return;
    }
    // Hydra: another head strikes from a different side.
    const float side = (index % 2 == 1 ? 1.0f : -1.0f) * (0.5f + 0.2f * static_cast<float>(index));
    HeadStrike(fx, to, angle + side, std::max(48.0f, targetRadius * 1.7f), 0.18f);
    const Beat b(fx, 0.15f);
    Splat(fx, to, targetRadius * (1.2f + 0.2f * static_cast<float>(index)));
    fx.Sound("venom/bite", to, 3, 0.8f, 0.03f);
    if (index >= 2) fx.Sound("venom/inject", to, 3, 0.75f, 0.05f);
}

// Serpent Barrage (Hydra E): one head darting out at one target (called once per bite, a beat apart).
void VenomChain(EffectsSystem& fx, const std::string& style, Vector2 from, Vector2 to, bool last) {
    (void)style;
    const float angle = std::atan2(to.y - from.y, to.x - from.x);
    const float d = Length(Sub(to, from));
    // the neck's path: a streak of venom spray from the body to the bite
    const Vector2 mid = Add(from, Scale(Sub(to, from), 0.5f));
    Mist(fx, mid, std::max(20.0f, d * 0.15f), 1, kTox, 0.6f, 8.0f);
    HeadStrike(fx, to, angle, 54.0f, std::clamp(d / 1400.0f, 0.12f, 0.24f));
    fx.Sound("venom/bite", to, 3, 0.7f, 0.03f);
    if (fx.RandomUnit() < 0.4f) fx.Sound("venom/hiss", from, 2, 0.45f, 0.12f);
    if (last) {
        const Beat b(fx, 0.18f);
        Splat(fx, to, 70.0f);
        fx.Sound("venom/barrage", from, 3, 0.6f, 0.4f);
    }
}

// ---------------------------------------------------------------------------------------------
// Dashes: Venom Strike (Basilisk E), Scorpion Rush (Manticore E), Plague Execution (Manticore R), Venom Claw blink
// ---------------------------------------------------------------------------------------------
void VenomDashStart(EffectsSystem& fx, const std::string& style, Vector2 at, float angle, bool leap) {
    if (style == "v_rake") {  // the spring of Venom Claw
        Gas(fx, at, 40.0f, 2, 90.0f, 0.8f, angle + kPi, 1.0f);
        fx.Sound("venom/tail_whoosh", at, 2, 0.5f, 0.1f);
        return;
    }
    if (style == "v_plague") {
        // The Manticore leaps high, its tail cocked: a downblast of fumes, drops shaken off the stinger.
        Gas(fx, at, 70.0f, fx.Extras() ? 6 : 4, 220.0f, 1.2f);
        Drops(fx, at, 10, 300.0f);
        Corrode(fx, at, 90.0f, 4.0f);
        fx.Sound("venom/roar", at, 5, 1.0f, 0.3f);
        fx.Sound("venom/tail_whoosh", at, 4, 0.9f, 0.1f);
        fx.Shake(0.15f);
        return;
    }
    if (style == "v_rush") {
        Gas(fx, at, 50.0f, 3, 160.0f, 0.9f, angle + kPi, 1.1f);
        fx.Sound("venom/rush", at, 4, 0.95f, 0.2f);
        fx.Sound("venom/roar", at, 3, 0.7f, 0.4f);
        return;
    }
    // Basilisk Venom Strike: it coils and darts, hissing.
    (void)leap;
    Mist(fx, at, 50.0f, 3, kGaze);
    Gas(fx, at, 40.0f, 2, 120.0f, 0.8f, angle + kPi, 1.0f);
    fx.Sound("venom/lunge", at, 4, 0.9f, 0.15f);
    fx.Sound("venom/hiss_low", at, 3, 0.7f, 0.3f);
}

void VenomDashStep(EffectsSystem& fx, const std::string& style, Vector2 at, float angle, bool leap, float dt, float& accumulator) {
    accumulator += dt;
    const float every = leap ? 0.045f : 0.05f;
    if (accumulator < every) return;
    accumulator = 0.0f;
    const Vector2 back = Sub(at, Scale(FromAngle(angle), 30.0f));
    if (style == "v_plague") {
        // In the air: venom streams off the stinger and spatters below; giant spikes are loosed down ahead.
        Drops(fx, at, 2, 120.0f, kDown, 1.0f);
        Gas(fx, back, 26.0f, 1, 20.0f, 0.8f);
        if (fx.RandomUnit() < 0.35f) {
            const Vector2 ahead = Add(at, Add(Scale(FromAngle(angle), Rnd(fx, 60.0f, 200.0f)), Scale(FromAngle(angle + kPi * 0.5f), Rnd(fx, -120.0f, 120.0f))));
            Fling(fx, VfxSprite::VenomSpike, Sub(ahead, Vector2{0.0f, 200.0f}), 40.0f, kDown, 1200.0f, 0.16f);
            const Beat b(fx, 0.16f);
            Decal(fx, VfxSprite::VenomSplash, ahead, Rnd(fx, 30.0f, 44.0f), Rnd(fx, 0.0f, kTau), 2.5f, 0.85f);
            fx.Sound("venom/spike", ahead, 1, 0.45f, 0.1f);
        }
        return;
    }
    if (style == "v_rush") {
        // Paws tearing the ground, venom dripping from the tail, fumes in the wake.
        Gas(fx, back, 30.0f, 1, 60.0f, 0.9f, angle + kPi, 1.0f);
        if (fx.RandomUnit() < 0.6f) Drops(fx, back, 2, 140.0f);
        if (fx.RandomUnit() < 0.4f) Decal(fx, VfxSprite::VenomSplash, back, Rnd(fx, 18.0f, 28.0f), Rnd(fx, 0.0f, kTau), 2.0f, 0.75f);
        return;
    }
    if (style == "v_rake") {
        Mist(fx, back, 20.0f, 1, kVio, 0.5f);
        return;
    }
    // Basilisk: a corroded streak along its path, mist curling off it.
    Decal(fx, VfxSprite::CorrodeMark, back, Rnd(fx, 26.0f, 38.0f), angle, 3.0f, 0.7f);
    if (fx.RandomUnit() < 0.5f) Mist(fx, back, 26.0f, 1, kTox, 0.9f);
}

void VenomDashHit(EffectsSystem& fx, const std::string& style, Vector2 at) {
    (void)style;
    Splat(fx, at, 50.0f);
    fx.Sound("venom/bite", at, 2, 0.6f, 0.05f);
}

void VenomImpact(EffectsSystem& fx, const std::string& style, Vector2 at, float radius) {
    if (style == "v_plague") {
        // The dive: the stinger drives into the main target and the venom inside erupts.
        Still(fx, VfxSprite::ManticoreSpirit, Sub(at, Vector2{0.0f, radius * 0.25f}), std::min(radius * 0.42f, 180.0f), 0.0f, 1.3f, VfxLayer::Top, 1.1f, 0.12f, 0.62f);
        Fling(fx, VfxSprite::MantiStinger, Sub(at, Vector2{0.0f, radius * 0.7f}), radius * 0.7f, kDown, radius * 4.0f, 0.15f);
        fx.Sound("venom/plague", at, 5, 1.0f, 0.3f);
        const Beat b(fx, 0.12f);
        fx.Sound("venom/burst_big", at, 5, 1.0f, 0.3f);
        Blast(fx, at, radius * 0.8f, 0.55f, nullptr);
        SplashFront(fx, at, radius * 0.4f, radius * 1.6f, fx.Extras() ? 18 : 12, 5.0f, 900.0f);
        for (int i = 0; i < (fx.Extras() ? 7 : 5); ++i) {
            const Beat c(fx, 0.1f + 0.07f * static_cast<float>(i));
            const float a = Rnd(fx, 0.0f, kTau);
            const Vector2 p = Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.4f, 1.3f)));
            Gas(fx, p, 80.0f, 2, 140.0f, 2.0f, a, 1.0f);
            Corrode(fx, p, Rnd(fx, 60.0f, 90.0f), 6.0f);
        }
        return;
    }
    if (style == "v_rush") {
        // Scorpion Rush ends in a pounce and a sting.
        Fling(fx, VfxSprite::MantiStinger, Sub(at, Vector2{0.0f, 70.0f}), 60.0f, kDown, 360.0f, 0.15f);
        const Beat b(fx, 0.13f);
        Blast(fx, at, radius * 0.6f, 0.25f, nullptr);
        Still(fx, VfxSprite::VenomRake, at, radius * 0.8f, Rnd(fx, 0.0f, kTau), 0.4f, VfxLayer::Over, 1.05f, 0.06f);
        fx.Sound("venom/sting", at, 4, 1.0f, 0.1f);
        fx.Sound("venom/burst", at, 3, 0.7f, 0.1f);
        return;
    }
    // Basilisk Venom Strike: the bite at the end, venom left on the ground (the pool zone draws itself).
    HeadStrike(fx, at, Rnd(fx, 0.0f, kTau), 60.0f, 0.16f);
    const Beat b(fx, 0.12f);
    Splat(fx, at, radius * 0.9f);
    Corrode(fx, at, radius * 1.1f, 4.5f);
    fx.Sound("venom/inject", at, 4, 0.9f, 0.1f);
    fx.Sound("venom/splat", at, 3, 0.7f, 0.1f);
    fx.Shake(0.08f);
}

// ---------------------------------------------------------------------------------------------
// Ultimate charges
// ---------------------------------------------------------------------------------------------
void VenomChargeStart(EffectsSystem& fx, const std::string& style, Vector2 at) {
    if (style == "v_stare") {
        fx.Sound("venom/gaze_charge", at, 4, 1.0f, 0.3f);
        fx.Sound("venom/hiss_low", at, 4, 0.8f, 0.3f);
        Light(fx, at, 120.0f, kGaze, 0.6f, 0.5f, VfxLayer::Under);
    } else if (style == "v_plague") {
        fx.Sound("venom/roar", at, 4, 0.9f, 0.4f);
        fx.Sound("venom/tail_whoosh", at, 3, 0.6f, 0.2f);
    } else {
        fx.Sound("venom/heads_rise", at, 4, 1.0f, 0.4f);
        Light(fx, at, 120.0f, kTox, 0.6f, 0.5f, VfxLayer::Under);
    }
}

void VenomCharge(EffectsSystem& fx, const std::string& style, Vector2 at, float radius, float progress, float dt, float& accumulator) {
    accumulator += dt;
    if (accumulator < 0.06f) return;
    accumulator = 0.0f;
    const float a = Rnd(fx, 0.0f, kTau);
    if (style == "v_stare") {
        // Light and mist drawn into the eyes.
        VfxSpec s;
        s.sprite = VfxSprite::SoftGlow;
        s.blend = VfxBlend::Additive;
        s.color0 = s.color1 = s.color2 = kGaze;
        s.alpha0 = 0.0f;
        s.alpha1 = 0.6f;
        s.alpha2 = 0.0f;
        s.sizeMin = 6.0f;
        s.sizeMax = 10.0f;
        s.speedMin = s.speedMax = radius * 2.4f;
        s.direction = a + kPi;
        s.spread = 0.1f;
        s.drag = 0.4f;
        s.lifeMin = s.lifeMax = 0.38f;
        fx.Emit(s, Add(at, Scale(FromAngle(a), radius * 1.8f)), 1);
        if (fx.RandomUnit() < 0.4f) Corrode(fx, Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.8f, 1.5f))), Rnd(fx, 20.0f, 34.0f), 2.0f);
        if (fx.RandomUnit() < 0.3f) fx.Shake(0.03f + 0.08f * progress);
        return;
    }
    if (style == "v_plague") {
        Drops(fx, Sub(at, Vector2{0.0f, radius * 0.8f}), 1, 120.0f, kDown, 1.2f);
        Gas(fx, at, 30.0f, 1, 40.0f, 0.8f, kUp, 1.2f);
        if (fx.RandomUnit() < 0.3f) Motes(fx, at, radius * 0.5f, 1, kVio);
        return;
    }
    // Hydra: venom boils up round the body, the heads drip.
    Bubbles(fx, Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.6f, 1.4f))), 14.0f, 1, 1.2f);
    Drops(fx, Sub(at, Vector2{0.0f, radius * 0.9f}), 1, 100.0f, kUp, 2.0f);
    Gas(fx, at, radius * 0.5f, 1, 50.0f, 0.9f, kUp, 1.4f, VfxLayer::Over, 0.5f + 0.3f * progress);
    if (fx.RandomUnit() < 0.25f) fx.Shake(0.03f + 0.06f * progress);
}

// ---------------------------------------------------------------------------------------------
// Matter: zones, flying globs and spikes, pools, the poison ticks
// ---------------------------------------------------------------------------------------------
void VenomFieldTick(EffectsSystem& fx, Vector2 at, float radius, float fade, int style, bool small, float dt, float& accumulator) {
    if (fade <= 0.0f) return;
    accumulator += dt;
    const float every = style == venom_zone::kStorm ? 0.05f : style == venom_zone::kPlague ? 0.08f : small ? 0.22f : 0.1f;
    if (accumulator < every) return;
    accumulator = 0.0f;
    const Vector2 p = Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * std::sqrt(fx.RandomUnit()) * 0.9f));
    switch (style) {
        case venom_zone::kStorm: {
            // The toxic storm: clouds swirling round the centre, venom raining, bubbles everywhere.
            const float a = std::atan2(p.y - at.y, p.x - at.x);
            Gas(fx, p, 80.0f, 1, 110.0f, 1.6f, a + kPi * 0.5f, 0.3f, VfxLayer::Over, 0.6f * fade);
            if (fx.RandomUnit() < 0.5f) Drops(fx, Sub(p, Vector2{0.0f, 120.0f}), 1, 80.0f, kDown, 0.4f);
            if (fx.RandomUnit() < 0.4f) Bubbles(fx, p, 20.0f, 1, 1.4f);
            if (fx.RandomUnit() < 0.12f) Decal(fx, VfxSprite::VenomSplash, p, Rnd(fx, 26.0f, 40.0f), Rnd(fx, 0.0f, kTau), 2.0f, 0.7f);
            break;
        }
        case venom_zone::kStare: {
            // Pressed under the stare: green mist flattened to the ground, stone dust, motes drawn to the centre.
            Mist(fx, p, 40.0f, 1, kGaze, 1.2f, 4.0f);
            if (fx.RandomUnit() < 0.35f) StoneChips(fx, p, 1, 90.0f);
            if (fx.RandomUnit() < 0.3f) Motes(fx, p, 10.0f, 1, kGaze, 20.0f);
            break;
        }
        case venom_zone::kCorrode: {
            // Corrosive ground: acid eating in, bubbling, fumes.
            Bubbles(fx, p, 16.0f, 1, 1.1f);
            if (fx.RandomUnit() < 0.4f) Mist(fx, p, 30.0f, 1, kTox, 1.0f);
            if (fx.RandomUnit() < 0.05f) fx.Sound("venom/bubble", p, 1, 0.35f, 0.4f);
            break;
        }
        case venom_zone::kSpikes: {
            if (fx.RandomUnit() < 0.3f) Gas(fx, p, 40.0f, 1, 40.0f, 1.0f, kUp, 1.2f, VfxLayer::Over, 0.5f);
            break;
        }
        case venom_zone::kPlague: {
            // The plague left by the dive: dark fumes rolling out of the crater, venom bubbling.
            Gas(fx, p, 70.0f, 1, 50.0f, 1.8f, kUp, 1.8f, VfxLayer::Over, 0.55f * fade);
            if (fx.RandomUnit() < 0.4f) Bubbles(fx, p, 18.0f, 1, 1.3f);
            if (fx.RandomUnit() < 0.2f) Motes(fx, p, 20.0f, 1, kVio);
            if (fx.RandomUnit() < 0.04f) fx.Sound("venom/bubble", p, 1, 0.35f, 0.4f);
            break;
        }
        default: {  // a corrosive pool
            Bubbles(fx, p, small ? 8.0f : 14.0f, 1, small ? 0.8f : 1.0f);
            if (fx.RandomUnit() < 0.35f) Mist(fx, p, small ? 20.0f : 30.0f, 1, kTox, 0.9f, 10.0f);
            if (fx.RandomUnit() < 0.03f) fx.Sound("venom/sizzle", p, 1, 0.3f, 0.5f);
            break;
        }
    }
}

void VenomMythTravel(EffectsSystem& fx, Vector2 at, Vector2 velocity, float radius, int kind, float dt, float& accumulator) {
    accumulator += dt;
    if (accumulator < 0.035f) return;
    accumulator = 0.0f;
    const float back = std::atan2(-velocity.y, -velocity.x);
    if (kind == 1) {  // a spike: a thin trail of fumes and a drip
        Gas(fx, at, radius * 1.4f, 1, 20.0f, 0.5f, back, 0.4f, VfxLayer::Over, 0.4f);
        if (fx.RandomUnit() < 0.4f) Drops(fx, at, 1, 60.0f, kDown, 1.0f, 0.7f);
        return;
    }
    // a glob: a stream of drops and mist
    Drops(fx, at, 1, 80.0f, back, 0.8f, 0.8f);
    if (fx.RandomUnit() < 0.5f) Gas(fx, at, radius * 1.6f, 1, 20.0f, 0.6f, back, 0.5f, VfxLayer::Over, 0.45f);
}

void VenomPool(EffectsSystem& fx, Vector2 at, float radius, float duration) {
    (void)duration;  // the pool surface is drawn by the zone (VenomRenderer.cpp)
    Splat(fx, at, radius * 0.9f);
    fx.Sound("venom/splat", at, 3, 0.7f, 0.05f);
}

void VenomPoisonTick(EffectsSystem& fx, Vector2 at, float radius, int stacks, float damage) {
    (void)damage;
    // Seen on the victim: venom bubbling out and dripping, fumes, the flesh eaten; fiercer with the stacks.
    const float k = Clamp(static_cast<float>(stacks) / 10.0f, 0.1f, 1.0f);
    Bubbles(fx, at, radius * 0.6f, 1 + static_cast<int>(3.0f * k), 0.9f + 0.4f * k, 0.5f);
    Drops(fx, at, 1 + static_cast<int>(3.0f * k), 120.0f + 120.0f * k, kUp, 1.6f, 0.7f);
    if (stacks >= 4) Mist(fx, at, radius, 1, kTox, 0.9f, 30.0f);
    if (stacks >= 8) {
        Gas(fx, at, radius * 1.2f, 1, 60.0f, 0.9f, kUp, 1.4f, VfxLayer::Over, 0.55f);
        Light(fx, at, radius * 2.0f, kVio, 0.22f, 0.4f);
    }
    // Heard on the victim: a tick of acid with every damage tick, then crunching, then a frightening surge.
    if (stacks >= 8) {
        fx.Sound("venom/corrode_surge", at, 3, 0.8f, 0.12f);
        fx.SoundLater("venom/corrode_heavy", at, 0.14f, 2, 0.55f);  // the next wave right behind it
    } else if (stacks >= 4) {
        fx.Sound("venom/corrode_heavy", at, 2, 0.7f, 0.08f);
        fx.SoundLater("venom/corrode_hit", at, 0.12f, 1, 0.45f);
    } else {
        fx.Sound("venom/corrode_hit", at, 2, 0.55f, 0.06f);
    }
}

// ---------------------------------------------------------------------------------------------
// Evolution and the always-on aura
// ---------------------------------------------------------------------------------------------
void VenomEvolution(EffectsSystem& fx, Vector2 at, float radius) {
    fx.Sound("venom/evolve", at, 5, 1.0f, 0.5f);
    Mist(fx, at, radius * 2.0f, 6, kTox, 1.6f);
    Bubbles(fx, at, radius * 1.2f, 10, 1.6f, 1.2f);
    const Beat b(fx, 1.5f);
    Blast(fx, at, radius * 1.0f, 0.45f, nullptr);
    SplashFront(fx, at, radius * 0.6f, radius * 2.8f, 14, 4.5f);
    Gas(fx, at, radius, 8, radius * 2.0f, 2.2f);
}

void VenomAuraTick(EffectsSystem& fx, const std::string& petId, Vector2 at, float radius, float facing, float moving,
                   float intensity, float dt, float& accumulator, float& soundTimer) {
    accumulator += dt * intensity;
    soundTimer -= dt;
    const Vector2 fwd = FromAngle(facing);
    const bool hydra = petId == "hydra";
    const bool manticore = petId == "manticore";
    // Now and then a hiss (or a growl) while it moves.
    if (soundTimer <= 0.0f) {
        soundTimer = Rnd(fx, 3.5f, 6.0f);
        if (moving > 0.2f || fx.RandomUnit() < 0.4f) {
            fx.Sound(manticore ? "venom/tail_whoosh" : hydra ? "venom/hiss" : "venom/hiss_low", at, 1, manticore ? 0.3f : 0.32f, 1.0f);
        }
    }
    if (accumulator < 0.12f) return;
    accumulator = 0.0f;
    // Fumes escaping the body (violet-green), drifting up.
    const Vector2 p = Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * Rnd(fx, 0.3f, 0.9f)));
    if (fx.RandomUnit() < 0.5f) Gas(fx, p, radius * 0.4f, 1, 20.0f, 1.2f, kUp, 1.0f, VfxLayer::Over, 0.38f);
    if (hydra) {
        // Venom frothing at the mouths: bubbles and drips up front.
        const Vector2 mouths = Add(at, Scale(fwd, radius * Rnd(fx, 0.9f, 1.5f)));
        if (fx.RandomUnit() < 0.5f) Bubbles(fx, mouths, radius * 0.5f, 1, 0.8f, 0.5f);
        if (fx.RandomUnit() < 0.3f) Motes(fx, mouths, radius * 0.5f, 1);
    } else if (manticore) {
        // Drops of venom falling off the stinger and smoking where they land; the spines glow.
        const Vector2 tip = Add(at, Add(Scale(fwd, radius * 0.6f), Vector2{0.0f, -radius * 1.1f}));
        if (fx.RandomUnit() < 0.5f) {
            Drops(fx, tip, 1, 40.0f, kDown, 0.4f, 0.8f);
            const Beat b(fx, 0.25f);
            const Vector2 ground = Add(tip, Vector2{0.0f, radius * 1.1f});
            Mist(fx, ground, 14.0f, 1, kVio, 0.8f, 20.0f);
            if (fx.RandomUnit() < 0.3f) Decal(fx, VfxSprite::CorrodeMark, ground, Rnd(fx, 10.0f, 16.0f), Rnd(fx, 0.0f, kTau), 2.0f, 0.6f);
        }
        if (fx.RandomUnit() < 0.25f) Motes(fx, tip, 8.0f, 1, kVio, 30.0f);
    } else {
        // Basilisk: thin mist curling round the head and spine; the ground near it corrodes as it passes.
        if (fx.RandomUnit() < 0.4f) Mist(fx, Add(at, Scale(fwd, radius * 0.6f)), radius * 0.4f, 1, kGaze, 1.0f, 12.0f);
        if (moving > 0.3f && fx.RandomUnit() < 0.35f) {
            Decal(fx, VfxSprite::CorrodeMark, Sub(at, Scale(fwd, radius * 0.5f)), Rnd(fx, 16.0f, 26.0f), facing, 2.5f, 0.55f);
        }
    }
    (void)kToxD;
    (void)kVioDark;
    (void)kBlood;
}

}  // namespace elymon::vfx
