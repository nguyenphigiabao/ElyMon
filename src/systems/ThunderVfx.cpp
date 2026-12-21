// Mythical Pets, THUNDER batch (owner spec 2026-12-10, docs/MYTHICAL_PETS_DESIGN.md): presentation of the
// Thunderbird, the Raiju and the Storm Pegasus. Visual only, own RNG (EffectsSystem). Theme: thunder, storms,
// the energy of the sky.
// Lightning is always natural and branching (midpoint displacement, forks that thin out, return strokes that
// flicker), never a straight zig-zag; bolts strike the ground from the sky, storm clouds gather and drift,
// flashes are capped additive light, and energy jumps between targets. Every skill plays in beats
// (EffectsSystem::SetEmitDelay): prepare (the storm gathers), cast (the spirit, the bolt), impact (thunderclap,
// flash, shake), aftermath (scorch, crawling arcs, rain, rolling thunder). Lightning, clouds and wind are energy
// (flat tones + capped glow, no ink); storm crystal is solid (inked). No rings: fronts are gusts, ground arcs and
// separate strikes at uneven distances. The sound is real thunder ("thunder/*", systems/ThunderAudio.cpp).
#include <algorithm>
#include <cmath>
#include <vector>

#include "core/MathUtils.h"
#include "systems/BossVfx.h"
#include "systems/EffectsSystem.h"
#include "systems/MythicVfx.h"

namespace elymon::vfx {

using namespace elymon::math;

namespace {

constexpr Color kElec{255, 204, 82, 255};   // owner 2026-12-11: every Thunder skill effect is gold
constexpr Color kBlue{230, 146, 30, 255};    // deep amber (was storm blue)
constexpr Color kWhite{255, 250, 228, 255};
constexpr Color kGold{255, 207, 58, 255};
constexpr Color kGoldHi{255, 241, 168, 255};
constexpr Color kRain{232, 218, 182, 255};
constexpr Color kWind{246, 234, 204, 255};
constexpr Color kStormShadow{30, 22, 10, 255};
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

// Storm light: capped (never a white-out, owner rule after the Phoenix R).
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
    s.alpha1 = alpha * 0.5f;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = 1.2f;
    s.speedMin = s.speedMax = 0.0f;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, 1);
}

void Still(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float rotationRad, float life, VfxLayer layer,
           float sizeEnd = 1.05f, float popIn = 0.2f, float alpha = 1.0f, bool mirror = false) {
    VfxSpec s;
    s.sprite = sprite;
    s.layer = layer;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{250, 234, 196, 255};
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

// A side-view spirit (its sprite faces +X) moving along `angle`, kept upright: mirrored when it heads left.
void SpiritCharge(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float angle, float life, VfxLayer layer, float speed,
                  float alpha, float sizeEnd = 1.1f, float popIn = 0.15f, float drag = 0.2f) {
    const bool left = std::cos(angle) < 0.0f;
    VfxSpec s;
    s.sprite = sprite;
    s.layer = layer;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{250, 234, 196, 255};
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

void Decal(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float rotation, float life, float alpha = 0.9f,
           Color color = WHITE) {
    if (sprite == VfxSprite::LightningScorch) {  // a light scorch, never a black web over the ground
        alpha *= 0.42f;
        size *= 0.8f;
    }
    VfxDecal d;
    d.sprite = sprite;
    d.position = at;
    d.size = size;
    d.rotation = rotation;
    d.color = color;
    d.alpha = alpha;
    d.life = d.maxLife = life;
    d.fadeIn = 0.1f;
    fx.Decal(d);
}

// The shadow a storm cloud throws over the ground (darkens it; never a hard disc: a soft glow decal).
void StormShadow(EffectsSystem& fx, Vector2 at, float radius, float life, float alpha = 0.5f) {
    Decal(fx, VfxSprite::SoftGlow, at, radius, 0.0f, life, alpha, kStormShadow);
}

// --- Natural lightning -----------------------------------------------------------------------
// Midpoint displacement: each segment is split and its middle pushed sideways by a share of its length.
std::vector<Vector2> Jag(EffectsSystem& fx, Vector2 a, Vector2 b, float rough, int depth) {
    std::vector<Vector2> pts{a, b};
    for (int d = 0; d < depth; ++d) {
        std::vector<Vector2> out;
        out.reserve(pts.size() * 2);
        out.push_back(pts[0]);
        for (std::size_t i = 1; i < pts.size(); ++i) {
            const Vector2 p = pts[i - 1], q = pts[i];
            const Vector2 dd = Sub(q, p);
            const float len = Length(dd);
            const Vector2 n = len > 0.0f ? Vector2{-dd.y / len, dd.x / len} : Vector2{0.0f, 0.0f};
            out.push_back(Add(Lerp(p, q, Rnd(fx, 0.4f, 0.6f)), Scale(n, Rnd(fx, -1.0f, 1.0f) * len * rough)));
            out.push_back(q);
        }
        pts.swap(out);
    }
    return pts;
}

int DepthFor(float len) { return std::clamp(static_cast<int>(std::log2(std::max(len, 10.0f) / 9.0f)), 2, 6); }

// One branching bolt: the main channel, forks off it and (High+) sub-forks, each thinner and shorter.
// Returns the main channel so a return stroke can flicker down the same path.
std::vector<Vector2> Branch(EffectsSystem& fx, Vector2 a, Vector2 b, float width, float life, int forks, Color glow = kElec,
                            Color core = kWhite, float rough = 0.2f) {
    const float len = Distance(a, b);
    const int depth = DepthFor(len);
    std::vector<Vector2> main = Jag(fx, a, b, rough, depth);
    fx.BoltPath(main, glow, width, life, core);
    const float dir = std::atan2(b.y - a.y, b.x - a.x);
    const int n = static_cast<int>(main.size());
    for (int f = 0; f < forks; ++f) {
        const int i = std::clamp(static_cast<int>(Rnd(fx, 0.15f, 0.8f) * static_cast<float>(n - 1)), 1, n - 2);
        const float t = static_cast<float>(i) / static_cast<float>(n - 1);
        const float side = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
        const float fa = dir + side * Rnd(fx, 0.35f, 0.95f);
        const float flen = len * Rnd(fx, 0.14f, 0.36f) * (1.0f - 0.5f * t);
        const Vector2 p = main[static_cast<std::size_t>(i)];
        const Vector2 q = Add(p, Scale(FromAngle(fa), flen));
        std::vector<Vector2> sub = Jag(fx, p, q, rough * 1.15f, std::max(2, depth - 1));
        if (fx.Extras() && flen > 40.0f && fx.RandomUnit() < 0.65f) {
            const Vector2 s0 = sub[sub.size() / 2];
            const Vector2 s1 = Add(s0, Scale(FromAngle(fa + side * Rnd(fx, 0.3f, 0.8f)), flen * 0.45f));
            fx.BoltPath(Jag(fx, s0, s1, rough * 1.2f, std::max(2, depth - 2)), glow, width * 0.28f, life * 0.7f, core);
        }
        fx.BoltPath(std::move(sub), glow, width * 0.52f, life * 0.85f, core);
    }
    return main;
}

// Hot sparks thrown off a strike (stretched along their flight).
void Sparks(EffectsSystem& fx, Vector2 at, int count, float speed, Color tint = kElec, float direction = 0.0f, float spread = kTau) {
    VfxSpec s;
    s.sprite = VfxSprite::Spark;
    s.blend = VfxBlend::Additive;
    s.layer = VfxLayer::Over;
    s.color0 = kWhite;
    s.color1 = tint;
    s.color2 = kBlue;
    s.alpha0 = 1.0f;
    s.alpha1 = 0.9f;
    s.alpha2 = 0.0f;
    s.sizeMin = 3.0f;
    s.sizeMax = 6.0f;
    s.sizeEnd = 0.5f;
    s.speedMin = speed * 0.4f;
    s.speedMax = speed;
    s.direction = direction;
    s.spread = spread;
    s.gravity = 260.0f;
    s.drag = 2.6f;
    s.alignToVelocity = true;
    s.stretch = 0.012f;
    s.lifeMin = 0.22f;
    s.lifeMax = 0.45f;
    s.essential = true;
    fx.Emit(s, at, count);
}

// Little arcs of static clinging to something (ElectricArc sprites, flickering out).
void Static(EffectsSystem& fx, Vector2 at, float radius, int count, Color tint = WHITE) {
    VfxSpec s;
    s.sprite = VfxSprite::ElectricArc;
    s.blend = VfxBlend::Additive;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = tint;
    s.color2 = kElec;
    s.alpha0 = 1.0f;
    s.alpha1 = 0.8f;
    s.alpha2 = 0.0f;
    s.sizeMin = radius * 0.25f;
    s.sizeMax = radius * 0.45f;
    s.speedMin = 10.0f;
    s.speedMax = 50.0f;
    s.spawnRadius = radius * 0.6f;
    s.lifeMin = 0.1f;
    s.lifeMax = 0.22f;
    fx.Emit(s, at, count);
}

// Glowing motes of charge drifting up.
void Motes(EffectsSystem& fx, Vector2 at, float radius, int count, Color tint = kElec) {
    VfxSpec s;
    s.sprite = VfxSprite::SoftGlow;
    s.blend = VfxBlend::Additive;
    s.layer = VfxLayer::Over;
    s.color0 = kWhite;
    s.color1 = tint;
    s.color2 = tint;
    s.alpha0 = 0.0f;
    s.alpha1 = 0.8f;
    s.alpha2 = 0.0f;
    s.sizeMin = 4.0f;
    s.sizeMax = 8.0f;
    s.speedMin = 20.0f;
    s.speedMax = 70.0f;
    s.direction = kUp;
    s.spread = 1.6f;
    s.spawnRadius = radius;
    s.gravity = -40.0f;
    s.lifeMin = 0.4f;
    s.lifeMax = 0.8f;
    fx.Emit(s, at, count);
}

// Storm wind: pale streaks of air blown along `angle` (a gale front, never a ring).
void Gale(EffectsSystem& fx, Vector2 at, float angle, float spread, int count, float distance, Color tint = kWind, float spawn = 0.0f) {
    VfxSpec s;
    s.sprite = VfxSprite::IceWind;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = tint;
    s.color2 = Color{216, 196, 150, 255};
    s.alpha0 = 0.0f;
    s.alpha1 = 0.7f;
    s.alpha2 = 0.0f;
    s.sizeMin = 16.0f + distance * 0.04f;
    s.sizeMax = 26.0f + distance * 0.07f;
    s.sizeEnd = 1.4f;
    s.speedMin = distance * 1.3f;
    s.speedMax = distance * 2.2f;
    s.direction = angle;
    s.spread = spread;
    s.drag = 1.6f;
    s.alignToVelocity = true;
    s.spawnRadius = spawn;
    s.lifeMin = 0.4f;
    s.lifeMax = 0.7f;
    fx.Emit(s, at, count);
}

// Wind curls whirling round a centre (tangential; `inward` > 0 spirals them in): the cyclone, the gathering storm.
void Whirl(EffectsSystem& fx, Vector2 at, float radius, int count, float inward, Color tint = kWind, float life = 0.8f) {
    VfxSpec s;
    s.sprite = VfxSprite::BlizzardCurl;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = tint;
    s.color2 = Color{206, 186, 140, 255};
    s.alpha0 = 0.0f;
    s.alpha1 = 0.7f;
    s.alpha2 = 0.0f;
    s.sizeEnd = 1.2f;
    s.drag = 0.8f;
    s.alignToVelocity = true;
    s.lifeMin = life * 0.7f;
    s.lifeMax = life;
    for (int i = 0; i < count; ++i) {
        const float a = Rnd(fx, 0.0f, kTau);
        const Vector2 p = Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.35f, 1.0f)));
        VfxSpec one = s;
        one.sizeMin = one.sizeMax = Rnd(fx, 0.14f, 0.22f) * radius + 12.0f;
        one.speedMin = one.speedMax = Rnd(fx, 160.0f, 280.0f) * std::min(1.6f, radius / 160.0f + 0.4f);
        one.direction = a + kPi * 0.5f + inward + Rnd(fx, -0.2f, 0.2f);
        one.spread = 0.0f;
        fx.Emit(one, p, 1);
    }
}

