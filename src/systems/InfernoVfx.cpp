// Phase 4G Inferno Highlands effects (presentation only): flame tongues, embers, molten rock, lava gobbets, volcanic
// smoke, heat shimmer, rolling heat rings, scorched ground, fire breath, meteor strikes, and what each Cindermaw /
// Infernal Dragon attack throws when it lands. Fire is the energy group of ART_DIRECTION (flat flipbook flames and a
// thin additive glow, no ink); molten rock is the solid group (obsidian chips with ink). The main shapes are
// `essential` so VFX Quality Low keeps them; the rest thins out on its own.
#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossSystem.h"
#include "systems/BossVfx.h"
#include "systems/EffectsSystem.h"

namespace elymon::bossvfx {

using namespace elymon::math;

namespace {
constexpr Color kGold{255, 232, 150, 255};     // Ember Yellow
constexpr Color kMolten{255, 140, 40, 255};    // Molten Orange
constexpr Color kLavaRed{214, 52, 24, 255};    // Lava Red
constexpr Color kCrimson{138, 24, 22, 255};    // Deep Crimson
constexpr Color kObsidian{34, 24, 30, 255};    // Obsidian Black
constexpr float kUp = -kPi * 0.5f;

VfxSpec FlameSpec(float sizeMin, float sizeMax, float lifeMin, float lifeMax) {
    VfxSpec s;
    s.sprite = VfxSprite::Flame1;
    s.frames = 3;
    s.frameRate = 16.0f;
    s.color0 = WHITE;
    s.color1 = Color{255, 236, 214, 255};
    s.color2 = Color{150, 96, 84, 255};
    s.alpha0 = 1.0f;
    s.alpha1 = 0.95f;
    s.alpha2 = 0.0f;
    s.sizeMin = sizeMin;
    s.sizeMax = sizeMax;
    s.sizeEnd = 0.4f;
    s.popIn = 0.15f;
    s.lifeMin = lifeMin;
    s.lifeMax = lifeMax;
    s.gravity = -150.0f;
    s.drag = 2.4f;
    s.alignToVelocity = true;
    s.randomAngle = false;
    return s;
}

VfxSpec Light(Color color, float size, float life, float alpha, VfxLayer layer = VfxLayer::Over) {
    VfxSpec s;
    s.sprite = VfxSprite::SoftGlow;
    s.blend = VfxBlend::Additive;
    s.layer = layer;
    s.color0 = s.color1 = s.color2 = color;
    s.alpha0 = alpha;
    s.alpha1 = alpha * 0.55f;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = 1.35f;
    s.speedMin = s.speedMax = 0.0f;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    return s;
}

void Peak(EffectsSystem& fx, Vector2 at, float size, float life) {  // the eight-petal fire burst at the heart of a blast
    VfxSpec s;
    s.sprite = VfxSprite::FireBurst;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{190, 110, 90, 255};
    s.alpha0 = 1.0f;
    s.alpha1 = 0.9f;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = 1.5f;
    s.popIn = 0.3f;
    s.speedMin = s.speedMax = 0.0f;
    s.spinMin = 0.6f;
    s.spinMax = 1.4f;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, 1);
}
}  // namespace

void Flames(EffectsSystem& fx, Vector2 at, float radius, int count, float direction, float spread) {
    VfxSpec s = FlameSpec(10.0f + radius * 0.12f, 18.0f + radius * 0.2f, 0.35f, 0.7f);
    s.speedMin = 60.0f + radius * 0.4f;
    s.speedMax = 140.0f + radius * 1.1f;
    s.direction = direction;
    s.spread = spread;
    s.spawnRadius = radius * 0.6f;
    s.essential = true;
    fx.Emit(s, at, count);
}

void Cinders(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::Spark;
    s.blend = VfxBlend::Additive;
    s.color0 = kGold;
    s.color1 = kMolten;
    s.color2 = kLavaRed;
    s.alpha2 = 0.0f;
    s.sizeMin = 2.0f;
    s.sizeMax = 3.6f;
    s.sizeEnd = 0.5f;
    s.speedMin = 50.0f;
    s.speedMax = 190.0f;
    s.direction = kUp;
    s.spread = 2.4f;
    s.lifeMin = 0.6f;
    s.lifeMax = 1.3f;
    s.gravity = -110.0f;
    s.drag = 1.4f;
    s.stretch = 0.01f;
    s.alignToVelocity = true;
    s.spawnRadius = radius;
    fx.Emit(s, at, count);
}

