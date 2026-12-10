// Mythical Pets, GLACIAL batch (owner spec 2026-12-10, docs/MYTHICAL_PETS_DESIGN.md): presentation of the Yeti,
// the Glacial Qilin and the Frost Wyrm, and of the Glacial freeze (ice tomb, shatter). Visual only, own RNG
// (EffectsSystem). Theme: blizzards, cold wind, frost, ice crystals, wide freezes, heavy ice impacts.
// Every skill plays in beats (EffectsSystem::SetEmitDelay): prepare (cold gathers, ground cracks), cast (the
// spirit / body part), impact (ice bursts up, shards, shake), aftermath (blizzard, frost, mist).
// Solids (glacier ice, blocks, crystals, shards) are inked sprites; cold light, frost and snow are energy
// (flat tones + a thin capped additive glow, no ink). Main shapes are `essential`.
#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossVfx.h"
#include "systems/EffectsSystem.h"
#include "systems/MythicVfx.h"

namespace elymon::vfx {

using namespace elymon::math;

namespace {

constexpr Color kCore{232, 255, 255, 255};
constexpr Color kCyan{127, 240, 255, 255};
constexpr Color kIce{143, 205, 240, 255};
constexpr Color kBlue{70, 130, 210, 255};
constexpr Color kDeep{34, 68, 126, 255};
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

// Cold light: capped like the Magma heat light (never a white-out).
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
           float sizeEnd = 1.05f, float popIn = 0.2f, float alpha = 1.0f) {
    VfxSpec s;
    s.sprite = sprite;
    s.layer = layer;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{200, 225, 240, 255};
    s.alpha0 = s.alpha1 = alpha;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = sizeEnd;
    s.popIn = popIn;
    s.speedMin = s.speedMax = 0.0f;
    s.randomAngle = false;
    s.direction = rotationRad;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, 1, rotationRad);
}

void Facing(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float angle, float life, VfxLayer layer,
            float sizeEnd = 1.05f, float popIn = 0.2f, float alpha = 1.0f, float speed = 0.01f) {
    VfxSpec s;
    s.sprite = sprite;
    s.layer = layer;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{200, 225, 240, 255};
    s.alpha0 = s.alpha1 = alpha;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = sizeEnd;
    s.popIn = popIn;
    s.speedMin = s.speedMax = speed;
    s.spread = 0.0f;
    s.drag = 0.0f;
    s.alignToVelocity = true;
    s.randomAngle = false;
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

// Ice shards (solid, inked sprite) flung out and tumbling down.
void Shards(EffectsSystem& fx, Vector2 at, int count, float speed, float direction = kUp, float spread = kTau, float size = 7.0f) {
    VfxSpec s;
    s.sprite = VfxSprite::IceShard;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{190, 220, 240, 255};
    s.alpha0 = s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.sizeMin = size * 0.6f;
    s.sizeMax = size * 1.3f;
    s.sizeEnd = 0.7f;
    s.speedMin = speed * 0.4f;
    s.speedMax = speed;
    s.direction = direction;
    s.spread = spread;
    s.gravity = 640.0f;
    s.drag = 0.7f;
    s.spinMin = -9.0f;
    s.spinMax = 9.0f;
    s.lifeMin = 0.45f;
    s.lifeMax = 0.85f;
    s.essential = true;
    fx.Emit(s, at, count);
}

// Heavy chunks of broken glacier (crystal clusters), fewer and slower than shards.
void Chunks(EffectsSystem& fx, Vector2 at, int count, float speed, float direction = kUp, float spread = kTau, float size = 9.0f) {
    VfxSpec s;
    s.sprite = VfxSprite::IceCluster1;
    s.frames = 3;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{180, 210, 235, 255};
    s.alpha0 = s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.sizeMin = size * 0.7f;
    s.sizeMax = size * 1.3f;
    s.sizeEnd = 0.8f;
    s.speedMin = speed * 0.4f;
    s.speedMax = speed;
    s.direction = direction;
    s.spread = spread;
    s.gravity = 760.0f;
    s.drag = 0.5f;
    s.spinMin = -6.0f;
    s.spinMax = 6.0f;
    s.lifeMin = 0.5f;
    s.lifeMax = 0.9f;
    s.essential = true;
    fx.Emit(s, at, count);
}

// Cold mist low on the ground (a few drifting wisps, never a disc).
void Mist(EffectsSystem& fx, Vector2 at, float radius, int count, float alpha = 0.55f) {
    VfxSpec s;
    s.sprite = VfxSprite::IceMist;
    s.layer = VfxLayer::Under;
    s.color0 = s.color1 = Color{235, 248, 255, 255};
    s.color2 = Color{190, 220, 245, 255};
    s.alpha0 = 0.0f;
    s.alpha1 = alpha;
    s.alpha2 = 0.0f;
    s.sizeMin = radius * 0.35f;
    s.sizeMax = radius * 0.6f;
    s.sizeEnd = 1.5f;
    s.speedMin = 10.0f;
    s.speedMax = 40.0f;
    s.spawnRadius = radius * 0.7f;
    s.lifeMin = 0.9f;
    s.lifeMax = 1.6f;
    s.spinMin = -0.4f;
    s.spinMax = 0.4f;
    fx.Emit(s, at, count);
}

// Curls of blowing snow swirling round a centre (tangential gusts): a blizzard, not a ring.
void Swirl(EffectsSystem& fx, Vector2 at, float radius, int count, float life = 0.8f, float spin = 1.0f) {
    VfxSpec s;
    s.sprite = VfxSprite::BlizzardCurl;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{210, 235, 255, 255};
    s.alpha0 = 0.0f;
    s.alpha1 = 0.6f;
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
        one.direction = a + spin * kPi * 0.5f + Rnd(fx, -0.25f, 0.25f);
        one.spread = 0.0f;
        fx.Emit(one, p, 1);
    }
}

// Gusts blown out along a direction (wing beats, cold fronts).
void Gusts(EffectsSystem& fx, Vector2 at, int count, float speed, float direction, float spread, float size) {
    VfxSpec s;
    s.sprite = VfxSprite::BlizzardCurl;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{210, 235, 255, 255};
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
    s.lifeMin = 0.45f;
    s.lifeMax = 0.75f;
    fx.Emit(s, at, count);
}

