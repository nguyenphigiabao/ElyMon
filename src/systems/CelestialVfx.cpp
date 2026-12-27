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

// Sets already in the game that the owner knows (the ElemenStaff's fire, ice and water; roots, snow, waves, lava of the
// bosses and Mythical pets). Shadow and Solar had too few: CelestialAudio.cpp adds theirs. TestCelestialSounds: none may ring.
const Sounds& Sfx(Biome biome) {
    static const Sounds k[6] = {
        {"boss/lash", "boss/log", "boss/sprout", "boss/roots", "boss/thorn_snap", "boss/ring_grow", "boss/slam",
         "boss/quills", "boss/thorn_snap", "boss/creak", "boss/roots", "boss/sprout", "boss/lash", "boss/sprout", "boss/creak", "boss/sprout", "celestial/fade_verdant", 0.8f},
        {"elemen/ice_shot", "glacial/avalanche_hit", "elemen/ice_burst", "glacial/ground_crack", "elemen/ice_release", "glacial/gust", "elemen/ice_blast",
         "boss/snow_throw", "boss/snow_thud", "elemen/ice_charge", "glacial/freeze_wave", "glacial/gust", "glacial/dash", "glacial/blizzard_big", "glacial/blizzard", "glacial/avalanche", "celestial/fade_glacial", 0.85f},
        {"celestial/shadow_cut", "celestial/shadow_burst", "celestial/shadow_burst", "celestial/shadow_grasp", "celestial/shadow_cut", "boss/shade_split", "celestial/shadow_blast",
         "beast/whoosh", "boss/shade_pop", "celestial/shadow_charge", "celestial/shadow_grasp", "celestial/shadow_grasp", "boss/shadow_sink", "boss/shade_split", "celestial/shadow_charge", "celestial/shadow_blast", "celestial/fade_shadow", 0.9f},
        {"celestial/solar_flare", "boss/solar_impact", "boss/heat_wave", "celestial/solar_flare", "celestial/solar_ray", "boss/dune_gust", "celestial/solar_blast",
         "celestial/solar_ray", "elemen/fire_ready", "boss/solar_charge", "celestial/solar_ray", "celestial/solar_bless", "boss/dune_gust", "boss/solar_horn", "boss/solar_charge", "celestial/solar_blast", "celestial/fade_solar", 0.75f},
        {"elemen/water_shot", "tidal/kick", "elemen/water_burst", "tidal/geyser", "elemen/water_release", "tidal/wave", "elemen/water_blast",
         "elemen/water_shot", "tidal/splash", "elemen/water_charge", "tidal/whirl", "tidal/wave", "tidal/splash", "tidal/wave_big", "elemen/water_charge", "tidal/breaker_wall", "celestial/fade_tidal", 0.9f},
        {"elemen/fire_shot", "mythic/slam", "elemen/fire_burst", "mythic/eruption", "elemen/fire_release", "mythic/fire_wave", "elemen/fire_blast",
         "mythic/orb_cast", "mythic/orb_burst", "elemen/fire_charge", "mythic/fire_wave", "elemen/fire_ready", "elemen/fire_release", "mythic/eruption_big", "mythic/lava_boil", "mythic/explosion_big", "celestial/fade_magma", 0.75f},
    };
    return k[Index(biome)];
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

// A rolling cloud of earth dust: it is thrown wide, hangs and settles.
void Plume(EffectsSystem& fx, Vector2 at, float radius, int count) {
    for (int i = 0; i < count; ++i) {
        const float a = kTau * (static_cast<float>(i) + fx.RandomUnit()) / static_cast<float>(count);
        kit::Cloud(fx, Add(at, Scale(FromAngle(a), radius * (0.3f + 0.5f * fx.RandomUnit()))), radius * (0.38f + 0.2f * fx.RandomUnit()), VfxRamp::Dust,
                   {1.0f + 0.7f * fx.RandomUnit(), 0.0f, 0.75f, 0.0f, 0.65f, i % 3 == 0 ? 2 : 1}, {std::cos(a) * radius * 1.3f, std::sin(a) * radius - 24.0f});
    }
}
}  // namespace

void Element(EffectsSystem& fx, Vector2 at, float radius, Biome biome, int count) { art::CelestialBits(fx, at, radius, Ramp(biome), count); }

