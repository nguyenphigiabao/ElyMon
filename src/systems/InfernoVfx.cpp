// Phase 4G Inferno Highlands effects (presentation only): flame tongues, embers, molten rock, lava gobbets, volcanic
// smoke, heat shimmer, rolling heat rings, scorched ground, fire breath, meteor strikes, and what each Cindermaw /
// Infernal Dragon attack throws when it lands. Fire is the energy group of ART_DIRECTION (flat flipbook flames and a
// thin additive glow, no ink); molten rock is the solid group (obsidian chips with ink). The main shapes are
// `essential` so VFX Quality Low keeps them; the rest thins out on its own.
#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossSystem.h"
#include "systems/BossArt.h"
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

void FireRing(EffectsSystem& fx, Vector2 at, float from, float to, float life) {  // the heat of something big: a torn wave of fire, tongues in it
    using namespace art;
    Front(fx, at, to, R::BossDragon, {life, 0.4f, 0.85f, 0.4f, 0.7f, 1}, 0.0f, 0.0f, 0.38f);
    for (int k = 0; k < 11; ++k) {
        const float a = kTau * (static_cast<float>(k) + Rnd(fx, -0.3f, 0.3f)) / 11.0f, len = (to - from) * Rnd(fx, 0.35f, 0.6f);
        Beat beat(fx, Rnd(fx, 0.0f, 0.1f));
        Jet(fx, At(at, a, from), a, len, len * 0.3f, R::BossDragon, {life * Rnd(fx, 0.6f, 0.9f), 0.5f, 0.95f, 0.3f, 0.65f, 1}, 0.35f);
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


void MeteorBlast(EffectsSystem& fx, Vector2 at, float radius) {  // a rock the size of a cart: fire, black stone, smoke
    using namespace art;
    constexpr R ramp = R::BossDragon;
    Flash(fx, at, radius * 0.9f, ramp, 0.16f);
    Blast(fx, at, radius * 0.9f, ramp, {0.5f, 0.5f, 1.0f, 1.0f, 0.55f, 1}, 0.8f);
    Front(fx, at, radius * 1.35f, R::Smoke, {0.55f, 0.0f, 0.85f, 0.0f, 0.7f, 1}, 0.0f, 0.0f, 0.45f);
    for (int k = 0; k < 9; ++k) {
        const float a = kTau * (static_cast<float>(k) + Rnd(fx, -0.32f, 0.32f)) / 9.0f, len = radius * Rnd(fx, 0.7f, 1.2f);
        Beat beat(fx, Rnd(fx, 0.0f, 0.08f));
        Jet(fx, At(at, a, radius * 0.42f), a, len, len * 0.27f, ramp, {Rnd(fx, 0.4f, 0.58f), 0.5f, 1.0f, 0.3f, 0.6f, k % 3 == 0 ? 2 : 1}, 0.35f);
    }
    Throw(fx, at, 11, Matter::Stone, R::ChimeraMagma, {11.0f, radius * 2.4f, 400.0f, 0.0f, kTau, radius * 0.3f, 1.8f, true, S::VolcanicRock});
    Throw(fx, at, 24, Matter::Ember, ramp, {4.0f, radius * 2.8f, 360.0f, 0.0f, kTau, radius * 0.3f, 1.1f});
    for (int k = 0; k < 5; ++k) {
        Beat beat(fx, 0.05f + 0.03f * static_cast<float>(k));
        const Vector2 p = Around(fx, at, radius * 0.9f);
        Cloud(fx, p, radius * Rnd(fx, 0.3f, 0.44f), R::Smoke, {Rnd(fx, 1.1f, 1.7f), 0.0f, 0.6f, 0.0f, 0.65f, 1}, {(p.x - at.x) * 0.5f, -44.0f});
    }
    Trace(fx, at, radius * 0.95f, ramp, 3.0f);
}

void BurnFlare(EffectsSystem& fx, Vector2 at, float radius, int count) {
    Flames(fx, at, radius * 0.6f, std::max(3, count / 2));
    Cinders(fx, at, radius * 0.7f, count);
}

// The sound and the shake of each blow (the pictures: systems/bosses/InfernoArt.cpp).
void InfernoImpact(EffectsSystem& fx, const BossStrike& s) {
    if (s.damage <= 0.0f && s.look != StrikeLook::LavaFlood) return;  // a pure warning (breath cone, charge lane)
    const char* sound = nullptr;
    float shake = 0.0f;
    switch (s.look) {
        case StrikeLook::MoltenBite: sound = "boss/cinder_bite", shake = 0.2f; break;
        case StrikeLook::CoalImpact: sound = "boss/coal_land", shake = 0.08f; break;
        case StrikeLook::LavaErupt: sound = "boss/lava_erupt", shake = 0.22f; break;
        case StrikeLook::HeatWave: sound = "boss/heat_wave", shake = 0.3f; break;
        case StrikeLook::DragonClaw: sound = "boss/dragon_claw", shake = 0.3f; break;
        case StrikeLook::TailSweep: sound = "boss/tail_sweep", shake = 0.5f; break;
        case StrikeLook::WingGust: sound = "boss/wing_flap", shake = 0.4f; break;
        case StrikeLook::FireBreath: shake = 0.06f; break;  // the breath sound runs over the whole stream
        case StrikeLook::Meteor: sound = "boss/meteor_impact", shake = 0.32f; break;
        case StrikeLook::LavaFlood:
            if (s.shape == StrikeShape::Cone || s.part != 0) return;
            sound = "boss/lava_dominion", shake = 0.45f;
            break;
        case StrikeLook::SkyCrash:
            sound = s.shape == StrikeShape::Circle ? "boss/meteor_impact" : "boss/heat_wave";
            shake = s.shape == StrikeShape::Circle ? 0.9f : 0.35f;
            break;
        default: return;
    }
    const Vector2 at = s.shape == StrikeShape::Lane ? Add(s.position, Scale(FromAngle(s.angle), s.length * 0.5f)) : s.position;
    if (sound != nullptr) fx.Sound(sound, at, 4, 0.95f, 0.06f);
    fx.Shake(shake);
}

}  // namespace elymon::bossvfx