// A glacier column cluster standing up out of the ground (`height` = drawn height) with its burst.
void PillarRise(EffectsSystem& fx, Vector2 at, float height, float life = 1.1f, bool sound = true) {
    Still(fx, VfxSprite::GlacialPillar, at, height * 0.5f, 0.0f, life, VfxLayer::Over, 1.0f, 0.18f);
    Light(fx, Add(at, {0.0f, -height * 0.3f}), height * 0.5f, kCyan, life * 0.5f, 0.4f);
    Shards(fx, at, fx.Extras() ? 8 : 5, height * 2.2f, kUp, 2.0f, 5.0f + height * 0.02f);
    bossvfx::Snow(fx, at, height * 0.25f, fx.Extras() ? 6 : 3, kUp, 2.4f);
    Decal(fx, VfxSprite::FrozenGround, at, height * 0.32f, Rnd(fx, 0.0f, kTau), life + 1.2f, 0.85f);
    if (sound) fx.Sound("glacial/pillar", at, 4, 0.6f, 0.05f);
}

// A giant block of glacier heaved out of the ground.
void BlockRise(EffectsSystem& fx, Vector2 at, float size, float life = 1.3f, bool sound = true) {
    Still(fx, VfxSprite::GlacialBlock, at, size, Rnd(fx, -0.08f, 0.08f), life, VfxLayer::Over, 1.0f, 0.16f);
    Chunks(fx, at, fx.Extras() ? 6 : 3, size * 5.0f, kUp, 2.2f, 6.0f + size * 0.05f);
    Shards(fx, at, 5, size * 5.0f, kUp, 2.6f, 5.0f);
    bossvfx::Snow(fx, at, size * 0.6f, fx.Extras() ? 5 : 3, kUp, kTau);
    Decal(fx, VfxSprite::FrozenGround, at, size * 0.9f, Rnd(fx, 0.0f, kTau), life + 1.6f, 0.85f);
    if (sound) fx.Sound("glacial/block_rise", at, 4, 0.6f, 0.05f);
}

// The heart of an ice explosion: cold flash, shards, chunks, snow burst, mist, frozen ground, cracks.
void IceBlast(EffectsSystem& fx, Vector2 at, float radius, float shake, const char* sound = "glacial/shatter", bool light = false) {
    Light(fx, at, radius * 1.3f, kCyan, 0.45f, 0.7f, VfxLayer::Top);
    Light(fx, at, radius * 0.55f, kCore, 0.2f, 0.85f, VfxLayer::Top);
    Shards(fx, at, fx.Extras() ? 16 : 9, radius * 3.2f, kUp, kTau, 5.0f + radius * 0.025f);
    Chunks(fx, at, fx.Extras() ? 8 : 4, radius * 2.6f, kUp, kTau, 6.0f + radius * 0.03f);
    bossvfx::Snow(fx, at, radius * 0.6f, light ? 3 : (fx.Extras() ? 10 : 6));
    if (!light) Mist(fx, at, radius, fx.Extras() ? 5 : 3);
    Decal(fx, VfxSprite::FrozenGround, at, radius * 0.8f, Rnd(fx, 0.0f, kTau), 4.0f, 0.85f);
    Decal(fx, VfxSprite::FrostCrack, at, radius * 0.75f, Rnd(fx, 0.0f, kTau), 3.5f, 0.85f);
    if (shake > 0.0f) fx.Shake(shake);
    if (sound != nullptr) fx.Sound(sound, at, 4, 0.85f, 0.04f);
}

// A blast of cold rolling outward (no ring): gusts and snow thrown out from uneven points round the centre.
void ColdFront(EffectsSystem& fx, Vector2 at, float from, float to, float life) {
    const int n = fx.Extras() ? 14 : 9;
    const float phase = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < n; ++i) {
        const float a = phase + kTau * static_cast<float>(i) / static_cast<float>(n) + Rnd(fx, -0.2f, 0.2f);
        const float r = from + (to - from) * Rnd(fx, 0.2f, 0.5f);
        const Beat b(fx, life * 0.25f * fx.RandomUnit());
        const Vector2 p = Add(at, Scale(FromAngle(a), r));
        Gusts(fx, p, 1, (to - from) * 1.6f, a, 0.15f, 22.0f);
        bossvfx::Snow(fx, Add(at, Scale(FromAngle(a), r * 1.2f)), 16.0f, 1, a, 0.5f);
    }
}

// Frost cracks running out from a centre, each ending in shards bursting up.
void Cracks(EffectsSystem& fx, Vector2 at, float radius, int count, float life, bool bursts) {
    const float phase = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < count; ++i) {
        const float a = phase + kTau * static_cast<float>(i) / static_cast<float>(count) + Rnd(fx, -0.15f, 0.15f);
        const Vector2 p = Add(at, Scale(FromAngle(a), radius * 0.5f));
        Decal(fx, VfxSprite::FrostCrack, p, radius * 0.32f, a, life, 0.85f);
        if (bursts) {
            const Beat b(fx, 0.04f * static_cast<float>(i % 4));
            Shards(fx, Add(at, Scale(FromAngle(a), radius * 0.9f)), 3, 240.0f, kUp, 1.2f, 4.5f);
        }
    }
}

// Snow falling over an area (the storm half of a blizzard).
void Snowfall(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec f;
    f.sprite = VfxSprite::IceSnow;
    f.layer = VfxLayer::Top;
    f.color0 = f.color1 = WHITE;
    f.color2 = Color{220, 236, 255, 255};
    f.alpha0 = 0.0f;
    f.alpha1 = 0.95f;
    f.alpha2 = 0.0f;
    f.sizeMin = 3.0f;
    f.sizeMax = 6.5f;
    f.speedMin = 120.0f;
    f.speedMax = 220.0f;
    f.direction = kPi * 0.5f - 0.5f;
    f.spread = 0.3f;
    f.drag = 0.2f;
    f.spinMin = -3.0f;
    f.spinMax = 3.0f;
    f.lifeMin = 0.7f;
    f.lifeMax = 1.1f;
    f.spawnRadius = radius;
    fx.Emit(f, Add(at, {-radius * 0.15f, -radius * 0.25f}), count);
}