// A storm cloud drifting over the ground (drawn above everything, see-through so the fight stays readable).
void Cloud(EffectsSystem& fx, Vector2 at, float size, float life, float alpha = 0.55f, float drift = 18.0f) {
    VfxSpec s;
    s.sprite = VfxSprite::StormCloud;
    s.layer = VfxLayer::Top;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{214, 204, 180, 255};
    s.alpha0 = 0.0f;
    s.alpha1 = alpha;
    s.alpha2 = 0.0f;
    s.sizeMin = size * 0.85f;
    s.sizeMax = size * 1.15f;
    s.sizeEnd = 1.15f;
    s.popIn = 0.0f;
    s.speedMin = drift * 0.4f;
    s.speedMax = drift;
    s.drag = 0.0f;
    s.spinMin = -0.08f;
    s.spinMax = 0.08f;
    s.lifeMin = life * 0.85f;
    s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, 1);
}

// Rain driven slantwise by the storm wind over an area.
void Rain(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::Spark;
    s.layer = VfxLayer::Top;
    s.color0 = s.color1 = kRain;
    s.color2 = kRain;
    s.alpha0 = 0.0f;
    s.alpha1 = 0.55f;
    s.alpha2 = 0.0f;
    s.sizeMin = 2.0f;
    s.sizeMax = 3.2f;
    s.speedMin = 700.0f;
    s.speedMax = 900.0f;
    s.direction = kPi * 0.5f + 0.32f;
    s.spread = 0.08f;
    s.drag = 0.0f;
    s.alignToVelocity = true;
    s.stretch = 0.02f;
    s.spawnRadius = radius;
    s.lifeMin = 0.12f;
    s.lifeMax = 0.24f;
    fx.Emit(s, Sub(at, Vector2{40.0f, 80.0f}), count);
}

// Shards of storm crystal (solid, inked) flung out and falling back.
void Crystals(EffectsSystem& fx, Vector2 at, int count, float speed, float direction = kUp, float spread = kTau) {
    VfxSpec s;
    s.sprite = VfxSprite::StormCrystal;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{236, 222, 190, 255};
    s.alpha0 = s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.sizeMin = 6.0f;
    s.sizeMax = 11.0f;
    s.speedMin = speed * 0.5f;
    s.speedMax = speed;
    s.direction = direction;
    s.spread = spread;
    s.gravity = 820.0f;
    s.drag = 0.8f;
    s.spinMin = -9.0f;
    s.spinMax = 9.0f;
    s.lifeMin = 0.5f;
    s.lifeMax = 0.85f;
    fx.Emit(s, at, count);
}

// Loose storm feathers tumbling down (the Thunderbird).
void Feathers(EffectsSystem& fx, Vector2 at, int count, float speed, float spawn = 0.0f) {
    VfxSpec s;
    s.sprite = VfxSprite::ThunderQuill;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{236, 220, 186, 255};
    s.alpha0 = s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.sizeMin = 9.0f;
    s.sizeMax = 14.0f;
    s.speedMin = speed * 0.4f;
    s.speedMax = speed;
    s.gravity = 70.0f;
    s.drag = 2.2f;
    s.spinMin = -4.0f;
    s.spinMax = 4.0f;
    s.spawnRadius = spawn;
    s.lifeMin = 0.9f;
    s.lifeMax = 1.4f;
    fx.Emit(s, at, count);
}

// Arcs crawling over the ground away from a strike (the energy spreading out, lying flat).
void GroundArcs(EffectsSystem& fx, Vector2 at, float reach, int count, Color glow = kElec, Color core = kWhite, float width = 2.4f) {
    const float phase = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < count; ++i) {
        const float a = phase + kTau * static_cast<float>(i) / static_cast<float>(count) + Rnd(fx, -0.45f, 0.45f);
        const Vector2 end = Add(at, Scale(FromAngle(a), reach * Rnd(fx, 0.45f, 1.0f)));
        Branch(fx, at, end, width, Rnd(fx, 0.18f, 0.3f), 1, glow, core, 0.28f);
    }
}

// A bolt from the sky onto one spot: the leader channel with forks, a return stroke flickering down the same
// path, the flash, the burst of light, a Lichtenberg scorch, arcs crawling over the ground, sparks, dust.
void SkyBolt(EffectsSystem& fx, Vector2 at, float size, float power, bool gold = false, bool sound = true) {
    const Color glow = gold ? kGold : kElec;
    const Color core = gold ? kGoldHi : kWhite;
    const Vector2 sky{at.x + Rnd(fx, -70.0f, 70.0f) * power, at.y - Rnd(fx, 330.0f, 430.0f)};
    std::vector<Vector2> path = Branch(fx, sky, at, 6.5f * power, 0.26f, power > 1.2f ? 4 : 3, glow, core, 0.2f);
    {
        const Beat b(fx, 0.07f);  // the return stroke: the same channel flashes again
        fx.BoltPath(path, glow, 4.6f * power, 0.15f, core);
    }
    if (fx.Extras()) {
        const Beat b(fx, 0.15f);
        fx.BoltPath(path, glow, 3.0f * power, 0.1f, core);
    }
    Light(fx, at, size * 2.6f, gold ? kGold : kElec, 0.3f, 0.85f);
    Light(fx, at, size * 1.1f, kWhite, 0.14f, 0.9f);
    Still(fx, VfxSprite::ThunderBurst, at, size * 0.95f, Rnd(fx, 0.0f, kTau), 0.22f, VfxLayer::Over, 1.3f, 0.08f);
    Decal(fx, VfxSprite::LightningScorch, at, size * 1.4f, Rnd(fx, 0.0f, kTau), 4.5f, 0.85f);
    GroundArcs(fx, at, size * 1.7f, 2 + static_cast<int>(power * 1.5f), glow, core);
    Sparks(fx, at, static_cast<int>((fx.Extras() ? 12.0f : 7.0f) * power), 260.0f + 120.0f * power, glow);
    if (fx.Extras()) Static(fx, at, size * 0.8f, 3);
    bossvfx::Dust(fx, at, size * 0.6f, 3);
    fx.Shake(0.04f * power);
    if (sound) fx.Sound(power > 1.3f ? "thunder/clap" : "thunder/strike", at, 4, std::min(1.0f, 0.5f + 0.2f * power), 0.04f);
}

// The heart of a thunderclap: a blinding (but capped) flash, the burst, radial arcs, gale outward, dust, crystals.
void Thunderclap(EffectsSystem& fx, Vector2 at, float radius, float shake, const char* sound, bool gold = false) {
    const Color glow = gold ? kGold : kElec;
    const Color core = gold ? kGoldHi : kWhite;
    Light(fx, at, radius * 2.2f, glow, 0.45f, 1.0f, VfxLayer::Under);
    Light(fx, at, radius * 1.2f, kWhite, 0.2f, 0.9f);
    Still(fx, VfxSprite::ThunderBurst, at, radius * 0.7f, Rnd(fx, 0.0f, kTau), 0.3f, VfxLayer::Over, 1.35f, 0.06f);
    Decal(fx, VfxSprite::LightningScorch, at, radius * 1.0f, Rnd(fx, 0.0f, kTau), 6.0f, 0.9f);
    GroundArcs(fx, at, radius * 1.05f, fx.Extras() ? 9 : 6, glow, core, 3.0f);
    const int gusts = fx.Extras() ? 10 : 6;
    for (int i = 0; i < gusts; ++i) {
        const float a = kTau * static_cast<float>(i) / static_cast<float>(gusts) + Rnd(fx, -0.3f, 0.3f);
        Gale(fx, Add(at, Scale(FromAngle(a), radius * 0.25f)), a, 0.25f, 2, radius * 0.9f);
    }
    Sparks(fx, at, fx.Extras() ? 24 : 14, 420.0f + radius, glow);
    bossvfx::Dust(fx, at, radius * 0.7f, fx.Extras() ? 10 : 6);
    if (fx.Extras()) bossvfx::DustSettle(fx, at, radius * 0.8f, 5);
    if (shake > 0.0f) fx.Shake(shake);
    if (sound != nullptr) fx.Sound(sound, at, 5, 1.0f, 0.05f);
}

// --- Tracked state (visual only) --------------------------------------------------------------------------
Vector2 g_heavenFrom{0.0f, 0.0f};  // where the Storm Pegasus took off for Heaven's Thunder
float g_heavenAngle = 0.0f;
float g_flashAccum = 0.0f;         // Flashstep: the bolt body is laid in short segments

}  // namespace

void ThunderBolt(EffectsSystem& fx, Vector2 from, Vector2 to, float width, float life, int forks) {
    Branch(fx, from, to, width, life, forks);
}

// ---------------------------------------------------------------------------------------------
// Personal hit marks
// ---------------------------------------------------------------------------------------------
void ThunderSignatureHit(EffectsSystem& fx, const std::string& petId, Vector2 at, float angle, float size, float power) {
    const float s = size * (0.8f + 0.3f * power);
    if (petId == "raiju") {  // rakes of golden lightning
        Still(fx, VfxSprite::ThunderClaw, at, s * 1.3f, angle + Rnd(fx, -0.4f, 0.4f), 0.24f, VfxLayer::Over, 1.1f, 0.08f);
        Branch(fx, Add(at, Scale(FromAngle(angle + 2.4f), s)), Add(at, Scale(FromAngle(angle - 0.7f), s)), 2.2f, 0.18f, 1, kGold, kGoldHi);
        Sparks(fx, at, 5, 220.0f, kGold, angle, 1.2f);
        Light(fx, at, s * 2.0f, kGold, 0.18f, 0.5f);
        return;
    }
    if (petId == "storm_pegasus") {  // storm crystal chips and arcs over the ground
        Crystals(fx, at, 3, 220.0f);
        GroundArcs(fx, at, s * 1.6f, 2);
        Light(fx, at, s * 1.8f, kElec, 0.18f, 0.45f);
        return;
    }
    // Thunderbird: a quill strike bursts into forks
    Still(fx, VfxSprite::ThunderBurst, at, s * 0.8f, Rnd(fx, 0.0f, kTau), 0.18f, VfxLayer::Over, 1.2f, 0.08f);
    GroundArcs(fx, at, s * 1.8f, 3);
    Sparks(fx, at, 6, 240.0f);
    Light(fx, at, s * 2.0f, kElec, 0.2f, 0.55f);
    fx.Sound("thunder/bolt_hit", at, 2, 0.5f, 0.05f);
}