void MagmaChunks(EffectsSystem& fx, Vector2 at, int count, float speed, float direction, float spread) {
    VfxSpec s;  // obsidian chips, still glowing orange inside: tinted warm, they cool to black as they fall
    s.sprite = VfxSprite::Debris;
    s.color0 = Color{255, 150, 80, 255};
    s.color1 = Color{120, 60, 50, 255};
    s.color2 = Color{52, 38, 42, 255};
    s.alpha0 = 1.0f;
    s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.sizeMin = 5.0f;
    s.sizeMax = 11.0f;
    s.sizeEnd = 0.8f;
    s.speedMin = speed * 0.5f;
    s.speedMax = speed;
    s.direction = direction;
    s.spread = spread;
    s.lifeMin = 0.5f;
    s.lifeMax = 0.9f;
    s.gravity = 640.0f;
    s.drag = 1.2f;
    s.spinMin = 3.0f;
    s.spinMax = 9.0f;
    s.essential = true;
    fx.Emit(s, at, count);
    VfxSpec g;  // the glowing hearts of the chips: short streaks
    g.sprite = VfxSprite::Spark;
    g.blend = VfxBlend::Additive;
    g.color0 = kGold;
    g.color1 = kMolten;
    g.color2 = kLavaRed;
    g.sizeMin = 2.5f;
    g.sizeMax = 4.0f;
    g.speedMin = speed * 0.6f;
    g.speedMax = speed * 1.1f;
    g.direction = direction;
    g.spread = spread;
    g.lifeMin = 0.3f;
    g.lifeMax = 0.55f;
    g.gravity = 500.0f;
    g.drag = 1.0f;
    g.alignToVelocity = true;
    g.stretch = 0.012f;
    fx.Emit(g, at, std::max(1, count / 2));
}

void LavaBurst(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec d;  // gobbets of lava flung up, falling back and darkening
    d.sprite = VfxSprite::Droplet;
    d.color0 = Color{255, 226, 140, 255};
    d.color1 = kMolten;
    d.color2 = kCrimson;
    d.alpha1 = 1.0f;
    d.alpha2 = 0.0f;
    d.sizeMin = 6.0f;
    d.sizeMax = 12.0f;
    d.sizeEnd = 0.55f;
    d.speedMin = 180.0f + radius * 0.6f;
    d.speedMax = 340.0f + radius * 1.6f;
    d.direction = kUp;
    d.spread = 2.6f;
    d.lifeMin = 0.45f;
    d.lifeMax = 0.8f;
    d.drag = 1.4f;
    d.gravity = 760.0f;
    d.alignToVelocity = true;
    d.stretch = 0.004f;
    d.spawnRadius = radius * 0.45f;
    d.essential = true;
    fx.Emit(d, at, count);
    Flames(fx, at, radius * 0.6f, std::max(2, count / 3));
    VfxSpec glow = Light(kMolten, radius * 0.9f, 0.4f, 0.45f, VfxLayer::Under);
    fx.Emit(glow, at, 1);
}

void AshSmoke(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::Smoke;
    s.layer = VfxLayer::Over;
    s.color0 = Color{110, 76, 66, 255};
    s.color1 = Color{70, 54, 54, 255};
    s.color2 = Color{48, 40, 42, 255};
    s.alpha0 = 0.0f;
    s.alpha1 = 0.6f;
    s.alpha2 = 0.0f;
    s.sizeMin = 16.0f + radius * 0.08f;
    s.sizeMax = 30.0f + radius * 0.14f;
    s.sizeEnd = 2.0f;
    s.speedMin = 20.0f;
    s.speedMax = 70.0f + radius * 0.3f;
    s.gravity = -40.0f;
    s.drag = 1.4f;
    s.spinMin = 0.2f;
    s.spinMax = 0.8f;
    s.lifeMin = 0.9f;
    s.lifeMax = 1.7f;
    s.spawnRadius = radius * 0.6f;
    fx.Emit(s, at, count);
}