// An ice spear dropping from the sky (0.25 s) and shattering where it lands.
void SpearFall(EffectsSystem& fx, Vector2 at, float size, bool sound) {
    const float dir = kPi * 0.5f + 0.18f;
    const float drop = 210.0f;
    const Vector2 from = Sub(at, Scale(FromAngle(dir), drop));
    VfxSpec spear;
    spear.sprite = VfxSprite::GlacialLance;
    spear.layer = VfxLayer::Top;
    spear.color0 = spear.color1 = spear.color2 = WHITE;
    spear.alpha0 = spear.alpha1 = spear.alpha2 = 1.0f;
    spear.sizeMin = spear.sizeMax = 26.0f * size;
    spear.speedMin = spear.speedMax = drop / 0.24f;
    spear.direction = dir;
    spear.spread = 0.0f;
    spear.drag = 0.0f;
    spear.alignToVelocity = true;
    spear.randomAngle = false;
    spear.lifeMin = spear.lifeMax = 0.24f;
    spear.essential = true;
    fx.Emit(spear, from, 1);
    VfxSpec glow = spear;  // its cold trail
    glow.sprite = VfxSprite::SoftGlow;
    glow.blend = VfxBlend::Additive;
    glow.color0 = glow.color1 = glow.color2 = kCyan;
    glow.alpha0 = 0.5f;
    glow.alpha2 = 0.2f;
    glow.sizeMin = glow.sizeMax = 18.0f * size;
    fx.Emit(glow, from, 1);
    const Beat b(fx, 0.24f);
    // The spear shatters on the ground (2026-12-10: the owner asked for much more breaking ice here):
    // a white-cold flash, the spear itself splitting into tumbling pieces, a spray of shards thrown up and
    // a second low spray skidding out along the ground, a few ice chunks, powdered ice and a puff of frost.
    const bool extras = fx.Extras();
    Light(fx, at, 80.0f * size, kCyan, 0.3f, 0.6f);
    Light(fx, at, 34.0f * size, kCore, 0.12f, 0.8f);
    {
        VfxSpec piece;  // the spear's own broken pieces, spinning away
        piece.sprite = VfxSprite::GlacialLance;
        piece.layer = VfxLayer::Over;
        piece.color0 = piece.color1 = WHITE;
        piece.color2 = Color{200, 230, 255, 255};
        piece.alpha0 = piece.alpha1 = 1.0f;
        piece.alpha2 = 0.0f;
        piece.sizeMin = 7.0f * size;
        piece.sizeMax = 11.0f * size;
        piece.sizeEnd = 0.8f;
        piece.speedMin = 140.0f * size;
        piece.speedMax = 300.0f * size;
        piece.direction = kUp;
        piece.spread = 2.6f;
        piece.gravity = 900.0f;
        piece.drag = 0.4f;
        piece.spinMin = -12.0f;
        piece.spinMax = 12.0f;
        piece.randomAngle = true;
        piece.lifeMin = 0.4f;
        piece.lifeMax = 0.65f;
        piece.essential = true;
        fx.Emit(piece, at, extras ? 4 : 3);
    }
    Shards(fx, at, extras ? 16 : 11, 340.0f * size, kUp, 2.6f, 5.5f);    // thrown up and falling back
    Shards(fx, at, extras ? 12 : 8, 260.0f * size, kUp, kTau, 4.0f);     // skidding out along the ground
    Chunks(fx, at, extras ? 3 : 2, 220.0f * size, kUp, 2.2f, 7.0f);
    bossvfx::Snow(fx, at, 24.0f * size, extras ? 7 : 4);
    Mist(fx, at, 34.0f * size, extras ? 2 : 1, 0.5f);
    Decal(fx, VfxSprite::FrozenGround, at, 34.0f * size, Rnd(fx, 0.0f, kTau), 2.8f, 0.8f);
    if (sound) {
        fx.Sound("glacial/spear_impact", at, 3, 0.65f, 0.07f);
        fx.Sound("glacial/shatter", at, 2, 0.4f, 0.1f);
    }
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// Personal hit marks
// ---------------------------------------------------------------------------------------------
void GlacialSignatureHit(EffectsSystem& fx, const std::string& petId, Vector2 at, float angle, float size, float power) {
    const float s = size * (0.8f + 0.3f * power);
    if (petId == "yeti") {  // a fist of glacier: crushed ice, a frost crack
        Shards(fx, at, 6, 260.0f, angle, 1.6f, 5.5f);
        Chunks(fx, at, 2, 200.0f, kUp, 2.0f, 6.0f);
        Decal(fx, VfxSprite::FrostCrack, at, s * 0.9f, angle, 2.0f, 0.8f);
        Light(fx, at, s * 1.4f, kCyan, 0.25f, 0.5f);
        fx.Sound("glacial/fist_hit", at, 2, 0.6f, 0.05f);
    } else if (petId == "glacial_qilin") {  // rime shards splinter off the target
        Shards(fx, at, 5, 240.0f, angle, 1.2f, 4.5f);
        Light(fx, at, s * 1.2f, kCyan, 0.22f, 0.55f);
        bossvfx::Snow(fx, at, s * 0.4f, 2);
        fx.Sound("glacial/shard_hit", at, 2, 0.55f, 0.05f);
    } else {  // Frost Wyrm: the orb bursts into frost
        Light(fx, at, s * 1.6f, kCyan, 0.3f, 0.6f);
        Shards(fx, at, 5, 220.0f, kUp, kTau, 4.5f);
        Mist(fx, at, s * 1.2f, 2, 0.45f);
        Decal(fx, VfxSprite::FrozenGround, at, s * 0.8f, Rnd(fx, 0.0f, kTau), 1.8f, 0.7f);
        fx.Sound("glacial/orb_hit", at, 2, 0.6f, 0.05f);
    }
}

// ---------------------------------------------------------------------------------------------
// Basic attacks
// ---------------------------------------------------------------------------------------------
void GlacialStrike(EffectsSystem& fx, const std::string& style, Vector2 from, Vector2 to, float petRadius, bool empowered) {
    (void)style;
    // Yeti: a fist of glacier ice comes down; the ground cracks and ice splinters fly.
    const float angle = std::atan2(to.y - from.y, to.x - from.x);
    Shards(fx, to, empowered ? 10 : 6, 300.0f, angle, 1.8f, 6.0f);
    Chunks(fx, to, empowered ? 5 : 2, 240.0f, kUp, 2.2f, 7.0f);
    bossvfx::Snow(fx, to, petRadius * 0.35f, 3, angle, 1.4f);
    Decal(fx, VfxSprite::FrostCrack, to, petRadius * 0.7f, angle, 2.2f, 0.85f);
    Light(fx, to, petRadius * 1.1f, kCyan, 0.28f, 0.55f);
    fx.Sound("glacial/punch", to, 2, 0.8f, 0.06f);
    if (empowered) fx.Shake(0.12f);
}

void GlacialShot(EffectsSystem& fx, const std::string& style, Vector2 at, float angle) {
    if (style == "g_orb") {  // the Wyrm spits a frost orb: cold breath curls off the jaws
        Light(fx, at, 34.0f, kCyan, 0.25f, 0.7f);
        bossvfx::Breath(fx, at, angle, 60.0f, 0.5f, 3);
        fx.Sound("glacial/orb_shot", at, 1, 0.6f, 0.05f);
        return;
    }
    Light(fx, at, 24.0f, kCyan, 0.2f, 0.7f);  // Qilin: a bolt of rime off the horn
    Shards(fx, at, 2, 160.0f, angle, 0.6f, 3.5f);
    fx.Sound("glacial/bolt_shot", at, 1, 0.55f, 0.05f);
}

void GlacialTravel(EffectsSystem& fx, Vector2 at, Vector2 velocity, float radius, int kind, float dt, float& accumulator) {
    const float back = std::atan2(-velocity.y, -velocity.x);
    VfxSpec s;  // frost streaming behind (cold breath), thin for the shard, thick for the orb and the lance
    s.sprite = VfxSprite::IceMist;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = Color{235, 250, 255, 255};
    s.color2 = Color{180, 220, 250, 255};
    s.alpha0 = 0.8f;
    s.alpha1 = 0.45f;
    s.alpha2 = 0.0f;
    s.sizeMin = radius * (kind == 0 ? 0.6f : 0.9f);
    s.sizeMax = radius * (kind == 0 ? 1.0f : 1.5f);
    s.sizeEnd = 1.6f;
    s.speedMin = 20.0f;
    s.speedMax = 70.0f;
    s.direction = back;
    s.spread = 0.6f;
    s.lifeMin = 0.25f;
    s.lifeMax = 0.45f;
    s.spawnRadius = radius * 0.3f;
    fx.EmitRate(s, at, kind == 0 ? 30.0f : 55.0f, dt, accumulator);
    if (fx.RandomUnit() < dt * (kind == 2 ? 26.0f : 10.0f)) {  // shards / snow flaking off
        Shards(fx, at, 1, 80.0f, back, 1.2f, kind == 2 ? 4.5f : 3.0f);
    }
    if (fx.RandomUnit() < dt * 12.0f) bossvfx::Snow(fx, at, radius * 0.6f, 1, back, 1.0f);
}

// ---------------------------------------------------------------------------------------------
// Projectile skill: Qilin Frost Lance (cast beat; the lance flies as a projectile)
// ---------------------------------------------------------------------------------------------
void GlacialCast(EffectsSystem& fx, const std::string& style, Vector2 at, float angle, float petRadius) {
    (void)style;
    // Prepare: cold crystallises along the horn; cast: the spear leaves with a crack of breaking air.
    const Vector2 horn = Add(at, Scale(FromAngle(angle), petRadius * 0.3f));
    Light(fx, horn, petRadius * 1.4f, kCyan, 0.35f, 0.8f);
    Light(fx, horn, petRadius * 0.5f, kCore, 0.18f, 0.9f);
    for (int i = 0; i < 6; ++i) {  // crystals drawn in to the horn
        const float a = angle + Rnd(fx, -1.6f, 1.6f);
        const Vector2 p = Add(horn, Scale(FromAngle(a), petRadius * 1.2f));
        Shards(fx, p, 1, 200.0f, a + kPi, 0.2f, 4.0f);
    }
    {
        const Beat b(fx, 0.06f);
        Gusts(fx, horn, 3, 420.0f, angle, 0.25f, 26.0f);
        bossvfx::Snow(fx, horn, 20.0f, 4, angle, 0.6f);
    }
    fx.Sound("glacial/lance_form", at, 3, 0.75f, 0.05f);
    fx.Sound("glacial/lance_throw", at, 3, 0.85f, 0.05f);
}

// ---------------------------------------------------------------------------------------------
// Cones: Wyrm Frost Breath, Wyrm Ice Spikes
// ---------------------------------------------------------------------------------------------
void GlacialCone(EffectsSystem& fx, const std::string& style, Vector2 origin, float angle, float spread, float range) {
    if (style == "g_spikes") {
        // Prepare: the ground cracks along the line; cast: great ice spikes burst up one after another.
        fx.Sound("glacial/ground_crack", origin, 3, 0.8f, 0.05f);
        const int n = std::max(5, static_cast<int>(range / 62.0f));
        for (int i = 0; i < n; ++i) {
            const float t = (static_cast<float>(i) + 0.8f) / static_cast<float>(n);
            const Vector2 p = Add(origin, Scale(FromAngle(angle + Rnd(fx, -0.05f, 0.05f)), range * t));
            {
                const Beat c(fx, 0.025f * static_cast<float>(i));
                Decal(fx, VfxSprite::FrostCrack, p, 40.0f, angle + Rnd(fx, -0.5f, 0.5f), 2.6f, 0.85f);
            }
            const Beat b(fx, 0.08f + 0.055f * static_cast<float>(i));
            PillarRise(fx, Add(p, Scale(FromAngle(angle + kPi * 0.5f), Rnd(fx, -16.0f, 16.0f))), Rnd(fx, 120.0f, 160.0f) * (0.8f + 0.3f * t),
                       0.95f, i % 2 == 0);
            if (i % 3 == 0) fx.Shake(0.08f);
        }
        {
            const Beat b(fx, 0.12f + 0.055f * static_cast<float>(n));
            Mist(fx, Add(origin, Scale(FromAngle(angle), range * 0.6f)), range * 0.3f, 4);
        }
        return;
    }
    // Frost Breath: the jaws open (the dragon's spirit flares over the head), a wide stream of freezing
    // energy pours out, the ground frosts over where it passes, and ice crystals spring up in the cone.
    Facing(fx, VfxSprite::WyrmSpirit, Add(origin, Scale(FromAngle(angle), 30.0f)), 54.0f, angle - kPi * 0.5f, 0.5f, VfxLayer::Over,
           1.15f, 0.25f, 0.7f);
    fx.Sound("glacial/dragon_roar", origin, 4, 0.85f, 0.15f);
    fx.Sound("glacial/breath", origin, 4, 0.95f, 0.05f);
    const int waves = 4;
    for (int w = 0; w < waves; ++w) {
        const Beat b(fx, 0.04f + 0.07f * static_cast<float>(w));
        bossvfx::Breath(fx, origin, angle, range, spread, fx.Extras() ? 10 : 6);
        Gusts(fx, origin, 3, range * 2.4f, angle, spread * 0.45f, 24.0f);
        Light(fx, Add(origin, Scale(FromAngle(angle), range * 0.35f * static_cast<float>(w + 1) / waves)), range * 0.4f, kCyan, 0.3f, 0.4f);
    }
    for (int i = 0; i < 9; ++i) {  // the ground freezes and crystals spring up across the fan
        const float a = angle + Rnd(fx, -0.5f, 0.5f) * spread;
        const float d = range * Rnd(fx, 0.3f, 0.95f);
        const Vector2 p = Add(origin, Scale(FromAngle(a), d));
        const Beat b(fx, 0.12f + d / range * 0.22f);
        Decal(fx, VfxSprite::FrozenGround, p, Rnd(fx, 30.0f, 50.0f), Rnd(fx, 0.0f, kTau), 3.5f, 0.85f);
        Chunks(fx, p, 1, 120.0f, kUp, 1.0f, 7.0f);
    }
    {
        const Beat b(fx, 0.3f);
        Mist(fx, Add(origin, Scale(FromAngle(angle), range * 0.6f)), range * 0.4f, 5);
    }
    fx.Shake(0.15f);
}

// ---------------------------------------------------------------------------------------------
// Self pulses: Yeti Absolute Frost, Wyrm Blizzard Wings
// ---------------------------------------------------------------------------------------------
void GlacialPulse(EffectsSystem& fx, const std::string& style, Vector2 at, float radius) {
    if (style == "g_wings") {
        // The wings rise (prepare) and beat down: a blizzard of razor ice blows out from both sides.
        fx.Sound("glacial/wing_beat", at, 4, 1.0f, 0.1f);
        {
            const Beat b(fx, 0.1f);
            Gusts(fx, at, fx.Extras() ? 14 : 9, radius * 2.6f, 0.0f, kTau, 30.0f);
            Shards(fx, at, fx.Extras() ? 16 : 10, radius * 2.8f, 0.0f, kTau, 5.0f);
            Swirl(fx, at, radius * 0.9f, fx.Extras() ? 10 : 6, 0.7f);
            ColdFront(fx, at, radius * 0.2f, radius, 0.4f);
            fx.Sound("glacial/gust", at, 4, 0.9f, 0.05f);
            fx.Shake(0.22f);
        }
        {
            const Beat b(fx, 0.3f);
            bossvfx::Snow(fx, at, radius * 0.8f, fx.Extras() ? 12 : 7);
            Mist(fx, at, radius, 4);
        }
        return;
    }
    // Absolute Frost: the Yeti roars (its blizzard face over it), a storm spins up round it and everything
    // in it freezes; the ground ices over and cracks.
    Still(fx, VfxSprite::YetiSpirit, Add(at, {0.0f, -radius * 0.42f}), radius * 0.4f, 0.0f, 0.9f, VfxLayer::Top, 1.2f, 0.25f, 0.9f);
    Light(fx, at, radius * 0.9f, kCyan, 0.6f, 0.5f);
    fx.Sound("glacial/yeti_roar", at, 5, 1.0f, 0.15f);
    {
        const Beat b(fx, 0.12f);
        Swirl(fx, at, radius, fx.Extras() ? 18 : 11, 0.9f);
        Snowfall(fx, at, radius, fx.Extras() ? 30 : 16);
        Cracks(fx, at, radius, 8, 3.5f, true);
        Decal(fx, VfxSprite::FrozenGround, at, radius * 0.9f, Rnd(fx, 0.0f, kTau), 4.5f, 0.8f);
        fx.Sound("glacial/blizzard", at, 4, 0.9f, 0.05f);
        fx.Shake(0.3f);
    }
    {
        const Beat b(fx, 0.4f);
        Swirl(fx, at, radius * 0.8f, fx.Extras() ? 10 : 6, 0.8f);
        Mist(fx, at, radius, 5);
    }
}

// ---------------------------------------------------------------------------------------------
// Nova: Yeti Glacial Cataclysm
// ---------------------------------------------------------------------------------------------
void GlacialNova(EffectsSystem& fx, const std::string& style, Vector2 at, float radius) {
    (void)style;
    // Cast: the fist hits the ground; impact: giant ice blocks heave up one after another in a spiral;
    // aftermath: a violent blizzard covers the area (the zone keeps it going).
    IceBlast(fx, at, radius * 0.45f, 0.5f, "glacial/cataclysm");
    Cracks(fx, at, radius, 9, 5.0f, false);
    fx.Sound("glacial/yeti_roar", at, 5, 0.9f, 0.2f);
    const float phase = Rnd(fx, 0.0f, kTau);
    const int blocks = fx.Extras() ? 15 : 10;
    for (int i = 0; i < blocks; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(blocks - 1);
        const float a = phase + t * kTau * 1.5f;
        const Vector2 p = Add(at, Scale(FromAngle(a), radius * (0.28f + 0.64f * t)));
        const Beat b(fx, 0.1f + 0.06f * static_cast<float>(i));
        BlockRise(fx, p, Rnd(fx, 46.0f, 66.0f), 1.6f, i % 2 == 0);
        if (i % 4 == 0) fx.Shake(0.2f);
    }
    {
        const Beat b(fx, 0.1f + 0.06f * static_cast<float>(blocks));
        Swirl(fx, at, radius, fx.Extras() ? 24 : 14, 1.0f);
        Snowfall(fx, at, radius, fx.Extras() ? 40 : 22);
        ColdFront(fx, at, radius * 0.3f, radius * 1.05f, 0.5f);
        Mist(fx, at, radius, 8);
        fx.Sound("glacial/blizzard_big", at, 5, 1.0f, 0.2f);
    }
    fx.SoundLoop("glacial/storm_loop", at, 5.0f, 3, 0.5f);
}

// ---------------------------------------------------------------------------------------------
// Ground zones: Yeti Frozen Smash, Qilin Eternal Winter, Wyrm Absolute Zero
// ---------------------------------------------------------------------------------------------
void GlacialZoneStart(EffectsSystem& fx, const std::string& style, Vector2 at, float radius, float duration) {
    if (style == "g_winter") {
        // Prepare: the sky darkens and the storm gathers over the area; the spears follow (zone strikes).
        Light(fx, at, radius * 1.0f, kBlue, 0.8f, 0.35f, VfxLayer::Under);
        Swirl(fx, at, radius, fx.Extras() ? 16 : 10, 1.1f);
        Snowfall(fx, at, radius, fx.Extras() ? 30 : 16);
        Mist(fx, at, radius, 5);
        Decal(fx, VfxSprite::FrozenGround, at, radius * 0.95f, Rnd(fx, 0.0f, kTau), duration + 1.0f, 0.75f);
        fx.Sound("glacial/winter_cast", at, 5, 1.0f, 0.2f);
        fx.SoundLoop("glacial/storm_loop", at, duration, 3, 0.55f);
        return;
    }
    if (style == "g_zero") {
        // The beam: a column of cold light drives into the ground, everything freezes in a flash, the
        // frost runs out in cracks and the cold front rolls over the area; the pillars follow (strikes).
        Still(fx, VfxSprite::FrostBeam, at, radius * 0.55f, 0.0f, 0.75f, VfxLayer::Top, 1.0f, 0.12f);
        Light(fx, at, radius * 1.1f, kCyan, 0.7f, 0.8f, VfxLayer::Top);
        Light(fx, at, radius * 0.5f, kCore, 0.35f, 0.9f, VfxLayer::Top);
        fx.Sound("glacial/beam", at, 5, 1.0f, 0.1f);
        {
            const Beat b(fx, 0.12f);
            IceBlast(fx, at, radius * 0.5f, 0.55f, "glacial/freeze_wave");
            Cracks(fx, at, radius, 10, duration + 1.0f, true);
            ColdFront(fx, at, radius * 0.2f, radius * 1.05f, 0.45f);
            Decal(fx, VfxSprite::FrozenGround, at, radius * 1.0f, Rnd(fx, 0.0f, kTau), duration + 1.2f, 0.85f);
            Mist(fx, at, radius, 8);
        }
        fx.SoundLoop("glacial/storm_loop", at, duration, 3, 0.45f);
        return;
    }
    // Frozen Smash: the arm comes down, the ground shatters, a shockwave of ice rolls out.
    IceBlast(fx, at, radius * 0.7f, 0.35f, "glacial/smash");
    Cracks(fx, at, radius, 7, duration + 0.6f, true);
    ColdFront(fx, at, radius * 0.25f, radius * 1.05f, 0.35f);
    for (int i = 0; i < 4; ++i) {  // the broken ice sticks up in slabs
        const float a = Rnd(fx, 0.0f, kTau);
        const Beat b(fx, 0.05f + 0.03f * static_cast<float>(i));
        BlockRise(fx, Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.35f, 0.75f))), Rnd(fx, 26.0f, 36.0f), duration * 0.6f, false);
    }
    fx.SoundLoop("glacial/frost_loop", at, duration, 2, 0.4f);
}