// ---------------------------------------------------------------------------------------------
// Basic attacks
// ---------------------------------------------------------------------------------------------
void ThunderStrike(EffectsSystem& fx, const std::string& style, Vector2 from, Vector2 to, float petRadius, bool empowered) {
    const float angle = std::atan2(to.y - from.y, to.x - from.x);
    if (style == "s_rake") {  // Raiju: fast rakes of electrified claws, alternating sides
        const float swing = fx.RandomUnit() < 0.5f ? 0.5f : -0.5f;
        Still(fx, VfxSprite::ThunderClaw, to, petRadius * (empowered ? 1.7f : 1.15f), angle + swing - 0.6f, 0.22f, VfxLayer::Over, 1.1f, 0.06f);
        Branch(fx, Add(to, Scale(FromAngle(angle + 2.2f), petRadius * 0.9f)), Add(to, Scale(FromAngle(angle - 0.8f), petRadius * 0.9f)), 2.0f,
               0.16f, 1, kGold, kGoldHi);
        Sparks(fx, to, fx.Extras() ? 7 : 4, 240.0f, kGold, angle, 1.2f);
        Light(fx, to, petRadius * 1.8f, kGold, 0.16f, 0.5f);
        fx.Sound("thunder/claw", to, 2, 0.6f, 0.04f);
        if (empowered) {  // Static Charge: the stored charge discharges as a bolt and a crack of thunder
            const Beat b(fx, 0.05f);
            SkyBolt(fx, to, petRadius * 1.3f, 1.0f, true, false);
            fx.Sound("thunder/crack", to, 3, 0.85f, 0.05f);
        }
        return;
    }
    // Storm Pegasus: a hoof shod in storm crystal; thunder cracks on every blow
    Crystals(fx, to, fx.Extras() ? 4 : 2, 240.0f);
    Still(fx, VfxSprite::ThunderBurst, to, petRadius * 0.7f, Rnd(fx, 0.0f, kTau), 0.16f, VfxLayer::Over, 1.2f, 0.06f);
    GroundArcs(fx, to, petRadius * 1.5f, 2);
    Light(fx, to, petRadius * 1.6f, kElec, 0.16f, 0.5f);
    bossvfx::Dust(fx, to, petRadius * 0.4f, 2);
    fx.Sound("thunder/hoof_strike", to, 2, 0.65f, 0.04f);
    if (empowered) {
        const Beat b(fx, 0.04f);
        SkyBolt(fx, to, petRadius * 1.3f, 1.0f);
    }
}

void ThunderShot(EffectsSystem& fx, const std::string& style, Vector2 at, float angle) {
    (void)style;  // the Thunderbird flings a storm feather with a beat of its wings
    Gale(fx, at, angle, 0.5f, fx.Extras() ? 3 : 2, 120.0f);
    Sparks(fx, at, 3, 160.0f, kElec, angle, 0.8f);
    Light(fx, at, 30.0f, kElec, 0.12f, 0.5f);
    fx.Sound("thunder/quill", at, 1, 0.5f, 0.05f);
}

void ThunderSkyStrike(EffectsSystem& fx, Vector2 at, float delay) {
    // Sky's Judgement: as the feather lands, a bolt from the sky strikes the target.
    const Beat b(fx, delay);
    SkyBolt(fx, at, 44.0f, 1.1f);
    Cloud(fx, Sub(at, Vector2{0.0f, 40.0f}), 110.0f, 0.9f, 0.4f, 12.0f);
}

void ThunderTravel(EffectsSystem& fx, Vector2 at, Vector2 velocity, float radius, int kind, float dt, float& accumulator) {
    (void)kind;
    accumulator += dt;
    if (accumulator < 0.03f) return;
    accumulator = 0.0f;
    const float angle = std::atan2(velocity.y, velocity.x);
    const Vector2 back = Sub(at, Scale(FromAngle(angle), radius * 2.4f));
    if (fx.RandomUnit() < 0.5f) {  // lightning crackling off the feather
        Branch(fx, at, Add(back, Scale(FromAngle(angle + kPi * 0.5f), Rnd(fx, -1.0f, 1.0f) * radius * 1.6f)), 1.6f, 0.1f, 0);
    }
    Sparks(fx, back, 1, 90.0f, kElec, angle + kPi, 1.0f);
}

void ThunderCast(EffectsSystem& fx, const std::string& style, Vector2 at, float angle, float petRadius) {
    (void)style;
    Gale(fx, at, angle, 0.6f, 3, 140.0f);
    Static(fx, at, petRadius, 3);
    Light(fx, at, petRadius * 2.0f, kElec, 0.18f, 0.5f);
    fx.Sound("thunder/crack", at, 3, 0.6f, 0.05f);
}

// ---------------------------------------------------------------------------------------------
// Storm Hooves (Storm Pegasus Q): rears, stamps both forehooves, lightning crawls over the ground ahead
// ---------------------------------------------------------------------------------------------
void ThunderCone(EffectsSystem& fx, const std::string& style, Vector2 origin, float angle, float spread, float range) {
    (void)style;
    const Vector2 dir = FromAngle(angle);
    const Vector2 hooves = Add(origin, Scale(dir, 36.0f));
    // Rear: wings beat, storm gathers in the hooves.
    Gale(fx, origin, angle + kPi, 0.9f, 3, 120.0f);
    Static(fx, hooves, 30.0f, 3);
    fx.Sound("thunder/neigh", origin, 3, 0.7f, 0.2f);
    const Beat stamp(fx, 0.14f);
    // Stamp: the hooves crash down, a crack of thunder, storm crystal flying.
    Thunderclap(fx, hooves, 70.0f, 0.18f, "thunder/stomp");
    Crystals(fx, hooves, fx.Extras() ? 8 : 5, 360.0f, angle, 1.4f);
    fx.Sound("thunder/crack", hooves, 4, 0.9f, 0.05f);
    // Lightning races over the ground through the fan, each arc forking as it goes; scorch along the paths.
    const int arcs = fx.Extras() ? 9 : 6;
    for (int i = 0; i < arcs; ++i) {
        const float rel = (static_cast<float>(i) + 0.5f) / static_cast<float>(arcs) - 0.5f;
        const float a = angle + rel * spread * 0.92f + Rnd(fx, -0.06f, 0.06f);
        const float reach = range * Rnd(fx, 0.72f, 1.0f);
        const Beat b(fx, 0.02f * static_cast<float>(i % 3));
        const Vector2 end = Add(hooves, Scale(FromAngle(a), reach));
        Branch(fx, hooves, end, 3.2f, 0.3f, 2, kElec, kWhite, 0.22f);
        Decal(fx, VfxSprite::LightningScorch, Lerp(hooves, end, 0.7f), reach * 0.22f, a, 3.5f, 0.7f);
        {
            const Beat tip(fx, 0.08f);
            Light(fx, end, 50.0f, kElec, 0.2f, 0.6f);
            Sparks(fx, end, 4, 200.0f);
            bossvfx::Dust(fx, end, 18.0f, 1);
        }
    }
    Gale(fx, hooves, angle, spread * 0.5f, fx.Extras() ? 8 : 5, range * 0.7f);
    fx.Sound("thunder/roll_short", Add(origin, Scale(dir, range * 0.5f)), 3, 0.7f, 0.2f);
    // Owner 2026-12-13 (Q looked thin): the stamp rolls out as three waves of storm across the fan; the sky above
    // darkens, bolts drop on each wave front and the ground crackles and throws crystal as it passes.
    StormShadow(fx, Add(hooves, Scale(dir, range * 0.55f)), range * 0.6f, 0.9f, 0.4f);
    for (int w = 0; w < 3; ++w) {
        const float d = range * (0.35f + 0.3f * static_cast<float>(w));
        const Beat wave(fx, 0.05f + 0.09f * static_cast<float>(w));
        const int n = 2 + w;
        for (int i = 0; i < n; ++i) {
            const float rel = n == 1 ? 0.0f : static_cast<float>(i) / static_cast<float>(n - 1) - 0.5f;
            const float a = angle + rel * spread * 0.8f + Rnd(fx, -0.08f, 0.08f);
            const Vector2 p = Add(hooves, Scale(FromAngle(a), d * Rnd(fx, 0.9f, 1.05f)));
            GroundArcs(fx, p, 46.0f + 12.0f * static_cast<float>(w), fx.Extras() ? 4 : 3);
            Static(fx, p, 26.0f, 2);
            bossvfx::Dust(fx, p, 22.0f, 2);
            if (i % 2 == w % 2) {  // a bolt on every other point of the wave front
                SkyBolt(fx, p, 30.0f + 6.0f * static_cast<float>(w), 0.8f, false, i == 0);
                Crystals(fx, p, fx.Extras() ? 5 : 3, 260.0f);
            }
        }
        fx.Shake(0.05f + 0.02f * static_cast<float>(w));
    }
}

void ThunderPulse(EffectsSystem& fx, const std::string& style, Vector2 at, float radius) {
    (void)style;
    Thunderclap(fx, at, radius, 0.15f, "thunder/clap");
}

void ThunderNova(EffectsSystem& fx, const std::string& style, Vector2 at, float radius) {
    (void)style;
    Thunderclap(fx, at, radius, 0.2f, "thunder/clap");
    for (int i = 0; i < 4; ++i) {
        const Beat b(fx, 0.06f + 0.08f * static_cast<float>(i));
        SkyBolt(fx, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * Rnd(fx, 0.3f, 0.85f))), 40.0f, 1.0f, false, i == 0);
    }
}