void HeatHaze(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec s;  // heat shimmer: faint, wavering, pale wisps rising (the hot air bends the light above the lava)
    s.sprite = VfxSprite::Mist;
    s.blend = VfxBlend::Additive;
    s.layer = VfxLayer::Over;
    s.color0 = Color{255, 220, 170, 255};
    s.color1 = Color{255, 180, 120, 255};
    s.color2 = Color{255, 140, 90, 255};
    s.alpha0 = 0.0f;
    s.alpha1 = 0.16f;
    s.alpha2 = 0.0f;
    s.sizeMin = 16.0f + radius * 0.1f;
    s.sizeMax = 28.0f + radius * 0.16f;
    s.sizeEnd = 1.6f;
    s.speedMin = 30.0f;
    s.speedMax = 80.0f;
    s.direction = kUp;
    s.spread = 0.5f;
    s.lifeMin = 0.8f;
    s.lifeMax = 1.4f;
    s.spinMin = -1.2f;
    s.spinMax = 1.2f;
    s.drag = 0.6f;
    s.spawnRadius = radius;
    fx.Emit(s, at, count);
}

void FireRing(EffectsSystem& fx, Vector2 at, float from, float to, float life) {
    VfxShockwave w;
    w.position = at;
    w.radiusStart = from;
    w.radiusEnd = to;
    w.thickness = 30.0f;
    w.color = Color{255, 150, 60, 255};
    w.alpha = 0.6f;
    w.blend = VfxBlend::Additive;
    w.life = w.maxLife = life;
    fx.Shockwave(w);
    VfxShockwave d = w;  // its dark scorched trailing edge
    d.thickness = 16.0f;
    d.color = Color{90, 36, 30, 255};
    d.alpha = 0.45f;
    d.blend = VfxBlend::Alpha;
    d.radiusStart = from * 0.92f;
    d.radiusEnd = to * 0.94f;
    fx.Shockwave(d);
    const int n = std::clamp(static_cast<int>(to * kTau / 120.0f), 8, 40);
    VfxSpec f = FlameSpec(14.0f, 24.0f, 0.3f, 0.55f);
    f.speedMin = (to - from) / life * 0.7f;
    f.speedMax = (to - from) / life * 1.0f;
    f.spread = 0.0f;
    f.gravity = -60.0f;
    for (int i = 0; i < n; ++i) {
        const float a = kTau * static_cast<float>(i) / static_cast<float>(n) + fx.RandomUnit() * 0.2f;
        fx.Emit(f, Add(at, Scale(FromAngle(a), from)), 1, a);
    }
}

void Scorched(EffectsSystem& fx, Vector2 at, float radius, float life) {
    VfxDecal d;
    d.sprite = VfxSprite::Scorch;
    d.position = at;
    d.size = radius;
    d.rotation = at.x * 0.37f + at.y * 0.11f;
    d.color = WHITE;
    d.alpha = 0.85f;
    d.life = d.maxLife = life;
    fx.Decal(d);
    VfxDecal c;  // glowing cracks in it, fading first
    c.sprite = VfxSprite::EarthCracks;
    c.blend = VfxBlend::Additive;
    c.position = at;
    c.size = radius * 0.9f;
    c.rotation = d.rotation + 1.3f;
    c.color = Color{255, 120, 40, 255};
    c.alpha = 0.7f;
    c.life = c.maxLife = life * 0.55f;
    fx.Decal(c);
}