void GlacialStrikeFall(EffectsSystem& fx, Vector2 at, float size, bool pillar) {
    if (pillar) {
        PillarRise(fx, at, Rnd(fx, 150.0f, 200.0f) * size, 1.2f, true);
        if (fx.RandomUnit() < 0.35f) fx.Shake(0.1f);
        return;
    }
    SpearFall(fx, at, size, size >= 1.0f || fx.RandomUnit() < 0.4f);
}

void GlacialFieldTick(EffectsSystem& fx, Vector2 at, float radius, float fade, bool small, float dt, float& accumulator) {
    if (fade <= 0.01f) return;
    const float area = small ? 0.5f : std::clamp(radius / 120.0f, 0.6f, 2.6f);
    VfxSpec f;  // snow drifting across the frozen ground
    f.sprite = VfxSprite::IceSnow;
    f.layer = VfxLayer::Over;
    f.color0 = f.color1 = WHITE;
    f.color2 = Color{220, 236, 255, 255};
    f.alpha0 = 0.0f;
    f.alpha1 = 0.9f * fade;
    f.alpha2 = 0.0f;
    f.sizeMin = 2.5f;
    f.sizeMax = small ? 4.0f : 5.5f;
    f.speedMin = 40.0f;
    f.speedMax = 110.0f;
    f.direction = 0.3f;
    f.spread = 0.8f;
    f.drag = 0.3f;
    f.spinMin = -3.0f;
    f.spinMax = 3.0f;
    f.lifeMin = 0.6f;
    f.lifeMax = 1.0f;
    f.spawnRadius = radius * 0.85f;
    fx.EmitRate(f, at, 16.0f * area * fade, dt, accumulator);
    if (!small && fx.RandomUnit() < dt * 2.2f * area * fade) Swirl(fx, at, radius * 0.8f, 1, 0.8f);
    if (fx.RandomUnit() < dt * 1.6f * area * fade) Mist(fx, at, radius * 0.7f, 1, 0.35f);
    if (fx.RandomUnit() < dt * 3.0f * area * fade) {  // a glint of crystal catching the light
        const Vector2 p = Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * std::sqrt(fx.RandomUnit()) * 0.85f));
        Light(fx, p, 18.0f, kCore, 0.3f, 0.7f);
    }
}