// ---------------------------------------------------------------------------------------------
// Zones: Lightning Barrage, Wrath of the Storm (storms of strikes), Cyclone Wings (a cyclone)
// ---------------------------------------------------------------------------------------------
void ThunderZoneStart(EffectsSystem& fx, const std::string& style, Vector2 at, float radius, float duration) {
    if (style == "s_cyclone") {
        // Cyclone Wings: the Pegasus' wings whip the air into a cyclone; it rises out of a burst of wind.
        Whirl(fx, at, radius * 0.9f, fx.Extras() ? 14 : 8, 0.5f);
        bossvfx::Dust(fx, at, radius * 0.7f, fx.Extras() ? 10 : 6);
        Still(fx, VfxSprite::StormCyclone, Add(at, Vector2{0.0f, radius * 0.25f}), radius * 1.0f, 0.0f, 0.5f, VfxLayer::Over, 1.1f, 0.4f, 0.9f);
        Branch(fx, Sub(at, Vector2{0.0f, radius * 1.4f}), at, 4.0f, 0.24f, 2);
        Light(fx, at, radius * 1.4f, kElec, 0.3f, 0.6f, VfxLayer::Under);
        fx.Sound("thunder/cyclone", at, 4, 0.9f, 0.1f);
        fx.SoundLoop("thunder/cyclone_loop", at, duration, 3, 0.65f);
        return;
    }
    const bool wrath = style == "s_wrath";
    // The storm gathers over the area: thunderclouds roll in, the ground darkens under them, the wind rises.
    StormShadow(fx, at, radius * (wrath ? 1.5f : 1.3f), duration + 0.6f, wrath ? 0.6f : 0.45f);
    const int clouds = wrath ? (fx.Extras() ? 7 : 5) : (fx.Extras() ? 4 : 3);
    for (int i = 0; i < clouds; ++i) {
        const float a = Rnd(fx, 0.0f, kTau);
        const Vector2 p = Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.1f, 0.75f)));
        Cloud(fx, Sub(p, Vector2{0.0f, radius * 0.25f}), radius * (wrath ? 0.75f : 0.65f), duration + 0.4f, wrath ? 0.6f : 0.5f);
    }
    for (int i = 0; i < (wrath ? 8 : 4); ++i) {
        const float a = Rnd(fx, 0.0f, kTau);
        Gale(fx, Add(at, Scale(FromAngle(a), radius)), a + kPi + 0.4f, 0.3f, 2, radius * 0.5f);
    }
    if (wrath) {
        // Wrath of the Storm: the Thunderbird's spirit spreads its wings across the storm, the first giant bolt.
        Still(fx, VfxSprite::ThunderbirdSpirit, Sub(at, Vector2{0.0f, radius * 0.25f}), std::min(210.0f, radius * 0.55f), 0.0f, 1.1f, VfxLayer::Top,
              1.12f, 0.25f, 0.8f);
        Light(fx, at, radius * 1.8f, kElec, 0.6f, 0.6f, VfxLayer::Under);
        {
            const Beat b(fx, 0.18f);
            SkyBolt(fx, at, 90.0f, 2.0f);
            Thunderclap(fx, at, radius * 0.45f, 0.3f, nullptr);
        }
        fx.Sound("thunder/eagle_cry", at, 4, 0.9f, 0.3f);
        fx.Sound("thunder/storm_gather", at, 5, 1.0f, 0.3f);
        fx.SoundLoop("thunder/storm_loop", at, duration, 4, 0.85f);
    } else {
        // Lightning Barrage: the first bolt cracks down as the cloud forms.
        const Beat b(fx, 0.12f);
        SkyBolt(fx, at, 50.0f, 1.2f);
        fx.Sound("thunder/storm_gather", at, 4, 0.7f, 0.3f);
        fx.SoundLoop("thunder/storm_loop", at, duration, 3, 0.55f);
    }
}

void ThunderStrikeFall(EffectsSystem& fx, Vector2 at, float size, int style) {
    if (style == 2) {  // Wrath of the Storm: giant bolts, each throwing forks to the ground around it
        SkyBolt(fx, at, 64.0f * size, 1.7f * size);
        if (fx.RandomUnit() < 0.5f) {
            const Beat b(fx, 0.05f);
            const Vector2 near = Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), Rnd(fx, 50.0f, 110.0f)));
            SkyBolt(fx, near, 36.0f, 0.9f, false, false);
        }
        if (fx.Extras()) Rain(fx, at, 90.0f, 6);
        return;
    }
    SkyBolt(fx, at, 46.0f * size, 1.15f * size);  // Lightning Barrage
}

void ThunderClap(EffectsSystem& fx, Vector2 at, float radius) {
    // The end of the Wrath of the Storm: the sky splits in one thunderclap; bolts crash down all over the storm
    // within a heartbeat, the gale blows outward, the scorched ground keeps crackling.
    Light(fx, at, radius * 2.0f, kWhite, 0.35f, 0.8f, VfxLayer::Under);
    SkyBolt(fx, at, 110.0f, 2.4f, false, false);
    Thunderclap(fx, at, radius * 0.8f, 0.55f, "thunder/clap_huge");
    fx.Sound("thunder/roll", at, 5, 1.0f, 0.3f);
    const int bolts = fx.Extras() ? 9 : 6;
    const float phase = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < bolts; ++i) {
        const float a = phase + kTau * static_cast<float>(i) / static_cast<float>(bolts) + Rnd(fx, -0.35f, 0.35f);
        const Vector2 p = Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.35f, 0.9f)));
        const Beat b(fx, 0.03f + 0.035f * static_cast<float>(i));
        SkyBolt(fx, p, 52.0f, 1.3f, false, i % 3 == 0);
    }
    {
        const Beat after(fx, 0.45f);  // aftermath: crawling arcs on the scorched ground, the rain sweeping on
        for (int i = 0; i < 4; ++i) GroundArcs(fx, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * Rnd(fx, 0.2f, 0.7f))), 60.0f, 2);
        if (fx.Extras()) Rain(fx, at, radius * 0.8f, 16);
        Motes(fx, at, radius * 0.6f, fx.Extras() ? 12 : 6);
    }
}

void ThunderCycloneLash(EffectsSystem& fx, Vector2 cyclone, float radius, Vector2 target, int index) {
    // Cyclone Wings (owner 2026-12-11): a bolt bursts out of the side of the funnel and jolts an enemy: it leaves
    // the funnel part-way up (the cyclone stands on its foot), forks on the way and explodes on the target.
    const Vector2 to = Sub(target, cyclone);
    const float side = to.x >= 0.0f ? 1.0f : -1.0f;
    const Vector2 from = Add(cyclone, Vector2{side * radius * Rnd(fx, 0.18f, 0.32f), -radius * Rnd(fx, 0.35f, 0.85f)});
    const Beat b(fx, 0.04f * static_cast<float>(index));  // the lashes crack out one after another, not as one
    Light(fx, from, radius * 0.45f, kGold, 0.14f, 0.55f);
    Branch(fx, from, target, 3.4f, 0.2f, fx.Extras() ? 2 : 1, kGold, kWhite, 0.24f);
    Light(fx, target, 70.0f, kGoldHi, 0.18f, 0.7f);
    Sparks(fx, target, fx.Extras() ? 8 : 4, 230.0f, kGold);
    Decal(fx, VfxSprite::LightningScorch, target, 40.0f, Rnd(fx, 0.0f, kTau), 2.4f, 0.6f);
    fx.Sound(index == 0 ? "thunder/crack" : "thunder/bolt_hit", target, 3, index == 0 ? 0.8f : 0.55f, 0.1f);
}

void ThunderFieldTick(EffectsSystem& fx, Vector2 at, float radius, float fade, int style, bool small, float dt, float& accumulator) {
    accumulator += dt;
    const float step = small ? 0.28f : 0.1f;
    if (accumulator < step) return;
    accumulator = 0.0f;
    if (fade <= 0.05f) return;
    if (small || style == 3) {  // charged ground (Flashstep / Tempest Flight trails): crackles across it
        if (fx.RandomUnit() < 0.55f * fade) {
            const float a = Rnd(fx, 0.0f, kTau);
            Branch(fx, Add(at, Scale(FromAngle(a), radius * 0.9f)), Add(at, Scale(FromAngle(a + Rnd(fx, 2.2f, 4.0f)), radius * 0.9f)), 1.5f,
                   0.12f, 0, small ? kGold : kElec, small ? kGoldHi : kWhite, 0.3f);
        }
        if (fx.RandomUnit() < 0.3f * fade) Sparks(fx, at, 1, 90.0f, kElec, kUp, 1.4f);
        return;
    }
    if (style == 1) {  // the cyclone: funnel frames crossfading, wind and debris whirling in, lightning lashing inside
        Still(fx, VfxSprite::StormCyclone, Add(at, Vector2{Rnd(fx, -8.0f, 8.0f), radius * 0.25f}), radius * Rnd(fx, 0.95f, 1.05f),
              Rnd(fx, -0.05f, 0.05f), 0.34f, VfxLayer::Over, 1.04f, 0.2f, 0.8f * fade);
        Whirl(fx, at, radius * 0.95f, fx.Extras() ? 3 : 2, 0.45f, kWind, 0.6f);
        if (fx.RandomUnit() < 0.35f) bossvfx::Dust(fx, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * 0.6f)), 20.0f, 1);
        if (fx.RandomUnit() < 0.4f * fade) {  // a bolt lashing down the funnel
            const Vector2 top = Add(at, Vector2{Rnd(fx, -radius * 0.4f, radius * 0.4f), -radius * 1.4f});
            Branch(fx, top, Add(at, Vector2{Rnd(fx, -radius * 0.2f, radius * 0.2f), Rnd(fx, -10.0f, 10.0f)}), 2.6f, 0.16f, 1);
            Light(fx, at, radius * 0.9f, kElec, 0.16f, 0.4f);
            fx.Sound("thunder/crack", at, 2, 0.45f, 0.15f);
        }
        return;
    }
    // A storm over the area (Lightning Barrage 0, Wrath of the Storm 4): rain, gusts, flickers inside the clouds,
    // small arcs on the wet ground.
    const bool great = style == 4;
    Rain(fx, at, radius * 0.9f, static_cast<int>((fx.Extras() ? (great ? 10.0f : 6.0f) : (great ? 5.0f : 3.0f)) * fade));
    if (fx.RandomUnit() < (great ? 0.3f : 0.15f) * fade) {  // a flash inside the clouds (sheet lightning)
        const Vector2 p = Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * Rnd(fx, 0.0f, 0.8f)));
        Light(fx, Sub(p, Vector2{0.0f, radius * 0.25f}), radius * 0.7f, kElec, 0.14f, 0.5f);
        if (fx.Extras()) {
            const Vector2 q = Add(p, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * 0.35f));
            fx.BoltPath(Jag(fx, Sub(p, Vector2{0.0f, radius * 0.3f}), Sub(q, Vector2{0.0f, radius * 0.3f}), 0.3f, 3), kElec, 1.4f, 0.12f, kWhite);
        }
    }
    if (fx.RandomUnit() < 0.18f * fade) {
        const float a = Rnd(fx, 0.0f, kTau);
        Gale(fx, Add(at, Scale(FromAngle(a), radius)), a + kPi + 0.5f, 0.3f, 1, radius * 0.5f);
    }
    if (great && fx.RandomUnit() < 0.25f * fade) {
        GroundArcs(fx, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * Rnd(fx, 0.1f, 0.8f))), 50.0f, 1);
    }
}