void Trail(EffectsSystem& fx, const BossShot& shot, Biome biome, float dt) { art::CelestialTrail(fx, shot, Ramp(biome), dt); }

void Impact(EffectsSystem& fx, const BossStrike& k, Biome b, bool heavy, const std::string& move) {
    art::Celestial(fx, k, Ramp(b), heavy, move);
    const Sounds& sfx = Sfx(b);
    switch (k.look) {
        case StrikeLook::CrystalSlash:
            if (heavy) fx.Shake(0.22f);
            fx.Sound(heavy ? sfx.smash : sfx.slash, k.position, 4, sfx.level, 0.05f);
            break;
        case StrikeLook::CrystalBurst:
            fx.Shake(heavy ? 0.35f : 0.22f);
            fx.Sound(sfx.burst, k.position, 4, sfx.level, 0.06f);
            break;
        case StrikeLook::CrystalSpire:
            fx.Shake(0.14f);
            fx.Sound(sfx.spire, k.position, 4, 0.9f * sfx.level, 0.07f);
            break;
        case StrikeLook::CrystalLane: fx.Sound(sfx.beam, k.position, 4, sfx.level, 0.06f); break;
        case StrikeLook::CrystalRing:
            fx.Shake(heavy ? 0.3f : 0.2f);
            fx.Sound(sfx.ring, k.position, 5, sfx.level, 0.08f);
            break;
        case StrikeLook::CrystalStar:
            fx.Shake(heavy ? 0.5f : 0.35f);
            fx.Sound(sfx.star, k.position, 5, sfx.level, 0.08f);
            break;
        default: break;
    }
}

void ShardBreak(EffectsSystem& fx, Vector2 at, Biome b) {
    art::CelestialFlare(fx, at, 30.0f, Ramp(b), 6);
    fx.Sound(Sfx(b).boltHit, at, 3, 0.7f * Sfx(b).level, 0.05f);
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
    // bursts with it (render/ScarRenderer, DrawCrystalScars).
    const VfxRamp ramp = Ramp(b);
    art::CelestialFlare(fx, Sub(at, Vector2{0.0f, radius * 0.4f}), radius * 1.5f, ramp, 20);
    kit::Geyser(fx, at, radius * 3.0f, ramp, 7, 1.3f, {0.6f, 0.45f, 0.95f, 0.8f, 0.5f, 2});
    Earth(fx, at, radius * 0.4f, 14, radius * 6.0f);
    Plume(fx, at, radius, 6);
    fx.Shake(0.3f);
    fx.Sound(Sfx(b).burst, at, 5, Sfx(b).level);
    fx.Sound("quake/impact", at, 4, 0.7f);
}