// ---------------------------------------------------------------------------------------------
// Targeted: Qilin Crystal Prison
// ---------------------------------------------------------------------------------------------
void GlacialBite(EffectsSystem& fx, const std::string& style, Vector2 from, Vector2 to, float targetRadius) {
    (void)style;
    (void)from;
    // Prepare: crystals rise in a circle round the prey; cast: they close in and lock (the tomb is the
    // freeze look); impact: a crack of ice and a cold flash.
    const float r = std::max(40.0f, targetRadius * 1.8f);
    fx.Sound("glacial/crystal_rise", to, 3, 0.8f, 0.05f);
    const int n = 8;
    for (int i = 0; i < n; ++i) {
        const float a = kTau * static_cast<float>(i) / static_cast<float>(n) + Rnd(fx, -0.15f, 0.15f);
        const Vector2 p = Add(to, Scale(FromAngle(a), r));
        const Beat b(fx, 0.03f * static_cast<float>(i));
        VfxSpec c;  // a crystal sliding in toward the target
        c.sprite = VfxSprite::IceCluster1;
        c.frames = 3;
        c.layer = VfxLayer::Over;
        c.color0 = c.color1 = WHITE;
        c.color2 = Color{200, 230, 250, 255};
        c.alpha0 = c.alpha1 = 1.0f;
        c.alpha2 = 0.6f;
        c.sizeMin = c.sizeMax = std::max(12.0f, targetRadius * 0.55f);
        c.popIn = 0.3f;
        c.speedMin = c.speedMax = (r - targetRadius * 0.6f) / 0.28f;
        c.direction = a + kPi;
        c.spread = 0.0f;
        c.drag = 0.0f;
        c.lifeMin = c.lifeMax = 0.3f;
        c.essential = true;
        fx.Emit(c, p, 1);
        Decal(fx, VfxSprite::FrostCrack, p, 26.0f, a, 2.0f, 0.75f);
    }
    {
        const Beat b(fx, 0.3f);
        Light(fx, to, r * 1.4f, kCyan, 0.35f, 0.7f);
        Shards(fx, to, 8, 260.0f, kUp, kTau, 5.0f);
        Mist(fx, to, r, 3);
        fx.Sound("glacial/prison", to, 4, 0.9f, 0.03f);
        fx.Shake(0.1f);
    }
}