// ---------------------------------------------------------------------------------------------
// Thunder Talons (Thunderbird Q), Lightning Claw (Raiju Q): springs onto the prey
// ---------------------------------------------------------------------------------------------
void ThunderBite(EffectsSystem& fx, const std::string& style, Vector2 from, Vector2 to, float targetRadius) {
    const float angle = std::atan2(to.y - from.y, to.x - from.x);
    const float size = std::max(40.0f, targetRadius * 1.4f);
    if (style == "s_talons") {
        // The swoop: a streak of lightning down onto the prey, feathers shed on the way.
        Branch(fx, from, to, 5.0f, 0.2f, 2);
        Gale(fx, from, angle, 0.3f, fx.Extras() ? 4 : 2, Distance(from, to) * 0.7f);
        Feathers(fx, Lerp(from, to, 0.5f), fx.Extras() ? 5 : 3, 120.0f, 30.0f);
        fx.Sound("thunder/dive_whoosh", from, 3, 0.7f, 0.1f);
        const Beat strike(fx, 0.06f);
        // The rake: two great talon rakes, then the lightning they carry explodes around the target.
        Still(fx, VfxSprite::ThunderClaw, to, size * 1.4f, angle - 0.7f, 0.3f, VfxLayer::Over, 1.1f, 0.06f);
        Still(fx, VfxSprite::ThunderClaw, to, size * 1.2f, angle - 0.1f, 0.26f, VfxLayer::Over, 1.1f, 0.06f);
        fx.Sound("thunder/talon", to, 4, 0.9f, 0.05f);
        fx.Sound("thunder/eagle_cry", from, 3, 0.65f, 0.4f);
        const Beat burst(fx, 0.08f);
        Thunderclap(fx, to, 120.0f, 0.18f, "thunder/clap");
        SkyBolt(fx, to, 50.0f, 1.3f, false, false);
        Feathers(fx, to, fx.Extras() ? 6 : 3, 180.0f);
        return;
    }
    // Lightning Claw, first strike: the Raiju lands on the prey as a flash of gold lightning and tears into it.
    Branch(fx, from, to, 6.0f, 0.18f, 2, kGold, kGoldHi);
    Light(fx, to, size * 1.6f, kGold, 0.2f, 0.6f);
    Still(fx, VfxSprite::ThunderClaw, to, size * 1.2f, angle - 0.5f, 0.2f, VfxLayer::Over, 1.1f, 0.05f);
    Sparks(fx, to, fx.Extras() ? 8 : 5, 260.0f, kGold, angle, 1.4f);
    fx.Sound("thunder/flash", from, 3, 0.7f, 0.05f);
    fx.Sound("thunder/claw", to, 3, 0.85f, 0.02f);
}

void ThunderFollowUp(EffectsSystem& fx, const std::string& style, int index, Vector2 from, Vector2 to, float targetRadius) {
    (void)style;  // Lightning Claw: claw strikes 2-5, each throwing a spark of lightning; the last stuns
    const float angle = std::atan2(to.y - from.y, to.x - from.x);
    const float size = std::max(40.0f, targetRadius * 1.4f);
    const bool last = index >= 4;
    const float swing = index % 2 == 0 ? -0.6f : 0.5f;
    Still(fx, VfxSprite::ThunderClaw, Add(to, Scale(FromAngle(angle + kPi * 0.5f), swing * 8.0f)), size * (last ? 1.6f : 1.15f),
          angle + swing - 0.2f, 0.2f, VfxLayer::Over, 1.1f, 0.05f);
    const Color glow = index % 2 == 0 ? kGold : kElec;
    const Color core = index % 2 == 0 ? kGoldHi : kWhite;
    Branch(fx, Add(to, Scale(FromAngle(angle + kPi * 0.5f + swing), size)), Add(to, Scale(FromAngle(angle - kPi * 0.5f + swing), size)), 2.4f,
           0.15f, 1, glow, core);
    Sparks(fx, to, last ? 12 : 4, last ? 360.0f : 220.0f, glow, angle, 1.5f);
    Light(fx, to, size * (last ? 2.2f : 1.4f), glow, 0.16f, 0.55f);
    fx.Sound("thunder/claw", to, 3, last ? 1.0f : 0.75f, 0.0f);
    if (last) {  // the last strike: a bolt from the sky and a crack of thunder
        SkyBolt(fx, to, size, 1.3f, true, false);
        Thunderclap(fx, to, 70.0f, 0.16f, "thunder/crack");
    } else {
        fx.Shake(0.04f);
    }
}

// ---------------------------------------------------------------------------------------------
// Chain Thunder (Raiju F), Thunder God Rampage (Raiju R): bolts from enemy to enemy
// ---------------------------------------------------------------------------------------------
void ThunderChain(EffectsSystem& fx, const std::string& style, Vector2 from, Vector2 to, bool last) {
    const float angle = std::atan2(to.y - from.y, to.x - from.x);
    if (style == "s_rampage") {
        // The Raiju itself, as a bolt, tears from one enemy to the next: a thick gold channel with a blue fork,
        // scorch along the path, claw rakes and a bolt from the sky on each target.
        Branch(fx, from, to, 9.0f, 0.26f, 3, kGold, kGoldHi, 0.16f);
        Branch(fx, from, to, 3.0f, 0.2f, 1, kElec, kWhite, 0.24f);
        Decal(fx, VfxSprite::LightningScorch, Lerp(from, to, 0.5f), Distance(from, to) * 0.3f + 20.0f, angle, 3.5f, 0.7f);
        Motes(fx, Lerp(from, to, 0.5f), 20.0f, 3, kGold);
        Still(fx, VfxSprite::ThunderClaw, to, 70.0f, angle - 0.6f, 0.24f, VfxLayer::Over, 1.12f, 0.05f);
        SkyBolt(fx, to, 50.0f, 1.2f, true, false);
        Sparks(fx, to, fx.Extras() ? 10 : 6, 320.0f, kGold, angle, 1.4f);
        // (owner 2026-12-13: more) the after-image of the Raiju streaks along the channel, a crossed second rake,
        // a blast of gold on the target, arcs racing over the ground, forks striking round it.
        SpiritCharge(fx, VfxSprite::RaijuSpirit, Lerp(from, to, 0.55f), 70.0f, angle, 0.28f, VfxLayer::Over, 380.0f, 0.55f, 1.05f);
        {
            const Beat b(fx, 0.05f);
            Still(fx, VfxSprite::ThunderClaw, to, 78.0f, angle + 0.7f, 0.24f, VfxLayer::Over, 1.12f, 0.05f, 1.0f, true);
            Still(fx, VfxSprite::ThunderBurst, to, 52.0f, Rnd(fx, 0.0f, kTau), 0.22f, VfxLayer::Over, 1.4f, 0.05f);
            Light(fx, to, 140.0f, kGold, 0.22f, 0.6f, VfxLayer::Under);
            GroundArcs(fx, to, 90.0f, fx.Extras() ? 4 : 3, kGold, kGoldHi);
            bossvfx::Dust(fx, to, 30.0f, 2);
        }
        for (int k = 0; k < (fx.Extras() ? 2 : 1); ++k) {
            const Beat b(fx, 0.08f + 0.05f * static_cast<float>(k));
            SkyBolt(fx, Add(to, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), Rnd(fx, 50.0f, 100.0f))), 32.0f, 0.9f, true, false);
        }
        fx.Sound("thunder/flash", from, 3, 0.75f, 0.0f);
        fx.Sound("thunder/strike", to, 4, 0.85f, 0.0f);
        fx.Shake(0.1f);
        (void)last;
        return;
    }
    // Chain Thunder: a bolt of thunder leaping to the next enemy (gold channel, blue forks), a burst on each.
    Branch(fx, from, to, 5.0f, 0.24f, 2, kGold, kGoldHi, 0.22f);
    Branch(fx, from, to, 2.0f, 0.18f, 1, kElec, kWhite, 0.28f);
    Still(fx, VfxSprite::ThunderBurst, to, 34.0f, Rnd(fx, 0.0f, kTau), 0.18f, VfxLayer::Over, 1.25f, 0.06f);
    Light(fx, to, 80.0f, kGold, 0.2f, 0.6f);
    Sparks(fx, to, fx.Extras() ? 7 : 4, 260.0f, kGold);
    Static(fx, to, 30.0f, 2, kGoldHi);
    SkyBolt(fx, to, 34.0f, 0.9f, true, false);  // owner 2026-12-13: more on the Raiju, the sky answers each jump
    GroundArcs(fx, to, 60.0f, 2, kGold, kGoldHi);
    fx.Sound("thunder/arc", to, 3, 0.75f, 0.0f);
    if (last) {
        Light(fx, to, 120.0f, kElec, 0.25f, 0.6f);
        fx.Sound("thunder/crack", to, 4, 0.85f, 0.05f);
        GroundArcs(fx, to, 70.0f, 3, kGold, kGoldHi);
    }
}

// ---------------------------------------------------------------------------------------------
// Dashes: Storm Dive (Thunderbird E), Flashstep (Raiju E), Tempest Flight (Pegasus E), Heaven's Thunder (Pegasus R)
// ---------------------------------------------------------------------------------------------
void ThunderDashStart(EffectsSystem& fx, const std::string& style, Vector2 at, float angle, bool leap) {
    (void)leap;
    if (style == "s_dive") {  // climbs into the storm: a heavy wingbeat throws wind and feathers down
        Gale(fx, at, kPi * 0.5f, 1.6f, fx.Extras() ? 8 : 5, 140.0f);
        Feathers(fx, at, fx.Extras() ? 6 : 3, 160.0f, 20.0f);
        bossvfx::Dust(fx, at, 40.0f, 4);
        Static(fx, at, 40.0f, 3);
        fx.Sound("thunder/wing_beat", at, 3, 0.9f, 0.1f);
        fx.Sound("thunder/eagle_cry", at, 3, 0.75f, 0.4f);
        return;
    }
    if (style == "s_flash") {  // the Raiju becomes a bolt: a gold flash where it stood
        Light(fx, at, 90.0f, kGold, 0.2f, 0.7f);
        Still(fx, VfxSprite::ThunderBurst, at, 40.0f, Rnd(fx, 0.0f, kTau), 0.16f, VfxLayer::Over, 1.2f, 0.05f);
        Sparks(fx, at, 8, 260.0f, kGold, angle + kPi, 1.8f);
        Decal(fx, VfxSprite::LightningScorch, at, 50.0f, angle, 3.0f, 0.75f);
        g_flashAccum = 0.0f;
        fx.Sound("thunder/flash", at, 4, 0.9f, 0.05f);
        return;
    }
    if (style == "s_flight") {  // a great wingbeat: wind blasts back, the storm rides with it
        Gale(fx, at, angle + kPi, 1.2f, fx.Extras() ? 8 : 5, 160.0f);
        bossvfx::Dust(fx, at, 40.0f, 4);
        Static(fx, at, 40.0f, 3);
        fx.Sound("thunder/wing_beat", at, 3, 0.9f, 0.1f);
        fx.Sound("thunder/wind_gust", at, 3, 0.8f, 0.1f);
        return;
    }
    if (style == "s_heaven") {  // soars high into the storm it calls: wind, crystals, thunder rolling in
        g_heavenFrom = at;
        g_heavenAngle = angle;
        Gale(fx, at, kPi * 0.5f, kTau, fx.Extras() ? 14 : 8, 200.0f);
        bossvfx::Dust(fx, at, 70.0f, fx.Extras() ? 10 : 6);
        Crystals(fx, at, fx.Extras() ? 8 : 4, 300.0f);
        SpiritCharge(fx, VfxSprite::PegasusSpirit, Sub(at, Vector2{0.0f, 40.0f}), 150.0f, angle, 0.5f, VfxLayer::Top, 260.0f, 0.75f, 1.0f);
        StormShadow(fx, Add(at, Scale(FromAngle(angle), 260.0f)), 320.0f, 1.4f, 0.4f);
        fx.Sound("thunder/neigh", at, 4, 1.0f, 0.3f);
        fx.Sound("thunder/wing_beat", at, 4, 1.0f, 0.1f);
        fx.Sound("thunder/storm_gather", at, 4, 0.9f, 0.3f);
        return;
    }
    // Thunder Talons / Lightning Claw blink: a crackle where it leaves from
    Light(fx, at, 60.0f, style == "s_claws" ? kGold : kElec, 0.14f, 0.5f);
    Sparks(fx, at, 4, 200.0f, style == "s_claws" ? kGold : kElec, angle + kPi, 1.6f);
}

