// Celestial Crystal System (2026-12-13, reworked 2026-12-14): presentation of the crystals and their guardians.
// Blows show only the biome's elemental power (leaves and vines, snow and frost, gloom, sunlight, water, fire and
// lava), earth thrown up and torn ground - no crystal spires, never a plain ring or disc. Crystal shards only fly
// when a Celestial's own body shatters.
#include "systems/CelestialVfx.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossSystem.h"
#include "systems/BossVfx.h"
#include "systems/EffectsSystem.h"

namespace elymon::celestialvfx {

using namespace elymon::math;

namespace {
int Index(Biome b) { return std::clamp(static_cast<int>(b), 0, 5); }
VfxSprite ShardSprite(Biome b) { return static_cast<VfxSprite>(static_cast<int>(VfxSprite::CelestialShardVerdant) + Index(b)); }

// Crystal shards thrown out (cel-shaded sprites, drawn with a white tint).
void Shards(EffectsSystem& fx, Vector2 at, Biome b, int count, float speed, float direction = 0.0f, float spread = kTau,
            float size = 9.0f, float spawn = 0.0f) {
    VfxSpec s;
    s.sprite = ShardSprite(b);
    s.sizeMin = size * 0.6f;
    s.sizeMax = size * 1.25f;
    s.sizeEnd = 0.55f;
    s.alpha1 = 1.0f;
    s.speedMin = speed * 0.45f;
    s.speedMax = speed;
    s.direction = direction;
    s.spread = spread;
    s.lifeMin = 0.45f;
    s.lifeMax = 0.85f;
    s.drag = 3.2f;
    s.gravity = 260.0f;
    s.spinMin = -9.0f;
    s.spinMax = 9.0f;
    s.spawnRadius = spawn;
    s.essential = true;
    fx.Emit(s, at, count);
}

// Light of the crystal (additive glow + four-point glints).
void Light(EffectsSystem& fx, Vector2 at, Biome b, float radius, float life, int glints, VfxLayer layer = VfxLayer::Over) {
    const Tint t = Of(b);
    VfxSpec g;
    g.sprite = VfxSprite::SoftGlow;
    g.blend = VfxBlend::Additive;
    g.layer = layer;
    g.color0 = g.color1 = t.glow;
    g.color2 = t.mid;
    g.alpha0 = 0.55f;
    g.alpha1 = 0.3f;
    g.sizeMin = g.sizeMax = radius;
    g.sizeEnd = 1.3f;
    g.speedMin = g.speedMax = 0.0f;
    g.lifeMin = g.lifeMax = life;
    g.essential = true;
    fx.Emit(g, at, 1);
    if (glints <= 0) return;
    VfxSpec s;
    s.sprite = VfxSprite::Star4;
    s.blend = VfxBlend::Additive;
    s.layer = layer;
    s.color0 = WHITE;
    s.color1 = t.light;
    s.color2 = t.glow;
    s.sizeMin = 6.0f;
    s.sizeMax = 13.0f;
    s.sizeEnd = 0.3f;
    s.popIn = 0.2f;
    s.speedMin = 20.0f;
    s.speedMax = radius * 1.4f;
    s.lifeMin = 0.3f;
    s.lifeMax = 0.6f;
    s.spawnRadius = radius * 0.4f;
    s.drag = 3.0f;
    fx.Emit(s, at, glints);
}

void Streaks(EffectsSystem& fx, Vector2 at, Biome b, int count, float speed, float direction, float spread, float spawn) {
    const Tint t = Of(b);
    VfxSpec s;
    s.sprite = VfxSprite::Spark;
    s.blend = VfxBlend::Additive;
    s.color0 = WHITE;
    s.color1 = t.light;
    s.color2 = t.mid;
    s.sizeMin = 3.0f;
    s.sizeMax = 6.0f;
    s.speedMin = speed * 0.5f;
    s.speedMax = speed;
    s.direction = direction;
    s.spread = spread;
    s.alignToVelocity = true;
    s.stretch = 0.03f;
    s.lifeMin = 0.18f;
    s.lifeMax = 0.34f;
    s.drag = 4.0f;
    s.spawnRadius = spawn;
    s.essential = true;
    fx.Emit(s, at, count);
}

// Cracked, glowing ground where a heavy blow landed: jagged cracks running out from it (decals, they fade).
void Scar(EffectsSystem& fx, Vector2 at, float radius, Biome b, float life = 2.2f) {
    const Tint t = Of(b);
    const int n = 3 + static_cast<int>(fx.RandomUnit() * 2.0f);
    const float turn = fx.RandomUnit() * kTau;
    for (int i = 0; i < n; ++i) {
        const float a = turn + kTau * (static_cast<float>(i) + 0.5f * fx.RandomUnit()) / static_cast<float>(n);
        const float length = radius * (0.8f + 0.5f * fx.RandomUnit());
        VfxDecal d;
        d.sprite = VfxSprite::SeismicCrack;
        d.position = Add(at, Scale(FromAngle(a), length * 0.5f));
        d.size = length * 0.25f;
        d.rotation = a;
        d.color = Color{196, 176, 156, 255};
        d.alpha = 0.85f;
        d.life = d.maxLife = life;
        fx.Decal(d);
    }
    VfxDecal g;
    g.sprite = VfxSprite::SoftGlow;
    g.blend = VfxBlend::Additive;
    g.position = at;
    g.size = radius * 0.7f;
    g.color = t.glow;
    g.alpha = 0.32f;
    g.life = g.maxLife = life * 0.45f;
    fx.Decal(g);
}

const char* SlashSound(bool heavy) { return heavy ? "celestial/smash" : "celestial/slash"; }
}  // namespace

Tint Of(Biome biome) {
    switch (biome) {
        case Biome::FrozenTundra: return {{46, 98, 168, 255}, {92, 168, 234, 255}, {166, 220, 255, 255}, {191, 239, 255, 255}};
        case Biome::ShadowWoods: return {{60, 26, 102, 255}, {110, 52, 182, 255}, {168, 104, 238, 255}, {200, 144, 255, 255}};
        case Biome::GoldenDunes: return {{166, 90, 16, 255}, {232, 160, 42, 255}, {255, 211, 94, 255}, {255, 228, 138, 255}};
        case Biome::AzureCoast: return {{19, 80, 142, 255}, {46, 138, 218, 255}, {112, 204, 255, 255}, {154, 230, 255, 255}};
        case Biome::InfernoHighlands: return {{122, 26, 12, 255}, {210, 66, 28, 255}, {255, 138, 52, 255}, {255, 176, 80, 255}};
        default: return {{31, 106, 42, 255}, {61, 170, 58, 255}, {134, 222, 82, 255}, {184, 255, 106, 255}};
    }
}


namespace {
const Color kSoil{112, 86, 62, 255};
const Color kStone{150, 142, 130, 255};

// Earth torn up and thrown into the air: clods of soil and stones that arc up and fall (solid, cel-shaded, inked).
void Earth(EffectsSystem& fx, Vector2 at, float spawn, int count, float speed, float spread = 2.6f) {
    VfxSpec s;
    s.sprite = VfxSprite::Debris;
    s.color0 = s.color1 = s.color2 = kSoil;
    s.sizeMin = 6.0f;
    s.sizeMax = 13.0f;
    s.sizeEnd = 0.8f;
    s.speedMin = speed * 0.45f;
    s.speedMax = speed;
    s.direction = -kPi * 0.5f;
    s.spread = spread;
    s.lifeMin = 0.6f;
    s.lifeMax = 1.05f;
    s.drag = 0.8f;
    s.gravity = 980.0f;
    s.spinMin = -12.0f;
    s.spinMax = 12.0f;
    s.spawnRadius = spawn;
    s.essential = true;
    fx.Emit(s, at, count);
    s.sprite = VfxSprite::RockShard;  // broken stones among the soil
    s.color0 = s.color1 = s.color2 = WHITE;
    s.sizeMin = 7.0f;
    s.sizeMax = 15.0f;
    fx.Emit(s, at, std::max(1, count / 3));
    s.sprite = VfxSprite::Debris;  // grit
    s.color0 = s.color1 = s.color2 = Color{86, 68, 52, 255};
    s.sizeMin = 2.5f;
    s.sizeMax = 4.5f;
    s.speedMax = speed * 1.15f;
    s.essential = false;
    fx.Emit(s, at, count);
}

// Pebbles hopping on trembling ground.
void Pebbles(EffectsSystem& fx, Vector2 at, float spawn, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::Debris;
    s.layer = VfxLayer::Under;
    s.color0 = s.color1 = s.color2 = kStone;
    s.sizeMin = 2.5f;
    s.sizeMax = 5.5f;
    s.speedMin = 60.0f;
    s.speedMax = 150.0f;
    s.direction = -kPi * 0.5f;
    s.spread = 1.2f;
    s.lifeMin = 0.25f;
    s.lifeMax = 0.4f;
    s.drag = 0.5f;
    s.gravity = 900.0f;
    s.spawnRadius = spawn;
    fx.Emit(s, at, count);
}

// Soil pouring off a body that rises out of the ground (falls back to its feet).
void SoilFall(EffectsSystem& fx, Vector2 from, float spawn, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::Debris;
    s.color0 = s.color1 = s.color2 = kSoil;
    s.sizeMin = 3.0f;
    s.sizeMax = 8.0f;
    s.speedMin = 20.0f;
    s.speedMax = 90.0f;
    s.direction = -kPi * 0.5f;
    s.spread = 2.4f;
    s.lifeMin = 0.4f;
    s.lifeMax = 0.7f;
    s.drag = 0.4f;
    s.gravity = 820.0f;
    s.spinMin = -8.0f;
    s.spinMax = 8.0f;
    s.spawnRadius = spawn;
    fx.Emit(s, from, count);
}

// A rolling cloud of earth dust (rises slowly, hangs, settles).
void Plume(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::DustCloud;
    s.color0 = Color{196, 176, 146, 255};
    s.color1 = Color{170, 150, 120, 255};
    s.color2 = Color{140, 124, 100, 255};
    s.alpha0 = 0.8f;
    s.alpha1 = 0.55f;
    s.sizeMin = radius * 0.35f;
    s.sizeMax = radius * 0.6f;
    s.sizeEnd = 1.9f;
    s.popIn = 0.15f;
    s.speedMin = radius * 0.4f;
    s.speedMax = radius * 1.4f;
    s.lifeMin = 1.0f;
    s.lifeMax = 1.7f;
    s.drag = 2.6f;
    s.gravity = -18.0f;
    s.spawnRadius = radius * 0.4f;
    s.essential = true;
    fx.Emit(s, at, count);
}

// The biome's power breaking out (aimed when `spread` < tau): only the element, never crystal.
void Power(EffectsSystem& fx, Vector2 at, float r, Biome b, int n, float dir = 0.0f, float spread = kTau) {
    const Tint t = Of(b);
    const int m = std::max(2, n / 3);
    switch (b) {
        case Biome::FrozenTundra:
            bossvfx::Snow(fx, at, r, n, dir, spread);
            bossvfx::IceBurst(fx, at, r * 0.45f, m);
            bossvfx::FrostMotes(fx, at, r * 0.6f, m);
            break;
        case Biome::ShadowWoods:
            bossvfx::Shadow(fx, at, r, n, dir, spread);
            bossvfx::Spores(fx, at, r * 0.6f, m, t.glow);
            break;
        case Biome::GoldenDunes:
            bossvfx::Motes(fx, at, r, n, t.glow);
            bossvfx::SandSpray(fx, at, dir, spread, m, r * 2.2f);
            bossvfx::HeatHaze(fx, at, r * 0.6f, m);
            Streaks(fx, at, b, m, r * 3.5f, dir, spread, r * 0.2f);  // sun rays
            break;
        case Biome::AzureCoast:
            bossvfx::Splash(fx, at, r, n, dir, spread);
            bossvfx::Foam(fx, at, r * 0.7f, m);
            bossvfx::Bubbles(fx, at, r * 0.5f, m);
            break;
        case Biome::InfernoHighlands:
            bossvfx::Flames(fx, at, r * 0.6f, n / 2 + 1, spread < kTau ? dir : -kPi * 0.5f, std::min(spread, 1.6f));
            bossvfx::Cinders(fx, at, r, n);
            bossvfx::MagmaChunks(fx, at, m, r * 2.6f, dir, spread);
            bossvfx::AshSmoke(fx, at, r * 0.5f, m);
            break;
        default:
            bossvfx::Leaves(fx, at, r, n, dir, spread);
            bossvfx::Motes(fx, at, r * 0.6f, m, t.glow);
            bossvfx::Splinters(fx, at, m, r * 2.4f);
            break;
    }
}

// The element bursting up out of the ground at one spot (what used to be a crystal spire).
void Eruption(EffectsSystem& fx, Vector2 at, float r, Biome b, bool big) {
    const Tint t = Of(b);
    const int k = big ? 2 : 1;
    switch (b) {
        case Biome::FrozenTundra:
            bossvfx::Snow(fx, at, r * 0.5f, 10 * k, -kPi * 0.5f, 1.4f);
            bossvfx::IceBurst(fx, at, r * 0.7f, 8 * k);
            bossvfx::Frost(fx, at, r * 0.9f);
            break;
        case Biome::ShadowWoods:
            bossvfx::Shadow(fx, at, r * 0.6f, 14 * k, -kPi * 0.5f, 1.0f);
            bossvfx::Spores(fx, at, r * 0.5f, 6 * k, t.glow);
            bossvfx::Motes(fx, at, r * 0.5f, 6 * k, t.glow);
            break;
        case Biome::GoldenDunes:  // a shaft of sunlight strikes down
            Streaks(fx, Sub(at, Vector2{0.0f, r * 2.2f}), b, 10 * k, r * 7.0f, kPi * 0.5f, 0.25f, r * 0.25f);
            Light(fx, at, b, r * 0.8f, 0.35f, 4 * k);
            bossvfx::Motes(fx, at, r * 0.6f, 8 * k, t.glow);
            bossvfx::HeatHaze(fx, at, r * 0.6f, 3 * k);
            break;
        case Biome::AzureCoast:
            bossvfx::Spout(fx, at, r * 0.6f, 14 * k);
            bossvfx::Splash(fx, at, r * 0.6f, 8 * k);
            bossvfx::Foam(fx, at, r * 0.8f, 5 * k);
            break;
        case Biome::InfernoHighlands:
            bossvfx::LavaBurst(fx, at, r * 0.6f, 10 * k);
            bossvfx::Flames(fx, at, r * 0.5f, 6 * k);
            bossvfx::AshSmoke(fx, at, r * 0.5f, 3 * k);
            bossvfx::Scorched(fx, at, r * 0.8f, 3.0f);
            break;
        default:
            bossvfx::VineBind(fx, at, r * 0.7f);
            bossvfx::Leaves(fx, at, r * 0.4f, 10 * k, -kPi * 0.5f, 1.6f);
            bossvfx::Motes(fx, at, r * 0.5f, 5 * k, t.glow);
            break;
    }
}

// Ground hurt by a blow: cracks, plus the element's own mark (rime, scorch, foam).
void Ground(EffectsSystem& fx, Vector2 at, float r, Biome b, float life = 2.2f) {
    Scar(fx, at, r, b, life);
    if (b == Biome::FrozenTundra) bossvfx::Frost(fx, at, r * 0.8f);
    else if (b == Biome::InfernoHighlands) bossvfx::Scorched(fx, at, r * 0.8f, life);
    else if (b == Biome::AzureCoast) bossvfx::Foam(fx, at, r * 0.6f, 4);
}

// A jagged crack running out from `from` along `angle` (the sprite is twice as long as it is tall).
void Crack(EffectsSystem& fx, Vector2 from, float angle, float length, float life) {
    VfxDecal d;
    d.sprite = VfxSprite::SeismicCrack;
    d.position = Add(from, Scale(FromAngle(angle), length * 0.5f));
    d.size = length * 0.25f;
    d.rotation = angle;
    d.color = Color{196, 176, 156, 255};
    d.alpha = 0.9f;
    d.fadeIn = 0.15f;
    d.life = d.maxLife = life;
    fx.Decal(d);
}
}  // namespace

void Element(EffectsSystem& fx, Vector2 at, float radius, Biome biome, int count) {
    switch (biome) {
        case Biome::FrozenTundra:
            bossvfx::Snow(fx, at, radius, count);
            bossvfx::IceBurst(fx, at, radius * 0.5f, std::max(2, count / 3));
            break;
        case Biome::ShadowWoods: bossvfx::Shadow(fx, at, radius, count); break;
        case Biome::GoldenDunes:
            bossvfx::Motes(fx, at, radius, count, Of(biome).glow);
            bossvfx::SandSpray(fx, at, 0.0f, kTau, std::max(2, count / 2), radius * 2.0f);
            break;
        case Biome::AzureCoast:
            bossvfx::Splash(fx, at, radius, count);
            bossvfx::Foam(fx, at, radius * 0.7f, std::max(2, count / 3));
            break;
        case Biome::InfernoHighlands:
            bossvfx::Cinders(fx, at, radius, count);
            bossvfx::Flames(fx, at, radius * 0.6f, std::max(2, count / 3));
            break;
        default: bossvfx::Leaves(fx, at, radius, count); break;
    }
}

void Impact(EffectsSystem& fx, const BossStrike& k, Biome b, bool heavy) {
    const float r = k.radius;
    switch (k.look) {
        case StrikeLook::CrystalSlash: {
            // The blow sweeps the cone: the element pours along it, energy streaks fly with it.
            const Vector2 tip = Add(k.position, Scale(FromAngle(k.angle), r * 0.6f));
            Power(fx, tip, r * 0.35f, b, heavy ? 16 : 9, k.angle, k.spread);
            Streaks(fx, tip, b, heavy ? 14 : 8, r * 4.0f, k.angle, k.spread * 0.9f, r * 0.15f);
            Light(fx, tip, b, r * 0.45f, 0.25f, heavy ? 6 : 3);
            if (heavy) {
                Ground(fx, tip, r * 0.5f, b);
                Earth(fx, tip, r * 0.25f, 6, 380.0f);
                fx.Shake(0.22f);
            }
            fx.Sound(SlashSound(heavy), k.position, 4, 1.0f, 0.05f);
            break;
        }
        case StrikeLook::CrystalBurst: {
            Light(fx, k.position, b, r * 0.8f, 0.35f, 10, VfxLayer::Top);
            Power(fx, k.position, r * 0.7f, b, heavy ? 24 : 16);
            Earth(fx, k.position, r * 0.4f, heavy ? 12 : 8, r * 3.2f);
            bossvfx::Dust(fx, k.position, r * 0.5f, heavy ? 8 : 5);
            Ground(fx, k.position, r * 0.8f, b);
            fx.Shake(heavy ? 0.35f : 0.22f);
            fx.Sound("celestial/burst", k.position, 4, 1.0f, 0.06f);
            break;
        }
        case StrikeLook::CrystalSpire: {
            // The element bursts up out of the ground under the target.
            Eruption(fx, k.position, r, b, false);
            Earth(fx, k.position, r * 0.3f, 7, r * 3.4f, 1.6f);
            Light(fx, Sub(k.position, Vector2{0.0f, r * 0.4f}), b, r * 0.5f, 0.3f, 4);
            Ground(fx, k.position, r * 0.7f, b, 1.8f);
            fx.Shake(0.14f);
            fx.Sound("celestial/spire", k.position, 4, 0.9f, 0.07f);
            break;
        }
        case StrikeLook::CrystalLane: {
            const Vector2 f = FromAngle(k.angle);
            const int n = std::max(3, static_cast<int>(k.length / 70.0f));
            for (int i = 0; i < n; ++i) {
                const float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(n);
                const Vector2 p = Add(k.position, Scale(f, k.length * t));
                Streaks(fx, p, b, 3, 700.0f, k.angle, 0.35f, k.half * 0.4f);
                if (i % 2 == 0) Power(fx, p, k.half * 0.6f, b, 4, k.angle, 0.8f);
            }
            Light(fx, Add(k.position, Scale(f, k.length)), b, k.half * 2.2f, 0.3f, 5);
            fx.Sound("celestial/beam", k.position, 4, 1.0f, 0.06f);
            break;
        }
        case StrikeLook::CrystalRing: {
            // The element breaks out of the ground all along the ring, thrown outwards (the gap inside is safe).
            const float mid = (k.radius + k.inner) * 0.5f;
            const int n = std::clamp(static_cast<int>(mid * kTau / 120.0f), 6, 26);
            for (int i = 0; i < n; ++i) {
                const float a = kTau * static_cast<float>(i) / static_cast<float>(n) + k.seed;
                const Vector2 p = Add(k.position, Scale(FromAngle(a), mid));
                Power(fx, p, (k.radius - k.inner) * 0.3f, b, 4, a, 1.1f);
                if (i % 3 == 0) Earth(fx, p, 10.0f, 3, 300.0f);
                if (i % 2 == 0) Crack(fx, p, a, (k.radius - k.inner) * 0.8f, 1.6f);
            }
            fx.Shake(heavy ? 0.3f : 0.2f);
            fx.Sound("celestial/ring", k.position, 5, 1.0f, 0.08f);
            break;
        }
        case StrikeLook::CrystalStar: {
            // Leap landings and the Ancients' signature blows: the element erupts at the centre and breaks out
            // round it, earth is thrown up, the ground is left torn.
            Eruption(fx, k.position, r * 0.9f, b, true);
            const int n = 7;
            for (int i = 0; i < n; ++i) {
                const float a = kTau * static_cast<float>(i) / static_cast<float>(n) + k.seed;
                Power(fx, Add(k.position, Scale(FromAngle(a), r * 0.55f)), r * 0.25f, b, 5, a, 0.9f);
            }
            Light(fx, k.position, b, r * 1.1f, 0.4f, 14, VfxLayer::Top);
            Earth(fx, k.position, r * 0.45f, 18, r * 3.4f);
            Plume(fx, k.position, r * 0.8f, 6);
            Ground(fx, k.position, r, b, 3.0f);
            fx.Shake(heavy ? 0.5f : 0.35f);
            fx.Sound("celestial/star", k.position, 5, 1.0f, 0.08f);
            break;
        }
        default: break;
    }
}

void ShardBreak(EffectsSystem& fx, Vector2 at, Biome b) {
    Power(fx, at, 18.0f, b, 6);
    Light(fx, at, b, 26.0f, 0.18f, 2);
    fx.Sound("celestial/shard", at, 3, 0.8f, 0.05f);
}

void Awaken(EffectsSystem& fx, Vector2 at, float radius, Biome b) {
    // The crystal breaks open: its light pours out and up, the element floods out of it, the rock bed under it
    // is thrown apart (what is left is torn ground, drawn by the renderer).
    Light(fx, Sub(at, Vector2{0.0f, radius * 0.6f}), b, radius * 1.4f, 0.6f, 18, VfxLayer::Top);
    Streaks(fx, at, b, 18, radius * 8.0f, -kPi * 0.5f, 1.0f, radius * 0.3f);
    Power(fx, Sub(at, Vector2{0.0f, radius * 0.4f}), radius, b, 22);
    Earth(fx, at, radius * 0.4f, 14, radius * 6.0f);
    bossvfx::Dust(fx, at, radius, 8);
    Plume(fx, at, radius, 4);
    fx.Shake(0.3f);
    fx.Sound("celestial/awaken", at, 5, 1.0f);
}

void Rising(EffectsSystem& fx, Vector2 at, float radius, Biome b, float before, float now, float length) {
    const float breach = length * kBreachAt;
    const float up = length * 0.85f;
    auto crossed = [&](float t) { return before < t && now >= t; };
    auto every = [&](float step) { return std::floor(before / step) != std::floor(now / step); };

    // 1. Underground: the ground trembles harder and harder and cracks open outwards from where it will break,
    //    the element seeping out of the cracks; pebbles hop.
    for (int i = 0; i < 4; ++i) {
        if (!crossed(breach * (0.04f + 0.23f * static_cast<float>(i)))) continue;
        const float a = kTau * (static_cast<float>(i) + 0.6f * fx.RandomUnit()) / 4.0f;
        const float reach = radius * (0.9f + 0.35f * static_cast<float>(i));
        Crack(fx, at, a, reach, length + 1.5f);
        const Vector2 p = Add(at, Scale(FromAngle(a), reach * 0.7f));
        bossvfx::Dust(fx, p, radius * 0.3f, 3);
        Pebbles(fx, p, radius * 0.6f, 6);
        Light(fx, p, b, radius * 0.35f, 0.5f, 2, VfxLayer::Under);
        Element(fx, p, radius * 0.3f, b, 3);
        fx.Shake(0.14f + 0.07f * static_cast<float>(i));
        fx.Sound("quake/crack", p, 4, 0.7f + 0.1f * static_cast<float>(i), 0.08f);
    }
    if (before <= 0.0f && now > 0.0f) fx.Sound("quake/rumble", at, 5, 1.0f);
    if (now < breach && every(0.07f)) Pebbles(fx, at, radius * 1.2f, 3);

    // 2. It breaks the surface: earth and stones thrown up, a cloud of dust, its element bursting out.
    if (crossed(breach)) {
        Earth(fx, at, radius * 0.45f, 26, radius * 7.5f);
        Plume(fx, at, radius * 1.2f, 8);
        bossvfx::Dust(fx, at, radius * 0.9f, 12);
        Power(fx, Sub(at, Vector2{0.0f, radius * 0.3f}), radius * 0.9f, b, 20);
        Light(fx, Sub(at, Vector2{0.0f, radius * 0.5f}), b, radius * 1.2f, 0.45f, 10, VfxLayer::Top);
        fx.Shake(0.55f);
        fx.Sound("quake/boulder", at, 5, 1.0f);
        fx.Sound("celestial/burst", at, 4, 0.8f, 0.05f);
    }

    // 3. Climbing out: soil pours off the body, dust rolls round its feet, the ground keeps shaking.
    if (now >= breach && now < up) {
        const float q = (now - breach) / std::max(0.05f, up - breach);
        if (every(0.07f)) {
            SoilFall(fx, Sub(at, Vector2{0.0f, radius * (0.4f + 1.6f * q)}), radius * 0.5f, 4);
            Pebbles(fx, at, radius * 0.9f, 2);
        }
        if (every(0.16f)) {
            bossvfx::Dust(fx, Add(at, Vector2{(fx.RandomUnit() - 0.5f) * radius * 1.4f, radius * 0.1f}), radius * 0.3f, 2);
            Element(fx, at, radius * 0.6f, b, 2);
        }
        if (every(0.2f)) fx.Shake(0.3f);
    }

    // 4. Out: the last soil drops off and the dust settles.
    if (crossed(up)) {
        SoilFall(fx, Sub(at, Vector2{0.0f, radius * 1.2f}), radius * 0.6f, 8);
        bossvfx::DustSettle(fx, at, radius * 1.3f, 10);
        fx.Shake(0.2f);
    }
}

void Fizzle(EffectsSystem& fx, Vector2 at, float radius, Biome b) {
    // Nothing answers: the light sinks back into the crystal, a wisp of its element drifts off.
    const Tint t = Of(b);
    VfxSpec s;
    s.sprite = VfxSprite::Smoke;
    s.color0 = s.color1 = Color{static_cast<unsigned char>(t.light.r / 2 + 100), static_cast<unsigned char>(t.light.g / 2 + 100),
                                static_cast<unsigned char>(t.light.b / 2 + 100), 255};
    s.color2 = t.mid;
    s.alpha0 = 0.5f;
    s.alpha1 = 0.3f;
    s.sizeMin = 10.0f;
    s.sizeMax = 18.0f;
    s.sizeEnd = 1.8f;
    s.speedMin = 10.0f;
    s.speedMax = 40.0f;
    s.gravity = -30.0f;
    s.lifeMin = 0.7f;
    s.lifeMax = 1.2f;
    s.spawnRadius = radius * 0.5f;
    fx.Emit(s, Sub(at, Vector2{0.0f, radius * 0.5f}), 6);
    Element(fx, Sub(at, Vector2{0.0f, radius * 0.4f}), radius * 0.3f, b, 3);
    fx.Sound("celestial/fizzle", at, 3, 0.9f);
}

void Charge(EffectsSystem& fx, Vector2 at, float radius, Biome b) {
    const Tint t = Of(b);
    VfxSpec s;
    s.sprite = VfxSprite::Star4;
    s.blend = VfxBlend::Additive;
    s.color0 = t.light;
    s.color1 = WHITE;
    s.color2 = t.glow;
    s.alpha0 = 0.0f;
    s.alpha1 = 1.0f;
    s.sizeMin = 4.0f;
    s.sizeMax = 9.0f;
    s.sizeEnd = 0.4f;
    s.spawnRadius = radius * 1.4f;
    s.speedMin = 0.0f;
    s.speedMax = 10.0f;
    s.gravity = -40.0f;
    s.lifeMin = 0.4f;
    s.lifeMax = 0.7f;
    s.essential = true;
    fx.Emit(s, Sub(at, Vector2{0.0f, radius * 0.6f}), 3);
}

void Dissolve(EffectsSystem& fx, Vector2 at, float radius, Biome b) {
    const Tint t = Of(b);
    VfxSpec s;
    s.sprite = VfxSprite::Star4;
    s.blend = VfxBlend::Additive;
    s.color0 = WHITE;
    s.color1 = t.light;
    s.color2 = t.glow;
    s.sizeMin = 5.0f;
    s.sizeMax = 11.0f;
    s.sizeEnd = 0.2f;
    s.speedMin = 10.0f;
    s.speedMax = 60.0f;
    s.gravity = -120.0f;
    s.lifeMin = 0.8f;
    s.lifeMax = 1.5f;
    s.spawnRadius = radius;
    s.essential = true;
    fx.Emit(s, Sub(at, Vector2{0.0f, radius * 0.8f}), 30);
    Light(fx, Sub(at, Vector2{0.0f, radius * 0.8f}), b, radius * 1.3f, 0.7f, 0, VfxLayer::Top);
    fx.Sound("celestial/dissolve", at, 4, 1.0f);
}

void Shatter(EffectsSystem& fx, Vector2 at, float radius, Biome b, bool big) {
    // The crystal body bursts (its own shards fly and fade), its element floods out.
    Shards(fx, Sub(at, Vector2{0.0f, radius * 0.6f}), b, big ? 40 : 22, radius * 5.0f, 0.0f, kTau, big ? 12.0f : 9.0f, radius * 0.6f);
    Light(fx, Sub(at, Vector2{0.0f, radius * 0.6f}), b, radius * 1.4f, 0.5f, big ? 20 : 10, VfxLayer::Top);
    Power(fx, Sub(at, Vector2{0.0f, radius * 0.4f}), radius, b, big ? 30 : 16);
    Ground(fx, at, radius * 1.1f, b, 3.5f);
    if (big) Earth(fx, at, radius * 0.5f, 12, radius * 4.0f);
    fx.Shake(big ? 0.5f : 0.3f);
    fx.Sound(big ? "celestial/shatter_big" : "celestial/shatter", at, 5, 1.0f);
}

void Heal(EffectsSystem& fx, Vector2 at, float radius, Biome b) {
    const Tint t = Of(b);
    VfxSpec s;
    s.sprite = VfxSprite::Star4;
    s.blend = VfxBlend::Additive;
    s.color0 = WHITE;
    s.color1 = t.glow;
    s.color2 = t.light;
    s.sizeMin = 6.0f;
    s.sizeMax = 12.0f;
    s.sizeEnd = 0.3f;
    s.speedMin = 20.0f;
    s.speedMax = 70.0f;
    s.gravity = -160.0f;
    s.lifeMin = 0.6f;
    s.lifeMax = 1.0f;
    s.spawnRadius = radius * 0.7f;
    s.essential = true;
    fx.Emit(s, at, 18);
    Light(fx, Sub(at, Vector2{0.0f, radius * 0.6f}), b, radius * 1.1f, 0.6f, 0);
    if (b == Biome::GoldenDunes) bossvfx::Motes(fx, at, radius, 12, t.glow);
}

void Ward(EffectsSystem& fx, Vector2 at, float radius, Biome b) {
    // Its element closes round the body as a shield, swirling in from every side.
    const int n = 8;
    for (int i = 0; i < n; ++i) {
        const float a = kTau * static_cast<float>(i) / static_cast<float>(n);
        Power(fx, Add(at, Scale(FromAngle(a), radius * 1.1f)), radius * 0.2f, b, 3, a + kPi * 0.6f, 0.7f);
    }
    Light(fx, Sub(at, Vector2{0.0f, radius * 0.5f}), b, radius * 1.2f, 0.5f, 10);
    Element(fx, at, radius, b, 10);
    fx.Sound("celestial/ward", at, 4, 1.0f);
}

void Blink(EffectsSystem& fx, Vector2 at, float radius, Biome b) {
    Power(fx, Sub(at, Vector2{0.0f, radius * 0.6f}), radius * 0.6f, b, 12);
    Element(fx, at, radius * 0.8f, b, 12);
    Light(fx, Sub(at, Vector2{0.0f, radius * 0.6f}), b, radius, 0.25f, 6);
    fx.Sound("celestial/blink", at, 4, 0.9f, 0.05f);
}

}  // namespace elymon::celestialvfx
