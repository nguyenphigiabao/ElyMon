// Celestial Crystal System (2026-12-13, reworked 2026-12-14): presentation of the crystals and their guardians: how one
// wakes, rises, mends, wards and dies, with every sound and shake. The pictures of its blows are in bosses/CelestialArt.cpp
// (VFX Overhaul phase 6, 2026-12-25). Only the biome's elemental power, no crystal spires, never a plain ring or disc;
// crystal shards only fly when a Celestial's own body shatters.
#include "systems/CelestialVfx.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossArt.h"
#include "systems/BossSystem.h"
#include "systems/BossVfx.h"
#include "systems/EffectsSystem.h"

namespace elymon::celestialvfx {

using namespace elymon::math;
namespace art = bossvfx::art;
namespace kit = vfx::kit;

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

VfxRamp Ramp(Biome b) { return static_cast<VfxRamp>(static_cast<int>(VfxRamp::CelVerdant) + Index(b)); }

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

// A rolling cloud of earth dust: it is thrown wide, hangs and settles.
void Plume(EffectsSystem& fx, Vector2 at, float radius, int count) {
    for (int i = 0; i < count; ++i) {
        const float a = kTau * (static_cast<float>(i) + fx.RandomUnit()) / static_cast<float>(count);
        kit::Cloud(fx, Add(at, Scale(FromAngle(a), radius * (0.3f + 0.5f * fx.RandomUnit()))), radius * (0.38f + 0.2f * fx.RandomUnit()), VfxRamp::Dust,
                   {1.0f + 0.7f * fx.RandomUnit(), 0.0f, 0.75f, 0.0f, 0.65f, i % 3 == 0 ? 2 : 1}, {std::cos(a) * radius * 1.3f, std::sin(a) * radius - 24.0f});
    }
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

void Element(EffectsSystem& fx, Vector2 at, float radius, Biome biome, int count) { art::CelestialBits(fx, at, radius, Ramp(biome), count); }

void Trail(EffectsSystem& fx, const BossShot& shot, Biome biome, float dt) { art::CelestialTrail(fx, shot, Ramp(biome), dt); }

void Impact(EffectsSystem& fx, const BossStrike& k, Biome b, bool heavy, const std::string& move) {
    art::Celestial(fx, k, Ramp(b), heavy, move);
    switch (k.look) {
        case StrikeLook::CrystalSlash:
            if (heavy) fx.Shake(0.22f);
            fx.Sound(heavy ? "celestial/smash" : "celestial/slash", k.position, 4, 1.0f, 0.05f);
            break;
        case StrikeLook::CrystalBurst:
            fx.Shake(heavy ? 0.35f : 0.22f);
            fx.Sound("celestial/burst", k.position, 4, 1.0f, 0.06f);
            break;
        case StrikeLook::CrystalSpire:
            fx.Shake(0.14f);
            fx.Sound("celestial/spire", k.position, 4, 0.9f, 0.07f);
            break;
        case StrikeLook::CrystalLane: fx.Sound("celestial/beam", k.position, 4, 1.0f, 0.06f); break;
        case StrikeLook::CrystalRing:
            fx.Shake(heavy ? 0.3f : 0.2f);
            fx.Sound("celestial/ring", k.position, 5, 1.0f, 0.08f);
            break;
        case StrikeLook::CrystalStar:
            fx.Shake(heavy ? 0.5f : 0.35f);
            fx.Sound("celestial/star", k.position, 5, 1.0f, 0.08f);
            break;
        default: break;
    }
}

void ShardBreak(EffectsSystem& fx, Vector2 at, Biome b) {
    art::CelestialFlare(fx, at, 30.0f, Ramp(b), 6);
    fx.Sound("celestial/shard", at, 3, 0.8f, 0.05f);
}

// The water a whirlpool is pulling in, at one point of it: `along` = 0 (the middle) .. 1 (its edge).
void Undertow(EffectsSystem& fx, Vector2 at, float radius, float angle, float along, Biome b) {
    const float far = radius * along;
    const Vector2 from = Add(at, Scale(FromAngle(angle), far)), to = Add(at, Scale(FromAngle(angle + 0.7f), far * 0.74f));
    const bool foam = fx.RandomUnit() < 0.35f;
    kit::Streak(fx, from, to, 6.0f + 6.0f * along, foam ? VfxRamp::Foam : Ramp(b), {0.5f, 0.1f, 0.75f, 0.1f, 0.35f, 1});
    kit::Drift(fx, foam ? VfxSprite::WaterShield : VfxSprite::Droplet, from, 1, {5.0f, 190.0f, angle + kPi * 0.8f, 0.4f, 0.0f, 0.8f, 0.7f, 12.0f, 0.0f, WHITE, false, 2});
    if (fx.RandomUnit() < 0.08f) kit::Swirl(fx, at, radius * 0.8f, Ramp(b), {0.9f, 0.1f, 0.6f, 0.2f, 0.6f, 1}, 1.0f, 4, 0.1f);
}

void Awaken(EffectsSystem& fx, Vector2 at, float radius, Biome b) {
    // The crystal breaks open: its light pours out and up, the element floods out of it, the rock bed under it
    // is thrown apart (what is left is torn ground, drawn by the renderer).
    const VfxRamp ramp = Ramp(b);
    art::CelestialFlare(fx, Sub(at, Vector2{0.0f, radius * 0.4f}), radius * 1.5f, ramp, 20);
    kit::Geyser(fx, at, radius * 3.0f, ramp, 7, 1.3f, {0.6f, 0.45f, 0.95f, 0.8f, 0.5f, 2});
    Earth(fx, at, radius * 0.4f, 14, radius * 6.0f);
    Plume(fx, at, radius, 6);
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
        kit::Flash(fx, p, radius * 0.4f, Ramp(b), 0.3f);  // its light, down there
        Element(fx, p, radius * 0.3f, b, 5);
        fx.Shake(0.14f + 0.07f * static_cast<float>(i));
        fx.Sound("quake/crack", p, 4, 0.7f + 0.1f * static_cast<float>(i), 0.08f);
    }
    if (before <= 0.0f && now > 0.0f) fx.Sound("quake/rumble", at, 5, 1.0f);
    if (now < breach && every(0.07f)) Pebbles(fx, at, radius * 1.2f, 3);

    // 2. It breaks the surface: earth and stones thrown up, a cloud of dust, its element bursting out.
    if (crossed(breach)) {
        Earth(fx, at, radius * 0.45f, 26, radius * 7.5f);
        kit::Front(fx, at, radius * 2.3f, VfxRamp::Dust, {0.7f, 0.0f, 0.85f, 0.0f, 0.7f, 1}, 0.0f, 0.0f, 0.5f);
        Plume(fx, at, radius * 1.3f, 10);
        art::CelestialFlare(fx, Sub(at, Vector2{0.0f, radius * 0.3f}), radius * 1.35f, Ramp(b), 20);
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
    const Vector2 mid = Sub(at, Vector2{0.0f, radius * 0.5f});
    for (int i = 0; i < 3; ++i) {
        kit::Cloud(fx, Add(mid, Scale(FromAngle(kTau * fx.RandomUnit()), radius * 0.35f)), radius * 0.45f, Ramp(b), {1.1f, 0.15f, 0.45f, 0.0f, 0.65f, 2},
                   {(fx.RandomUnit() - 0.5f) * 24.0f, -28.0f});
    }
    Element(fx, mid, radius * 0.3f, b, 4);
    fx.Sound("celestial/fizzle", at, 3, 0.9f);
}

void Charge(EffectsSystem& fx, Vector2 at, float radius, Biome b) {
    const Vector2 mid = Sub(at, Vector2{0.0f, radius * 0.6f});
    kit::Motes(fx, mid, radius * 1.3f, 2, Ramp(b), 3.6f, 60.0f);
    kit::Drift(fx, VfxSprite::Star4, mid, 2, {10.0f, 12.0f, 0.0f, kTau, -40.0f, 1.0f, 0.55f, radius * 1.3f, 0.5f, RampTone(Ramp(b), 3), true, 2});
}

void Dissolve(EffectsSystem& fx, Vector2 at, float radius, Biome b) {
    const Vector2 mid = Sub(at, Vector2{0.0f, radius * 0.8f});
    kit::Flash(fx, mid, radius * 1.3f, Ramp(b), 0.6f);
    kit::Motes(fx, mid, radius, 26, Ramp(b), 4.4f, 150.0f);
    kit::Drift(fx, VfxSprite::Star4, mid, 12, {13.0f, 50.0f, 0.0f, kTau, -120.0f, 1.0f, 1.2f, radius, 0.6f, RampTone(Ramp(b), 3), true, 2});
    Element(fx, mid, radius * 0.7f, b, 8);
    fx.Sound("celestial/dissolve", at, 4, 1.0f);
}

void Shatter(EffectsSystem& fx, Vector2 at, float radius, Biome b, bool big) {
    // The crystal body bursts from its chest (its own shards fly and fade), its element floods out.
    const Vector2 mid = Sub(at, Vector2{0.0f, radius * 1.2f});
    art::CelestialFlare(fx, mid, radius * (big ? 2.0f : 1.7f), Ramp(b), big ? 34 : 20);
    Shards(fx, mid, b, big ? 40 : 22, radius * 6.0f, 0.0f, kTau, big ? 20.0f : 13.0f, radius);
    if (b != Biome::AzureCoast) kit::Trace(fx, at, radius * 1.1f, Ramp(b), 3.2f);
    if (big) Earth(fx, at, radius * 0.5f, 12, radius * 4.0f);
    fx.Shake(big ? 0.5f : 0.3f);
    fx.Sound(big ? "celestial/shatter_big" : "celestial/shatter", at, 5, 1.0f);
}

void Heal(EffectsSystem& fx, Vector2 at, float radius, Biome b) {
    // The Solar Celestial's blessing: sunlight falls on the one it mends, whose own element answers.
    const Vector2 mid = Sub(at, Vector2{0.0f, radius * 0.5f});
    art::SunShaft(fx, at, radius * 1.5f, 0.0f, VfxRamp::CelSolar, 0.7f);
    kit::Motes(fx, mid, radius, 18, VfxRamp::CelSolar, 4.2f, 150.0f);
    kit::Drift(fx, VfxSprite::Star4, mid, 10, {15.0f, 60.0f, 0.0f, kTau, -90.0f, 1.4f, 0.9f, radius * 0.8f, 0.6f, RampTone(VfxRamp::CelSolar, 3), true, 2});
    if (b != Biome::GoldenDunes) Element(fx, mid, radius * 0.8f, b, 10);
}

void Ward(EffectsSystem& fx, Vector2 at, float radius, Biome b, float lift) {
    // Its element closes round the body from every side and sets into a shield.
    const VfxRamp ramp = Ramp(b);
    const Vector2 mid = Sub(at, Vector2{0.0f, lift});
    kit::Swirl(fx, mid, radius * 1.7f, b == Biome::FrozenTundra ? VfxRamp::Snow : ramp, {0.6f, 0.15f, 0.95f, 0.4f, 0.6f, 1}, 0.8f, 5, 0.35f);
    Element(fx, mid, radius * 1.1f, b, 14);
    kit::Drift(fx, VfxSprite::Star4, mid, 10, {14.0f, 70.0f, 0.0f, kTau, -30.0f, 2.0f, 0.8f, radius, 0.6f, RampTone(ramp, 3), true, 2});
    {
        kit::Beat beat(fx, 0.14f);
        kit::Dome(fx, mid, radius * 1.4f, ramp, {0.7f, 0.5f, 0.8f, 0.7f, 0.4f, 2});
        if (b == Biome::FrozenTundra) art::SnowCrystal(fx, mid, radius * 1.35f, -kPi * 0.5f, 0.6f);
    }
    fx.Sound("celestial/ward", at, 4, 1.0f);
}

void Blink(EffectsSystem& fx, Vector2 at, float radius, Biome b) {
    art::VoidStep(fx, Sub(at, Vector2{0.0f, radius * 0.6f}), radius * 1.3f, Ramp(b));
    fx.Sound("celestial/blink", at, 4, 0.9f, 0.05f);
}

}  // namespace elymon::celestialvfx