void ThunderDashStep(EffectsSystem& fx, const std::string& style, Vector2 at, float angle, bool leap, float dt, float& accumulator) {
    accumulator += dt;
    const Vector2 dir = FromAngle(angle);
    const Vector2 side{-dir.y, dir.x};
    if (style == "s_flash") {  // the bolt body: a jagged channel laid behind it, gold charge scorched on the ground
        if (accumulator < 0.016f) return;
        accumulator = 0.0f;
        Branch(fx, Sub(at, Scale(dir, 70.0f)), Add(at, Scale(dir, 10.0f)), 7.0f, 0.2f, fx.RandomUnit() < 0.5f ? 1 : 0, kGold, kGoldHi, 0.24f);
        Light(fx, at, 70.0f, kGold, 0.12f, 0.5f);
        g_flashAccum += 1.0f;
        if (static_cast<int>(g_flashAccum) % 3 == 0) Decal(fx, VfxSprite::LightningScorch, at, 34.0f, angle, 2.6f, 0.6f);
        Sparks(fx, at, 2, 160.0f, kGold, angle + kPi, 1.4f);
        return;
    }
    if (accumulator < 0.03f) return;
    accumulator = 0.0f;
    if (style == "s_dive") {  // up into the storm and down like a bolt: feathers, sparks, crackling wings
        if (fx.RandomUnit() < 0.5f) Feathers(fx, at, 1, 60.0f, 20.0f);
        Branch(fx, Add(at, Scale(side, 30.0f)), Add(at, Add(Scale(side, 70.0f), Scale(dir, -30.0f))), 1.6f, 0.1f, 0);
        Branch(fx, Sub(at, Scale(side, 30.0f)), Sub(at, Add(Scale(side, 70.0f), Scale(dir, 30.0f))), 1.6f, 0.1f, 0);
        Sparks(fx, at, 2, 120.0f, kElec, angle + kPi, 1.0f);
        (void)leap;
        return;
    }
    if (style == "s_flight") {  // wind and lightning along the flight path
        Gale(fx, Sub(at, Scale(dir, 30.0f)), angle + kPi, 0.5f, 1, 140.0f, kWind, 20.0f);
        if (fx.RandomUnit() < 0.45f) {
            const float sg = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
            Branch(fx, Add(at, Scale(side, sg * 40.0f)), Add(Sub(at, Scale(dir, 90.0f)), Scale(side, sg * 70.0f)), 2.0f, 0.14f, 1);
        }
        if (fx.RandomUnit() < 0.3f) Motes(fx, at, 30.0f, 1);
        return;
    }
    if (style == "s_heaven") {  // high in the storm: clouds stream past, lightning crackles round it
        if (fx.RandomUnit() < 0.35f) Cloud(fx, Add(at, Scale(side, Rnd(fx, -60.0f, 60.0f))), 70.0f, 0.6f, 0.4f, 30.0f);
        Gale(fx, at, angle + kPi, 0.5f, 1, 180.0f, kWind, 30.0f);
        if (fx.RandomUnit() < 0.5f) Branch(fx, Add(at, Scale(side, Rnd(fx, -80.0f, 80.0f))), Sub(at, Scale(dir, 80.0f)), 2.2f, 0.12f, 1);
        return;
    }
}

void ThunderDashHit(EffectsSystem& fx, const std::string& style, Vector2 at) {
    if (style == "s_flash") {  // the bolt passes straight through the enemy
        Still(fx, VfxSprite::ThunderClaw, at, 56.0f, Rnd(fx, 0.0f, kTau), 0.2f, VfxLayer::Over, 1.1f, 0.05f);
        Light(fx, at, 80.0f, kGold, 0.18f, 0.6f);
        Sparks(fx, at, 6, 260.0f, kGold);
        Static(fx, at, 30.0f, 2, kGoldHi);
        fx.Sound("thunder/crack", at, 3, 0.75f, 0.03f);
        return;
    }
    // Tempest Flight: struck by the gale and the lightning riding it
    Branch(fx, Sub(at, Vector2{Rnd(fx, -40.0f, 40.0f), 160.0f}), at, 3.0f, 0.16f, 1);
    Gale(fx, at, Rnd(fx, 0.0f, kTau), kTau, 3, 120.0f);
    Light(fx, at, 70.0f, kElec, 0.16f, 0.5f);
    fx.Sound("thunder/bolt_hit", at, 3, 0.75f, 0.03f);
}