// ---------------------------------------------------------------------------------------------
// Dashes: Yeti Avalanche Charge, Qilin Glacial Dash
// ---------------------------------------------------------------------------------------------
void GlacialDashStart(EffectsSystem& fx, const std::string& style, Vector2 at, float angle, bool leap) {
    (void)leap;
    if (style == "g_dash") {  // the hooves strike sparks of ice; a crack of cold air
        Shards(fx, at, 6, 220.0f, angle + kPi, 1.2f, 4.0f);
        Gusts(fx, at, 3, 300.0f, angle, 0.4f, 24.0f);
        Light(fx, at, 70.0f, kCyan, 0.3f, 0.6f);
        fx.Sound("glacial/dash", at, 3, 0.85f, 0.05f);
        return;
    }
    // Avalanche: the Yeti curls up, snow bursts off its back, the roll begins with a rumble.
    bossvfx::Snow(fx, at, 50.0f, fx.Extras() ? 10 : 6, angle + kPi, 1.6f);
    Chunks(fx, at, 3, 200.0f, angle + kPi, 1.2f, 7.0f);
    Decal(fx, VfxSprite::FrostCrack, at, 50.0f, angle, 2.2f, 0.8f);
    fx.Sound("glacial/avalanche", at, 4, 0.9f, 0.1f);
    fx.Sound("glacial/yeti_roar", at, 3, 0.6f, 0.3f);
}