void Rising(EffectsSystem& fx, Vector2 at, float radius, Biome b, float before, float now, float length) {
    const float breach = length * kBreachAt;
    const float up = length * 0.85f;
    const float broken = radius * 2.25f;  // the broken ground (kRiseRadius, drawn by render/ScarRenderer)
    const VfxRamp ramp = Ramp(b);
    const Sounds& sfx = Sfx(b);
    auto crossed = [&](float t) { return before < t && now >= t; };
    auto every = [&](float step) { return std::floor(before / step) != std::floor(now / step); };

    // 1. Underground: the ground heaves higher and higher (the plates themselves), its element forcing its way out through
    //    the seams, pebbles hopping. Three jolts, each stronger.
    if (before <= 0.0f && now > 0.0f) {
        fx.Sound("quake/rumble", at, 5, 1.0f);
        fx.Sound(sfx.stir, at, 4, 0.9f * sfx.level);
    }
    for (int i = 0; i < 3; ++i) {
        if (!crossed(breach * (0.08f + 0.29f * static_cast<float>(i)))) continue;
        const float f = static_cast<float>(i), a = kTau * fx.RandomUnit();
        for (int k = 0; k < 3; ++k) {
            const Vector2 p = Add(at, Scale(FromAngle(a + kTau * static_cast<float>(k) / 3.0f), broken * (0.2f + 0.22f * f)));
            bossvfx::Dust(fx, p, radius * 0.3f, 2);
            Pebbles(fx, p, radius * 0.5f, 5);
        }
        fx.Shake(0.16f + 0.09f * f);
        fx.Sound("quake/crack", at, 4, 0.7f + 0.15f * f, 0.08f);
    }
    if (now < breach) {
        if (every(0.07f)) Pebbles(fx, at, broken * 0.7f * now / breach + 10.0f, 3);
        if (every(0.09f)) art::CelestialSeep(fx, at, broken * (0.25f + 0.6f * now / breach), radius, ramp);
    }

    // 2. It breaks out: the ground goes up in pieces, earth and dust with it, and the element pours out of the hole.
    if (crossed(breach)) {
        Earth(fx, at, radius * 0.6f, 34, radius * 8.5f);
        kit::Throw(fx, at, 12, kit::Matter::Clod, VfxRamp::BoarMud, {radius * 0.16f, radius * 4.4f, radius * 7.0f, 0.0f, kTau, radius * 0.5f, 1.7f, true});
        kit::Front(fx, at, radius * 3.0f, VfxRamp::Dust, {0.8f, 0.0f, 0.85f, 0.0f, 0.75f, 1}, 0.0f, 0.0f, 0.5f);
        Plume(fx, at, radius * 1.6f, 10);
        art::CelestialBirth(fx, at, radius, ramp);
        fx.Shake(0.75f);
        fx.Sound("quake/dive_crash", at, 5, 1.0f);
        fx.Sound(sfx.breach, at, 5, sfx.level);
    }

    // 3. Climbing out: soil pours off the body, the pit crumbles, its element wraps round it.
    if (now >= breach && now < up) {
        const float q = (now - breach) / std::max(0.05f, up - breach);
        if (every(0.07f)) {
            SoilFall(fx, Sub(at, Vector2{0.0f, radius * (0.4f + 1.6f * q)}), radius * 0.5f, 4);
            Pebbles(fx, at, broken * 0.8f, 2);
        }
        if (every(0.12f)) {
            bossvfx::Dust(fx, Add(at, Vector2{(fx.RandomUnit() - 0.5f) * radius * 1.6f, radius * 0.1f}), radius * 0.3f, 2);
            Element(fx, Sub(at, Vector2{0.0f, radius * 1.5f * q}), radius * 0.8f, b, 3);
        }
        if (every(0.2f)) fx.Shake(0.3f);
        if (every(0.3f)) fx.Sound("quake/rubble", at, 3, 0.6f, 0.2f);
    }

    // 4. Out: the last soil drops off, its element flares once round it, the dust settles.
    if (crossed(up)) {
        SoilFall(fx, Sub(at, Vector2{0.0f, radius * 1.2f}), radius * 0.6f, 8);
        Element(fx, Sub(at, Vector2{0.0f, radius * 1.2f}), radius, b, 16);
        bossvfx::DustSettle(fx, at, radius * 1.6f, 10);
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
    fx.Sound(Sfx(b).fade, at, 3, 0.9f);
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
    fx.Sound(Sfx(b).fade, at, 4, 1.0f);
}

void Shatter(EffectsSystem& fx, Vector2 at, float radius, Biome b, bool big) {
    // The crystal body bursts from its chest (its own shards fly and fade), its element floods out.
    const Vector2 mid = Sub(at, Vector2{0.0f, radius * 1.2f});
    art::CelestialFlare(fx, mid, radius * (big ? 2.0f : 1.7f), Ramp(b), big ? 34 : 20);
    Shards(fx, mid, b, big ? 40 : 22, radius * 6.0f, 0.0f, kTau, big ? 20.0f : 13.0f, radius);
    if (b != Biome::AzureCoast) kit::Trace(fx, at, radius * 1.1f, Ramp(b), 3.2f);
    if (big) Earth(fx, at, radius * 0.5f, 12, radius * 4.0f);
    fx.Shake(big ? 0.5f : 0.3f);
    fx.Sound(big ? Sfx(b).breach : Sfx(b).burst, at, 5, Sfx(b).level);
    if (big) fx.Sound(Sfx(b).smash, at, 5, 0.9f * Sfx(b).level);  // the weight of the body coming down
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
    fx.Sound(Sfx(b).ward, at, 4, 0.9f * Sfx(b).level);
}

void Blink(EffectsSystem& fx, Vector2 at, float radius, Biome b) {
    art::VoidStep(fx, Sub(at, Vector2{0.0f, radius * 0.6f}), radius * 1.3f, Ramp(b));
    fx.Sound(Sfx(b).blink, at, 4, 0.9f * Sfx(b).level, 0.05f);
}

}  // namespace elymon::celestialvfx