void ThunderImpact(EffectsSystem& fx, const std::string& style, Vector2 at, float radius) {
    if (style == "s_dive") {
        // Storm Dive lands like a bolt: the bird and the lightning hit the ground together, thunder explodes.
        SkyBolt(fx, at, 70.0f, 1.8f, false, false);
        Thunderclap(fx, at, radius, 0.28f, "thunder/clap");
        Still(fx, VfxSprite::ThunderbirdSpirit, Sub(at, Vector2{0.0f, radius * 0.25f}), std::min(220.0f, radius * 0.62f), 0.0f, 0.45f, VfxLayer::Top,
              1.15f, 0.1f, 0.7f);
        Feathers(fx, at, fx.Extras() ? 10 : 5, 260.0f, 20.0f);
        Crystals(fx, at, fx.Extras() ? 6 : 3, 340.0f);
        {
            const Beat after(fx, 0.12f);  // forks keep striking round it for a moment
            for (int i = 0; i < 3; ++i) {
                const Beat b(fx, 0.06f * static_cast<float>(i));
                SkyBolt(fx, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * Rnd(fx, 0.5f, 0.9f))), 36.0f, 0.9f, false, i == 0);
            }
        }
        fx.Sound("thunder/roll_short", at, 4, 0.8f, 0.2f);
        return;
    }
    if (style == "s_flash") {  // Flashstep arrival: a gold crack where the bolt grounds
        Light(fx, at, 90.0f, kGold, 0.2f, 0.65f);
        Still(fx, VfxSprite::ThunderBurst, at, 46.0f, Rnd(fx, 0.0f, kTau), 0.18f, VfxLayer::Over, 1.25f, 0.05f);
        GroundArcs(fx, at, 80.0f, 3, kGold, kGoldHi);
        Decal(fx, VfxSprite::LightningScorch, at, 56.0f, Rnd(fx, 0.0f, kTau), 3.0f, 0.75f);
        fx.Sound("thunder/crack", at, 3, 0.7f, 0.05f);
        return;
    }
    if (style == "s_flight") {  // Tempest Flight ends with the gale rolling on past it
        Gale(fx, at, Rnd(fx, 0.0f, kTau), kTau, fx.Extras() ? 8 : 5, 140.0f);
        GroundArcs(fx, at, 70.0f, 2);
        bossvfx::Dust(fx, at, 36.0f, 3);
        return;
    }
    if (style == "s_rampage") {
        // Thunder God Rampage finisher: the Raiju's spirit roars over the last target, a giant bolt of gold and
        // blue lightning smashes down with it, thunderclap and shockwave of wind and dust.
        Still(fx, VfxSprite::RaijuSpirit, Sub(at, Vector2{0.0f, radius * 0.35f}), std::min(240.0f, radius * 0.8f), 0.0f, 0.8f, VfxLayer::Top, 1.18f, 0.15f, 0.85f);
        fx.Sound("thunder/roar", at, 4, 1.0f, 0.2f);
        const Beat smash(fx, 0.1f);
        SkyBolt(fx, at, 100.0f, 2.3f, true, false);
        Branch(fx, Sub(at, Vector2{40.0f, 380.0f}), at, 6.0f, 0.24f, 3, kElec, kWhite, 0.2f);
        Thunderclap(fx, at, radius, 0.5f, "thunder/clap_huge", true);
        GroundArcs(fx, at, radius * 1.1f, fx.Extras() ? 6 : 4, kElec, kWhite, 2.6f);
        fx.Sound("thunder/roll", at, 4, 0.9f, 0.3f);
        // (owner 2026-12-13: more) two rings of gold detonations race out from the blow, claw rakes torn into the
        // ground all round, the scorch of a great claw.
        Decal(fx, VfxSprite::LightningScorch, at, radius * 1.3f, Rnd(fx, 0.0f, kTau), 6.0f, 0.9f);
        for (int wave = 0; wave < 2; ++wave) {
            const int n = 6 + 3 * wave;
            const float ring = radius * (0.55f + 0.4f * static_cast<float>(wave));
            const float wphase = Rnd(fx, 0.0f, kTau);
            const Beat w(fx, 0.18f + 0.2f * static_cast<float>(wave));
            for (int i = 0; i < n; ++i) {
                const float a = wphase + kTau * static_cast<float>(i) / static_cast<float>(n) + Rnd(fx, -0.2f, 0.2f);
                const Vector2 p = Add(at, Scale(FromAngle(a), ring * Rnd(fx, 0.85f, 1.15f)));
                const Beat b(fx, Rnd(fx, 0.0f, 0.05f));
                SkyBolt(fx, p, 38.0f, 1.1f, true, false);
                Still(fx, VfxSprite::ThunderClaw, p, 50.0f, a + Rnd(fx, -0.5f, 0.5f), 0.26f, VfxLayer::Over, 1.1f, 0.05f, 1.0f, i % 2 == 0);
                Sparks(fx, p, 4, 280.0f, kGold, a, 1.4f);
            }
            fx.Sound("thunder/clap", Add(at, Scale(FromAngle(wphase), ring)), 4, 0.8f, 0.06f);
            fx.Shake(0.22f);
        }
        const Beat after(fx, 0.6f);
        Motes(fx, at, radius * 0.6f, fx.Extras() ? 12 : 6, kGold);
        for (int i = 0; i < 3; ++i) GroundArcs(fx, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * 0.5f)), 60.0f, 1, kGold, kGoldHi);
        return;
    }
    if (style == "s_heaven") {
        // Heaven's Thunder (reworked 2026-12-13, owner: "not wow enough, more explosive"). Staged like a sky falling:
        //  0.00 s  the Pegasus dives in on a column of five converging bolts: blinding flash, giant thunderclap,
        //          its spirit rears over the crater, a spiral of lightning tears out over the ground;
        //  0.15-0.75 s three rings of detonations race outward (bolt + blast each), the ground ripping open;
        //  1.15 s  the judgement: one colossal bolt hits the centre again, a second, bigger thunderclap, the gale
        //          blasts outward; the storm stays over the crater, rain, crawling arcs (the follow-up strike zone,
        //          2.4 s, keeps hitting).
        const float dir = std::atan2(at.y - g_heavenFrom.y, at.x - g_heavenFrom.x);
        StormShadow(fx, at, radius * 1.7f, 4.2f, 0.55f);
        for (int i = 0; i < (fx.Extras() ? 7 : 4); ++i) Cloud(fx, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * Rnd(fx, 0.2f, 0.9f))),
                                                               radius * 0.65f, 3.6f, 0.5f, 26.0f);
        SkyBolt(fx, at, 150.0f, 3.2f, true, false);
        for (int k = 0; k < 4; ++k) {  // the column: bolts converging from all round the sky
            const float side = (k % 2 == 0 ? -1.0f : 1.0f) * (k < 2 ? 1.0f : 0.55f);
            const Vector2 sky{at.x + side * Rnd(fx, 150.0f, 260.0f), at.y - Rnd(fx, 300.0f, 420.0f)};
            Branch(fx, sky, at, k < 2 ? 6.5f : 4.5f, 0.3f, 3, kElec, kWhite, 0.24f);
        }
        Thunderclap(fx, at, radius * 1.1f, 0.75f, "thunder/clap_huge", true);
        Decal(fx, VfxSprite::LightningScorch, at, radius * 1.4f, Rnd(fx, 0.0f, kTau), 7.0f, 0.95f);
        SpiritCharge(fx, VfxSprite::PegasusSpirit, Sub(at, Vector2{0.0f, radius * 0.35f}), std::min(250.0f, radius * 0.62f), dir, 1.0f, VfxLayer::Top, 40.0f, 0.9f,
                     1.15f, 0.12f, 1.5f);
        Crystals(fx, at, fx.Extras() ? 20 : 12, 620.0f);
        Feathers(fx, at, fx.Extras() ? 10 : 6, 320.0f, 30.0f);
        bossvfx::Dust(fx, at, radius * 0.9f, fx.Extras() ? 14 : 8);
        fx.Sound("thunder/neigh", at, 4, 1.0f, 0.3f);
        fx.Sound("thunder/roll", at, 5, 1.0f, 0.3f);
        // Lightning tearing out over the ground in a spiral.
        const int arms = fx.Extras() ? 12 : 8;
        const float phase = Rnd(fx, 0.0f, kTau);
        for (int i = 0; i < arms; ++i) {
            const float a = phase + kTau * static_cast<float>(i) / static_cast<float>(arms);
            const Beat b(fx, 0.06f + 0.03f * static_cast<float>(i));
            const Vector2 end = Add(at, Scale(FromAngle(a + 0.4f), radius * Rnd(fx, 0.95f, 1.3f)));
            Branch(fx, Add(at, Scale(FromAngle(a), radius * 0.15f)), end, 3.8f, 0.32f, 2, kElec, kWhite, 0.24f);
            Decal(fx, VfxSprite::LightningScorch, Lerp(at, end, 0.65f), radius * 0.28f, a, 6.0f, 0.75f);
        }
        // Three rings of detonations racing outward: a bolt and a blast at each, the ground ripping open.
        for (int wave = 0; wave < 3; ++wave) {
            const int n = 5 + 2 * wave + (fx.Extras() ? wave : 0);
            const float ring = radius * (0.45f + 0.32f * static_cast<float>(wave));
            const float wphase = Rnd(fx, 0.0f, kTau);
            const Beat w(fx, 0.15f + 0.2f * static_cast<float>(wave));
            for (int i = 0; i < n; ++i) {
                const float a = wphase + kTau * static_cast<float>(i) / static_cast<float>(n) + Rnd(fx, -0.2f, 0.2f);
                const Vector2 p = Add(at, Scale(FromAngle(a), ring * Rnd(fx, 0.88f, 1.12f)));
                const Beat b(fx, Rnd(fx, 0.0f, 0.06f));
                SkyBolt(fx, p, 40.0f, 1.15f, i % 2 == 0, false);
                Still(fx, VfxSprite::ThunderBurst, p, 44.0f, Rnd(fx, 0.0f, kTau), 0.24f, VfxLayer::Over, 1.4f, 0.06f);
                Light(fx, p, 120.0f, kGold, 0.25f, 0.55f, VfxLayer::Under);
                Gale(fx, p, a, 0.6f, 1, 90.0f);
                Sparks(fx, p, fx.Extras() ? 8 : 5, 320.0f, kGold, a, 1.4f);
                bossvfx::Dust(fx, p, 34.0f, 2);
            }
            fx.Sound("thunder/clap", Add(at, Scale(FromAngle(wphase), ring)), 4, 0.85f, 0.06f);
            fx.Shake(0.25f - 0.05f * static_cast<float>(wave));
        }
        {
            // The judgement: one colossal bolt hits the centre again and the sky splits a second time.
            const Beat judge(fx, 1.15f);
            Light(fx, at, radius * 2.2f, kWhite, 0.3f, 0.75f, VfxLayer::Under);
            SkyBolt(fx, at, 170.0f, 3.4f, true, false);
            for (int k = 0; k < 2; ++k) Branch(fx, Vector2{at.x + (k == 0 ? -1.0f : 1.0f) * 200.0f, at.y - 400.0f}, at, 5.5f, 0.28f, 3);
            Thunderclap(fx, at, radius * 1.25f, 0.85f, "thunder/clap_huge", true);
            const int gusts = fx.Extras() ? 14 : 9;
            for (int i = 0; i < gusts; ++i) {
                const float a = kTau * static_cast<float>(i) / static_cast<float>(gusts) + Rnd(fx, -0.25f, 0.25f);
                Gale(fx, Add(at, Scale(FromAngle(a), radius * 0.3f)), a, 0.3f, 2, radius * 1.3f);
            }
            Crystals(fx, at, fx.Extras() ? 14 : 8, 560.0f);
            fx.Sound("thunder/roll", at, 5, 1.0f, 0.4f);
        }
        const Beat after(fx, 1.5f);  // rain sweeps the crater, arcs keep crawling, the thunder rolls away
        if (fx.Extras()) Rain(fx, at, radius, 24);
        Motes(fx, at, radius * 0.8f, fx.Extras() ? 16 : 8, kGold);
        for (int i = 0; i < 5; ++i) GroundArcs(fx, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * Rnd(fx, 0.2f, 0.9f))), 70.0f, 2, kGold, kGoldHi);
        return;
    }
    Thunderclap(fx, at, radius, 0.2f, "thunder/clap");
}

// ---------------------------------------------------------------------------------------------
// Ultimate charges
// ---------------------------------------------------------------------------------------------
void ThunderChargeStart(EffectsSystem& fx, const std::string& style, Vector2 at) {
    if (style == "s_wrath") {  // the Thunderbird spreads its wings and calls the storm
        Still(fx, VfxSprite::ThunderbirdSpirit, Sub(at, Vector2{0.0f, 60.0f}), 150.0f, 0.0f, 0.85f, VfxLayer::Top, 1.25f, 0.4f, 0.75f);
        Gale(fx, at, kPi * 0.5f, kTau, fx.Extras() ? 10 : 6, 160.0f);
        fx.Sound("thunder/eagle_cry", at, 4, 1.0f, 0.3f);
        fx.Sound("thunder/storm_gather", at, 4, 0.8f, 0.3f);
        return;
    }
    if (style == "s_rampage") {  // the Raiju crouches and its fur stands on end with charge
        Still(fx, VfxSprite::RaijuSpirit, Sub(at, Vector2{0.0f, 70.0f}), 110.0f, 0.0f, 0.65f, VfxLayer::Top, 1.2f, 0.35f, 0.6f);
        fx.Sound("thunder/growl", at, 4, 1.0f, 0.3f);
        fx.Sound("thunder/static_build", at, 4, 0.8f, 0.3f);
        return;
    }
    if (style == "s_heaven") {  // the Pegasus rears, wings high, and the sky darkens
        Gale(fx, at, kUp, kTau, fx.Extras() ? 10 : 6, 180.0f);
        Cloud(fx, Sub(at, Vector2{0.0f, 80.0f}), 160.0f, 1.2f, 0.5f, 10.0f);
        fx.Sound("thunder/neigh", at, 4, 1.0f, 0.3f);
        fx.Sound("thunder/storm_gather", at, 4, 0.8f, 0.3f);
        return;
    }
    fx.Sound("thunder/static_build", at, 3, 0.7f, 0.3f);
}

void ThunderCharge(EffectsSystem& fx, const std::string& style, Vector2 at, float radius, float progress, float dt, float& accumulator) {
    accumulator += dt;
    if (accumulator < 0.05f) return;
    accumulator = 0.0f;
    const bool gold = style == "s_rampage";
    const Color glow = gold ? kGold : kElec;
    const Color core = gold ? kGoldHi : kWhite;
    // Lightning crackling up off the body into the sky, more and more of it.
    if (fx.RandomUnit() < 0.35f + 0.5f * progress) {
        const Vector2 sky{at.x + Rnd(fx, -90.0f, 90.0f), at.y - Rnd(fx, 180.0f, 300.0f)};
        Branch(fx, Add(at, Vector2{Rnd(fx, -20.0f, 20.0f), -20.0f}), sky, 2.0f + 2.0f * progress, 0.12f, 1, glow, core);
    }
    // Charge drawn in: sparks and wind whirling inward, crackles round the feet.
    Whirl(fx, at, std::min(radius, 200.0f) * (1.0f - 0.4f * progress), 1, 0.9f, gold ? Color{255, 236, 170, 255} : kWind, 0.5f);
    if (fx.RandomUnit() < 0.5f) GroundArcs(fx, at, 50.0f + 50.0f * progress, 1, glow, core, 1.8f);
    Motes(fx, at, 40.0f, 1, glow);
    if (style == "s_wrath" || style == "s_heaven") {
        if (fx.RandomUnit() < 0.2f) Cloud(fx, Add(at, Vector2{Rnd(fx, -120.0f, 120.0f), -Rnd(fx, 40.0f, 120.0f)}), 110.0f, 0.9f, 0.45f, 30.0f);
        if (fx.RandomUnit() < 0.12f + 0.3f * progress) {  // distant strikes round it as the storm builds
            const Vector2 p = Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), Rnd(fx, 90.0f, 200.0f)));
            SkyBolt(fx, p, 30.0f, 0.7f, false, fx.RandomUnit() < 0.4f);
        }
    }
    if (progress > 0.6f && fx.RandomUnit() < 0.3f) fx.Shake(0.03f);
}