void FireBreath(EffectsSystem& fx, Vector2 from, float angle, float range, float spread, int count) {
    VfxSpec s = FlameSpec(22.0f, 40.0f, 0.4f, 0.62f);
    s.speedMin = range * 1.3f;
    s.speedMax = range * 1.9f;
    s.direction = angle;
    s.spread = spread;
    s.gravity = -30.0f;
    s.drag = 1.6f;
    s.sizeEnd = 1.5f;  // the stream billows as it spreads
    s.essential = true;
    fx.Emit(s, from, count);
    VfxSpec core = s;  // white-hot core of the stream
    core.sprite = VfxSprite::Spark;
    core.frames = 1;
    core.frameRate = 0.0f;
    core.blend = VfxBlend::Additive;
    core.color0 = Color{255, 250, 220, 255};
    core.color1 = kGold;
    core.color2 = kMolten;
    core.sizeMin = 6.0f;
    core.sizeMax = 10.0f;
    core.sizeEnd = 1.0f;
    core.spread = spread * 0.5f;
    core.stretch = 0.0016f;
    core.lifeMin = 0.25f;
    core.lifeMax = 0.4f;
    fx.Emit(core, from, std::max(2, count / 2));
    AshSmoke(fx, Add(from, Scale(FromAngle(angle), range * 0.7f)), range * 0.2f, 1);
}

void MeteorBlast(EffectsSystem& fx, Vector2 at, float radius) {
    fx.Emit(Light(Color{255, 230, 170, 255}, radius * 1.6f, 0.25f, 0.8f, VfxLayer::Top), at, 1);
    Peak(fx, at, radius * 0.95f, 0.42f);
    MagmaChunks(fx, at, 14, 520.0f, kUp, 3.6f);
    LavaBurst(fx, at, radius * 0.6f, 12);
    AshSmoke(fx, at, radius * 0.7f, 6);
    Cinders(fx, at, radius * 0.5f, 10);
    FireRing(fx, at, radius * 0.25f, radius * 1.25f, 0.35f);
    Scorched(fx, at, radius * 0.95f, 3.0f);
}

void BurnFlare(EffectsSystem& fx, Vector2 at, float radius, int count) {
    Flames(fx, at, radius * 0.6f, std::max(3, count / 2));
    Cinders(fx, at, radius * 0.7f, count);
}