void GlacialDashStep(EffectsSystem& fx, const std::string& style, Vector2 at, float angle, bool leap, float dt, float& accumulator) {
    (void)leap;
    accumulator += dt;
    const float back = angle + kPi;
    if (style == "g_dash") {  // a blade of cold wind and ice in the wake
        if (accumulator >= 0.04f) {
            accumulator = 0.0f;
            Gusts(fx, at, 1, 120.0f, back, 0.3f, 22.0f);
            Shards(fx, at, 2, 140.0f, back, 1.4f, 4.0f);
            Light(fx, at, 40.0f, kCyan, 0.25f, 0.45f);
            Decal(fx, VfxSprite::FrozenGround, at, 26.0f, Rnd(fx, 0.0f, kTau), 2.8f, 0.7f);
        }
        return;
    }
    // Avalanche: a snowball's wake: snow spraying out, chunks of ice, the ground churned white.
    if (accumulator >= 0.045f) {
        accumulator = 0.0f;
        bossvfx::Snow(fx, at, 34.0f, 3, back, 1.8f);
        Chunks(fx, at, 1, 160.0f, back, 1.4f, 6.0f);
        Decal(fx, VfxSprite::FrozenGround, at, 34.0f, Rnd(fx, 0.0f, kTau), 2.4f, 0.65f);
        if (fx.RandomUnit() < 0.3f) fx.Sound("glacial/step", at, 2, 0.5f, 0.15f);
    }
}

void GlacialDashHit(EffectsSystem& fx, const std::string& style, Vector2 at) {
    Shards(fx, at, 5, 240.0f, kUp, kTau, 5.0f);
    bossvfx::Snow(fx, at, 24.0f, 3);
    Light(fx, at, 50.0f, kCyan, 0.25f, 0.55f);
    fx.Sound(style == "g_dash" ? "glacial/slash" : "glacial/fist_hit", at, 3, 0.8f, 0.05f);
}

void GlacialImpact(EffectsSystem& fx, const std::string& style, Vector2 at, float radius) {
    if (style == "g_avalanche") {  // the avalanche bursts: a wall of snow and ice blocks
        IceBlast(fx, at, radius * 0.8f, 0.45f, "glacial/avalanche_hit");
        ColdFront(fx, at, radius * 0.2f, radius, 0.4f);
        for (int i = 0; i < 3; ++i) {
            const Beat b(fx, 0.05f * static_cast<float>(i));
            BlockRise(fx, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * 0.5f)), Rnd(fx, 28.0f, 40.0f), 1.0f, i == 0);
        }
        bossvfx::Snow(fx, at, radius, fx.Extras() ? 14 : 8);
        return;
    }
    IceBlast(fx, at, radius * 0.5f, 0.15f, "glacial/shard_hit", true);
}

// ---------------------------------------------------------------------------------------------
// Ultimate wind-ups
// ---------------------------------------------------------------------------------------------
void GlacialChargeStart(EffectsSystem& fx, const std::string& style, Vector2 at) {
    fx.Sound("glacial/gather", at, 5, 0.9f, 0.2f);
    if (style == "g_cataclysm") {
        fx.Sound("glacial/yeti_roar", at, 4, 0.7f, 0.2f);
        Cracks(fx, at, 140.0f, 5, 1.2f, false);
    } else if (style == "g_zero") {
        fx.Sound("glacial/dragon_roar", at, 4, 0.9f, 0.15f);
        fx.Sound("glacial/wing_beat", at, 4, 0.8f, 0.1f);
    } else {
        fx.Sound("glacial/crystal_rise", at, 4, 0.7f, 0.2f);
        Light(fx, at, 140.0f, kCyan, 0.6f, 0.5f);
    }
}

void GlacialCharge(EffectsSystem& fx, const std::string& style, Vector2 at, float radius, float progress, float dt, float& accumulator) {
    accumulator += dt;
    if (accumulator < 0.05f) return;
    accumulator = 0.0f;
    if (style == "g_zero") {  // cold energy pours in to the area and the sky over it goes dark blue
        for (int i = 0; i < 2; ++i) {
            const float a = Rnd(fx, 0.0f, kTau);
            const Vector2 p = Add(at, Scale(FromAngle(a), radius * (0.9f - 0.5f * progress)));
            Shards(fx, p, 1, 180.0f, a + kPi, 0.2f, 3.5f);
        }
        Light(fx, at, 60.0f + 160.0f * progress, kCyan, 0.12f, 0.35f);
        if (fx.RandomUnit() < 0.4f) Mist(fx, at, radius * 0.6f, 1, 0.3f);
        return;
    }
    if (style == "g_winter") {  // snow spirals up into the sky over the target area
        const float a = progress * 10.0f;
        for (int i = 0; i < 2; ++i) {
            const Vector2 p = Add(at, Scale(FromAngle(a + static_cast<float>(i) * kPi), radius * (0.8f - 0.4f * progress)));
            Gusts(fx, p, 1, 160.0f, a + static_cast<float>(i) * kPi + kPi * 0.5f, 0.1f, 22.0f);
        }
        bossvfx::Snow(fx, at, radius * 0.4f, 2);
        return;
    }
    // Cataclysm: snow is sucked in toward the Yeti, the ground groans and cracks shine.
    const float a = Rnd(fx, 0.0f, kTau);
    const Vector2 p = Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.5f, 1.0f)));
    bossvfx::Snow(fx, p, 20.0f, 2, a + kPi, 0.3f);
    if (fx.RandomUnit() < 0.3f) fx.Shake(0.05f + 0.1f * progress);
}

// ---------------------------------------------------------------------------------------------
// The Glacial freeze
// ---------------------------------------------------------------------------------------------
void GlacialFreezeOn(EffectsSystem& fx, Vector2 at, float radius, bool boss) {
    // Ice crystallises over the body from the ground up: shards drawn in, frost on the ground, a deep crack.
    const float r = radius * (boss ? 1.1f : 1.4f);
    for (int i = 0; i < 6; ++i) {
        const float a = kTau * static_cast<float>(i) / 6.0f + Rnd(fx, -0.2f, 0.2f);
        Shards(fx, Add(at, Scale(FromAngle(a), r * 1.3f)), 1, r * 3.0f, a + kPi, 0.15f, 4.5f);
    }
    Decal(fx, VfxSprite::FrozenGround, at, r * 1.1f, Rnd(fx, 0.0f, kTau), boss ? 3.0f : 3.5f, 0.85f);
    Light(fx, at, r * 1.6f, kCyan, 0.3f, 0.6f);
    Mist(fx, at, r, 2, 0.4f);
    fx.Sound("glacial/freeze_on", at, 4, 0.85f, 0.04f);
}