// ---------------------------------------------------------------------------------------------
// Evolution and the always-on aura
// ---------------------------------------------------------------------------------------------
void ThunderEvolution(EffectsSystem& fx, Vector2 at, float radius) {
    fx.Sound("thunder/evolve", at, 5, 1.0f, 0.5f);
    // A light storm shade and thin clouds: the bolts carry the moment, not a grey blot over the pet.
    StormShadow(fx, at, radius * 3.2f, 2.0f, 0.3f);
    for (int i = 0; i < 4; ++i) Cloud(fx, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * Rnd(fx, 1.2f, 2.4f))), radius * 1.2f, 1.8f, 0.24f, 16.0f);
    {
        const Beat b(fx, 0.3f);
        SkyBolt(fx, at, radius * 1.6f, 2.6f, false, false);
        Thunderclap(fx, at, radius * 2.4f, 0.5f, "thunder/clap_huge");
    }
    for (int i = 0; i < 7; ++i) {
        const Beat b(fx, 0.42f + 0.06f * static_cast<float>(i));
        const float a = kTau * static_cast<float>(i) / 7.0f + Rnd(fx, -0.3f, 0.3f);
        SkyBolt(fx, Add(at, Scale(FromAngle(a), radius * Rnd(fx, 1.6f, 2.6f))), radius * 0.8f, 1.2f, false, i % 3 == 0);
    }
}

void ThunderAuraTick(EffectsSystem& fx, const std::string& petId, Vector2 at, float radius, float facing, float moving,
                     float intensity, float dt, float& accumulator, float& soundTimer) {
    accumulator += dt * intensity;
    soundTimer -= dt;
    const Vector2 fwd = FromAngle(facing);
    const Vector2 side{-fwd.y, fwd.x};
    const bool bird = petId == "thunderbird";
    const bool raiju = petId == "raiju";
    // Movement: wingbeats (Thunderbird), quick crackling paw steps (Raiju), ringing hooves (Pegasus).
    if (moving > 0.3f && soundTimer <= 0.0f) {
        soundTimer = bird ? 0.55f : (raiju ? 0.2f : 0.28f);
        fx.Sound(bird ? "thunder/wing_soft" : (raiju ? "thunder/step" : "thunder/hoof"), at, 1, bird ? 0.3f : 0.32f, 0.15f);
        if (!bird) {
            const float sg = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
            const Vector2 foot = Add(at, Add(Scale(fwd, radius * Rnd(fx, -0.4f, 0.4f)), Scale(side, sg * radius * 0.3f)));
            Light(fx, foot, radius * 0.4f, raiju ? kGold : kElec, 0.25f, 0.5f, VfxLayer::Under);
            if (fx.RandomUnit() < 0.5f) Decal(fx, VfxSprite::LightningScorch, foot, radius * 0.25f, facing, 1.2f, 0.45f);
        }
    } else if (moving <= 0.3f && soundTimer <= 0.0f) {
        soundTimer = Rnd(fx, 1.4f, 2.8f);  // standing still: a small crackle of static now and then
        fx.Sound("thunder/static", at, 1, 0.22f, 0.5f);
    }
    if (accumulator < 0.05f) return;
    accumulator = 0.0f;
    if (bird) {
        // Small thunderclouds wheeling round the body, branching lightning along the wings and the talons.
        if (fx.RandomUnit() < 0.08f) {
            const float a = Rnd(fx, 0.0f, kTau);
            VfxSpec s;
            s.sprite = VfxSprite::StormCloud;
            s.layer = VfxLayer::Under;
            s.color0 = s.color1 = s.color2 = WHITE;
            s.alpha0 = 0.0f;
            s.alpha1 = 0.5f;
            s.alpha2 = 0.0f;
            s.sizeMin = s.sizeMax = radius * 0.42f;
            s.speedMin = s.speedMax = radius * 1.3f;
            s.direction = a + kPi * 0.5f;
            s.spread = 0.0f;
            s.drag = 0.6f;
            s.lifeMin = s.lifeMax = 1.0f;
            fx.Emit(s, Add(at, Scale(FromAngle(a), radius * 1.1f)), 1);
        }
        if (fx.RandomUnit() < 0.22f) {
            const float sg = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
            const Vector2 root = Add(at, Scale(side, sg * radius * 0.5f));
            const Vector2 tip = Add(at, Add(Scale(side, sg * radius * Rnd(fx, 1.3f, 1.9f)), Scale(fwd, -radius * Rnd(fx, 0.0f, 0.5f))));
            Branch(fx, root, tip, 1.6f, 0.12f, 1);
        }
        if (fx.RandomUnit() < 0.1f) Branch(fx, Add(at, Scale(fwd, radius * 0.2f)), Add(at, Vector2{Rnd(fx, -10.0f, 10.0f), radius * 0.8f}), 1.4f, 0.1f, 0);
        if (moving > 0.3f && fx.RandomUnit() < 0.15f) Feathers(fx, Sub(at, Scale(fwd, radius * 0.6f)), 1, 40.0f, radius * 0.4f);
        return;
    }
    if (raiju) {
        // Small lightning running down the four legs and along the spine; charge particles and a trailing band of
        // lightning behind it as it runs.
        if (fx.RandomUnit() < 0.25f) {
            const float fb = fx.RandomUnit() < 0.5f ? 0.45f : -0.45f;
            const float sg = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
            const Vector2 hip = Add(at, Add(Scale(fwd, radius * fb), Scale(side, sg * radius * 0.25f)));
            const Vector2 paw = Add(hip, Add(Scale(side, sg * radius * 0.25f), Scale(fwd, radius * 0.1f)));
            Branch(fx, hip, paw, 1.4f, 0.1f, 0, fx.RandomUnit() < 0.5f ? kGold : kElec, fx.RandomUnit() < 0.5f ? kGoldHi : kWhite, 0.35f);
        }
        if (fx.RandomUnit() < 0.18f) {
            Branch(fx, Sub(at, Scale(fwd, radius * 0.8f)), Add(at, Scale(fwd, radius * 0.5f)), 1.6f, 0.12f, 1, kGold, kGoldHi, 0.18f);
        }
        if (moving > 0.3f) {
            Motes(fx, Sub(at, Scale(fwd, radius * 0.5f)), radius * 0.4f, 1, fx.RandomUnit() < 0.5f ? kGold : kElec);
            if (fx.RandomUnit() < 0.5f) {
                const Vector2 tail = Sub(at, Scale(fwd, radius * 0.7f));
                Branch(fx, tail, Sub(tail, Add(Scale(fwd, radius * Rnd(fx, 1.0f, 1.8f)), Scale(side, Rnd(fx, -1.0f, 1.0f) * radius * 0.4f))), 2.4f,
                       0.16f, 1, kGold, kGoldHi, 0.22f);
            }
        }
        return;
    }
    // Storm Pegasus: storm cloud and wind swirling round the wings, lightning down the legs and the mane, sparks.
    if (fx.RandomUnit() < 0.18f) Whirl(fx, at, radius * 1.3f, 1, 0.0f, kWind, 0.7f);
    if (fx.RandomUnit() < 0.06f) {
        VfxSpec s;
        s.sprite = VfxSprite::StormCloud;
        s.layer = VfxLayer::Under;
        s.color0 = s.color1 = s.color2 = WHITE;
        s.alpha0 = 0.0f;
        s.alpha1 = 0.45f;
        s.alpha2 = 0.0f;
        s.sizeMin = s.sizeMax = radius * 0.4f;
        s.speedMin = s.speedMax = 30.0f;
        s.direction = facing + kPi;
        s.spread = 0.6f;
        s.lifeMin = s.lifeMax = 0.9f;
        const float sg = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
        fx.Emit(s, Add(at, Scale(side, sg * radius * 0.8f)), 1);
    }
    if (fx.RandomUnit() < 0.2f) {
        const float fb = fx.RandomUnit() < 0.5f ? 0.4f : -0.35f;
        const float sg = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
        const Vector2 knee = Add(at, Add(Scale(fwd, radius * fb), Scale(side, sg * radius * 0.22f)));
        Branch(fx, knee, Add(knee, Vector2{Rnd(fx, -6.0f, 6.0f), radius * 0.45f}), 1.3f, 0.1f, 0);
    }
    if (fx.RandomUnit() < 0.12f) {  // the mane crackles
        const Vector2 neck = Add(at, Scale(fwd, radius * 0.55f));
        Branch(fx, neck, Sub(neck, Add(Scale(fwd, radius * 0.6f), Vector2{0.0f, radius * 0.2f})), 1.4f, 0.1f, 1);
    }
    if (moving > 0.3f && fx.RandomUnit() < 0.4f) Motes(fx, Sub(at, Scale(fwd, radius * 0.6f)), radius * 0.4f, 1);
}

void RaijuBoltTick(EffectsSystem& fx, Vector2 at, float radius, float facing, float dt, float& accumulator) {
    accumulator += dt;
    if (accumulator < 0.02f) return;
    accumulator = 0.0f;
    const Vector2 fwd = FromAngle(facing);
    const Vector2 side{-fwd.y, fwd.x};
    // the channel it leaves behind on the water, a fork now and then
    Branch(fx, Sub(at, Scale(fwd, radius * 2.6f)), Sub(at, Scale(fwd, radius * 0.6f)), 6.0f, 0.18f, fx.RandomUnit() < 0.4f ? 1 : 0, kGold, kGoldHi, 0.22f);
    Light(fx, at, radius * 1.4f, kGold, 0.1f, 0.45f, VfxLayer::Under);
    Sparks(fx, Sub(at, Scale(fwd, radius * 0.5f)), 3, 220.0f, kGold, facing + kPi, 1.2f);  // spray off the water
    if (fx.RandomUnit() < 0.3f) {
        const float sg = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
        Branch(fx, Add(at, Scale(side, sg * radius * 0.4f)), Add(Sub(at, Scale(fwd, radius * 1.2f)), Scale(side, sg * radius * 1.1f)), 2.0f, 0.12f, 0, kGold, kWhite);
    }
    if (fx.RandomUnit() < 0.08f) fx.Sound("thunder/static", at, 1, 0.3f, 0.3f);
}

}  // namespace elymon::vfx