void InfernoImpact(EffectsSystem& fx, const BossStrike& s) {
    if (s.damage <= 0.0f && s.look != StrikeLook::LavaFlood) return;  // a pure warning (breath cone, charge lane)
    const Vector2 f = FromAngle(s.angle);
    const char* sound = "boss/rock_crack";
    float shake = 0.15f;
    switch (s.look) {
        case StrikeLook::MoltenBite: {  // jaws snapping shut: a gout of fire from the glowing maw
            const Vector2 tip = Add(s.position, Scale(f, s.radius * 0.62f));
            Flames(fx, tip, 30.0f, 10, s.angle, 1.4f);
            Cinders(fx, tip, 30.0f, 10);
            MagmaChunks(fx, tip, 4, 260.0f, s.angle, 1.2f);
            sound = "boss/cinder_bite";
            shake = 0.2f;
            break;
        }
        case StrikeLook::CoalImpact:  // a glowing coal smashes and scatters
            Peak(fx, s.position, s.radius * 0.6f, 0.3f);
            MagmaChunks(fx, s.position, 7, 330.0f, kUp, 3.2f);
            Cinders(fx, s.position, s.radius * 0.4f, 6);
            Scorched(fx, s.position, s.radius * 0.7f, 2.2f);
            sound = "boss/coal_land";
            shake = 0.08f;
            break;
        case StrikeLook::LavaErupt:  // the ground splits and lava fountains out
            LavaBurst(fx, s.position, s.radius, 22);
            MagmaChunks(fx, s.position, 8, 380.0f, kUp, 3.0f);
            HeatHaze(fx, s.position, s.radius * 0.6f, 3);
            Scorched(fx, s.position, s.radius * 1.05f, 2.0f);
            sound = "boss/lava_erupt";
            shake = 0.22f;
            break;
        case StrikeLook::HeatWave:  // the roar's heat rolls out
            if (s.shape == StrikeShape::Circle) {
                Peak(fx, s.position, s.radius * 0.8f, 0.36f);
                FireRing(fx, s.position, s.radius * 0.2f, s.radius, 0.3f);
                Cinders(fx, s.position, s.radius * 0.6f, 18);
            } else {
                FireRing(fx, s.position, s.inner, s.radius, 0.32f);
                HeatHaze(fx, s.position, s.radius * 0.8f, 6);
            }
            sound = "boss/heat_wave";
            shake = 0.3f;
            break;
        case StrikeLook::DragonClaw:
        case StrikeLook::TailSweep:
        case StrikeLook::WingGust: {
            const bool tail = s.look == StrikeLook::TailSweep, gust = s.look == StrikeLook::WingGust;
            const int n = gust ? 9 : 6;
            for (int i = 0; i < n; ++i) {  // fire raked along the arc of the blow
                const float a = s.angle + s.spread * (static_cast<float>(i) / static_cast<float>(n - 1) - 0.5f);
                const Vector2 p = Add(s.position, Scale(FromAngle(a), s.radius * (gust ? 0.7f : 0.78f)));
                Flames(fx, p, 26.0f, gust ? 3 : 2, a, 0.8f);
                if (!gust && i % 2 == 0) MagmaChunks(fx, p, 2, 300.0f, a, 1.0f);
            }
            if (gust) {
                FireRing(fx, s.position, s.radius * 0.3f, s.radius, 0.35f);
                AshSmoke(fx, Add(s.position, Scale(f, s.radius * 0.6f)), s.radius * 0.3f, 5);
            } else {
                Scorched(fx, Add(s.position, Scale(f, s.radius * 0.6f)), s.radius * 0.35f, 2.4f);
            }
            sound = gust ? "boss/wing_flap" : tail ? "boss/tail_sweep" : "boss/dragon_claw";
            shake = tail ? 0.5f : gust ? 0.4f : 0.3f;
            break;
        }
        case StrikeLook::FireBreath:  // one pulse of the stream
            {  // from the jaws (s.length, set by the dragon) or the inner edge of the cone
                const float jaws = s.length > s.inner ? s.length : s.inner;
                FireBreath(fx, Add(s.position, Scale(f, jaws)), s.angle, s.radius - jaws, s.spread * 0.5f, 10);
            }
            Scorched(fx, Add(s.position, Scale(f, s.radius * 0.7f)), s.radius * 0.18f, 2.0f);
            sound = nullptr;  // the breath sound runs over the whole stream
            shake = 0.06f;
            break;
        case StrikeLook::Meteor:
            MeteorBlast(fx, s.position, s.radius);
            sound = "boss/meteor_impact";
            shake = 0.32f;
            break;
        case StrikeLook::LavaFlood:  // the lava wells up through the cracked ground
            if (s.shape == StrikeShape::Cone) return;  // the quarter's warning cone
            LavaBurst(fx, s.position, s.radius * 0.7f, 10);
            HeatHaze(fx, s.position, s.radius * 0.6f, 2);
            Scorched(fx, s.position, s.radius, 4.0f);
            sound = s.part == 0 ? "boss/lava_dominion" : nullptr;
            shake = s.part == 0 ? 0.45f : 0.0f;
            break;
        case StrikeLook::SkyCrash:  // the dragon smashes down out of the sky
            if (s.shape == StrikeShape::Circle) {
                fx.Emit(Light(Color{255, 236, 190, 255}, s.radius * 1.8f, 0.3f, 0.85f, VfxLayer::Top), s.position, 1);
                Peak(fx, s.position, s.radius * 0.9f, 0.5f);
                MagmaChunks(fx, s.position, 24, 640.0f);
                LavaBurst(fx, s.position, s.radius * 0.7f, 26);
                AshSmoke(fx, s.position, s.radius, 12);
                FireRing(fx, s.position, s.radius * 0.3f, s.radius * 1.2f, 0.4f);
                Scorched(fx, s.position, s.radius * 1.1f, 4.0f);
                sound = "boss/meteor_impact";
                shake = 0.9f;
            } else {
                FireRing(fx, s.position, s.inner, s.radius, 0.4f);
                Cinders(fx, s.position, s.radius * 0.7f, 20);
                sound = "boss/heat_wave";
                shake = 0.35f;
            }
            break;
        default: return;
    }
    const Vector2 at = s.shape == StrikeShape::Lane ? Add(s.position, Scale(f, s.length * 0.5f)) : s.position;
    if (sound != nullptr) fx.Sound(sound, at, 4, 0.95f, 0.06f);
    if (shake > 0.0f) fx.Shake(shake);
}

}  // namespace elymon::bossvfx