void GlacialShatter(EffectsSystem& fx, Vector2 at, float radius, bool boss) {
    // Owner 2026-12-10: when the freeze ends the ice breaks apart off the body: the tomb bursts into
    // shards and chunks flying outward, a cold flash, snow and mist, a frost crack where it stood.
    const float r = radius * (boss ? 0.9f : 1.2f);
    Light(fx, at, r * 2.0f, kCyan, 0.3f, 0.75f, VfxLayer::Top);
    Light(fx, at, r * 0.8f, kCore, 0.15f, 0.85f, VfxLayer::Top);
    const int n = fx.Extras() ? 14 : 9;
    for (int i = 0; i < n; ++i) {  // shards thrown off every side of the body
        const float a = kTau * static_cast<float>(i) / static_cast<float>(n) + Rnd(fx, -0.2f, 0.2f);
        Shards(fx, Add(at, Scale(FromAngle(a), r * 0.6f)), 1, r * 4.5f + 120.0f, a - 0.35f, 0.5f, 5.0f + r * 0.04f);
    }
    Chunks(fx, at, fx.Extras() ? 7 : 4, r * 3.5f + 100.0f, kUp, kTau, 6.0f + r * 0.05f);
    bossvfx::Snow(fx, at, r * 0.8f, fx.Extras() ? 8 : 5);
    Mist(fx, at, r * 1.2f, 2, 0.45f);
    Decal(fx, VfxSprite::FrostCrack, at, r * 1.2f, Rnd(fx, 0.0f, kTau), 2.2f, 0.75f);
    fx.Sound("glacial/shatter", at, 4, boss ? 1.0f : 0.85f, 0.04f);
    if (boss) fx.Shake(0.12f);
}

// ---------------------------------------------------------------------------------------------
// Evolution and the always-on aura
// ---------------------------------------------------------------------------------------------
void GlacialEvolution(EffectsSystem& fx, Vector2 at, float radius) {
    fx.Sound("glacial/evolve", at, 5, 1.0f, 0.5f);
    Light(fx, at, radius * 2.0f, kCyan, 1.2f, 0.5f, VfxLayer::Under);
    Swirl(fx, at, radius * 2.2f, fx.Extras() ? 20 : 12, 1.2f);
    Cracks(fx, at, radius * 2.4f, 10, 4.0f, true);
    {
        const Beat b(fx, 0.25f);
        Still(fx, VfxSprite::FrostBeam, at, radius * 1.6f, 0.0f, 0.8f, VfxLayer::Top, 1.0f, 0.12f);
        IceBlast(fx, at, radius * 1.4f, 0.6f, "glacial/freeze_wave");
        ColdFront(fx, at, radius * 0.4f, radius * 3.0f, 0.6f);
    }
    for (int i = 0; i < 8; ++i) {
        const Beat b(fx, 0.35f + 0.05f * static_cast<float>(i));
        const float a = kTau * static_cast<float>(i) / 8.0f;
        PillarRise(fx, Add(at, Scale(FromAngle(a + 0.3f * static_cast<float>(i % 2)), radius * (2.3f + 0.4f * static_cast<float>(i % 2)))), radius * (0.9f + 0.3f * static_cast<float>(i % 3)), 1.0f, i % 4 == 0);
    }
}

void GlacialAuraTick(EffectsSystem& fx, const std::string& petId, Vector2 at, float radius, float facing, float moving,
                     float intensity, float dt, float& accumulator, float& soundTimer) {
    accumulator += dt * intensity;
    soundTimer -= dt;
    const Vector2 fwd = FromAngle(facing);
    const Vector2 side{-fwd.y, fwd.x};
    // Heavy footfalls / wing beats (sound + frost prints: the Qilin's glow).
    if (moving > 0.3f && soundTimer <= 0.0f) {
        const bool wyrm = petId == "frost_wyrm";
        soundTimer = wyrm ? 0.5f : (petId == "yeti" ? 0.36f : 0.28f);
        fx.Sound(wyrm ? "glacial/wing_beat" : "glacial/step", at, 1, wyrm ? 0.25f : (petId == "yeti" ? 0.5f : 0.3f), 0.2f);
        if (!wyrm) {
            const float sg = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
            const Vector2 foot = Add(at, Add(Scale(fwd, radius * Rnd(fx, -0.4f, 0.3f)), Scale(side, sg * radius * 0.35f)));
            Decal(fx, VfxSprite::FrozenGround, foot, radius * (petId == "yeti" ? 0.3f : 0.2f), facing, 1.4f, 0.7f);
            if (petId == "glacial_qilin") Light(fx, foot, radius * 0.35f, kCyan, 0.5f, 0.45f, VfxLayer::Under);
            else bossvfx::Snow(fx, foot, radius * 0.15f, 1);
        }
    }
    if (accumulator < 0.05f) return;
    accumulator = 0.0f;
    // Cold breath from the mouth (a puff every so often, longer while casting).
    const Vector2 mouth = Add(at, Scale(fwd, radius * (petId == "frost_wyrm" ? 1.25f : 1.0f)));
    if (fx.RandomUnit() < 0.18f) bossvfx::Breath(fx, mouth, facing, radius * 0.6f, 0.4f, 1);
    // A small blizzard swirling round the body, snow catching in the fur / scales, crystals forming.
    if (fx.RandomUnit() < 0.22f) Swirl(fx, at, radius * 1.1f, 1, 0.7f);
    if (fx.RandomUnit() < 0.35f) bossvfx::Snow(fx, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * 0.8f)), radius * 0.2f, 1);
    if (fx.RandomUnit() < 0.2f) {  // a crystal forming on the body, flashing, melting away
        const Vector2 p = Add(at, Add(Scale(fwd, radius * Rnd(fx, -0.7f, 0.5f)), Scale(side, radius * Rnd(fx, -0.5f, 0.5f))));
        Light(fx, p, radius * 0.25f, kCore, 0.35f, 0.7f);
    }
    if (petId == "frost_wyrm") {  // cold wind curling round the wings
        for (float sg : {-1.0f, 1.0f}) {
            if (fx.RandomUnit() < 0.25f) {
                const Vector2 tip = Add(at, Add(Scale(side, sg * radius * 1.2f), Scale(fwd, -radius * 0.3f)));
                Gusts(fx, tip, 1, 60.0f, facing + kPi + sg * 0.4f, 0.4f, radius * 0.25f);
            }
        }
    } else if (petId == "glacial_qilin" && fx.RandomUnit() < 0.25f) {  // the ribbons of the mane shed snow
        bossvfx::Snow(fx, Sub(at, Scale(fwd, radius * 0.2f)), radius * 0.2f, 1, facing + kPi, 0.6f);
    }
}

}  // namespace elymon::vfx
