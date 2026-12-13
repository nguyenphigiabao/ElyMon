#include "systems/BeastVfx.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "core/MathUtils.h"
#include "systems/EffectsSystem.h"
#include "systems/MythicVfx.h"

// Base Pet Expansion (2026-12-06): one presentation layer for the 24 new Base Pets. Each effect is
// built from a body-part shape (claw marks, jaw arcs, horn thrust, stomp ring, roar waves...) plus an
// element layer (embers, frost chips, spray, rock, sparks, venom). Everything is visual only and uses
// the effects' own RNG; gameplay hit tests live in SkillSystem / CombatSystem.
namespace elymon::vfx {

using namespace math;

namespace {

struct Pal {
    Color main, light, dark;
};

Pal PalOf(Element e) {
    switch (e) {
        case Element::Fire: return {{255, 122, 48, 255}, {255, 226, 110, 255}, {170, 42, 22, 255}};
        case Element::Ice: return {{140, 222, 255, 255}, {240, 252, 255, 255}, {52, 120, 196, 255}};
        case Element::Glacial: return {{150, 220, 255, 255}, {236, 255, 255, 255}, {34, 68, 126, 255}};
        case Element::Thunder: return {{255, 200, 80, 255}, {255, 250, 225, 255}, {110, 66, 10, 255}};  // gold (owner 2026-12-11)
        case Element::Tidal: return {{60, 170, 240, 255}, {226, 252, 255, 255}, {18, 52, 120, 255}};
        case Element::Quake: return {{206, 150, 76, 255}, {255, 224, 150, 255}, {70, 48, 28, 255}};  // stone, seismic amber
        case Element::Venom: return {{132, 214, 64, 255}, {214, 255, 140, 255}, {70, 26, 110, 255}};  // acid toxin, venom violet
        case Element::Water: return {{72, 160, 250, 255}, {176, 244, 252, 255}, {22, 76, 160, 255}};
        case Element::Earth: return {{186, 140, 84, 255}, {246, 206, 128, 255}, {96, 72, 40, 255}};
        case Element::Lightning: return {{255, 218, 70, 255}, {255, 255, 236, 255}, {64, 132, 230, 255}};
        case Element::Poison: return {{170, 100, 228, 255}, {190, 242, 96, 255}, {84, 34, 128, 255}};
        default: return {{235, 235, 235, 255}, {255, 255, 255, 255}, {120, 120, 120, 255}};
    }
}

float Rnd(EffectsSystem& fx, float lo, float hi) { return lo + (hi - lo) * fx.RandomUnit(); }

bool Is(const std::string& fx, std::initializer_list<const char*> names) {
    for (const char* n : names) {
        if (fx == n) return true;
    }
    return false;
}

void Glow(EffectsSystem& fx, Vector2 at, float size, Color c, float life, float alpha = 0.7f) {
    VfxSpec s;
    s.sprite = VfxSprite::SoftGlow;
    s.blend = VfxBlend::Additive;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = s.color2 = c;
    s.alpha0 = alpha;
    s.alpha1 = alpha * 0.5f;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = 1.4f;
    s.speedMin = s.speedMax = 0.0f;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, 1);
}

void Wave(EffectsSystem& fx, Vector2 at, float r0, float r1, float thickness, Color c, float life, float alpha = 0.85f,
          VfxLayer layer = VfxLayer::Under) {
    VfxShockwave w;
    w.position = at;
    w.radiusStart = r0;
    w.radiusEnd = r1;
    w.thickness = thickness;
    w.color = c;
    w.alpha = alpha;
    w.layer = layer;
    w.life = w.maxLife = life;
    fx.Shockwave(w);
}

void GroundDecal(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float rotation, Color c, float life, float alpha = 0.8f) {
    VfxDecal d;
    d.sprite = sprite;
    d.position = at;
    d.size = size;
    d.rotation = rotation;
    d.color = c;
    d.alpha = alpha;
    d.life = d.maxLife = life;
    fx.Decal(d);
}

// A slash streak (claw, talon, swipe): light core over a darker element rim, no ink (energy group).
void Slash(EffectsSystem& fx, Vector2 a, Vector2 b, const Pal& p, float width, float life) {
    fx.Bolt(a, b, p.dark, width * 1.7f, life);
    fx.Bolt(a, b, p.light, width, life * 0.85f);
}

// Element layer: the matter the hit throws off.
void ElementBits(EffectsSystem& fx, Element e, Vector2 at, int count, float spread, float speed, float dir = 0.0f,
                 float arc = kTau) {
    VfxSpec s;
    s.direction = dir;
    s.spread = arc;
    s.spawnRadius = spread;
    s.speedMin = speed * 0.4f;
    s.speedMax = speed;
    s.lifeMin = 0.25f;
    s.lifeMax = 0.55f;
    s.sizeEnd = 0.3f;
    switch (e) {
        case Element::Fire:
            s.sprite = VfxSprite::Flame1;
            s.frames = 3;
            s.frameRate = 14.0f;
            s.sizeMin = 5.0f;
            s.sizeMax = 10.0f;
            s.gravity = -120.0f;
            s.alignToVelocity = true;
            break;
        case Element::Ice: {
            s.sprite = VfxSprite::IceShard;
            s.sizeMin = 3.0f;
            s.sizeMax = 7.0f;
            s.sizeEnd = 0.6f;
            s.gravity = 220.0f;
            s.spinMin = -8.0f;
            s.spinMax = 8.0f;
            VfxSpec snow = s;  // and a puff of snow with every ice burst
            snow.sprite = VfxSprite::IceSnow;
            snow.sizeMin = 2.0f;
            snow.sizeMax = 4.5f;
            snow.gravity = 30.0f;
            snow.speedMax = speed * 0.6f;
            snow.lifeMin = 0.5f;
            snow.lifeMax = 0.9f;
            fx.Emit(snow, at, count);
            break;
        }
        case Element::Water:
            s.sprite = VfxSprite::Droplet;
            s.color0 = s.color1 = s.color2 = Color{176, 236, 255, 255};
            s.sizeMin = 2.5f;
            s.sizeMax = 5.0f;
            s.gravity = 320.0f;
            s.alignToVelocity = true;
            break;
        case Element::Earth:
            s.sprite = VfxSprite::Debris;
            s.color0 = s.color1 = s.color2 = Color{150, 120, 84, 255};
            s.sizeMin = 2.5f;
            s.sizeMax = 5.5f;
            s.gravity = 400.0f;
            s.spinMin = -9.0f;
            s.spinMax = 9.0f;
            break;
        case Element::Lightning:
            s.sprite = VfxSprite::ElectricArc;
            s.blend = VfxBlend::Additive;
            s.sizeMin = 4.0f;
            s.sizeMax = 8.0f;
            s.spinMin = -8.0f;
            s.spinMax = 8.0f;
            s.lifeMin = 0.12f;
            s.lifeMax = 0.28f;
            break;
        case Element::Poison:
            s.sprite = VfxSprite::Droplet;
            s.color0 = s.color1 = s.color2 = Color{190, 242, 96, 255};
            s.sizeMin = 2.5f;
            s.sizeMax = 4.5f;
            s.gravity = 280.0f;
            s.alignToVelocity = true;
            break;
        default:
            s.sprite = VfxSprite::Spark;
            break;
    }
    fx.Emit(s, at, count);
}

Color DustTint(Element e) {
    switch (e) {
        case Element::Fire: return Color{120, 106, 100, 255};
        case Element::Ice: return Color{236, 246, 255, 255};
        case Element::Water: return Color{220, 240, 250, 255};
        case Element::Lightning: return Color{206, 214, 232, 255};
        case Element::Poison: return Color{206, 192, 224, 255};
        default: return Color{196, 170, 128, 255};
    }
}

void Dust(EffectsSystem& fx, Vector2 at, float radius, int count, Color tint = Color{214, 196, 160, 255}) {
    VfxSpec s;
    s.sprite = VfxSprite::Dust;
    s.layer = VfxLayer::Under;
    s.color0 = s.color1 = s.color2 = tint;
    s.alpha0 = 0.75f;
    s.alpha1 = 0.45f;
    s.alpha2 = 0.0f;
    s.sizeMin = radius * 0.18f;
    s.sizeMax = radius * 0.32f;
    s.sizeEnd = 1.8f;
    s.spawnRadius = radius * 0.25f;
    s.speedMin = radius * 0.6f;
    s.speedMax = radius * 1.6f;
    s.drag = 4.0f;
    s.lifeMin = 0.45f;
    s.lifeMax = 0.8f;
    fx.Emit(s, at, count);
}

const char* ElementHitSound(Element e) {
    switch (e) {
        case Element::Fire: return "fire/flame_shot_hit";
        case Element::Ice: return "ice/shard_hit";
        case Element::Water: return "water/splash";
        case Element::Earth: return "earth/pebble_hit";
        case Element::Lightning: return "lightning/claw";
        case Element::Poison: return "poison/venom_hit";
        default: return "beast/impact_light";
    }
}

const char* ElementBigSound(Element e) {
    switch (e) {
        case Element::Fire: return "fire/fireball_explode";
        case Element::Ice: return "ice/shard_hit";
        case Element::Water: return "water/splash";
        case Element::Earth: return "earth/slam";
        case Element::Lightning: return "lightning/zap";
        case Element::Poison: return "poison/poison_orb_burst";
        default: return "beast/impact_heavy";
    }
}

// Body sound of an fx (BeastAudio.cpp).
const char* BodySound(const std::string& fx) {
    if (Is(fx, {"claw", "talon", "maul"})) return fx == "maul" ? "beast/maul" : "beast/claw";
    if (Is(fx, {"bite", "frenzy", "skull"})) return "beast/bite";
    if (Is(fx, {"gore", "charge"})) return "beast/gore";
    if (Is(fx, {"stomp", "quake", "trunk"})) return "beast/stomp";
    if (fx == "tail") return "beast/tail";
    if (fx == "pincer") return "beast/pincer";
    if (fx == "sting") return "beast/sting";
    if (fx == "roar") return "beast/roar";
    if (fx == "howl" || fx == "storm") return "beast/howl";
    if (fx == "trumpet") return "beast/trumpet";
    if (fx == "screech" || fx == "dive" || fx == "wing" || fx == "feather") return "beast/screech";
    if (fx == "croak" || fx == "tongue") return "beast/croak";
    if (fx == "hiss") return "beast/hiss";
    if (fx == "ink") return "beast/ink";
    if (fx == "web") return "beast/web";
    if (fx == "spit") return "beast/spit";
    if (fx == "shock") return "beast/shock";
    if (fx == "shell") return "beast/shell";
    if (fx == "burrow") return "beast/dig";
    if (fx == "tentacle") return "beast/tentacle";
    if (fx == "pounce") return "beast/leap";
    if (fx == "aurora") return "beast/aurora";
    return "beast/whoosh";
}

// Silk threads flung outward (tarantula): pale streaks, alpha blended, slow to fade.
void SilkThreads(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec s;
    s.sprite = VfxSprite::Spark;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = s.color2 = Color{246, 246, 250, 255};
    s.alpha0 = 0.95f;
    s.alpha1 = 0.7f;
    s.alpha2 = 0.0f;
    s.alignToVelocity = true;
    s.randomAngle = false;
    s.stretch = 0.05f;
    s.sizeMin = 2.0f;
    s.sizeMax = 3.0f;
    s.speedMin = radius * 2.2f;
    s.speedMax = radius * 3.0f;
    s.drag = 4.0f;
    s.lifeMin = 0.35f;
    s.lifeMax = 0.5f;
    s.essential = true;
    fx.Emit(s, at, count);
}

}  // namespace

// -------------------------------------------------------------------------------------------------
// Personal hit marks (2026-12-07 review 2): one look per Base Pet, no shared spark burst.
// -------------------------------------------------------------------------------------------------

namespace {
std::string g_signature;
bool g_ultimate = false;  // the skill playing is the pet's R

// One still mark (claw rake, bite, rosette...) at a fixed rotation: pops in, holds, fades.
void Mark(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float angle, Color c, float life,
          VfxLayer layer = VfxLayer::Over, float sizeEnd = 1.12f, VfxBlend blend = VfxBlend::Alpha, float alpha = 1.0f) {
    VfxSpec s;
    s.sprite = sprite;
    s.blend = blend;
    s.layer = layer;
    s.color0 = s.color1 = s.color2 = c;
    s.alpha0 = alpha;
    s.alpha1 = alpha * 0.9f;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = sizeEnd;
    s.popIn = 0.22f;
    s.speedMin = s.speedMax = 1.5f;  // creeping velocity = rotation (alignToVelocity), no visible motion
    s.direction = angle;
    s.spread = 0.0f;
    s.drag = 0.0f;
    s.alignToVelocity = true;
    s.randomAngle = false;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, 1);
}

// A handful of loose bits (feathers, drool, clods, beads) thrown from the hit.
void Fling(EffectsSystem& fx, VfxSprite sprite, Vector2 at, Color c, int count, float sizeLo, float sizeHi, float speedLo,
           float speedHi, float dir, float arc, float gravity, float lifeLo, float lifeHi, VfxLayer layer = VfxLayer::Over,
           bool align = false, float spin = 0.0f) {
    VfxSpec s;
    s.sprite = sprite;
    s.layer = layer;
    s.color0 = s.color1 = s.color2 = c;
    s.alpha1 = 0.9f;
    s.sizeMin = sizeLo;
    s.sizeMax = sizeHi;
    s.sizeEnd = 0.7f;
    s.speedMin = speedLo;
    s.speedMax = speedHi;
    s.direction = dir;
    s.spread = arc;
    s.gravity = gravity;
    s.drag = 2.5f;
    s.lifeMin = lifeLo;
    s.lifeMax = lifeHi;
    s.alignToVelocity = align;
    s.spinMin = -spin;
    s.spinMax = spin;
    fx.Emit(s, at, count);
}
}  // namespace

BeastSignature::BeastSignature(const std::string& petId, bool ultimate) : previous_(g_signature), previousUltimate_(g_ultimate) {
    g_signature = petId;
    g_ultimate = ultimate;
}
BeastSignature::~BeastSignature() {
    g_signature = previous_;
    g_ultimate = previousUltimate_;
}
const std::string& CurrentBeastSignature() { return g_signature; }
bool CurrentBeastUltimate() { return g_ultimate; }

bool BeastSignatureHit(EffectsSystem& fx, Element e, Vector2 at, float angle, float size, float power) {
    if (IsMythicPet(CurrentBeastSignature())) { MythicSignatureHit(fx, CurrentBeastSignature(), at, angle, size, power); return true; }
    const std::string& id = g_signature;
    if (id.empty()) return false;
    const float k = power;
    const float s = size * k * 1.5f;
    const Vector2 dir = FromAngle(angle);
    const Vector2 side{-dir.y, dir.x};
    using S = VfxSprite;
    if (id == "african_wild_dog") {
        // Pack hunter: ember fang marks, and the scorched paw prints of the pack closing in round the prey.
        Mark(fx, S::BiteMarks, at, s * 0.7f, angle + kPi * 0.5f, Color{255, 150, 64, 255}, 0.34f);
        for (float sign : {-1.0f, 1.0f}) {
            const float a = angle + kPi + sign * 0.95f;
            GroundDecal(fx, S::PawPrint, Add(at, Scale(FromAngle(a), s * 0.95f)), s * 0.26f, a + kPi * 0.5f, Color{70, 34, 22, 255}, 1.8f, 0.6f);
        }
        Fling(fx, S::Flame1, at, WHITE, 4, 4.0f, 7.0f, 60.0f, 130.0f, angle, 1.4f, -120.0f, 0.25f, 0.45f, VfxLayer::Over, true);
    } else if (id == "bengal_tiger") {
        // Burning stripes: a rake of flame with the tiger's dark stripes seared into the ground under it.
        GroundDecal(fx, S::ClawMarks, at, s * 0.62f, angle + 0.6f, Color{60, 24, 14, 255}, 2.0f, 0.6f);
        Mark(fx, S::ClawMarks, at, s * 0.62f, angle + 0.6f, Color{255, 132, 44, 255}, 0.3f);
        Mark(fx, S::ClawMarks, at, s * 0.45f, angle + 0.6f, Color{255, 230, 140, 255}, 0.2f, VfxLayer::Over, 1.05f, VfxBlend::Additive, 0.7f);
        Fling(fx, S::Flame1, at, WHITE, 5, 5.0f, 9.0f, 50.0f, 120.0f, angle - kPi * 0.5f, 2.4f, -140.0f, 0.3f, 0.5f, VfxLayer::Over, true);
    } else if (id == "lion") {
        // Solar mane: a ring of curling flame locks flares round the blow like a lion's mane.
        Mark(fx, S::ManeFlare, at, s * 0.62f, angle, WHITE, 0.38f, VfxLayer::Over, 1.35f);
        Fling(fx, S::Star4, at, Color{255, 220, 110, 255}, 4, 3.0f, 5.0f, 20.0f, 60.0f, -kPi * 0.5f, 2.0f, -60.0f, 0.4f, 0.7f);
    } else if (id == "fire_salamander") {
        // Molten skin: drops of magma splash off and smoke where they land.
        GroundDecal(fx, S::Scorch, at, s * 0.45f, Rnd(fx, 0.0f, kTau), Color{80, 30, 18, 255}, 1.8f, 0.55f);
        Fling(fx, S::Droplet, at, Color{255, 128, 40, 255}, 6, 3.0f, 6.0f, 80.0f, 170.0f, angle, 2.2f, 260.0f, 0.3f, 0.5f, VfxLayer::Over, true);
        Fling(fx, S::Smoke, at, Color{90, 80, 76, 255}, 3, 7.0f, 11.0f, 10.0f, 30.0f, -kPi * 0.5f, 1.0f, -50.0f, 0.5f, 0.8f);
    } else if (id == "arctic_fox") {
        // Frost nip: white fang marks and a puff of powder snow.
        Mark(fx, S::BiteMarks, at, s * 0.62f, angle + kPi * 0.5f, Color{214, 244, 255, 255}, 0.32f);
        GroundDecal(fx, S::IceFrost, at, s * 0.55f, Rnd(fx, 0.0f, kTau), Color{200, 236, 255, 255}, 1.6f, 0.55f);
        Fling(fx, S::IceSnow, at, WHITE, 7, 3.0f, 6.0f, 30.0f, 90.0f, angle, 2.4f, 40.0f, 0.4f, 0.7f);
    } else if (id == "polar_bear") {
        // A huge frosted paw print stamped in the snow, ice chunks knocked loose.
        GroundDecal(fx, S::PawPrint, at, s * 0.6f, angle + kPi * 0.5f, Color{120, 186, 232, 255}, 2.2f, 0.7f);
        Mark(fx, S::PawPrint, at, s * 0.55f, angle + kPi * 0.5f, Color{70, 140, 210, 255}, 0.36f, VfxLayer::Over, 1.08f, VfxBlend::Alpha, 0.9f);
        Fling(fx, S::IceCluster1, at, WHITE, 4, 4.0f, 8.0f, 90.0f, 180.0f, angle, 2.0f, 320.0f, 0.35f, 0.6f, VfxLayer::Over, false, 6.0f);
        Dust(fx, at, s * 0.9f, 4, Color{232, 244, 255, 255});
    } else if (id == "snow_leopard") {
        // Silent claws: three thin frost-blue gashes and a few snow twinkles.
        Mark(fx, S::ClawMarks, at, s * 0.55f, angle + 0.4f, Color{160, 222, 255, 255}, 0.26f);
        Fling(fx, S::Star4, at, Color{230, 248, 255, 255}, 4, 2.5f, 4.5f, 15.0f, 45.0f, angle, kTau, 0.0f, 0.35f, 0.6f);
        Fling(fx, S::IceShard, at, WHITE, 3, 3.0f, 5.0f, 70.0f, 140.0f, angle, 1.2f, 200.0f, 0.25f, 0.45f, VfxLayer::Over, false, 6.0f);
    } else if (id == "reindeer") {
        // Northern light: an aurora ribbon swept across the target, frost hoof prints under it.
        Mark(fx, S::Aurora, at, s * 0.42f, angle + kPi * 0.5f, WHITE, 0.45f, VfxLayer::Over, 1.25f, VfxBlend::Alpha, 0.85f);
        for (float sign : {-1.0f, 1.0f}) {
            GroundDecal(fx, S::HoofPrint, Add(at, Scale(side, sign * s * 0.3f)), s * 0.22f, angle + kPi * 0.5f, Color{150, 206, 236, 255}, 1.8f, 0.6f);
        }
    } else if (id == "sea_turtle") {
        // Ancient shell: a patch of shell plates flashes over the blow, a ripple runs out.
        Mark(fx, S::HexShell, at, s * 0.48f, angle, WHITE, 0.4f, VfxLayer::Over, 1.1f, VfxBlend::Alpha, 0.9f);
        GroundDecal(fx, S::Splash, at, s * 0.5f, Rnd(fx, 0.0f, kTau), Color{120, 190, 240, 255}, 0.9f, 0.5f);
        Fling(fx, S::Droplet, at, Color{176, 244, 252, 255}, 4, 2.5f, 5.0f, 60.0f, 130.0f, angle, 2.6f, 220.0f, 0.3f, 0.5f, VfxLayer::Over, true);
    } else if (id == "crocodile") {
        // Death grip: a long row of jaw marks and a splash of muddy river water.
        Mark(fx, S::BiteMarks, at, s * 0.78f, angle + kPi * 0.5f, Color{150, 196, 110, 255}, 0.36f);
        Fling(fx, S::WaterSplash, at, Color{150, 170, 120, 255}, 2, 8.0f, 12.0f, 20.0f, 50.0f, angle, 2.0f, 0.0f, 0.3f, 0.45f);
        Fling(fx, S::Droplet, at, Color{140, 160, 110, 255}, 5, 2.5f, 5.0f, 70.0f, 150.0f, angle, 2.4f, 240.0f, 0.3f, 0.5f, VfxLayer::Over, true);
    } else if (id == "octopus") {
        // Suckers: rings of sucker marks round the target and a blot of ink.
        GroundDecal(fx, S::Splash, at, s * 0.42f, Rnd(fx, 0.0f, kTau), Color{40, 44, 86, 255}, 1.5f, 0.6f);
        for (int i = 0; i < 4; ++i) {
            const float a = angle + kPi * 0.5f + static_cast<float>(i) * kTau / 4.0f + 0.3f;
            Mark(fx, S::Sucker, Add(at, Scale(FromAngle(a), s * 0.32f)), s * 0.13f, a, Color{240, 150, 206, 255}, 0.4f);
        }
    } else if (id == "blue_crab") {
        // Two claws snapping shut on the target from both sides; a few bubbles.
        Mark(fx, S::Pincer, Add(at, Scale(side, s * 0.32f)), s * 0.34f, angle - 0.5f, WHITE, 0.26f, VfxLayer::Over, 0.95f);
        Mark(fx, S::Pincer, Add(at, Scale(side, -s * 0.32f)), s * 0.34f, angle + 0.5f, WHITE, 0.26f, VfxLayer::Over, 0.95f);
        Fling(fx, S::Bubble1, at, Color{190, 232, 255, 255}, 4, 2.5f, 5.0f, 15.0f, 45.0f, -kPi * 0.5f, 2.0f, -60.0f, 0.4f, 0.7f);
    } else if (id == "boar") {
        // Tusks: two ivory crescents rip upward through the target, mud splatters.
        Mark(fx, S::Tusk, Add(at, Scale(side, s * 0.16f)), s * 0.3f, angle - 0.35f, WHITE, 0.3f, VfxLayer::Over, 1.0f);
        Mark(fx, S::Tusk, Add(at, Scale(side, -s * 0.16f)), s * 0.3f, angle + 0.35f, WHITE, 0.3f, VfxLayer::Over, 1.0f);
        GroundDecal(fx, S::Splash, at, s * 0.4f, Rnd(fx, 0.0f, kTau), Color{96, 70, 44, 255}, 1.6f, 0.6f);
        Dust(fx, at, s * 0.8f, 4, Color{170, 140, 100, 255});
    } else if (id == "rhinoceros") {
        // Bedrock horn: a stone horn bursts up under the target, cracks run out along the charge.
        Mark(fx, S::EarthPillar, Add(at, Vector2{0.0f, s * 0.25f}), s * 0.6f, 0.0f, WHITE, 0.42f, VfxLayer::Over, 0.9f);
        GroundDecal(fx, S::EarthCracks, at, s * 0.55f, angle, WHITE, 1.6f, 0.7f);
        Fling(fx, S::Debris, at, Color{150, 120, 84, 255}, 4, 3.0f, 6.0f, 90.0f, 170.0f, angle, 2.0f, 320.0f, 0.3f, 0.55f, VfxLayer::Over, false, 8.0f);
    } else if (id == "elephant") {
        // Titan step: a broad round footprint pressed into the earth, a ring of dust and leaves.
        GroundDecal(fx, S::RoundPrint, at, s * 0.55f, angle + kPi * 0.5f, Color{96, 74, 48, 255}, 2.4f, 0.65f);
        Mark(fx, S::RoundPrint, at, s * 0.5f, angle + kPi * 0.5f, Color{92, 64, 40, 255}, 0.38f, VfxLayer::Over, 1.1f, VfxBlend::Alpha, 0.9f);
        Dust(fx, at, s * 1.1f, 6, Color{196, 172, 128, 255});
        Fling(fx, S::Leaf, at, WHITE, 3, 4.0f, 6.0f, 50.0f, 110.0f, angle, kTau, 60.0f, 0.5f, 0.8f, VfxLayer::Over, false, 5.0f);
        Fling(fx, S::EarthRock, at, WHITE, 3, 4.0f, 7.0f, 80.0f, 150.0f, angle, 2.4f, 300.0f, 0.3f, 0.55f, VfxLayer::Over, false, 7.0f);
    } else if (id == "armadillo") {
        // Digger: earthy claw scrapes and clods of dirt thrown over the target.
        Mark(fx, S::ClawMarks, at, s * 0.45f, angle + 0.5f, Color{206, 166, 108, 255}, 0.26f);
        Fling(fx, S::Debris, at, Color{132, 100, 64, 255}, 7, 3.0f, 6.0f, 90.0f, 200.0f, angle, 1.4f, 340.0f, 0.3f, 0.6f, VfxLayer::Over, false, 8.0f);
        Dust(fx, at, s * 0.7f, 4, Color{180, 150, 108, 255});
    } else if (id == "jaguar") {
        // Rosettes: the jaguar's spots flash in electric blue where the claws land, gold rake on top.
        for (int i = 0; i < 3; ++i) {
            const float a = angle + kPi * 0.5f + static_cast<float>(i) * kTau / 3.0f + Rnd(fx, -0.3f, 0.3f);
            Mark(fx, S::Rosette, Add(at, Scale(FromAngle(a), s * 0.3f)), s * 0.13f, Rnd(fx, 0.0f, kTau), Color{60, 150, 240, 255}, 0.42f,
                 VfxLayer::Over, 1.15f, VfxBlend::Alpha, 0.9f);
        }
        Mark(fx, S::ClawMarks, at, s * 0.5f, angle + 0.45f, Color{255, 214, 96, 255}, 0.24f);
        ElementBits(fx, e, at, 3, s * 0.2f, 90.0f, angle, 2.0f);
    } else if (id == "golden_eagle") {
        // Storm plumage: golden feathers knocked loose, crackling as they drift down.
        Fling(fx, S::StormFeather, at, WHITE, 3, 6.0f, 9.0f, 40.0f, 100.0f, angle, 2.2f, 40.0f, 0.6f, 0.9f, VfxLayer::Over, false, 4.0f);
        ElementBits(fx, e, at, 3, s * 0.2f, 90.0f, angle, 2.0f);
    } else if (id == "electric_eel") {
        // Plasma: a crackling ball pops on the target and arcs crawl out.
        Mark(fx, S::Plasma, at, s * 0.3f, Rnd(fx, 0.0f, kTau), WHITE, 0.2f, VfxLayer::Over, 1.5f, VfxBlend::Additive, 0.9f);
        ElementBits(fx, e, at, 5, s * 0.25f, 110.0f, angle, kTau);
    } else if (id == "peregrine_falcon") {
        // Stoop: two talon hooks and a wind gust blowing on through the target.
        Mark(fx, S::ClawMarks, at, s * 0.48f, angle + 0.35f, Color{232, 242, 255, 255}, 0.22f);
        Fling(fx, S::IceWind, Sub(at, Scale(dir, s * 0.3f)), Color{226, 238, 255, 255}, 2, 10.0f, 14.0f, 260.0f, 320.0f, angle, 0.25f, 0.0f, 0.22f, 0.3f,
              VfxLayer::Over, true);
        Fling(fx, S::StormFeather, at, WHITE, 1, 5.0f, 7.0f, 30.0f, 70.0f, angle, 1.6f, 30.0f, 0.6f, 0.8f, VfxLayer::Over, false, 4.0f);
    } else if (id == "scorpion") {
        // Sting: the hooked stinger stabs in and leaves a violet bead of venom on the sand.
        Mark(fx, S::Stinger, Sub(at, Scale(dir, s * 0.35f)), s * 0.34f, angle, WHITE, 0.28f, VfxLayer::Over, 1.0f);
        GroundDecal(fx, S::Splash, at, s * 0.3f, Rnd(fx, 0.0f, kTau), Color{150, 80, 210, 255}, 1.6f, 0.6f);
        Dust(fx, at, s * 0.6f, 3, Color{226, 200, 150, 255});
    } else if (id == "tarantula") {
        // Silk: strands thrown over the target with lime venom beads.
        SilkThreads(fx, at, s * 0.9f, 6);
        Fling(fx, S::Bubble1, at, Color{190, 242, 96, 255}, 4, 2.5f, 4.0f, 30.0f, 70.0f, angle, kTau, 80.0f, 0.4f, 0.6f);
    } else if (id == "poison_dart_frog") {
        // Toxin: an azure spotted splat and drops sprayed off it.
        Mark(fx, S::FrogSplat, at, s * 0.32f, Rnd(fx, 0.0f, kTau), WHITE, 0.45f, VfxLayer::Under, 1.05f);
        Fling(fx, S::FrogDrop, at, WHITE, 4, 3.0f, 5.0f, 80.0f, 150.0f, angle, 2.4f, 200.0f, 0.3f, 0.5f, VfxLayer::Over, true);
    } else if (id == "komodo_dragon") {
        // Septic bite: sickly yellow-green jaw marks, drool dripping, a faint rot mist.
        Mark(fx, S::BiteMarks, at, s * 0.7f, angle + kPi * 0.5f, Color{206, 214, 96, 255}, 0.36f);
        Fling(fx, S::Droplet, at, Color{196, 214, 90, 255}, 6, 2.5f, 5.0f, 30.0f, 80.0f, kPi * 0.5f, 1.4f, 340.0f, 0.4f, 0.7f, VfxLayer::Over, true);
        Fling(fx, S::Mist, at, Color{150, 170, 70, 255}, 2, 10.0f, 16.0f, 8.0f, 20.0f, 0.0f, kTau, -20.0f, 0.6f, 0.9f, VfxLayer::Under);
    } else {
        return false;
    }
    return true;
}

bool BeastHeavy(const std::string& fx) {
    return Is(fx, {"gore", "maul", "stomp", "trunk", "quake", "charge", "tail", "shell"});
}

namespace {
void Forks(EffectsSystem& fx, Vector2 at, int count, float reach, float width, float life, float rot);
void ToxinSmoke(EffectsSystem& fx, Vector2 at, float size, int count);
}  // namespace

// -------------------------------------------------------------------------------------------------
// Skill shapes with character (owner review 2026-12-08): no more flat rings, concentric sound waves or
// arcs of streaks. Every Base Pet's cones, pulses, novas, buffs and landings are built from its own
// body (spirit face, claw rakes, prints, shell plates, tentacles...) and solid bits of its element.
// -------------------------------------------------------------------------------------------------

namespace {
using S = VfxSprite;

// One sprite that travels (a spirit face, a thrown claw, a wave crest): velocity, drag, pop-in, fade.
// align = false keeps the sprite upright (faces), true turns it along the motion.
void Travel(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float dir, float speed, float drag, Color c,
            float life, VfxLayer layer, bool align, VfxBlend blend = VfxBlend::Alpha, float alpha = 1.0f,
            float sizeEnd = 1.2f, float popIn = 0.18f) {
    VfxSpec s;
    s.sprite = sprite;
    s.blend = blend;
    s.layer = layer;
    s.color0 = s.color1 = s.color2 = c;
    s.alpha0 = alpha;
    s.alpha1 = alpha * 0.85f;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = sizeEnd;
    s.popIn = popIn;
    s.speedMin = s.speedMax = std::max(1.5f, speed);
    s.direction = dir;
    s.spread = 0.0f;
    s.drag = drag;
    s.alignToVelocity = align;
    s.randomAngle = false;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, 1);
}

// Flame tongues (they point along their motion and curl upward as they rise).
void FlameTongues(EffectsSystem& fx, Vector2 at, int count, float spawn, float sizeLo, float sizeHi, float dir, float arc,
                  float speedLo, float speedHi, float lifeLo = 0.35f, float lifeHi = 0.6f, float gravity = -170.0f,
                  float drag = 2.5f) {
    VfxSpec s;
    s.sprite = S::Flame1;
    s.frames = 3;
    s.frameRate = 14.0f;
    s.layer = VfxLayer::Over;
    s.alignToVelocity = true;
    s.sizeMin = sizeLo;
    s.sizeMax = sizeHi;
    s.sizeEnd = 0.35f;
    s.spawnRadius = spawn;
    s.direction = dir;
    s.spread = arc;
    s.speedMin = speedLo;
    s.speedMax = speedHi;
    s.gravity = gravity;
    s.drag = drag;
    s.lifeMin = lifeLo;
    s.lifeMax = lifeHi;
    s.essential = true;
    fx.Emit(s, at, count);
}

// Hot embers drifting up.
void Embers(EffectsSystem& fx, Vector2 at, float spawn, int count, Color c = Color{255, 170, 70, 255}) {
    VfxSpec s;
    s.sprite = S::SoftGlow;
    s.blend = VfxBlend::Additive;
    s.color0 = Color{255, 236, 170, 255};
    s.color1 = c;
    s.color2 = Color{200, 60, 20, 255};
    s.alpha0 = 0.95f;
    s.alpha1 = 0.7f;
    s.alpha2 = 0.0f;
    s.sizeMin = 2.0f;
    s.sizeMax = 4.0f;
    s.sizeEnd = 0.5f;
    s.spawnRadius = spawn;
    s.speedMin = 10.0f;
    s.speedMax = 50.0f;
    s.gravity = -110.0f;
    s.drag = 1.0f;
    s.lifeMin = 0.6f;
    s.lifeMax = 1.1f;
    fx.Emit(s, at, count);
}

// Element matter bursting up at one spot (an ice spike cluster, a rock pillar, a splash...).
void Burst(EffectsSystem& fx, Element e, Vector2 at, float size, float life = 0.6f) {
    switch (e) {
        case Element::Fire:
            FlameTongues(fx, at, 3, size * 0.25f, size * 0.55f, size * 0.85f, -kPi * 0.5f, 0.9f, 40.0f, 110.0f, life * 0.6f, life);
            break;
        case Element::Ice: {
            VfxSpec s;
            s.sprite = S::IceCluster1;
            s.frames = 3;
            s.layer = VfxLayer::Over;
            s.alpha1 = 0.95f;
            s.sizeMin = size * 0.85f;
            s.sizeMax = size * 1.1f;
            s.sizeEnd = 0.9f;
            s.popIn = 0.3f;
            s.speedMin = s.speedMax = 0.0f;
            s.randomAngle = false;
            s.lifeMin = s.lifeMax = life;
            s.essential = true;
            fx.Emit(s, at, 1);
            break;
        }
        case Element::Water:
            Mark(fx, S::WaterSplash, at, size, Rnd(fx, 0.0f, kTau), WHITE, life * 0.7f, VfxLayer::Over, 1.3f);
            Fling(fx, S::Droplet, at, Color{176, 236, 255, 255}, 3, 2.5f, 4.5f, 60.0f, 140.0f, -kPi * 0.5f, 2.2f, 300.0f, 0.3f, 0.5f,
                  VfxLayer::Over, true);
            break;
        case Element::Earth:
            Mark(fx, S::EarthPillar, Add(at, Vector2{0.0f, size * 0.3f}), size, 0.0f, WHITE, life, VfxLayer::Over, 0.9f);
            Fling(fx, S::Debris, at, Color{150, 120, 84, 255}, 3, 2.5f, 5.0f, 70.0f, 150.0f, -kPi * 0.5f, 2.4f, 380.0f, 0.3f, 0.55f,
                  VfxLayer::Over, false, 8.0f);
            break;
        case Element::Lightning: {
            VfxSpec f;
            f.sprite = S::ElectricFlash;
            f.essential = true;
            f.speedMin = f.speedMax = 0.0f;
            f.sizeMin = f.sizeMax = size * 0.8f;
            f.lifeMin = f.lifeMax = 0.2f;
            f.popIn = 0.12f;
            f.sizeEnd = 1.3f;
            fx.Emit(f, at, 1);
            break;
        }
        case Element::Poison:
            Mark(fx, S::Splash, at, size * 0.8f, Rnd(fx, 0.0f, kTau), WHITE, life, VfxLayer::Under, 1.1f);
            Fling(fx, S::Bubble1, at, WHITE, 2, size * 0.2f, size * 0.32f, 10.0f, 30.0f, -kPi * 0.5f, 1.0f, -50.0f, 0.4f, 0.7f);
            break;
        default:
            break;
    }
}

// A ring of element bursts round a point, staggered in and out so it never reads as a drawn circle.
void Eruption(EffectsSystem& fx, Element e, Vector2 at, float radius, int count, float size) {
    const float rot = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < count; ++i) {
        const float a = rot + static_cast<float>(i) * kTau / static_cast<float>(count) + Rnd(fx, -0.2f, 0.2f);
        const float d = radius * (i % 2 == 0 ? Rnd(fx, 0.78f, 0.95f) : Rnd(fx, 0.5f, 0.68f));
        Burst(fx, e, Add(at, Scale(FromAngle(a), d)), size * Rnd(fx, 0.8f, 1.15f), Rnd(fx, 0.5f, 0.7f));
    }
}

// Cracked ground as a field of smaller splits round the blow (one huge crack sprite reads as thick sticks).
void CrackField(EffectsSystem& fx, Vector2 at, float radius, int count, float life) {
    GroundDecal(fx, S::EarthCracks, at, std::min(radius * 0.45f, 90.0f), Rnd(fx, 0.0f, kTau), WHITE, life, 0.8f);
    const float rot = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < count; ++i) {
        const float a = rot + static_cast<float>(i) * kTau / static_cast<float>(count) + Rnd(fx, -0.3f, 0.3f);
        const Vector2 p = Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.38f, 0.72f)));
        GroundDecal(fx, S::EarthCracks, p, std::min(radius * Rnd(fx, 0.26f, 0.36f), 70.0f), a, WHITE, life * Rnd(fx, 0.8f, 1.0f), 0.7f);
    }
}

// Water left on the ground: a few wet splashes (the ripple ring decal read as a drawn circle).
void WetGround(EffectsSystem& fx, Vector2 at, float radius, int count, float life) {
    for (int i = 0; i < count; ++i) {
        const Vector2 p = Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * std::sqrt(Rnd(fx, 0.0f, 0.7f))));
        GroundDecal(fx, S::Splash, p, radius * Rnd(fx, 0.2f, 0.3f), Rnd(fx, 0.0f, kTau), Color{110, 180, 232, 255}, life, 0.45f);
    }
}

// Ground left behind by the element.
void ElementGround(EffectsSystem& fx, Element e, Vector2 at, float size, float life) {
    switch (e) {
        case Element::Fire: GroundDecal(fx, S::Scorch, at, size, Rnd(fx, 0.0f, kTau), WHITE, life, 0.7f); break;
        case Element::Ice:
            Fling(fx, S::IceSnow, at, WHITE, 5, 3.0f, 5.0f, 20.0f, 60.0f, 0.0f, kTau, 30.0f, 0.5f, 0.8f);
            Fling(fx, S::IceShard, at, WHITE, 3, 3.0f, 5.0f, 60.0f, 120.0f, -kPi * 0.5f, 2.0f, 260.0f, 0.3f, 0.5f, VfxLayer::Over, false, 6.0f);
            break;
        case Element::Water: GroundDecal(fx, S::Splash, at, size * 0.8f, Rnd(fx, 0.0f, kTau), Color{120, 190, 240, 255}, life * 0.6f, 0.55f); break;
        case Element::Earth: GroundDecal(fx, S::EarthCracks, at, size, Rnd(fx, 0.0f, kTau), WHITE, life, 0.75f); break;
        case Element::Lightning: GroundDecal(fx, S::Scorch, at, size, Rnd(fx, 0.0f, kTau), Color{60, 70, 110, 255}, life, 0.45f); break;
        case Element::Poison: GroundDecal(fx, S::Puddle, at, size, Rnd(fx, 0.0f, kTau), WHITE, life, 0.6f); break;
        default: break;
    }
}

// A voice blast (roar, howl, trumpet, croak): gusts of air streaking out instead of drawn rings.
void Gusts(EffectsSystem& fx, Vector2 at, float dir, float arc, float range, Color c, int count, float alpha = 0.75f) {
    VfxSpec s;
    s.sprite = S::IceWind;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = s.color2 = c;
    s.alpha0 = alpha;
    s.alpha1 = alpha * 0.6f;
    s.alpha2 = 0.0f;
    s.alignToVelocity = true;
    s.randomAngle = false;
    s.sizeMin = range * 0.07f;
    s.sizeMax = range * 0.12f;
    s.sizeEnd = 1.4f;
    s.spawnRadius = range * 0.08f;
    s.direction = dir;
    s.spread = arc;
    s.speedMin = range * 2.2f;
    s.speedMax = range * 3.0f;
    s.drag = 3.2f;
    s.lifeMin = 0.32f;
    s.lifeMax = 0.48f;
    s.essential = true;
    fx.Emit(s, at, count);
}

// The fire tiger's spirit: an upright roaring face with a glow behind it.
void TigerSpirit(EffectsSystem& fx, Vector2 at, float size, float dir, float speed, float drag, float life, float alpha) {
    Travel(fx, S::SoftGlow, at, size * 1.25f, dir, speed, drag, Color{255, 110, 36, 255}, life * 0.85f, VfxLayer::Over, false,
           VfxBlend::Additive, alpha * 0.55f, 1.35f, 0.1f);
    Travel(fx, S::TigerSpirit, at, size, dir, speed, drag, WHITE, life, VfxLayer::Top, false, VfxBlend::Alpha, alpha, 1.22f, 0.22f);
}

// A burning claw rake (Rending Swipe, Infernal Maul, Blazing Pounce): fire gashes over a seared gouge.
// The sprite's gashes run at about +1 rad from its X axis, so rot = across - 1 puts them across `across`.
void FlameRake(EffectsSystem& fx, Vector2 at, float size, float across, float life) {
    const float rot = across - 1.0f;
    GroundDecal(fx, S::ClawMarks, at, size * 0.95f, rot + 0.05f, Color{46, 18, 10, 255}, life * 5.0f, 0.7f);
    Mark(fx, S::FlameClaw, at, size, rot, WHITE, life, VfxLayer::Over, 1.08f);
    Mark(fx, S::FlameClaw, at, size * 0.86f, rot, Color{255, 214, 150, 255}, life * 0.6f, VfxLayer::Top, 1.12f, VfxBlend::Additive, 0.55f);
    // Fire licks off the gashes.
    const Vector2 along = FromAngle(across);
    for (int i = -2; i <= 2; ++i) {
        const Vector2 p = Add(at, Scale(along, static_cast<float>(i) * size * 0.32f));
        FlameTongues(fx, p, 2, size * 0.12f, size * 0.1f, size * 0.17f, -kPi * 0.5f, 1.0f, 40.0f, 110.0f, 0.35f, 0.6f);
    }
}

// Tiger R, Infernal Maul: the tiger rears up as its spirit, both burning paws come down across the
// fan, tiger stripes are seared into the ground and the whole arc bursts into flame.
void TigerMaul(EffectsSystem& fx, Vector2 origin, float angle, float spread, float range) {
    const Vector2 dir = FromAngle(angle);
    TigerSpirit(fx, Add(origin, Scale(dir, range * 0.22f)), range * 0.3f, angle, range * 2.4f, 3.4f, 0.7f, 0.95f);
    for (float sign : {-1.0f, 1.0f}) {
        const float a = angle + sign * spread * 0.27f;
        FlameRake(fx, Add(origin, Scale(FromAngle(a), range * 0.62f)), range * 0.3f, angle + kPi * 0.5f - sign * 0.6f, 0.6f);
    }
    for (int i = 0; i < 3; ++i) {
        const float a = angle + (static_cast<float>(i) - 1.0f) * spread * 0.34f;
        GroundDecal(fx, S::StripeScorch, Add(origin, Scale(FromAngle(a), range * (i == 1 ? 0.84f : 0.4f))), range * 0.2f,
                    a + kPi * 0.5f, WHITE, 3.4f, 0.8f);
    }
    GroundDecal(fx, S::Scorch, Add(origin, Scale(dir, range * 0.55f)), range * 0.5f, angle, WHITE, 3.0f, 0.55f);
    for (int i = 0; i < 12; ++i) {
        const float a = angle + Rnd(fx, -0.47f, 0.47f) * spread;
        const Vector2 p = Add(origin, Scale(FromAngle(a), range * Rnd(fx, 0.32f, 0.98f)));
        FlameTongues(fx, p, 2, 6.0f, range * 0.045f, range * 0.08f, -kPi * 0.5f, 0.7f, 50.0f, 150.0f, 0.4f, 0.75f);
    }
    Embers(fx, Add(origin, Scale(dir, range * 0.55f)), range * 0.4f, 22);
    Dust(fx, Add(origin, Scale(dir, range * 0.5f)), range * 0.45f, 8, Color{120, 96, 80, 255});
    fx.Shake(0.2f);
}

// Tiger E, Rending Swipe: one burning rake across the front, a tiger stripe burnt under it.
void TigerSwipe(EffectsSystem& fx, Vector2 origin, float angle, float range) {
    const Vector2 dir = FromAngle(angle);
    FlameRake(fx, Add(origin, Scale(dir, range * 0.62f)), range * 0.42f, angle + kPi * 0.5f + 0.3f, 0.42f);
    GroundDecal(fx, S::StripeScorch, Add(origin, Scale(dir, range * 0.78f)), range * 0.24f, angle + kPi * 0.5f, WHITE, 2.4f, 0.7f);
    Embers(fx, Add(origin, Scale(dir, range * 0.6f)), range * 0.3f, 10);
    fx.Shake(0.06f);
}

// Tiger F, Tiger Roar: the fire tiger's face roars over the pet and a blast of flame tongues runs out.
void TigerRoar(EffectsSystem& fx, Vector2 at, float radius) {
    TigerSpirit(fx, Add(at, Vector2{0.0f, -radius * 0.38f}), radius * 0.38f, -kPi * 0.5f, 70.0f, 2.0f, 0.8f, 0.95f);
    FlameTongues(fx, at, 32, 10.0f, radius * 0.05f, radius * 0.085f, 0.0f, kTau, radius * 3.6f, radius * 4.3f, 0.42f, 0.55f, -60.0f, 3.3f);
    Gusts(fx, at, 0.0f, kTau, radius, Color{255, 214, 150, 255}, 10, 0.55f);
    GroundDecal(fx, S::StripeScorch, at, radius * 0.5f, Rnd(fx, 0.0f, kTau), WHITE, 2.6f, 0.75f);
    GroundDecal(fx, S::Scorch, at, radius * 0.85f, 0.0f, WHITE, 2.4f, 0.4f);
    Embers(fx, at, radius * 0.5f, 16);
    fx.Shake(0.1f);
}

// Paw / hoof / round prints scattered round a point (a stamping herd, a pack).
void Prints(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float radius, int count, float size, Color c, float life) {
    for (int i = 0; i < count; ++i) {
        const float a = Rnd(fx, 0.0f, kTau);
        const Vector2 p = Add(at, Scale(FromAngle(a), radius * std::sqrt(Rnd(fx, 0.08f, 1.0f))));
        GroundDecal(fx, sprite, p, size * Rnd(fx, 0.85f, 1.15f), Rnd(fx, 0.0f, kTau), c, life, 0.6f);
    }
}

// Lightning forks from the centre to the rim (discharges, storm buffs).
void RadialForks(EffectsSystem& fx, Vector2 at, float radius, int count, float life) {
    const Pal p = PalOf(Element::Lightning);
    for (int i = 0; i < count; ++i) {
        const float a = static_cast<float>(i) * kTau / static_cast<float>(count) + Rnd(fx, -0.25f, 0.25f);
        Vector2 prev = Add(at, Scale(FromAngle(a), radius * 0.12f));
        for (int k = 1; k <= 4; ++k) {
            const float t = static_cast<float>(k) / 4.0f;
            const Vector2 pt = Add(at, Scale(FromAngle(a + Rnd(fx, -0.18f, 0.18f)), radius * (0.12f + 0.88f * t)));
            fx.Bolt(prev, pt, p.dark, 6.0f - 3.0f * t, life * 0.7f);
            fx.Bolt(prev, pt, p.light, 3.0f - 1.5f * t, life * 0.6f);
            prev = pt;
        }
    }
}

// Rising motes for buffs (no ring): element-tinted twinkles drifting up off the pet.
void RisingMotes(EffectsSystem& fx, Vector2 at, float radius, Color light, Color main, int count) {
    VfxSpec rise;
    rise.sprite = S::Star4;
    rise.blend = VfxBlend::Additive;
    rise.color0 = rise.color1 = light;
    rise.color2 = main;
    rise.sizeMin = 3.0f;
    rise.sizeMax = 6.0f;
    rise.spawnRadius = radius * 0.6f;
    rise.speedMin = 10.0f;
    rise.speedMax = 40.0f;
    rise.gravity = -90.0f;
    rise.lifeMin = 0.5f;
    rise.lifeMax = 0.9f;
    rise.essential = true;
    fx.Emit(rise, at, count);
}

// -------------------------------------------------------------------------------------------------
// Depth and matter per element (owner review 2026-12-08, round 2): every skill gets a ground shadow,
// a mist layer and plenty of fine particles of its element; ice gets the most (frost mist + ice dust).
// -------------------------------------------------------------------------------------------------

// Frost mist: pale cold vapour rolling low and slowly fading.
void FrostMist(EffectsSystem& fx, Vector2 at, float radius, int count) {
    VfxSpec m;
    m.sprite = S::IceMist;
    m.layer = VfxLayer::Over;
    m.color0 = Color{240, 250, 255, 255};
    m.color1 = Color{206, 236, 255, 255};
    m.color2 = Color{170, 214, 250, 255};
    m.alpha0 = 0.6f;
    m.alpha1 = 0.38f;
    m.alpha2 = 0.0f;
    m.sizeMin = radius * 0.2f;
    m.sizeMax = radius * 0.34f;
    m.sizeEnd = 1.9f;
    m.spawnRadius = radius * 0.55f;
    m.speedMin = 8.0f;
    m.speedMax = 38.0f;
    m.drag = 1.0f;
    m.gravity = -10.0f;
    m.spinMin = -0.6f;
    m.spinMax = 0.6f;
    m.lifeMin = 0.9f;
    m.lifeMax = 1.5f;
    m.essential = true;
    fx.Emit(m, at, count);
}

// Ice dust: snow flakes, glinting twinkles and tiny shards thrown about.
void IceDust(EffectsSystem& fx, Vector2 at, float radius, int count) {
    Fling(fx, S::IceSnow, at, WHITE, count, 2.5f, 5.0f, radius * 0.5f, radius * 1.6f, 0.0f, kTau, 25.0f, 0.6f, 1.1f);
    Fling(fx, S::IceShard, at, WHITE, count / 2, 2.5f, 5.0f, radius * 1.0f, radius * 2.4f, -kPi * 0.5f, kTau, 320.0f, 0.35f, 0.6f,
          VfxLayer::Over, false, 9.0f);
    VfxSpec tw;
    tw.sprite = S::Star4;
    tw.blend = VfxBlend::Additive;
    tw.color0 = Color{255, 255, 255, 255};
    tw.color1 = Color{190, 236, 255, 255};
    tw.color2 = Color{120, 200, 255, 255};
    tw.sizeMin = 2.5f;
    tw.sizeMax = 5.0f;
    tw.sizeEnd = 0.2f;
    tw.spawnRadius = radius * 0.8f;
    tw.speedMin = 5.0f;
    tw.speedMax = 30.0f;
    tw.gravity = -20.0f;
    tw.lifeMin = 0.5f;
    tw.lifeMax = 0.9f;
    fx.Emit(tw, at, count / 2 + 2);
}

// A shadow of the element pressed onto the ground under a blow: the first depth layer.
void GroundShade(EffectsSystem& fx, Element e, Vector2 at, float radius, float life, float alpha) {
    const Pal p = PalOf(e);
    GroundDecal(fx, S::SoftGlow, at, radius, 0.0f, p.dark, life, alpha);
}

// The atmosphere of an element round a blow (shadow + mist + fine matter). k = intensity (~1).
void Atmos(EffectsSystem& fx, Element e, Vector2 at, float radius, float k) {
    const int n = std::max(2, static_cast<int>(10.0f * k));
    switch (e) {
        case Element::Ice:
            GroundShade(fx, e, at, radius * 1.1f, 1.2f, 0.3f);
            FrostMist(fx, at, radius, n / 2 + 3);
            IceDust(fx, at, radius * 0.6f, n * 2);
            break;
        case Element::Fire:
            GroundShade(fx, e, at, radius, 1.0f, 0.25f);
            Fling(fx, S::Smoke, at, Color{80, 64, 58, 255}, n / 2 + 1, radius * 0.1f, radius * 0.18f, 10.0f, 40.0f, -kPi * 0.5f, 1.6f, -60.0f,
                  0.8f, 1.3f, VfxLayer::Over, false, 1.0f);
            Embers(fx, at, radius * 0.6f, n + 4);
            FlameTongues(fx, at, n / 2, radius * 0.5f, 5.0f, 9.0f, -kPi * 0.5f, 1.0f, 30.0f, 90.0f);
            break;
        case Element::Water:
            GroundShade(fx, e, at, radius, 1.0f, 0.28f);
            Fling(fx, S::Mist, at, Color{200, 236, 250, 255}, n / 2 + 1, radius * 0.14f, radius * 0.24f, 10.0f, 40.0f, 0.0f, kTau, -10.0f,
                  0.7f, 1.1f, VfxLayer::Over);
            Fling(fx, S::Droplet, at, Color{176, 236, 255, 255}, n + 4, 2.5f, 5.0f, radius * 0.8f, radius * 1.8f, -kPi * 0.5f, kTau, 320.0f,
                  0.35f, 0.6f, VfxLayer::Over, true);
            Fling(fx, S::Bubble1, at, Color{190, 236, 255, 255}, n / 2, 2.5f, 5.0f, 10.0f, 40.0f, -kPi * 0.5f, kTau, -60.0f, 0.5f, 0.9f);
            break;
        case Element::Earth:
            GroundShade(fx, e, at, radius, 1.2f, 0.3f);
            Dust(fx, at, radius, n, Color{196, 170, 128, 255});
            Fling(fx, S::Debris, at, Color{140, 112, 78, 255}, n + 2, 2.0f, 4.5f, radius * 0.8f, radius * 1.8f, -kPi * 0.5f, kTau, 420.0f,
                  0.35f, 0.65f, VfxLayer::Over, false, 9.0f);
            Fling(fx, S::EarthRock, at, WHITE, n / 3 + 1, 3.0f, 6.0f, radius * 0.6f, radius * 1.4f, -kPi * 0.5f, kTau, 420.0f, 0.4f, 0.7f,
                  VfxLayer::Over, false, 7.0f);
            break;
        case Element::Lightning: {
            GroundShade(fx, e, at, radius, 0.8f, 0.25f);
            VfxSpec arc;
            arc.sprite = S::ElectricArc;
            arc.blend = VfxBlend::Additive;
            arc.sizeMin = 4.0f;
            arc.sizeMax = 9.0f;
            arc.sizeEnd = 0.3f;
            arc.spawnRadius = radius * 0.7f;
            arc.speedMin = 20.0f;
            arc.speedMax = 90.0f;
            arc.spinMin = -8.0f;
            arc.spinMax = 8.0f;
            arc.lifeMin = 0.12f;
            arc.lifeMax = 0.3f;
            fx.Emit(arc, at, n + 2);
            Fling(fx, S::Star4, at, Color{200, 232, 255, 255}, n, 2.5f, 4.5f, radius * 0.5f, radius * 1.4f, 0.0f, kTau, 0.0f, 0.3f, 0.5f);
            break;
        }
        case Element::Poison:
            GroundShade(fx, e, at, radius, 1.2f, 0.28f);
            Fling(fx, S::Mist, at, Color{170, 120, 210, 255}, n / 2 + 1, radius * 0.14f, radius * 0.24f, 8.0f, 30.0f, 0.0f, kTau, -15.0f,
                  0.8f, 1.2f, VfxLayer::Over);
            Fling(fx, S::Bubble1, at, WHITE, n / 2 + 1, 3.0f, 6.0f, 10.0f, 40.0f, -kPi * 0.5f, kTau, -50.0f, 0.5f, 0.9f);
            Fling(fx, S::Droplet, at, Color{190, 242, 96, 255}, n, 2.5f, 4.5f, radius * 0.7f, radius * 1.5f, -kPi * 0.5f, kTau, 300.0f, 0.35f,
                  0.6f, VfxLayer::Over, true);
            break;
        default:
            break;
    }
}

// An ice explosion where an ice beast slams into a target: flash, a crown of crystals bursting up,
// shards flying, snow and frost mist rolling out.
void IceExplosion(EffectsSystem& fx, Vector2 at, float size, float power) {
    Glow(fx, at, size * 1.5f, Color{200, 240, 255, 255}, 0.22f, 0.8f);
    Burst(fx, Element::Ice, at, size * 0.75f, 0.75f);
    const int ring = power > 1.2f ? 7 : 5;
    const float rot = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < ring; ++i) {
        const float a = rot + static_cast<float>(i) * kTau / static_cast<float>(ring);
        Burst(fx, Element::Ice, Add(at, Scale(FromAngle(a), size * Rnd(fx, 0.55f, 0.8f))), size * Rnd(fx, 0.38f, 0.5f), Rnd(fx, 0.55f, 0.75f));
    }
    Fling(fx, S::IceShard, at, WHITE, static_cast<int>(14.0f * power), 3.0f, 6.5f, size * 3.0f, size * 6.0f, 0.0f, kTau, 260.0f, 0.4f,
          0.7f, VfxLayer::Over, true);
    FrostMist(fx, at, size * 2.0f, static_cast<int>(4.0f * power) + 2);
    IceDust(fx, at, size, static_cast<int>(12.0f * power));
    fx.Shake(0.05f * power);
    fx.Sound("ice/shard_hit", at, 3, 0.7f, 0.08f);
    fx.Sound("ice/fracture_freeze", at, 3, 0.45f * power, 0.1f);
}
}  // namespace

// -------------------------------------------------------------------------------------------------
// Basic attacks
// -------------------------------------------------------------------------------------------------

void BeastStrike(EffectsSystem& fx, const std::string& style, Element e, Vector2 from, Vector2 to, float petRadius,
                 bool empowered) {
    if (IsMythicFx(style)) { MythicStrike(fx, style, from, to, petRadius, empowered); return; }
    const Pal p = PalOf(e);
    Vector2 dir = Sub(to, from);
    if (LengthSq(dir) < 1.0f) dir = {1.0f, 0.0f};
    dir = Normalize(dir);
    const float a = std::atan2(dir.y, dir.x);
    const Vector2 side{-dir.y, dir.x};
    const bool heavy = BeastHeavy(style) || empowered;
    const float size = std::max(18.0f, petRadius * 0.9f) * (empowered ? 1.35f : 1.0f);

    const bool signature = BeastSignatureHit(fx, e, to, a, size, empowered ? 1.35f : 1.0f);
    if (signature) {
        // The pet's own mark replaces the generic streaks.
    } else if (Is(style, {"claw", "talon", "maul"})) {
        // Three parallel rake marks across the target.
        const int marks = style == "talon" ? 2 : 3;
        for (int i = 0; i < marks; ++i) {
            const float off = (static_cast<float>(i) - (marks - 1) * 0.5f) * size * 0.32f;
            const Vector2 c = Add(to, Scale(dir, off * 0.3f));
            const Vector2 s0 = Add(c, Add(Scale(side, size * 0.7f), Scale(dir, off - size * 0.3f)));
            const Vector2 s1 = Add(c, Add(Scale(side, -size * 0.7f), Scale(dir, off + size * 0.3f)));
            Slash(fx, s0, s1, p, style == "maul" ? 5.5f : 3.6f, 0.2f);
        }
    } else if (Is(style, {"bite", "frenzy", "tongue"})) {
        // Two jaw arcs closing on the target.
        for (float sign : {-1.0f, 1.0f}) {
            Vector2 prev = Add(to, Add(Scale(side, sign * size * 0.75f), Scale(dir, -size * 0.35f)));
            for (int k = 1; k <= 4; ++k) {
                const float t = static_cast<float>(k) / 4.0f;
                const Vector2 pt = Add(to, Add(Scale(side, sign * size * 0.75f * (1.0f - t * 0.85f)),
                                               Scale(dir, -size * 0.35f + size * 0.75f * std::sin(t * kPi * 0.5f))));
                Slash(fx, prev, pt, p, 3.4f, 0.18f);
                prev = pt;
            }
        }
    } else if (Is(style, {"gore", "charge", "pincer", "sting", "trunk", "tail"})) {
        // A thrust: one long tapered streak driven into the target.
        const Vector2 back = Add(to, Scale(dir, -size * 1.3f));
        Slash(fx, back, Add(to, Scale(dir, size * 0.3f)), p, style == "sting" ? 3.0f : 6.0f, 0.18f);
        if (style == "tail" || style == "trunk") {
            Slash(fx, Add(to, Scale(side, size * 0.8f)), Add(to, Scale(side, -size * 0.8f)), p, 4.5f, 0.2f);
        }
    } else {
        Slash(fx, Add(to, Scale(side, size * 0.6f)), Add(to, Scale(side, -size * 0.6f)), p, 4.0f, 0.18f);
    }
    if (!signature) {
        Glow(fx, to, size * (heavy ? 1.1f : 0.8f), p.main, 0.16f, heavy ? 0.5f : 0.35f);
        ElementBits(fx, e, to, heavy ? 8 : 4, size * 0.3f, heavy ? 180.0f : 120.0f, a, 2.2f);
    }
    if (heavy) {
        Dust(fx, to, size * 1.4f, 5, DustTint(e));
        fx.Shake(empowered ? 0.08f : 0.04f);
    }
    fx.Sound(BodySound(style), to, heavy ? 3 : 1, heavy ? 0.8f : 0.55f, 0.06f);
    fx.Sound(ElementHitSound(e), to, 1, heavy ? 0.5f : 0.32f, 0.08f);
    if (empowered) {
        fx.Sound("beast/impact_heavy", to, 3, 0.7f, 0.1f);
        Eruption(fx, e, to, size * 1.6f, 5, size * 0.4f);
    }
}

void BeastShot(EffectsSystem& fx, const std::string& style, Element e, Vector2 at, float angle) {
    if (IsMythicFx(style)) { MythicShot(fx, style, at, angle); return; }
    const Pal p = PalOf(e);
    ElementBits(fx, e, at, 4, 4.0f, 120.0f, angle, 0.7f);
    Glow(fx, at, 14.0f, p.main, 0.12f, 0.5f);
    fx.Sound(BodySound(style), at, 1, 0.42f, 0.06f);
}

// -------------------------------------------------------------------------------------------------
// Skills
// -------------------------------------------------------------------------------------------------

void BeastCast(EffectsSystem& fx, const std::string& style, Element e, Vector2 at, float angle, float petRadius) {
    if (IsMythicFx(style)) { MythicCast(fx, style, at, angle, petRadius); return; }
    const Pal p = PalOf(e);
    ElementBits(fx, e, at, 14, petRadius * 0.3f, 220.0f, angle, 0.9f);
    Glow(fx, at, petRadius * 0.9f, p.main, 0.2f, 0.45f);
    if (style == "ink") {
        VfxSpec s;
        s.sprite = VfxSprite::Mist;
        s.color0 = s.color1 = s.color2 = Color{40, 44, 86, 255};
        s.alpha0 = 0.8f;
        s.alpha1 = 0.5f;
        s.alpha2 = 0.0f;
        s.sizeMin = 12.0f;
        s.sizeMax = 22.0f;
        s.sizeEnd = 2.0f;
        s.direction = angle;
        s.spread = 0.8f;
        s.speedMin = 60.0f;
        s.speedMax = 160.0f;
        s.lifeMin = 0.5f;
        s.lifeMax = 0.9f;
        fx.Emit(s, at, 8);
    }
    fx.Sound(BodySound(style), at, 3, 0.75f, 0.08f);
}

// -------------------------------------------------------------------------------------------------
// Staged skills (2026-12-08 round 4): the owner found Komodo R, Dart Frog F and Tarantula F too plain.
// They play in beats over ~1 s (EffectsSystem::SetEmitDelay), with their own sprites.
// -------------------------------------------------------------------------------------------------

namespace {
// Everything emitted inside this scope starts `seconds` later (nests: adds to the outer beat).
struct Beat {
    Beat(EffectsSystem& fx, float seconds) : fx_(fx), previous_(fx.EmitDelay()) { fx.SetEmitDelay(previous_ + seconds); }
    ~Beat() { fx_.SetEmitDelay(previous_); }
    Beat(const Beat&) = delete;
    Beat& operator=(const Beat&) = delete;

private:
    EffectsSystem& fx_;
    float previous_;
};

const Color kKomodoVenom{206, 222, 92, 255};
const Color kKomodoRot{138, 156, 62, 255};
const Color kKomodoDark{58, 66, 20, 255};

// A low cloud rolling outward along the ground (never a blob sitting on the pet).
void RollingCloud(EffectsSystem& fx, Vector2 at, float radius, int count, Color c0, Color c1, Color c2, float alpha) {
    VfxSpec m;
    m.sprite = S::Mist;
    m.layer = VfxLayer::Under;
    m.color0 = c0;
    m.color1 = c1;
    m.color2 = c2;
    m.alpha0 = alpha;
    m.alpha1 = alpha * 0.6f;
    m.alpha2 = 0.0f;
    m.sizeMin = radius * 0.1f;
    m.sizeMax = radius * 0.16f;
    m.sizeEnd = 2.2f;
    m.spawnRadius = radius * 0.18f;
    m.speedMin = radius * 0.7f;
    m.speedMax = radius * 1.3f;
    m.drag = 2.2f;
    m.gravity = -6.0f;
    m.lifeMin = 0.9f;
    m.lifeMax = 1.4f;
    fx.Emit(m, at, count);
}

// Komodo Primal Frenzy: the dragon whips round in a feeding frenzy. Septic jaws snap all around it in
// a spiral (one bite every 0.085 s), each leaving punctures, drool and a rising skull; then four jaws
// close in together, venom bursts out and life drains back into the komodo.
void KomodoFrenzy(EffectsSystem& fx, Vector2 at, float radius) {
    // The lunge: rot shadow and a stained ground, a sickly flash, the first cloud rolling out.
    GroundDecal(fx, S::SoftGlow, at, radius * 1.05f, 0.0f, kKomodoDark, 2.6f, 0.5f);
    GroundDecal(fx, S::Splash, at, radius * 0.5f, Rnd(fx, 0.0f, kTau), Color{110, 128, 36, 255}, 3.0f, 0.5f);
    Glow(fx, at, radius * 0.55f, kKomodoVenom, 0.35f, 0.35f);
    RollingCloud(fx, at, radius, 16, Color{196, 210, 110, 255}, kKomodoRot, Color{90, 100, 44, 255}, 0.5f);
    Dust(fx, at, radius * 0.6f, 10, Color{150, 150, 96, 255});
    fx.Sound("beast/hiss", at, 5, 0.8f, 0.1f);

    // The frenzy: nine snaps spiralling out.
    constexpr int kBites = 9;
    const float rot = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < kBites; ++i) {
        const float a = rot + static_cast<float>(i) * kTau * 0.382f;
        const float d = radius * (0.3f + 0.55f * static_cast<float>(i) / (kBites - 1));
        const Vector2 p = Add(at, Scale(FromAngle(a), d));
        Beat beat(fx, 0.06f + 0.085f * static_cast<float>(i));
        Mark(fx, S::KomodoJaw, p, radius * Rnd(fx, 0.15f, 0.19f), a, WHITE, 0.3f, VfxLayer::Over, 0.72f);
        Mark(fx, S::BiteMarks, p, radius * 0.11f, a + kPi * 0.5f, kKomodoVenom, 1.3f, VfxLayer::Under, 1.0f);
        GroundDecal(fx, S::Splash, p, radius * 0.08f, Rnd(fx, 0.0f, kTau), Color{120, 140, 40, 255}, 2.2f, 0.55f);
        Fling(fx, S::Droplet, p, Color{210, 228, 96, 255}, 7, 2.5f, 5.0f, 60.0f, 150.0f, a, 2.2f, 340.0f, 0.35f, 0.6f, VfxLayer::Over, true);
        Fling(fx, S::Mist, p, kKomodoRot, 2, 12.0f, 18.0f, 10.0f, 30.0f, 0.0f, kTau, -18.0f, 0.6f, 0.9f, VfxLayer::Under);
        Dust(fx, p, 14.0f, 2, Color{150, 150, 96, 255});
        if (i % 3 == 1) Fling(fx, S::VenomSkull, p, Color{196, 230, 90, 255}, 1, 9.0f, 11.0f, 10.0f, 20.0f, -kPi * 0.5f, 0.4f, -70.0f, 0.7f, 0.9f);
        fx.Sound("beast/bite", p, 4, 0.55f, 0.0f);
    }

    // The kill: four jaws close in on the middle together, venom bursts, the life drains back.
    {
        Beat beat(fx, 0.9f);
        for (int k = 0; k < 4; ++k) {
            const float a = rot + kPi * 0.25f + static_cast<float>(k) * kTau / 4.0f;
            const Vector2 p = Add(at, Scale(FromAngle(a), radius * 0.62f));
            Mark(fx, S::KomodoJaw, p, radius * 0.24f, a + kPi, WHITE, 0.34f, VfxLayer::Over, 0.7f);
            Mark(fx, S::BiteMarks, p, radius * 0.15f, a + kPi * 0.5f, kKomodoVenom, 1.6f, VfxLayer::Under, 1.0f);
        }
        Glow(fx, at, radius * 0.8f, kKomodoVenom, 0.4f, 0.45f);
        Fling(fx, S::Droplet, at, Color{210, 228, 96, 255}, 30, 3.0f, 6.0f, radius * 1.2f, radius * 2.2f, 0.0f, kTau, 260.0f, 0.4f, 0.7f,
              VfxLayer::Over, true);
        RollingCloud(fx, at, radius, 20, Color{206, 222, 120, 255}, kKomodoRot, Color{70, 80, 34, 255}, 0.55f);
        for (int k = 0; k < 6; ++k) {
            const float a = static_cast<float>(k) * kTau / 6.0f + Rnd(fx, -0.3f, 0.3f);
            GroundDecal(fx, S::Splash, Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.45f, 0.85f))), radius * 0.13f, a,
                        Color{120, 140, 40, 255}, 2.6f, 0.55f);
        }
        Fling(fx, S::VenomSkull, at, Color{196, 230, 90, 255}, 4, 11.0f, 14.0f, radius * 0.6f, radius * 1.0f, 0.0f, kTau, -40.0f, 0.8f, 1.1f);
        fx.Sound("beast/impact_heavy", at, 5, 0.9f, 0.0f);
        fx.Sound("beast/bite", at, 5, 0.9f, 0.0f);
    }
    // Life drained from everything bitten flows back into the dragon (Primal Frenzy heals 40 %).
    {
        Beat beat(fx, 1.05f);
        VfxSpec drain;
        drain.sprite = S::SoftGlow;
        drain.blend = VfxBlend::Additive;
        drain.color0 = Color{230, 255, 140, 255};
        drain.color1 = kKomodoVenom;
        drain.color2 = Color{120, 200, 80, 255};
        drain.alpha0 = 0.8f;
        drain.alpha1 = 0.7f;
        drain.alpha2 = 0.0f;
        drain.sizeMin = 4.0f;
        drain.sizeMax = 7.0f;
        drain.drag = 0.6f;
        drain.lifeMin = drain.lifeMax = 0.5f;
        for (int k = 0; k < 18; ++k) {
            const float a = static_cast<float>(k) * kTau / 18.0f + Rnd(fx, -0.15f, 0.15f);
            const float d = radius * Rnd(fx, 0.6f, 0.95f);
            drain.direction = a + kPi;
            drain.spread = 0.1f;
            drain.speedMin = drain.speedMax = d / 0.5f * 0.9f;
            fx.Emit(drain, Add(at, Scale(FromAngle(a), d)), 1);
        }
        Glow(fx, at, 60.0f, Color{170, 240, 110, 255}, 0.4f, 0.55f);
    }
}

const Color kFrogAzure{47, 111, 224, 255};
const Color kFrogAzureLight{120, 176, 255, 255};
const Color kFrogGoldTone{255, 224, 74, 255};

// Poison Dart Frog Skin Secretion: its skin glistens and beads with slime, three pulses of azure toxin
// are sweated off in spotted drops; they rain down round the frog as splats that smoke (the smoke the
// owner liked on Toxic Monsoon), a low toxic mist creeps out and gold glints flash on the wet skin.
void FrogSecretion(EffectsSystem& fx, Vector2 at, float radius) {
    Glow(fx, at, 46.0f, kFrogAzure, 0.4f, 0.3f);
    GroundDecal(fx, S::SoftGlow, at, radius * 0.95f, 0.0f, Color{16, 28, 80, 255}, 2.2f, 0.45f);
    GroundDecal(fx, S::Splash, at, radius * 0.42f, Rnd(fx, 0.0f, kTau), Color{36, 70, 170, 255}, 2.6f, 0.5f);
    VfxSpec slime;  // slime beading up on the skin
    slime.sprite = S::Bubble1;
    slime.frames = 3;
    slime.playOnce = true;
    slime.layer = VfxLayer::Over;
    slime.color0 = slime.color1 = slime.color2 = Color{170, 210, 255, 255};
    slime.sizeMin = 3.0f;
    slime.sizeMax = 6.0f;
    slime.spawnRadius = 26.0f;
    slime.speedMin = 4.0f;
    slime.speedMax = 14.0f;
    slime.gravity = -30.0f;
    slime.lifeMin = 0.5f;
    slime.lifeMax = 0.9f;
    fx.Emit(slime, at, 12);
    fx.Sound("beast/croak", at, 4, 0.6f, 0.1f);

    // Three pulses of toxin sweat sprayed off the skin.
    for (int w = 0; w < 3; ++w) {
        Beat beat(fx, 0.13f * static_cast<float>(w));
        const float rot = Rnd(fx, 0.0f, kTau);
        GroundDecal(fx, S::Splash, at, radius * (0.22f + 0.08f * static_cast<float>(w)), rot, Color{40, 90, 200, 255}, 0.6f, 0.45f);
        Fling(fx, S::FrogDrop, at, WHITE, 14, 5.0f, 8.0f, radius * 2.2f, radius * 3.2f, rot, kTau, 60.0f, 0.4f, 0.55f, VfxLayer::Over, true);
        Fling(fx, S::Droplet, at, kFrogAzureLight, 10, 2.0f, 3.5f, radius * 2.0f, radius * 2.8f, rot + 0.3f, kTau, 60.0f, 0.3f, 0.45f,
              VfxLayer::Over, true);
        fx.Sound("beast/spit", at, 3, 0.45f, 0.0f);
    }
    // Where the drops land: spotted splats that smoke, a splash, now and then a gold glint.
    const float rot = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < 14; ++i) {
        const float a = rot + static_cast<float>(i) * kTau / 14.0f + Rnd(fx, -0.2f, 0.2f);
        const Vector2 p = Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.45f, 0.95f)));
        Beat beat(fx, 0.22f + Rnd(fx, 0.0f, 0.4f));
        Mark(fx, S::FrogSplat, p, radius * Rnd(fx, 0.11f, 0.16f), Rnd(fx, 0.0f, kTau), WHITE, 1.8f, VfxLayer::Under, 1.08f);
        Fling(fx, S::Droplet, p, kFrogAzureLight, 3, 2.0f, 3.0f, 40.0f, 90.0f, -kPi * 0.5f, 2.0f, 260.0f, 0.2f, 0.35f, VfxLayer::Over, true);
        ToxinSmoke(fx, p, 11.0f, 1);
        if (i % 3 == 0) Mark(fx, S::Star4, p, 5.0f, 0.0f, kFrogGoldTone, 0.35f, VfxLayer::Over, 0.4f, VfxBlend::Additive, 0.9f);
    }
    // Toxic mist creeping out low.
    {
        Beat beat(fx, 0.12f);
        RollingCloud(fx, at, radius, 14, Color{150, 200, 255, 255}, Color{70, 130, 220, 255}, Color{40, 80, 170, 255}, 0.3f);
    }
    // Gold glints flash on the wet skin.
    for (int k = 0; k < 4; ++k) {
        Beat beat(fx, 0.1f + 0.15f * static_cast<float>(k));
        Mark(fx, S::Star4, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), Rnd(fx, 8.0f, 24.0f))), Rnd(fx, 5.0f, 8.0f), 0.0f, kFrogGoldTone, 0.3f,
             VfxLayer::Over, 0.5f, VfxBlend::Additive, 1.0f);
    }
    fx.Shake(0.05f);
}

// Tarantula Hair Flick: the spider kicks a cloud of urticating hairs off its abdomen. Barbed tufts
// tumble down the fan inside a rust-brown haze with fine pale glints and lime venom beads, then settle
// on the ground along the fan.
void HairFlick(EffectsSystem& fx, Vector2 origin, float angle, float spread, float range) {
    const Vector2 dir = FromAngle(angle);
    auto at = [&](float rel, float dist) { return Add(origin, Scale(FromAngle(angle + rel * spread), range * dist)); };
    const Vector2 start = Add(origin, Scale(dir, range * 0.12f));
    // The kick: a puff of loose hair at the spider.
    Fling(fx, S::Dust, start, Color{150, 104, 70, 255}, 5, 8.0f, 12.0f, 20.0f, 60.0f, angle + kPi, 1.6f, 0.0f, 0.4f, 0.6f, VfxLayer::Over);
    // The haze: a rust-brown cloud drifting out over the fan.
    VfxSpec haze;
    haze.sprite = S::Dust;
    haze.layer = VfxLayer::Over;
    haze.color0 = Color{170, 120, 80, 255};
    haze.color1 = Color{130, 92, 66, 255};
    haze.color2 = Color{96, 70, 56, 255};
    haze.alpha0 = 0.55f;
    haze.alpha1 = 0.35f;
    haze.alpha2 = 0.0f;
    haze.sizeMin = range * 0.07f;
    haze.sizeMax = range * 0.11f;
    haze.sizeEnd = 2.4f;
    haze.direction = angle;
    haze.spread = spread * 0.8f;
    haze.speedMin = range * 1.1f;
    haze.speedMax = range * 1.9f;
    haze.drag = 2.4f;
    haze.lifeMin = 0.7f;
    haze.lifeMax = 1.1f;
    haze.essential = true;
    fx.Emit(haze, start, 14);
    // The tufts: barbed bristles tumbling, in two flicks.
    VfxSpec tuft;
    tuft.sprite = S::HairTuft;
    tuft.layer = VfxLayer::Over;
    tuft.alpha1 = 0.95f;
    tuft.sizeMin = 9.0f;
    tuft.sizeMax = 14.0f;
    tuft.sizeEnd = 0.85f;
    tuft.direction = angle;
    tuft.spread = spread * 0.85f;
    tuft.speedMin = range * 1.6f;
    tuft.speedMax = range * 2.6f;
    tuft.drag = 2.8f;
    tuft.spinMin = 3.0f;
    tuft.spinMax = 8.0f;
    tuft.lifeMin = 0.55f;
    tuft.lifeMax = 0.85f;
    tuft.essential = true;
    fx.Emit(tuft, start, 12);
    {
        Beat beat(fx, 0.08f);
        fx.Emit(tuft, start, 10);
        fx.Emit(haze, start, 6);
    }
    // Fine bristles glinting in the light, lime venom beads.
    VfxSpec glint;
    glint.sprite = S::SoftGlow;
    glint.layer = VfxLayer::Over;
    glint.color0 = glint.color1 = glint.color2 = Color{246, 222, 170, 255};
    glint.alpha0 = 0.8f;
    glint.alpha1 = 0.6f;
    glint.alpha2 = 0.0f;
    glint.sizeMin = 1.5f;
    glint.sizeMax = 2.6f;
    glint.direction = angle;
    glint.spread = spread * 0.9f;
    glint.speedMin = range * 1.5f;
    glint.speedMax = range * 2.8f;
    glint.drag = 2.0f;
    glint.lifeMin = 0.5f;
    glint.lifeMax = 0.8f;
    fx.Emit(glint, start, 30);
    Fling(fx, S::Bubble1, at(0.0f, 0.5f), Color{190, 242, 96, 255}, 10, 2.5f, 4.0f, 30.0f, 90.0f, angle, spread, 80.0f, 0.4f, 0.6f);
    // The hairs settle along the fan, itchy little puffs where they land.
    for (int i = 0; i < 7; ++i) {
        const float rel = Rnd(fx, -0.42f, 0.42f);
        const Vector2 p = at(rel, Rnd(fx, 0.45f, 0.95f));
        Beat beat(fx, Rnd(fx, 0.22f, 0.4f));
        Mark(fx, S::HairTuft, p, Rnd(fx, 7.0f, 10.0f), Rnd(fx, 0.0f, kTau), WHITE, 2.2f, VfxLayer::Under, 1.0f);
        Dust(fx, p, 8.0f, 1, Color{150, 110, 80, 255});
    }
    fx.Sound("beast/whoosh", origin, 3, 0.5f, 0.1f);
}
}  // namespace

void HairFlickHit(EffectsSystem& fx, Vector2 at, float angle, float size) {
    // Hairs stuck in the target: tufts, a rash puff and a venom bead (no silk streaks here).
    for (int k = 0; k < 3; ++k) {
        Mark(fx, S::HairTuft, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), size * Rnd(fx, 0.1f, 0.4f))), size * Rnd(fx, 0.3f, 0.4f),
             angle + Rnd(fx, -0.6f, 0.6f), WHITE, 0.8f, VfxLayer::Over, 1.0f);
    }
    Fling(fx, S::Dust, at, Color{170, 110, 90, 255}, 3, 6.0f, 9.0f, 10.0f, 40.0f, 0.0f, kTau, -10.0f, 0.4f, 0.6f, VfxLayer::Over);
    Fling(fx, S::Bubble1, at, Color{190, 242, 96, 255}, 3, 2.5f, 4.0f, 30.0f, 70.0f, angle, kTau, 80.0f, 0.4f, 0.6f);
}

// -------------------------------------------------------------------------------------------------
// Ultimates with blast (2026-12-08 round 5): the owner wanted Golden Eagle, Peregrine Falcon, Jaguar and
// Fire Salamander R stronger, with more of their element. Staged in beats like Primal Frenzy.
// -------------------------------------------------------------------------------------------------

namespace {
const Color kStormBlue{90, 170, 255, 255};  // same as the bolt blue: the renderer adds a white core
const Color kStormWhite{239, 252, 255, 255};
const Color kStormGold{255, 214, 110, 255};
const Color kStormScorch{44, 54, 104, 255};
const Color kFireOrange{255, 120, 40, 255};

// A bolt from the sky onto one spot: thick bolt + white core + a side branch, a flash, forks running
// over the ground, plasma, a blue scorch, arcs and dust. Wrap it in a Beat to time it.
void SkyStrike(EffectsSystem& fx, Vector2 at, float size, float power) {
    const Vector2 sky{at.x + Rnd(fx, -50.0f, 50.0f), at.y - Rnd(fx, 300.0f, 400.0f)};
    fx.Bolt(sky, at, kStormBlue, 8.0f * power, 0.26f);
    fx.Bolt(sky, at, kStormWhite, 3.0f * power, 0.2f);
    const Vector2 mid = Lerp(sky, at, Rnd(fx, 0.45f, 0.65f));
    fx.Bolt(mid, Add(mid, Vector2{Rnd(fx, -70.0f, 70.0f), Rnd(fx, 30.0f, 90.0f)}), kStormBlue, 2.6f * power, 0.18f);
    Glow(fx, at, size * 1.6f, kStormBlue, 0.28f, 0.7f);
    Glow(fx, at, size * 0.8f, kStormWhite, 0.14f, 0.9f);
    Burst(fx, Element::Lightning, at, size);
    Mark(fx, S::Plasma, at, size * 0.55f, Rnd(fx, 0.0f, kTau), WHITE, 0.3f, VfxLayer::Over, 1.5f, VfxBlend::Additive, 0.9f);
    Forks(fx, at, 4, size * 1.3f, 2.2f * power, 0.2f, Rnd(fx, 0.0f, kTau));
    GroundDecal(fx, S::Scorch, at, size * 0.8f, Rnd(fx, 0.0f, kTau), kStormScorch, 2.4f, 0.5f);
    Fling(fx, S::ElectricArc, at, WHITE, 4, size * 0.25f, size * 0.4f, 60.0f, 180.0f, 0.0f, kTau, 0.0f, 0.15f, 0.28f, VfxLayer::Over, true);
    Dust(fx, at, size * 0.6f, 3, Color{176, 184, 206, 255});
    fx.Shake(0.04f * power);
    fx.Sound("lightning/thunder_strike", at, 4, std::min(1.0f, 0.45f + 0.2f * power), 0.0f);
}

// Golden Eagle R Tempest Wings: the eagle's storm spirit, wings spread, sweeps down the fan in a gale of
// golden feathers; the sky goes dark over it and lightning rains down along its path, the strikes
// chained by arcs, then the biggest bolt crashes at the far end.
void EagleTempest(EffectsSystem& fx, Vector2 origin, float angle, float spread, float range) {
    const Vector2 dir = FromAngle(angle);
    auto at = [&](float rel, float dist) { return Add(origin, Scale(FromAngle(angle + rel * spread), range * dist)); };
    GroundDecal(fx, S::SoftGlow, at(0.0f, 0.55f), range * 1.0f, 0.0f, Color{18, 26, 64, 255}, 1.3f, 0.45f);  // storm shadow
    const Vector2 start = Add(origin, Scale(dir, range * 0.08f));
    Travel(fx, S::SoftGlow, start, range * 0.6f, angle, range * 3.0f, 3.0f, kStormGold, 0.5f, VfxLayer::Over, false, VfxBlend::Additive,
           0.45f, 1.3f, 0.1f);
    Travel(fx, S::StormEagle, start, range * 0.5f, angle, range * 3.0f, 3.0f, WHITE, 0.55f, VfxLayer::Top, true, VfxBlend::Alpha, 0.95f,
           1.2f, 0.15f);
    Gusts(fx, origin, angle, spread * 0.9f, range, Color{255, 236, 170, 255}, 20);
    Fling(fx, S::StormFeather, at(0.0f, 0.15f), WHITE, 22, 7.0f, 12.0f, range * 1.4f, range * 2.6f, angle, spread * 0.9f, 0.0f, 0.5f, 0.85f,
          VfxLayer::Over, true);
    {
        Beat beat(fx, 0.18f);  // loose feathers tumbling down after the gale
        Fling(fx, S::StormFeather, at(0.0f, 0.5f), WHITE, 12, 6.0f, 10.0f, 30.0f, 120.0f, angle, spread, 30.0f, 0.8f, 1.2f, VfxLayer::Over,
              false, 5.0f);
        Gusts(fx, origin, angle, spread * 0.7f, range, Color{200, 230, 255, 255}, 10, 0.5f);
    }
    // Lightning rains down along the eagle's path, chained by arcs.
    constexpr int kStrikes = 7;
    Vector2 prev = start;
    for (int i = 0; i < kStrikes; ++i) {
        const float rel = std::fmod(static_cast<float>(i) * 0.618f + 0.3f, 1.0f) - 0.5f;
        const Vector2 p = at(rel * 0.8f, 0.3f + 0.55f * static_cast<float>(i) / (kStrikes - 1));
        Beat beat(fx, 0.06f + 0.07f * static_cast<float>(i));
        SkyStrike(fx, p, range * 0.13f, 1.0f);
        fx.Bolt(prev, p, kStormBlue, 3.0f, 0.2f);
        Fling(fx, S::StormFeather, p, WHITE, 3, 6.0f, 9.0f, 40.0f, 110.0f, 0.0f, kTau, 30.0f, 0.5f, 0.8f, VfxLayer::Over, false, 4.0f);
        prev = p;
    }
    {
        Beat beat(fx, 0.62f);  // the crash at the far end
        const Vector2 p = at(0.0f, 0.82f);
        SkyStrike(fx, p, range * 0.22f, 1.8f);
        SkyStrike(fx, Add(p, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), range * 0.08f)), range * 0.14f, 1.2f);
        Forks(fx, p, 7, range * 0.38f, 3.0f, 0.26f, Rnd(fx, 0.0f, kTau));
        Fling(fx, S::StormFeather, p, WHITE, 10, 7.0f, 11.0f, range * 0.6f, range * 1.1f, 0.0f, kTau, 20.0f, 0.6f, 0.9f, VfxLayer::Over, true);
        Dust(fx, p, range * 0.3f, 10, Color{176, 184, 206, 255});
        fx.Shake(0.16f);
    }
    fx.Sound("beast/screech", origin, 5, 0.9f, 0.1f);
    fx.Sound("lightning/storm_charge", origin, 4, 0.6f, 0.1f);
    fx.Shake(0.1f);
}

// Peregrine Falcon R Thunder Stoop, launch: a bolt drops on the falcon as it stoops, the air blasts back.
void FalconLaunch(EffectsSystem& fx, Vector2 at, float angle) {
    SkyStrike(fx, at, 40.0f, 1.1f);
    Gusts(fx, at, angle + kPi, 1.4f, 170.0f, Color{200, 230, 255, 255}, 12);
    fx.Sound("lightning/dash", at, 5, 0.9f, 0.1f);
}

// Thunder Stoop, the dive: lightning afterimages of the falcon, a scorched track that crackles and then
// detonates behind it in a chain of small blasts.
void FalconTrail(EffectsSystem& fx, Vector2 at, float angle, float dt) {
    auto chance = [&](float perSecond) { return fx.RandomUnit() < perSecond * dt; };
    if (chance(34.0f)) {
        Travel(fx, S::FalconStoop, at, 54.0f, angle, 6.0f, 1.0f, WHITE, 0.3f, VfxLayer::Over, true, VfxBlend::Additive, 0.6f, 0.85f, 0.0f);
    }
    if (chance(22.0f)) GroundDecal(fx, S::Scorch, at, Rnd(fx, 22.0f, 30.0f), angle, kStormScorch, 1.8f, 0.45f);
    if (chance(28.0f)) Forks(fx, at, 2, 40.0f, 2.2f, 0.16f, Rnd(fx, 0.0f, kTau));
    if (chance(40.0f)) Fling(fx, S::ElectricArc, at, WHITE, 1, 8.0f, 13.0f, 20.0f, 80.0f, angle + kPi, 1.4f, 0.0f, 0.15f, 0.3f, VfxLayer::Over, true);
    if (chance(11.0f)) {
        Beat beat(fx, Rnd(fx, 0.22f, 0.36f));  // the track blows up behind the falcon
        Burst(fx, Element::Lightning, at, 44.0f);
        Glow(fx, at, 60.0f, kStormBlue, 0.25f, 0.6f);
        Mark(fx, S::Plasma, at, 26.0f, Rnd(fx, 0.0f, kTau), WHITE, 0.25f, VfxLayer::Over, 1.5f, VfxBlend::Additive, 0.85f);
        Forks(fx, at, 3, 46.0f, 2.4f, 0.18f, Rnd(fx, 0.0f, kTau));
        Dust(fx, at, 26.0f, 2, Color{176, 184, 206, 255});
        fx.Sound("lightning/zap", at, 2, 0.4f, 0.0f);
    }
}

// Thunder Stoop, the crash: the falcon hits like a thunderbolt. A triple bolt, a white flash, a plasma
// blast with feathers, arcs and rock flung out, a ring of secondary blasts, then aftershock strikes.
void FalconThunderclap(EffectsSystem& fx, Vector2 at, float radius) {
    SkyStrike(fx, at, radius * 0.5f, 2.2f);
    for (int k = 0; k < 2; ++k) {
        const Vector2 sky{at.x + Rnd(fx, -120.0f, 120.0f), at.y - 360.0f};
        fx.Bolt(sky, at, kStormBlue, 10.0f, 0.3f);
    }
    Mark(fx, S::FalconStoop, at, radius * 0.75f, kPi * 0.5f, WHITE, 0.22f, VfxLayer::Top, 1.3f, VfxBlend::Additive, 0.95f);
    Glow(fx, at, radius * 2.2f, kStormWhite, 0.16f, 0.85f);
    Glow(fx, at, radius * 1.5f, kStormBlue, 0.5f, 0.7f);
    Mark(fx, S::Plasma, at, radius * 0.95f, Rnd(fx, 0.0f, kTau), WHITE, 0.4f, VfxLayer::Over, 1.4f, VfxBlend::Additive, 0.95f);
    Forks(fx, at, 10, radius * 1.2f, 3.4f, 0.3f, Rnd(fx, 0.0f, kTau));
    Fling(fx, S::ElectricArc, at, WHITE, 22, 10.0f, 18.0f, radius * 1.6f, radius * 2.6f, 0.0f, kTau, 0.0f, 0.2f, 0.35f, VfxLayer::Over, true);
    Fling(fx, S::StormFeather, at, WHITE, 16, 7.0f, 12.0f, radius * 1.4f, radius * 2.4f, 0.0f, kTau, 30.0f, 0.5f, 0.85f, VfxLayer::Over, true);
    Fling(fx, S::Debris, at, Color{120, 120, 140, 255}, 16, 3.0f, 6.0f, radius * 1.4f, radius * 2.6f, 0.0f, kTau, 300.0f, 0.4f, 0.7f,
          VfxLayer::Over, false, 9.0f);
    GroundDecal(fx, S::Scorch, at, radius * 1.0f, Rnd(fx, 0.0f, kTau), kStormScorch, 3.0f, 0.6f);
    for (int k = 0; k < 6; ++k) {
        const float a = static_cast<float>(k) * kTau / 6.0f + Rnd(fx, -0.3f, 0.3f);
        GroundDecal(fx, S::Scorch, Add(at, Scale(FromAngle(a), radius * 0.7f)), radius * 0.3f, a, kStormScorch, 2.6f, 0.45f);
    }
    Dust(fx, at, radius, 18, Color{176, 184, 206, 255});
    fx.Shake(0.34f);
    fx.Sound("beast/impact_heavy", at, 5, 1.0f, 0.0f);
    fx.Sound("lightning/discharge", at, 5, 0.9f, 0.0f);
    // A ring of secondary blasts, fed by arcs from the crater.
    const float rot = Rnd(fx, 0.0f, kTau);
    for (int k = 0; k < 6; ++k) {
        const float a = rot + static_cast<float>(k) * kTau / 6.0f;
        const Vector2 p = Add(at, Scale(FromAngle(a), radius * 0.8f));
        Beat beat(fx, 0.08f + 0.03f * static_cast<float>(k));
        fx.Bolt(at, p, kStormBlue, 5.0f, 0.22f);
        Burst(fx, Element::Lightning, p, radius * 0.38f);
        Glow(fx, p, radius * 0.5f, kStormBlue, 0.25f, 0.6f);
        Mark(fx, S::Plasma, p, radius * 0.22f, Rnd(fx, 0.0f, kTau), WHITE, 0.25f, VfxLayer::Over, 1.5f, VfxBlend::Additive, 0.85f);
        Dust(fx, p, radius * 0.25f, 3, Color{176, 184, 206, 255});
        if (k % 2 == 0) fx.Sound("lightning/zap", p, 3, 0.45f, 0.0f);
    }
    {
        Beat beat(fx, 0.12f);
        Fling(fx, S::ElectricArc, at, WHITE, 14, 8.0f, 14.0f, radius * 1.2f, radius * 2.0f, 0.0f, kTau, 0.0f, 0.2f, 0.35f, VfxLayer::Over, true);
        fx.Shake(0.12f);
    }
    // Aftershocks: bolts keep hitting round the crater.
    for (int k = 0; k < 5; ++k) {
        Beat beat(fx, 0.3f + 0.09f * static_cast<float>(k));
        SkyStrike(fx, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * Rnd(fx, 0.4f, 1.15f))), radius * 0.2f, 1.1f);
    }
}

// Jaguar R Thunder Ambush, take-off: thunder answers the jaguar's roar.
void JaguarTakeoff(EffectsSystem& fx, Vector2 at, float angle) {
    SkyStrike(fx, at, 36.0f, 1.0f);
    Gusts(fx, at, angle + kPi, 1.2f, 150.0f, Color{200, 230, 255, 255}, 10);
    fx.Sound("beast/roar", at, 5, 0.85f, 0.1f);
}

// Thunder Ambush, in the air: a crackling trail with the jaguar's rosettes flashing on the ground under it.
void JaguarTrail(EffectsSystem& fx, Vector2 at, float angle, float dt) {
    auto chance = [&](float perSecond) { return fx.RandomUnit() < perSecond * dt; };
    if (chance(26.0f)) Forks(fx, at, 2, 36.0f, 2.2f, 0.16f, Rnd(fx, 0.0f, kTau));
    if (chance(40.0f)) Fling(fx, S::ElectricArc, at, WHITE, 1, 8.0f, 13.0f, 20.0f, 80.0f, angle + kPi, 1.4f, 0.0f, 0.15f, 0.3f, VfxLayer::Over, true);
    if (chance(14.0f)) {
        GroundDecal(fx, S::Rosette, Add(at, Scale(FromAngle(angle + kPi * 0.5f), Rnd(fx, -24.0f, 24.0f))), Rnd(fx, 14.0f, 20.0f),
                    Rnd(fx, 0.0f, kTau), Color{110, 196, 255, 255}, 1.2f, 0.7f);
    }
}

// Thunder Ambush, the landing: lightning crashes down with the jaguar, the storm jaguar's roaring face
// rises out of the blast, two giant claw rakes and a huge rosette burn into the ground, then a ring of
// bolts goes off round it and the rosettes flash outward.
void JaguarAmbush(EffectsSystem& fx, Vector2 at, float radius) {
    SkyStrike(fx, at, radius * 0.45f, 2.2f);
    for (int k = 0; k < 2; ++k) {
        const Vector2 sky{at.x + Rnd(fx, -140.0f, 140.0f), at.y - 360.0f};
        fx.Bolt(sky, at, kStormBlue, 9.0f, 0.3f);
    }
    Glow(fx, at, radius * 2.0f, kStormWhite, 0.16f, 0.8f);
    Glow(fx, at, radius * 1.4f, kStormBlue, 0.5f, 0.65f);
    Travel(fx, S::SoftGlow, Add(at, Vector2{0.0f, -radius * 0.35f}), radius * 0.6f, -kPi * 0.5f, 90.0f, 1.2f, kStormBlue, 0.6f,
           VfxLayer::Over, false, VfxBlend::Additive, 0.5f, 1.3f, 0.1f);
    Travel(fx, S::JaguarSpirit, Add(at, Vector2{0.0f, -radius * 0.35f}), radius * 0.42f, -kPi * 0.5f, 90.0f, 1.2f, WHITE, 0.6f,
           VfxLayer::Top, false, VfxBlend::Alpha, 1.0f, 1.25f, 0.2f);
    const float rake = Rnd(fx, 0.0f, kTau);
    Mark(fx, S::ClawMarks, at, radius * 1.0f, rake, Color{150, 220, 255, 255}, 0.6f, VfxLayer::Over, 1.1f, VfxBlend::Additive, 0.95f);
    Mark(fx, S::ClawMarks, at, radius * 0.85f, rake + 1.6f, Color{255, 214, 96, 255}, 0.5f, VfxLayer::Over, 1.1f);
    GroundDecal(fx, S::Rosette, at, radius * 0.85f, Rnd(fx, 0.0f, kTau), Color{90, 170, 255, 255}, 2.6f, 0.55f);
    GroundDecal(fx, S::Scorch, at, radius * 0.9f, Rnd(fx, 0.0f, kTau), kStormScorch, 3.0f, 0.5f);
    Mark(fx, S::Plasma, at, radius * 0.8f, Rnd(fx, 0.0f, kTau), WHITE, 0.38f, VfxLayer::Over, 1.4f, VfxBlend::Additive, 0.95f);
    Forks(fx, at, 9, radius * 1.15f, 3.2f, 0.3f, Rnd(fx, 0.0f, kTau));
    Fling(fx, S::ElectricArc, at, WHITE, 18, 10.0f, 16.0f, radius * 1.5f, radius * 2.4f, 0.0f, kTau, 0.0f, 0.2f, 0.35f, VfxLayer::Over, true);
    Fling(fx, S::Debris, at, Color{120, 112, 104, 255}, 14, 3.0f, 6.0f, radius * 1.3f, radius * 2.4f, 0.0f, kTau, 300.0f, 0.4f, 0.7f,
          VfxLayer::Over, false, 9.0f);
    Dust(fx, at, radius, 16, Color{176, 184, 206, 255});
    fx.Shake(0.32f);
    fx.Sound("beast/impact_heavy", at, 5, 1.0f, 0.0f);
    {
        Beat beat(fx, 0.05f);
        fx.Sound("beast/roar", at, 5, 0.9f, 0.0f);
    }
    // A ring of bolts goes off round the landing, one after another.
    const float rot = Rnd(fx, 0.0f, kTau);
    for (int k = 0; k < 8; ++k) {
        const float a = rot + static_cast<float>(k) * kTau / 8.0f;
        const Vector2 p = Add(at, Scale(FromAngle(a), radius * 0.85f));
        Beat beat(fx, 0.12f + 0.035f * static_cast<float>(k));
        SkyStrike(fx, p, radius * 0.2f, 1.0f);
        fx.Bolt(at, p, kStormBlue, 3.0f, 0.2f);
    }
    // The rosettes flash out across the ground.
    {
        Beat beat(fx, 0.48f);
        for (int k = 0; k < 7; ++k) {
            const float a = rot + 0.4f + static_cast<float>(k) * kTau / 7.0f;
            const Vector2 p = Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.45f, 1.05f)));
            Mark(fx, S::Rosette, p, radius * Rnd(fx, 0.12f, 0.17f), Rnd(fx, 0.0f, kTau), Color{120, 210, 255, 255}, 0.5f, VfxLayer::Over, 1.3f,
                 VfxBlend::Additive, 0.95f);
        }
        Forks(fx, at, 6, radius * 1.35f, 2.6f, 0.24f, rot + 0.3f);
        Glow(fx, at, radius * 1.2f, kStormBlue, 0.3f, 0.45f);
        fx.Sound("lightning/discharge", at, 4, 0.7f, 0.0f);
        fx.Shake(0.1f);
    }
}

// One pillar of fire bursting out of the ground (Firestorm), with the burnt patch it leaves.
void FirePillar(EffectsSystem& fx, Vector2 at, float size, float scorchLife) {
    Glow(fx, at, size * 2.2f, kFireOrange, 0.35f, 0.6f);
    FlameTongues(fx, at, 9, size * 0.3f, size * 0.8f, size * 1.3f, -kPi * 0.5f, 0.5f, 260.0f, 420.0f, 0.35f, 0.55f, -220.0f, 2.0f);
    FlameTongues(fx, at, 6, size * 0.4f, size * 0.5f, size * 0.8f, 0.0f, kTau, 60.0f, 140.0f, 0.3f, 0.45f, -120.0f, 2.5f);
    Mark(fx, S::FireBurst, at, size * 1.3f, Rnd(fx, 0.0f, kTau), WHITE, 0.3f, VfxLayer::Over, 1.4f);
    Embers(fx, at, size * 0.5f, 6);
    if (fx.RandomUnit() < 0.5f) Fling(fx, S::Smoke, at, Color{120, 106, 98, 255}, 1, size * 0.5f, size * 0.8f, 20.0f, 60.0f, -kPi * 0.5f, 1.2f, -60.0f, 0.8f, 1.2f);
    if (scorchLife > 0.0f) GroundDecal(fx, S::Scorch, at, size * 1.5f, Rnd(fx, 0.0f, kTau), WHITE, scorchLife, 0.8f);
}

// A whirl of flame spinning over the burning ground.
void FireWhirlSpin(EffectsSystem& fx, Vector2 at, float size, float life) {
    VfxSpec w;
    w.sprite = S::FireWhirl;
    w.layer = VfxLayer::Over;
    w.alpha0 = 0.0f;
    w.alpha1 = 0.75f;
    w.alpha2 = 0.0f;
    w.sizeMin = size * 0.9f;
    w.sizeMax = size * 1.1f;
    w.sizeEnd = 1.15f;
    w.popIn = 0.2f;
    w.spinMin = 7.0f;
    w.spinMax = 10.0f;
    w.speedMin = 8.0f;
    w.speedMax = 26.0f;
    w.drag = 0.4f;
    w.lifeMin = w.lifeMax = life;
    w.essential = true;
    fx.Emit(w, at, 1);
    Embers(fx, at, size * 0.4f, 4);
    FlameTongues(fx, at, 4, size * 0.4f, size * 0.4f, size * 0.7f, -kPi * 0.5f, 0.7f, 60.0f, 140.0f, 0.3f, 0.5f, -160.0f, 2.5f);
}

// Fire Salamander R Firestorm (was "Lava Flood": lava belongs to the Mythical Magma element, so no
// molten liquid here). The salamander's flame spirit bursts out of the ground in a fireball, pillars of
// fire erupt one after another on a spiral, a blast of hot air and smoke, fire whirls spin up; the
// ground left behind is scorched and keeps burning (BeastStyleZoneTick style 6 + DrawBeastZone).
void SalamanderFirestorm(EffectsSystem& fx, Vector2 at, float radius, float duration) {
    Glow(fx, at, radius * 1.3f, kFireOrange, 0.6f, 0.6f);
    Glow(fx, at, radius * 0.6f, Color{255, 236, 170, 255}, 0.25f, 0.8f);
    Travel(fx, S::SalamanderSpirit, at, radius * 0.62f, Rnd(fx, 0.0f, kTau), 40.0f, 1.0f, WHITE, 0.6f, VfxLayer::Over, true,
           VfxBlend::Alpha, 1.0f, 1.12f, 0.2f);
    Mark(fx, S::FireBurst, at, radius * 0.75f, Rnd(fx, 0.0f, kTau), WHITE, 0.4f, VfxLayer::Over, 1.5f);
    FlameTongues(fx, at, 28, 10.0f, radius * 0.09f, radius * 0.14f, 0.0f, kTau, radius * 2.0f, radius * 2.8f, 0.4f, 0.6f, -60.0f, 3.0f);
    Embers(fx, at, radius * 0.4f, 30);
    Gusts(fx, at, 0.0f, kTau, radius, Color{255, 190, 120, 255}, 14, 0.5f);
    Fling(fx, S::Smoke, at, Color{110, 98, 92, 255}, 6, radius * 0.1f, radius * 0.16f, 40.0f, 120.0f, -kPi * 0.5f, 2.2f, -60.0f, 1.0f, 1.6f);
    GroundDecal(fx, S::Scorch, at, radius * 0.55f, Rnd(fx, 0.0f, kTau), WHITE, duration + 0.5f, 0.85f);
    fx.Shake(0.22f);
    fx.Sound("fire/inferno_burst", at, 5, 0.9f, 0.1f);
    fx.Sound("fire/fireball_explode", at, 4, 0.7f, 0.1f);
    // Pillars of fire erupt on a spiral out from the middle.
    const float rot = Rnd(fx, 0.0f, kTau);
    constexpr int kPillars = 11;
    for (int i = 0; i < kPillars; ++i) {
        const float a = rot + static_cast<float>(i) * 2.4f;
        const float d = radius * (0.2f + 0.68f * std::sqrt(static_cast<float>(i) / (kPillars - 1)));
        const Vector2 p = Add(at, Scale(FromAngle(a), d));
        Beat beat(fx, 0.08f + 0.055f * static_cast<float>(i));
        FirePillar(fx, p, radius * Rnd(fx, 0.11f, 0.14f), duration);
        fx.Shake(0.03f);
        fx.Sound("fire/flame_shot_hit", p, 2, 0.45f, 0.0f);
    }
    // Fire whirls spin up.
    for (int k = 0; k < 3; ++k) {
        Beat beat(fx, 0.3f + 0.15f * static_cast<float>(k));
        FireWhirlSpin(fx, Add(at, Scale(FromAngle(rot + static_cast<float>(k) * kTau / 3.0f), radius * 0.5f)), radius * 0.14f, 1.6f);
    }
}
}  // namespace

// -------------------------------------------------------------------------------------------------
// 2026-12-08 round 6: the Ultimates of the other Fire, Ice, Water, Earth and Poison Base Pets, staged in
// beats like round 5 (the owner liked Eagle/Falcon/Jaguar/Salamander): the wind-up, the blow, waves of the
// element breaking outward one after another, a finale. Ice and Earth get the most matter; Poison gets a
// deadly air (skulls of miasma rising, dark rot rolling low).
// -------------------------------------------------------------------------------------------------
namespace {
const Color kIcePale{220, 244, 255, 255};
const Color kSunGold{255, 200, 80, 255};
const Color kSunOrange{255, 150, 40, 255};
const Color kSunCream{255, 244, 190, 255};
const Color kInkNavy{40, 44, 86, 255};
const Color kEarthDust{196, 170, 128, 255};
const Color kRockBrown{140, 112, 78, 255};
const Color kSprayBlue{176, 236, 255, 255};
const Color kMiasma0{86, 66, 100, 255};
const Color kMiasma1{46, 34, 58, 255};
const Color kMiasma2{16, 12, 22, 255};
const Color kSickLime{176, 236, 80, 255};

// A thing standing on the ground (ice spike, rock spike, geyser, tentacle): grows up out of the ground at
// `at` to `height`, tilted by `lean` round its foot (radians, + leans the top to +X).
void Upright(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float height, float lean, float life, Color c = WHITE) {
    Mark(fx, sprite, at, height * 0.5f, lean, c, life, VfxLayer::Over, 0.96f);
}

// Lean outward from a centre: the top tilts away from it (a crown), or toward it with k < 0.
float LeanFrom(Vector2 centre, Vector2 at, float k) {
    const Vector2 d = Sub(at, centre);
    const float len = Length(d);
    return len > 1.0f ? d.x / len * k : 0.0f;
}

// An ice cluster bursting up (a wide clump of slabs, drawn at ~0.72 of `height`: never one tall spike
// flanked by two short ones): snow and shards thrown off it, frost at its foot; it shatters as it goes.
void IceSpike(EffectsSystem& fx, Vector2 at, float height, float lean, float hold) {
    Upright(fx, S::FrostSpike, at, height * 0.72f, lean, hold);
    GroundDecal(fx, S::IceFrost, at, height * 0.42f, Rnd(fx, 0.0f, kTau), kIcePale, hold + 1.4f, 0.6f);
    Fling(fx, S::IceShard, at, WHITE, 4, 2.5f, 5.0f, 90.0f, 190.0f, -kPi * 0.5f, 2.2f, 320.0f, 0.3f, 0.55f, VfxLayer::Over, false, 9.0f);
    Fling(fx, S::IceSnow, at, WHITE, 5, 2.5f, 4.5f, 30.0f, 100.0f, -kPi * 0.5f, 2.6f, 40.0f, 0.5f, 0.8f);
    Beat beat(fx, hold * 0.72f);  // it shatters into shards and glitter
    const Vector2 mid = Sub(at, Vector2{0.0f, height * 0.3f});
    Fling(fx, S::IceShard, mid, WHITE, 7, 3.0f, 6.0f, 90.0f, 220.0f, 0.0f, kTau, 320.0f, 0.35f, 0.6f, VfxLayer::Over, true);
    Glow(fx, mid, height * 0.35f, Color{200, 240, 255, 255}, 0.16f, 0.45f);
    IceDust(fx, at, height * 0.3f, 4);
}

// A clump of rock slabs heaved out of the ground (drawn at ~0.72 of `height`, see IceSpike): a crack at
// its foot, chips flung; it crumbles back down.
void RockSpike(EffectsSystem& fx, Vector2 at, float height, float lean, float hold) {
    Upright(fx, S::StoneSpike, at, height * 0.72f, lean, hold);
    GroundDecal(fx, S::EarthCracks, at, std::min(height * 0.55f, 70.0f), Rnd(fx, 0.0f, kTau), WHITE, hold + 1.8f, 0.75f);
    Fling(fx, S::Debris, at, kRockBrown, 5, 2.5f, 5.5f, 100.0f, 210.0f, -kPi * 0.5f, 2.2f, 440.0f, 0.35f, 0.6f, VfxLayer::Over, false, 9.0f);
    Dust(fx, at, height * 0.42f, 3, kEarthDust);
    Beat beat(fx, hold * 0.74f);
    const Vector2 mid = Sub(at, Vector2{0.0f, height * 0.28f});
    Fling(fx, S::EarthRock, mid, WHITE, 3, 4.0f, 7.0f, 60.0f, 160.0f, -kPi * 0.5f, kTau, 440.0f, 0.4f, 0.7f, VfxLayer::Over, false, 7.0f);
    Fling(fx, S::Debris, mid, Color{150, 120, 84, 255}, 6, 2.0f, 4.5f, 60.0f, 170.0f, 0.0f, kTau, 440.0f, 0.3f, 0.55f, VfxLayer::Over, false, 9.0f);
    Dust(fx, at, height * 0.35f, 2, kEarthDust);
}

// A burst of water out of the ground (a wide fan of jets, never one tall column: the owner found the
// first column shape crude); it collapses into spray. `height` = the old column height: the fan is drawn
// at about two thirds of it, so it keeps the same footprint.
void WaterSpout(EffectsSystem& fx, Vector2 at, float height, float hold) {
    Upright(fx, S::Geyser, at, height * 0.66f, Rnd(fx, -0.06f, 0.06f), hold);
    Mark(fx, S::WaterSplash, at, height * 0.34f, Rnd(fx, 0.0f, kTau), WHITE, 0.5f, VfxLayer::Under, 1.4f);
    Fling(fx, S::Droplet, Sub(at, Vector2{0.0f, height * 0.35f}), kSprayBlue, 10, 2.5f, 5.0f, 90.0f, 210.0f, -kPi * 0.5f, 2.8f, 420.0f, 0.45f,
          0.8f, VfxLayer::Over, true);
    Beat beat(fx, hold * 0.7f);
    Fling(fx, S::Droplet, Sub(at, Vector2{0.0f, height * 0.25f}), kSprayBlue, 10, 2.5f, 5.0f, 60.0f, 180.0f, 0.0f, kTau, 480.0f, 0.35f, 0.6f,
          VfxLayer::Over, true);
    Mark(fx, S::WaterSplash, at, height * 0.4f, Rnd(fx, 0.0f, kTau), WHITE, 0.45f, VfxLayer::Under, 1.5f);
}

// A skull of miasma rising off the ground and dissolving: the deadly air of the poison Ultimates.
void DeathSkullRise(EffectsSystem& fx, Vector2 at, float size, Color c = WHITE) {
    Travel(fx, S::SoftGlow, at, size * 1.1f, -kPi * 0.5f, 55.0f, 0.6f, Color{120, 200, 60, 255}, 1.0f, VfxLayer::Over, false,
           VfxBlend::Additive, 0.28f, 1.3f, 0.2f);
    Travel(fx, S::DeathSkull, at, size, -kPi * 0.5f + Rnd(fx, -0.15f, 0.15f), 60.0f, 0.6f, c, 1.3f, VfxLayer::Over, false,
           VfxBlend::Alpha, 0.92f, 1.35f, 0.28f);
}

// Dark rot rolling low over the ground.
void Miasma(EffectsSystem& fx, Vector2 at, float radius, int count) {
    RollingCloud(fx, at, radius * 1.15f, count, kMiasma0, kMiasma1, kMiasma2, 0.28f);
}

// An icicle falls out of the sky and bursts into an ice spike.
void Icefall(EffectsSystem& fx, Vector2 at, float size) {
    Travel(fx, S::IceShard, Sub(at, Vector2{0.0f, 260.0f}), size * 0.6f, kPi * 0.5f, 1300.0f, 0.0f, WHITE, 0.2f, VfxLayer::Top, true,
           VfxBlend::Alpha, 1.0f, 1.0f, 0.0f);
    Beat beat(fx, 0.2f);
    IceExplosion(fx, at, size, 0.8f);
    IceSpike(fx, at, size * 2.4f, Rnd(fx, -0.25f, 0.25f), 0.75f);
}

// The frost nova shared by the ice Ultimates: a white flash, an ice explosion, frozen ground, a blizzard
// gust, then crowns of ice spikes bursting up ring after ring outward (each ring a beat), snow settling.
void FrostNova(EffectsSystem& fx, Vector2 at, float radius, float power, int rings, float t0) {
    Glow(fx, at, radius * 1.2f, Color{170, 226, 255, 255}, 0.22f, 0.38f);
    Glow(fx, at, radius * 0.45f, WHITE, 0.1f, 0.45f);
    IceExplosion(fx, at, radius * 0.22f, 1.6f * power);
    GroundDecal(fx, S::SoftGlow, at, radius * 1.2f, 0.0f, Color{52, 120, 196, 255}, 2.6f, 0.18f);
    GroundDecal(fx, S::IceFrost, at, radius * 1.1f, Rnd(fx, 0.0f, kTau), kIcePale, 3.2f, 0.75f);
    RollingCloud(fx, at, radius * 1.1f, 9, Color{240, 250, 255, 255}, Color{206, 236, 255, 255}, Color{170, 214, 250, 255}, 0.3f);
    Gusts(fx, at, 0.0f, kTau, radius, Color{230, 246, 255, 255}, 18, 0.6f);
    Fling(fx, S::IceShard, at, WHITE, static_cast<int>(26.0f * power), 3.0f, 7.0f, radius * 1.6f, radius * 2.8f, 0.0f, kTau, 200.0f, 0.45f,
          0.8f, VfxLayer::Over, true);
    fx.Shake(0.22f * power);
    const float rot = Rnd(fx, 0.0f, kTau);
    for (int ring = 0; ring < rings; ++ring) {
        const float t = rings == 1 ? 0.6f : static_cast<float>(ring) / static_cast<float>(rings - 1);
        const float rr = radius * (0.34f + 0.6f * t);
        const int n = 6 + ring * 4;
        {
            Beat beat(fx, t0 + 0.13f * static_cast<float>(ring));
            FrostMist(fx, at, rr * 1.1f, 2);
            fx.Shake(0.08f * power);
            fx.Sound("ice/fracture_freeze", at, 3, 0.6f, 0.0f);
        }
        for (int k = 0; k < n; ++k) {
            const float a = rot + static_cast<float>(ring) * 0.3f + static_cast<float>(k) * kTau / static_cast<float>(n) + Rnd(fx, -0.12f, 0.12f);
            const Vector2 p = Add(at, Scale(FromAngle(a), rr * Rnd(fx, 0.9f, 1.08f)));
            Beat beat(fx, t0 + 0.13f * static_cast<float>(ring) + 0.012f * static_cast<float>(k));
            IceSpike(fx, p, radius * (0.3f + 0.12f * t) * Rnd(fx, 0.8f, 1.1f), LeanFrom(at, p, 0.32f), 0.95f);
        }
    }
    Beat beat(fx, t0 + 0.5f);  // snow settles over the frozen field
    Fling(fx, S::IceSnow, at, WHITE, 30, 2.5f, 5.0f, 10.0f, 50.0f, 0.0f, kTau, 40.0f, 0.9f, 1.4f);
    IceDust(fx, at, radius * 0.6f, 18);
    fx.Sound("ice/shard_hit", at, 3, 0.6f, 0.0f);
}

// ---- Fire ----

// African Wild Dog R Pack Blitz, one leg of the chain: a hound of flame runs it on a burning track and bites;
// on the last target the whole pack closes in, hounds bursting out of the flames all round.
void PackBlitzBounce(EffectsSystem& fx, Vector2 from, Vector2 to, bool last) {
    const Vector2 d = Sub(to, from);
    const float len = std::max(1.0f, Length(d));
    const float ang = std::atan2(d.y, d.x);
    const Vector2 side{-d.y / len, d.x / len};
    Travel(fx, S::SoftGlow, from, 46.0f, ang, len / 0.16f, 0.0f, kFireOrange, 0.17f, VfxLayer::Over, false, VfxBlend::Additive, 0.5f, 1.0f,
           0.05f);
    Travel(fx, S::FireHound, from, 30.0f, ang, len / 0.16f, 0.0f, WHITE, 0.17f, VfxLayer::Over, true, VfxBlend::Alpha, 0.95f, 1.0f, 0.1f);
    for (int k = 1; k <= 5; ++k) {  // a burning track behind it
        const Vector2 p = Add(from, Scale(d, static_cast<float>(k) / 6.0f));
        Beat beat(fx, 0.03f * static_cast<float>(k));
        FlameTongues(fx, p, 2, 8.0f, 7.0f, 12.0f, -kPi * 0.5f, 0.8f, 40.0f, 110.0f, 0.3f, 0.5f);
        Embers(fx, p, 10.0f, 2);
        if (k % 2 == 0) {
            GroundDecal(fx, S::PawPrint, Add(p, Scale(side, (k % 4 == 0 ? 9.0f : -9.0f))), 9.0f, ang + kPi * 0.5f, Color{60, 24, 12, 255}, 2.2f, 0.55f);
        }
    }
    {
        Beat beat(fx, 0.16f);  // the bite
        Glow(fx, to, 64.0f, kFireOrange, 0.3f, 0.65f);
        Mark(fx, S::BiteMarks, to, 30.0f, ang, Color{255, 190, 110, 255}, 0.45f, VfxLayer::Over, 1.15f);
        Mark(fx, S::FireBurst, to, 36.0f, Rnd(fx, 0.0f, kTau), WHITE, 0.32f, VfxLayer::Over, 1.45f);
        FlameTongues(fx, to, 14, 8.0f, 8.0f, 13.0f, 0.0f, kTau, 120.0f, 220.0f, 0.3f, 0.5f, -80.0f, 3.0f);
        Embers(fx, to, 18.0f, 10);
        GroundDecal(fx, S::Scorch, to, 34.0f, Rnd(fx, 0.0f, kTau), WHITE, 2.6f, 0.7f);
        fx.Shake(0.05f);
        fx.Sound("beast/bite", to, 3, 0.6f, 0.0f);
        fx.Sound("fire/flame_shot_hit", to, 2, 0.5f, 0.0f);
    }
    if (!last) return;
    Beat beat(fx, 0.24f);  // the pack closes in
    Glow(fx, to, 160.0f, kFireOrange, 0.5f, 0.7f);
    Glow(fx, to, 70.0f, Color{255, 236, 170, 255}, 0.2f, 0.9f);
    Mark(fx, S::FireBurst, to, 72.0f, Rnd(fx, 0.0f, kTau), WHITE, 0.45f, VfxLayer::Over, 1.5f);
    const float rot = Rnd(fx, 0.0f, kTau);
    for (int k = 0; k < 6; ++k) {
        const float a = rot + static_cast<float>(k) * kTau / 6.0f;
        Travel(fx, S::FireHound, Add(to, Scale(FromAngle(a), 20.0f)), 26.0f, a, 560.0f, 2.6f, WHITE, 0.45f, VfxLayer::Over, true,
               VfxBlend::Alpha, 0.9f, 1.0f, 0.12f);
    }
    for (int k = 0; k < 7; ++k) {
        const float a = rot + 0.45f + static_cast<float>(k) * kTau / 7.0f;
        Beat b2(fx, 0.06f + 0.035f * static_cast<float>(k));
        FirePillar(fx, Add(to, Scale(FromAngle(a), Rnd(fx, 70.0f, 115.0f))), Rnd(fx, 16.0f, 22.0f), 2.6f);
    }
    FlameTongues(fx, to, 30, 10.0f, 10.0f, 16.0f, 0.0f, kTau, 260.0f, 360.0f, 0.4f, 0.55f, -60.0f, 3.2f);
    Embers(fx, to, 50.0f, 30);
    Prints(fx, S::PawPrint, to, 110.0f, 10, 10.0f, Color{60, 24, 12, 255}, 3.0f);
    GroundDecal(fx, S::Scorch, to, 110.0f, Rnd(fx, 0.0f, kTau), WHITE, 3.2f, 0.8f);
    Fling(fx, S::Smoke, to, Color{110, 98, 92, 255}, 5, 18.0f, 28.0f, 40.0f, 120.0f, -kPi * 0.5f, 2.2f, -60.0f, 1.0f, 1.5f);
    fx.Shake(0.26f);
    fx.Sound("beast/howl", to, 5, 0.8f, 0.0f);
    fx.Sound("fire/inferno_burst", to, 5, 0.9f, 0.0f);
}

// Lion R Pride Sunfall: the lion's sun face blazes up over it, sun rays sweep the ground, sunbeams crash
// down on a spiral one after another as pillars of fire, then the whole field flares.
void LionSunfall(EffectsSystem& fx, Vector2 at, float radius) {
    GroundDecal(fx, S::SoftGlow, at, radius * 1.15f, 0.0f, Color{255, 170, 60, 255}, 1.6f, 0.35f);
    const Vector2 head = Add(at, Vector2{0.0f, -radius * 0.42f});
    Travel(fx, S::SoftGlow, head, radius * 0.7f, -kPi * 0.5f, 40.0f, 1.0f, kSunGold, 0.9f, VfxLayer::Over, false, VfxBlend::Additive, 0.55f, 1.3f,
           0.1f);
    Travel(fx, S::SunLion, head, radius * 0.36f, -kPi * 0.5f, 40.0f, 1.0f, WHITE, 0.95f, VfxLayer::Top, false, VfxBlend::Alpha, 1.0f, 1.2f, 0.2f);
    Mark(fx, S::ManeFlare, at, radius * 0.5f, Rnd(fx, 0.0f, kTau), WHITE, 0.75f, VfxLayer::Over, 1.5f);
    Gusts(fx, at, 0.0f, kTau, radius, Color{255, 226, 140, 255}, 16, 0.55f);
    const float rot = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < 12; ++i) {  // sun rays sweep out over the ground
        const float a = rot + static_cast<float>(i) * kTau / 12.0f;
        const Vector2 tip = Add(at, Scale(FromAngle(a), radius * (i % 2 == 0 ? 1.0f : 0.72f)));
        fx.Bolt(at, tip, kSunOrange, 9.0f, 0.35f);
        fx.Bolt(at, tip, kSunCream, 3.5f, 0.3f);
    }
    fx.Sound("beast/roar", at, 5, 0.9f, 0.0f);
    fx.Shake(0.12f);
    constexpr int kBeams = 12;
    for (int i = 0; i < kBeams; ++i) {
        const float a = rot + 0.3f + static_cast<float>(i) * 2.4f;
        const float d = radius * (0.28f + 0.66f * std::sqrt(static_cast<float>(i) / (kBeams - 1)));
        const Vector2 p = Add(at, Scale(FromAngle(a), d));
        Beat beat(fx, 0.12f + 0.05f * static_cast<float>(i));
        const Vector2 sky{p.x + 40.0f, p.y - 360.0f};
        fx.Bolt(sky, p, kSunOrange, 16.0f, 0.32f);
        fx.Bolt(sky, p, kSunCream, 6.5f, 0.28f);
        Glow(fx, p, radius * 0.3f, kSunGold, 0.35f, 0.7f);
        FirePillar(fx, p, radius * 0.1f, 3.0f);
        Fling(fx, S::Star4, p, kSunCream, 5, 3.0f, 6.0f, 60.0f, 160.0f, 0.0f, kTau, -40.0f, 0.4f, 0.7f);
        fx.Shake(0.035f);
        if (i % 3 == 0) fx.Sound("fire/flame_shot_hit", p, 2, 0.5f, 0.0f);
    }
    Beat beat(fx, 0.8f);  // solar flare
    Glow(fx, at, radius * 1.2f, Color{255, 200, 90, 255}, 0.35f, 0.32f);
    Glow(fx, at, radius * 0.45f, kSunCream, 0.16f, 0.5f);
    FlameTongues(fx, at, 40, 14.0f, radius * 0.06f, radius * 0.1f, 0.0f, kTau, radius * 3.2f, radius * 4.0f, 0.45f, 0.6f, -60.0f, 3.3f);
    Embers(fx, at, radius * 0.8f, 40);
    Fling(fx, S::Smoke, at, Color{120, 106, 98, 255}, 6, radius * 0.08f, radius * 0.13f, 40.0f, 120.0f, -kPi * 0.5f, 2.4f, -60.0f, 1.0f, 1.5f);
    GroundDecal(fx, S::Scorch, at, radius * 0.9f, Rnd(fx, 0.0f, kTau), WHITE, 3.0f, 0.6f);
    fx.Shake(0.24f);
    fx.Sound("fire/inferno_burst", at, 5, 0.9f, 0.0f);
}

// ---- Ice ----

// Arctic Fox R Frostfall Pounce, take-off: snow blasts back, a burst of frost where it sprang.
void FoxFrostLaunch(EffectsSystem& fx, Vector2 at, float angle) {
    IceExplosion(fx, at, 26.0f, 1.0f);
    Gusts(fx, at, angle + kPi, 1.3f, 170.0f, Color{236, 246, 255, 255}, 12);
    FrostMist(fx, at, 60.0f, 4);
}

// Frostfall Pounce in the air: a comet trail of snow and ice, little spikes snapping up on the ground under it.
void FoxFrostTrail(EffectsSystem& fx, Vector2 at, float angle, float dt) {
    auto chance = [&](float perSecond) { return fx.RandomUnit() < perSecond * dt; };
    if (chance(30.0f)) IceDust(fx, at, 26.0f, 3);
    if (chance(18.0f)) FrostMist(fx, at, 50.0f, 1);
    if (chance(26.0f)) Fling(fx, S::IceShard, at, WHITE, 2, 3.0f, 5.0f, 40.0f, 110.0f, angle + kPi, 1.0f, 0.0f, 0.25f, 0.4f, VfxLayer::Over, true);
    if (chance(9.0f)) {
        Beat beat(fx, Rnd(fx, 0.05f, 0.15f));
        IceSpike(fx, Add(at, Scale(FromAngle(angle + kPi * 0.5f), Rnd(fx, -26.0f, 26.0f))), Rnd(fx, 34.0f, 48.0f), Rnd(fx, -0.3f, 0.3f), 0.7f);
    }
}

// Frostfall Pounce, the landing: the frost nova with two crowns of spikes, and icicles fall all round.
void FoxFrostfall(EffectsSystem& fx, Vector2 at, float radius) {
    FrostNova(fx, at, radius, 1.0f, 2, 0.03f);
    BeastSignatureHit(fx, Element::Ice, at, Rnd(fx, 0.0f, kTau), std::min(40.0f, radius * 0.3f), 1.4f);
    fx.Sound("beast/impact_heavy", at, 5, 0.9f, 0.0f);
    for (int k = 0; k < 6; ++k) {
        Beat beat(fx, 0.12f + 0.07f * static_cast<float>(k));
        Icefall(fx, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * Rnd(fx, 0.3f, 1.0f))), Rnd(fx, 18.0f, 24.0f));
    }
}

// Polar Bear R Glacier Crush: the ice bear's face roars over it, a giant paw slams the ground, then the
// glacier bursts up in three crowns of spikes, ring after ring, and shatters.
void PolarGlacier(EffectsSystem& fx, Vector2 at, float radius) {
    const Vector2 head = Add(at, Vector2{0.0f, -radius * 0.42f});
    Travel(fx, S::SoftGlow, head, radius * 0.65f, -kPi * 0.5f, 40.0f, 1.0f, Color{140, 222, 255, 255}, 0.8f, VfxLayer::Over, false,
           VfxBlend::Additive, 0.5f, 1.3f, 0.1f);
    Travel(fx, S::IceBear, head, radius * 0.34f, -kPi * 0.5f, 40.0f, 1.0f, WHITE, 0.9f, VfxLayer::Top, false, VfxBlend::Alpha, 1.0f, 1.2f, 0.2f);
    Mark(fx, S::PawPrint, at, radius * 0.42f, Rnd(fx, -0.4f, 0.4f), Color{200, 236, 255, 255}, 0.5f, VfxLayer::Over, 1.1f);
    GroundDecal(fx, S::PawPrint, at, radius * 0.45f, Rnd(fx, -0.4f, 0.4f), Color{120, 186, 232, 255}, 3.2f, 0.8f);
    fx.Sound("beast/roar", at, 5, 0.85f, 0.0f);
    FrostNova(fx, at, radius, 1.25f, 3, 0.08f);
    Beat beat(fx, 0.75f);  // the glacier groans and a last blast of snow goes out
    Gusts(fx, at, 0.0f, kTau, radius * 1.2f, Color{236, 246, 255, 255}, 16, 0.55f);
    Fling(fx, S::IceShard, at, WHITE, 24, 3.0f, 6.5f, radius * 1.4f, radius * 2.4f, 0.0f, kTau, 200.0f, 0.4f, 0.7f, VfxLayer::Over, true);
    fx.Shake(0.16f);
    fx.Sound("ice/fracture_freeze", at, 4, 0.7f, 0.0f);
}

// Snow Leopard R Avalanche Strike, one leg of the chain: an avalanche of snow runs down it, an icy rake and an
// ice explosion on the target, spikes snap up round it; the last target is buried under the avalanche.
void AvalancheBounce(EffectsSystem& fx, Vector2 from, Vector2 to, bool last) {
    const Vector2 d = Sub(to, from);
    const float len = std::max(1.0f, Length(d));
    const float ang = std::atan2(d.y, d.x);
    const Vector2 side{-d.y / len, d.x / len};
    Gusts(fx, from, ang, 0.35f, len, Color{236, 246, 255, 255}, 8, 0.6f);
    for (int k = 1; k <= 4; ++k) {
        const Vector2 p = Add(from, Scale(d, static_cast<float>(k) / 5.0f));
        Beat beat(fx, 0.025f * static_cast<float>(k));
        FrostMist(fx, p, 44.0f, 1);
        IceDust(fx, p, 20.0f, 4);
        Fling(fx, S::IceSnow, p, WHITE, 4, 3.0f, 5.0f, 60.0f, 140.0f, ang, 0.8f, 40.0f, 0.4f, 0.7f);
    }
    {
        Beat beat(fx, 0.12f);
        Mark(fx, S::ClawMarks, to, 38.0f, ang + kPi * 0.5f, Color{200, 240, 255, 255}, 0.5f, VfxLayer::Over, 1.12f);
        IceExplosion(fx, to, 32.0f, 1.3f);
        for (float sign : {-1.0f, 1.0f}) {
            const Vector2 p = Add(to, Scale(side, sign * 26.0f));
            IceSpike(fx, p, Rnd(fx, 52.0f, 66.0f), side.x * sign * 0.35f, 0.8f);
        }
        fx.Sound("beast/claw", to, 3, 0.6f, 0.0f);
    }
    if (!last) return;
    Beat beat(fx, 0.22f);
    FrostNova(fx, to, 150.0f, 1.0f, 2, 0.04f);
    Fling(fx, S::IceCluster1, Sub(to, Vector2{0.0f, 120.0f}), WHITE, 6, 8.0f, 14.0f, 40.0f, 120.0f, kPi * 0.5f, 1.4f, 700.0f, 0.35f, 0.5f);
    for (int k = 0; k < 4; ++k) {
        Beat b2(fx, 0.1f + 0.08f * static_cast<float>(k));
        Icefall(fx, Add(to, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), Rnd(fx, 50.0f, 140.0f))), Rnd(fx, 18.0f, 22.0f));
    }
}

// Reindeer R Northern Stampede, take-off: the aurora flares over the herd, frost bursts under the hooves.
void ReindeerAurora(EffectsSystem& fx, Vector2 at, float angle) {
    for (int k = 0; k < 3; ++k) {
        const Vector2 p = Add(at, Vector2{Rnd(fx, -40.0f, 40.0f), -50.0f - 22.0f * static_cast<float>(k)});
        Travel(fx, S::Aurora, p, 46.0f + 10.0f * static_cast<float>(k), -kPi * 0.5f, 40.0f, 1.0f, WHITE, 0.9f, VfxLayer::Top, false,
               VfxBlend::Additive, 0.75f, 1.3f, 0.2f);
    }
    IceExplosion(fx, at, 30.0f, 1.2f);
    Gusts(fx, at, angle + kPi, 1.3f, 180.0f, Color{200, 255, 236, 255}, 12);
    fx.Sound("beast/aurora", at, 4, 0.7f, 0.0f);
}

// Northern Stampede on the run: ice spikes burst up both sides of the track, aurora ribbons trail behind.
void ReindeerStampedeStep(EffectsSystem& fx, Vector2 at, float angle, float dt) {
    auto chance = [&](float perSecond) { return fx.RandomUnit() < perSecond * dt; };
    const Vector2 back = FromAngle(angle + kPi);
    const Vector2 side{-back.y, back.x};
    for (float sign : {-1.0f, 1.0f}) {
        if (chance(11.0f)) {
            const Vector2 pt = Add(at, Add(Scale(side, sign * Rnd(fx, 40.0f, 64.0f)), Scale(back, Rnd(fx, 0.0f, 20.0f))));
            IceSpike(fx, pt, Rnd(fx, 46.0f, 70.0f), side.x * sign * 0.35f, 0.9f);
        }
    }
    if (chance(6.0f)) {
        Travel(fx, S::Aurora, Add(at, Vector2{0.0f, -46.0f}), Rnd(fx, 34.0f, 46.0f), -kPi * 0.5f, 30.0f, 1.0f, WHITE, 0.8f, VfxLayer::Over, false,
               VfxBlend::Additive, 0.6f, 1.3f, 0.2f);
    }
    if (chance(10.0f)) GroundDecal(fx, S::HoofPrint, Add(at, Scale(side, Rnd(fx, -12.0f, 12.0f))), 12.0f, angle + kPi * 0.5f, Color{150, 206, 236, 255}, 2.2f, 0.6f);
    if (chance(24.0f)) FrostMist(fx, at, 60.0f, 1);
    if (chance(40.0f)) IceDust(fx, at, 30.0f, 3);
}

// Northern Stampede, the end of the run: the frost nova, the aurora bursts up, icicles fall.
void ReindeerFinale(EffectsSystem& fx, Vector2 at, float radius) {
    const float r = std::max(radius, 150.0f);
    FrostNova(fx, at, r, 1.0f, 2, 0.03f);
    for (int k = 0; k < 4; ++k) {
        const Vector2 p = Add(at, Vector2{Rnd(fx, -70.0f, 70.0f), -60.0f - 20.0f * static_cast<float>(k)});
        Travel(fx, S::Aurora, p, 54.0f, -kPi * 0.5f, 50.0f, 1.0f, WHITE, 1.0f, VfxLayer::Top, false, VfxBlend::Additive, 0.75f, 1.35f, 0.2f);
    }
    fx.Sound("beast/impact_heavy", at, 5, 0.9f, 0.0f);
    for (int k = 0; k < 4; ++k) {
        Beat beat(fx, 0.12f + 0.08f * static_cast<float>(k));
        Icefall(fx, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), r * Rnd(fx, 0.3f, 0.9f))), Rnd(fx, 18.0f, 22.0f));
    }
}

// ---- Water ----

// Sea Turtle R Ancient Tide: the shell blazes, three tidal waves roll out, geysers burst round the rim.
void TurtleTide(EffectsSystem& fx, Vector2 at, float radius) {
    Glow(fx, at, radius * 1.2f, Color{72, 160, 250, 255}, 0.5f, 0.5f);
    GroundDecal(fx, S::SoftGlow, at, radius * 1.15f, 0.0f, Color{22, 76, 160, 255}, 2.0f, 0.35f);
    Mark(fx, S::HexShell, at, radius * 0.42f, 0.0f, WHITE, 0.9f, VfxLayer::Over, 1.25f, VfxBlend::Alpha, 0.95f);
    Mark(fx, S::HexShell, at, radius * 0.36f, 0.0f, Color{176, 244, 252, 255}, 0.5f, VfxLayer::Top, 1.35f, VfxBlend::Additive, 0.6f);
    const float rot = Rnd(fx, 0.0f, kTau);
    for (int w = 0; w < 3; ++w) {
        Beat beat(fx, 0.16f * static_cast<float>(w));
        constexpr int n = 11;
        for (int k = 0; k < n; ++k) {
            const float a = rot + static_cast<float>(w) * 0.9f + (static_cast<float>(k) + Rnd(fx, -0.35f, 0.35f)) * kTau / n;
            Beat b2(fx, Rnd(fx, 0.0f, 0.08f));
            Travel(fx, S::WaterWave, Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.1f, 0.3f))),
                   radius * (0.11f + 0.025f * static_cast<float>(w)) * Rnd(fx, 0.75f, 1.2f), a,
                   radius * (2.2f + 0.4f * static_cast<float>(w)) * Rnd(fx, 0.75f, 1.15f), 2.8f, WHITE, Rnd(fx, 0.45f, 0.62f), VfxLayer::Over,
                   true, VfxBlend::Alpha, 0.95f, 1.5f);
        }
        Fling(fx, S::Droplet, at, kSprayBlue, 20, 2.5f, 5.0f, radius * 1.4f, radius * 2.4f, 0.0f, kTau, 260.0f, 0.4f, 0.65f, VfxLayer::Over, true);
        fx.Shake(0.1f);
        fx.Sound("water/splash", at, 4, 0.8f, 0.0f);
    }
    for (int i = 0; i < 10; ++i) {
        const float a = rot + 0.3f + static_cast<float>(i) * kTau / 10.0f;
        const Vector2 p = Add(at, Scale(FromAngle(a), radius * (i % 2 == 0 ? 0.88f : 0.6f)));
        Beat beat(fx, 0.2f + 0.045f * static_cast<float>(i));
        WaterSpout(fx, p, radius * Rnd(fx, 0.4f, 0.52f), 0.9f);
        if (i % 3 == 0) fx.Sound("water/splash", p, 3, 0.55f, 0.0f);
    }
    Beat beat(fx, 0.72f);
    WetGround(fx, at, radius, 8, 3.0f);
    Fling(fx, S::Bubble1, at, Color{190, 236, 255, 255}, 14, 3.0f, 6.0f, 20.0f, 80.0f, 0.0f, kTau, -60.0f, 0.6f, 1.0f);
    fx.Shake(0.18f);
}

// Crocodile R River Ambush: the water darkens and churns into a whirl, then two huge jaws burst up out of it
// and snap shut in the middle, geysers bursting round the rim.
void CrocAmbush(EffectsSystem& fx, Vector2 at, float radius) {
    GroundDecal(fx, S::SoftGlow, at, radius * 1.15f, 0.0f, Color{24, 60, 54, 255}, 1.8f, 0.25f);
    for (int k = 0; k < 12; ++k) {  // the whirl: crests spiralling in
        const float a = static_cast<float>(k) * kTau / 12.0f;
        Travel(fx, S::WaterWave, Add(at, Scale(FromAngle(a), radius * 0.92f)), radius * 0.11f, a + kPi * 0.5f + 0.5f, radius * 1.6f, 2.0f, WHITE,
               0.55f, VfxLayer::Over, true, VfxBlend::Alpha, 0.9f, 1.2f);
    }
    fx.Sound("water/splash", at, 4, 0.7f, 0.0f);
    {
        Beat beat(fx, 0.14f);  // the jaws burst up and snap shut
        const float a = Rnd(fx, 0.0f, kTau);
        for (float sign : {-1.0f, 1.0f}) {
            const float dir = a + (sign > 0.0f ? 0.0f : kPi);
            const Vector2 p = Add(at, Scale(FromAngle(dir), radius * 0.32f));
            Mark(fx, S::KomodoJaw, p, radius * 0.36f, dir + kPi, Color{170, 214, 180, 255}, 0.42f, VfxLayer::Over, 0.74f);
        }
        WaterSpout(fx, at, radius * 0.75f, 0.8f);
        Mark(fx, S::BiteMarks, at, radius * 0.4f, a + kPi * 0.5f, Color{236, 248, 255, 255}, 0.6f, VfxLayer::Over, 1.15f);
        Glow(fx, at, radius * 0.9f, Color{150, 220, 255, 255}, 0.2f, 0.6f);
        Fling(fx, S::Droplet, at, kSprayBlue, 30, 3.0f, 6.0f, radius * 1.4f, radius * 2.4f, 0.0f, kTau, 300.0f, 0.4f, 0.7f, VfxLayer::Over, true);
        fx.Shake(0.26f);
        fx.Sound("beast/bite", at, 5, 0.9f, 0.0f);
        fx.Sound("beast/impact_heavy", at, 5, 0.8f, 0.0f);
    }
    const float rot = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < 8; ++i) {
        const float a = rot + static_cast<float>(i) * kTau / 8.0f;
        Beat beat(fx, 0.26f + 0.04f * static_cast<float>(i));
        WaterSpout(fx, Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.7f, 0.92f))), radius * Rnd(fx, 0.38f, 0.5f), 0.8f);
    }
}

// Octopus R Kraken Embrace: ink bursts out, eight tentacles rear up out of the water round it one after
// another, then they all slam down on the middle, a whirl of water and ink.
void KrakenEmbrace(EffectsSystem& fx, Element e, Vector2 at, float radius) {
    const Pal p = PalOf(e);
    GroundDecal(fx, S::Splash, at, radius * 0.35f, Rnd(fx, 0.0f, kTau), kInkNavy, 3.0f, 0.6f);
    GroundDecal(fx, S::SoftGlow, at, radius * 1.1f, 0.0f, Color{20, 30, 70, 255}, 2.0f, 0.22f);
    for (int k = 0; k < 7; ++k) {  // ink squirted out in splats, not one dark disc
        const float a = Rnd(fx, 0.0f, kTau);
        GroundDecal(fx, S::Splash, Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.25f, 0.6f))), radius * Rnd(fx, 0.1f, 0.16f), a, kInkNavy, 2.6f, 0.6f);
    }
    RollingCloud(fx, at, radius * 1.1f, 8, Color{70, 74, 130, 255}, kInkNavy, Color{20, 22, 50, 255}, 0.3f);
    Fling(fx, S::Droplet, at, Color{60, 64, 120, 255}, 18, 3.0f, 6.0f, radius * 1.0f, radius * 1.8f, 0.0f, kTau, 260.0f, 0.4f, 0.7f, VfxLayer::Over, true);
    fx.Sound("beast/ink", at, 4, 0.7f, 0.0f);
    const float rot = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < 8; ++i) {
        const float a = rot + static_cast<float>(i) * kTau / 8.0f;
        const Vector2 pt = Add(at, Scale(FromAngle(a), radius * 0.8f));
        Beat beat(fx, 0.06f + 0.05f * static_cast<float>(i));
        Upright(fx, S::Tentacle, pt, radius * 0.6f, LeanFrom(at, pt, -0.45f), 0.95f);
        Mark(fx, S::WaterSplash, pt, radius * 0.16f, Rnd(fx, 0.0f, kTau), WHITE, 0.5f, VfxLayer::Under, 1.4f);
        Fling(fx, S::Droplet, pt, kSprayBlue, 8, 2.5f, 5.0f, 80.0f, 180.0f, -kPi * 0.5f, 2.4f, 400.0f, 0.35f, 0.6f, VfxLayer::Over, true);
        if (i % 2 == 0) fx.Sound("beast/tentacle", pt, 3, 0.6f, 0.0f);
    }
    Beat beat(fx, 0.62f);  // the embrace: all eight slam down on the middle
    for (int i = 0; i < 8; ++i) {
        const float a = rot + static_cast<float>(i) * kTau / 8.0f;
        Vector2 prev = Add(at, Scale(FromAngle(a), radius * 0.95f));
        for (int k = 1; k <= 5; ++k) {
            const float t = static_cast<float>(k) / 5.0f;
            const Vector2 pt = Add(at, Scale(FromAngle(a + 0.3f * std::sin(t * kPi)), radius * (0.95f - 0.6f * t)));
            fx.Bolt(prev, pt, p.dark, 18.0f - 8.0f * t, 0.4f);
            fx.Bolt(prev, pt, Color{232, 120, 170, 255}, 12.0f - 5.0f * t, 0.36f);
            if (k % 2 == 1) Mark(fx, S::Sucker, pt, 8.0f - 2.0f * t, a, Color{255, 200, 226, 255}, 0.5f);
            prev = pt;
        }
        Mark(fx, S::WaterSplash, prev, radius * 0.16f, Rnd(fx, 0.0f, kTau), WHITE, 0.45f, VfxLayer::Over, 1.4f);
    }
    Glow(fx, at, radius * 0.8f, Color{120, 190, 255, 255}, 0.25f, 0.35f);
    Fling(fx, S::Droplet, at, kSprayBlue, 30, 3.0f, 6.0f, radius * 1.2f, radius * 2.2f, 0.0f, kTau, 300.0f, 0.4f, 0.7f, VfxLayer::Over, true);
    fx.Shake(0.28f);
    fx.Sound("water/splash", at, 5, 0.9f, 0.0f);
    fx.Sound("beast/impact_heavy", at, 5, 0.85f, 0.0f);
}

// Blue Crab R Tidal Pincers: a tide surges down the fan, two giant pincers swing in from the sides and clash
// in a burst of water, then geysers erupt along the far edge.
void CrabTidalPincers(EffectsSystem& fx, Vector2 origin, float angle, float spread, float range) {
    const Vector2 dir = FromAngle(angle);
    const Vector2 side{-dir.y, dir.x};
    auto at = [&](float rel, float dist) { return Add(origin, Scale(FromAngle(angle + rel * spread), range * dist)); };
    for (int i = 0; i < 12; ++i) {
        const float a = angle + (static_cast<float>(i) / 11.0f - 0.5f) * spread * 0.9f;
        Travel(fx, S::WaterWave, Add(origin, Scale(FromAngle(a), range * 0.15f)), range * 0.1f, a, range * 2.2f, 2.6f, WHITE, 0.55f, VfxLayer::Over,
               true, VfxBlend::Alpha, 0.95f, 1.5f);
    }
    Gusts(fx, origin, angle, spread * 0.8f, range, Color{190, 236, 255, 255}, 12, 0.5f);
    Fling(fx, S::Droplet, at(0.0f, 0.3f), kSprayBlue, 20, 2.5f, 5.0f, range * 1.2f, range * 2.0f, angle, spread * 0.8f, 200.0f, 0.4f, 0.65f,
          VfxLayer::Over, true);
    const Vector2 clash = at(0.0f, 0.62f);
    for (float sign : {-1.0f, 1.0f}) {  // the pincers swing in
        const Vector2 start = Add(clash, Scale(side, sign * range * 0.44f));
        const Vector2 to = Sub(clash, start);
        Travel(fx, S::Pincer, start, range * 0.24f, std::atan2(to.y, to.x), range * 1.5f, 3.2f, WHITE, 0.34f, VfxLayer::Over, true,
               VfxBlend::Alpha, 1.0f, 1.0f, 0.15f);
    }
    fx.Sound("beast/pincer", clash, 5, 0.8f, 0.0f);
    {
        Beat beat(fx, 0.22f);  // the clash
        for (float sign : {-1.0f, 1.0f}) {
            Mark(fx, S::Pincer, Add(clash, Scale(side, sign * range * 0.12f)), range * 0.22f, angle - sign * 0.55f, WHITE, 0.45f,
                 VfxLayer::Over, 1.0f);
        }
        Glow(fx, clash, range * 0.6f, Color{170, 230, 255, 255}, 0.2f, 0.75f);
        WaterSpout(fx, clash, range * 0.55f, 0.85f);
        Mark(fx, S::WaterSplash, clash, range * 0.26f, Rnd(fx, 0.0f, kTau), WHITE, 0.5f, VfxLayer::Over, 1.5f);
        Fling(fx, S::Droplet, clash, kSprayBlue, 30, 3.0f, 6.0f, range * 0.9f, range * 1.6f, 0.0f, kTau, 320.0f, 0.4f, 0.7f, VfxLayer::Over, true);
        fx.Shake(0.26f);
        fx.Sound("water/splash", clash, 5, 0.9f, 0.0f);
        fx.Sound("beast/impact_heavy", clash, 5, 0.8f, 0.0f);
    }
    for (int i = 0; i < 5; ++i) {
        Beat beat(fx, 0.3f + 0.05f * static_cast<float>(i));
        const float rel = (static_cast<float>(i) / 4.0f - 0.5f) * 0.8f;
        WaterSpout(fx, at(rel, 0.9f), range * Rnd(fx, 0.34f, 0.44f), 0.8f);
    }
    WetGround(fx, at(0.0f, 0.6f), range * 0.6f, 6, 2.6f);
}

// ---- Earth ----

// Waves of rock spikes going out from the middle, a ring per beat.
void SpikeWaves(EffectsSystem& fx, Vector2 at, float radius, int waves, float t0, float step, float tall) {
    const float rot = Rnd(fx, 0.0f, kTau);
    for (int w = 0; w < waves; ++w) {
        const float t = waves == 1 ? 1.0f : static_cast<float>(w) / static_cast<float>(waves - 1);
        const float rr = radius * (0.34f + 0.58f * t);
        const int n = 5 + 4 * w;
        {
            Beat beat(fx, t0 + step * static_cast<float>(w));
            Dust(fx, at, rr, 10, kEarthDust);
            Glow(fx, at, rr * 1.1f, Color{255, 214, 140, 255}, 0.18f, 0.3f);
            fx.Shake(0.12f);
            fx.Sound("earth/slam", at, 4, 0.6f, 0.0f);
        }
        for (int k = 0; k < n; ++k) {
            const float a = rot + static_cast<float>(w) * 0.35f + static_cast<float>(k) * kTau / static_cast<float>(n) + Rnd(fx, -0.12f, 0.12f);
            const Vector2 p = Add(at, Scale(FromAngle(a), rr * Rnd(fx, 0.9f, 1.08f)));
            Beat beat(fx, t0 + step * static_cast<float>(w) + 0.012f * static_cast<float>(k));
            RockSpike(fx, p, radius * tall * (0.85f + 0.3f * t) * Rnd(fx, 0.85f, 1.1f), LeanFrom(at, p, 0.3f), 1.05f);
        }
    }
}

// Boulders thrown up and a dust cloud rolling out: the tail of every earth Ultimate.
void EarthFallout(EffectsSystem& fx, Vector2 at, float radius, int rocks) {
    Fling(fx, S::EarthRock, at, WHITE, rocks, 7.0f, 13.0f, radius * 0.9f, radius * 1.8f, -kPi * 0.5f, kTau, 440.0f, 0.6f, 0.95f, VfxLayer::Over, false,
          7.0f);
    Fling(fx, S::Debris, at, kRockBrown, rocks * 2, 2.5f, 5.0f, radius * 1.0f, radius * 2.0f, 0.0f, kTau, 440.0f, 0.4f, 0.7f, VfxLayer::Over, false,
          9.0f);
    RollingCloud(fx, at, radius * 1.1f, 10, Color{226, 208, 170, 255}, kEarthDust, Color{150, 124, 90, 255}, 0.32f);
}

// Wild Boar R Stampede Quake: the tusks slam the ground, the herd stamps and the ground bursts up in three
// waves of rock spikes, boulders and dust.
void BoarQuake(EffectsSystem& fx, Vector2 at, float radius, float duration) {
    Glow(fx, at, radius * 0.8f, Color{246, 206, 128, 255}, 0.3f, 0.45f);
    BeastSignatureHit(fx, Element::Earth, at, Rnd(fx, 0.0f, kTau), radius * 0.35f, 1.6f);
    CrackField(fx, at, radius, 10, duration);
    fx.Shake(0.28f);
    fx.Sound("beast/stomp", at, 5, 0.9f, 0.0f);
    SpikeWaves(fx, at, radius, 3, 0.06f, 0.16f, 0.46f);
    for (int w = 0; w < 3; ++w) {
        Beat beat(fx, 0.06f + 0.16f * static_cast<float>(w));
        Prints(fx, S::HoofPrint, at, radius * (0.4f + 0.28f * static_cast<float>(w)), 5, radius * 0.08f, Color{92, 66, 40, 255}, duration);
        fx.Sound("beast/stomp", at, 3, 0.6f, 0.0f);
    }
    Beat beat(fx, 0.12f);
    EarthFallout(fx, at, radius, 12);
}

// Rhinoceros R Earthshaker, take-off: the ground splits under the first stride.
void RhinoLaunch(EffectsSystem& fx, Vector2 at, float angle) {
    CrackField(fx, at, 80.0f, 4, 1.8f);
    Dust(fx, at, 70.0f, 12, kEarthDust);
    Fling(fx, S::Debris, at, kRockBrown, 12, 2.5f, 5.0f, 120.0f, 240.0f, angle + kPi, 1.4f, 420.0f, 0.4f, 0.65f, VfxLayer::Over, false, 9.0f);
    RockSpike(fx, Add(at, Scale(FromAngle(angle + kPi), 30.0f)), 60.0f, 0.0f, 0.8f);
    fx.Shake(0.12f);
    fx.Sound("earth/slam", at, 4, 0.7f, 0.0f);
}

// Earthshaker on the run: rock spikes tear up both sides of the track, cracks, a wall of dust.
void RhinoRuptureStep(EffectsSystem& fx, Vector2 at, float angle, float dt) {
    auto chance = [&](float perSecond) { return fx.RandomUnit() < perSecond * dt; };
    const Vector2 back = FromAngle(angle + kPi);
    const Vector2 side{-back.y, back.x};
    for (float sign : {-1.0f, 1.0f}) {
        if (chance(12.0f)) {
            const Vector2 pt = Add(at, Add(Scale(side, sign * Rnd(fx, 44.0f, 66.0f)), Scale(back, Rnd(fx, 0.0f, 20.0f))));
            RockSpike(fx, pt, Rnd(fx, 66.0f, 92.0f), side.x * sign * 0.32f, 0.9f);
        }
    }
    if (chance(14.0f)) GroundDecal(fx, S::EarthCracks, at, Rnd(fx, 24.0f, 36.0f), angle, WHITE, 2.2f, 0.7f);
    if (chance(30.0f)) Fling(fx, S::Debris, at, kRockBrown, 2, 2.0f, 4.5f, 70.0f, 160.0f, -kPi * 0.5f, 2.0f, 420.0f, 0.3f, 0.5f, VfxLayer::Over, false, 8.0f);
    if (chance(20.0f)) Dust(fx, at, 40.0f, 2, kEarthDust);
}

// Earthshaker, the slam at the end: the ground caves in, two waves of rock spikes, boulders, an aftershock.
void RhinoEarthshaker(EffectsSystem& fx, Vector2 at, float radius) {
    Glow(fx, at, radius * 0.9f, Color{255, 214, 140, 255}, 0.25f, 0.5f);
    GroundDecal(fx, S::SoftGlow, at, radius * 1.1f, 0.0f, Color{70, 50, 30, 255}, 2.6f, 0.25f);
    BeastSignatureHit(fx, Element::Earth, at, Rnd(fx, 0.0f, kTau), radius * 0.35f, 1.6f);
    CrackField(fx, at, radius, 12, 3.0f);
    Eruption(fx, Element::Earth, at, radius * 0.6f, 8, radius * 0.16f);
    fx.Shake(0.34f);
    fx.Sound("beast/impact_heavy", at, 5, 1.0f, 0.0f);
    fx.Sound("earth/slam", at, 5, 0.9f, 0.0f);
    SpikeWaves(fx, at, radius, 2, 0.04f, 0.16f, 0.5f);
    {
        Beat beat(fx, 0.08f);
        EarthFallout(fx, at, radius, 14);
    }
    Beat beat(fx, 0.5f);  // aftershock
    CrackField(fx, at, radius * 1.2f, 8, 2.2f);
    Dust(fx, at, radius, 14, kEarthDust);
    fx.Shake(0.14f);
    fx.Sound("earth/slam", at, 4, 0.6f, 0.0f);
}

// Elephant R Titan Quake: four colossal stomps one after another round the elephant, each cracking the
// ground and thrusting up spikes, then the whole field erupts.
void TitanQuake(EffectsSystem& fx, Vector2 at, float radius) {
    fx.Sound("beast/trumpet", at, 5, 0.85f, 0.0f);
    const float rot = Rnd(fx, 0.0f, kTau);
    for (int s = 0; s < 4; ++s) {
        const float a = rot + static_cast<float>(s) * kTau / 4.0f;
        const Vector2 p = Add(at, Scale(FromAngle(a), radius * 0.36f));
        Beat beat(fx, 0.18f * static_cast<float>(s));
        GroundDecal(fx, S::RoundPrint, p, radius * 0.16f, Rnd(fx, 0.0f, kTau), Color{88, 66, 42, 255}, 3.2f, 0.6f);
        Glow(fx, p, radius * 0.35f, Color{246, 206, 128, 255}, 0.2f, 0.4f);
        CrackField(fx, p, radius * 0.45f, 4, 2.8f);
        Dust(fx, p, radius * 0.42f, 10, kEarthDust);
        for (int k = 0; k < 4; ++k) {
            const float b = a + static_cast<float>(k) * kTau / 4.0f + 0.4f;
            const Vector2 q = Add(p, Scale(FromAngle(b), radius * 0.2f));
            Beat b2(fx, 0.03f + 0.012f * static_cast<float>(k));
            RockSpike(fx, q, radius * Rnd(fx, 0.26f, 0.32f), LeanFrom(p, q, 0.3f), 0.9f);
        }
        fx.Shake(0.15f);
        fx.Sound("beast/stomp", p, 5, 0.85f, 0.0f);
        fx.Sound("earth/slam", p, 4, 0.6f, 0.0f);
    }
    Beat beat(fx, 0.78f);  // the field erupts
    for (int k = 0; k < 14; ++k) {
        const float a = rot + 0.2f + static_cast<float>(k) * kTau / 14.0f;
        const Vector2 p = Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.78f, 0.95f)));
        Beat b2(fx, 0.02f * static_cast<float>(k));
        RockSpike(fx, p, radius * Rnd(fx, 0.4f, 0.48f), LeanFrom(at, p, 0.3f), 1.05f);
    }
    Eruption(fx, Element::Earth, at, radius * 0.6f, 10, radius * 0.13f);
    EarthFallout(fx, at, radius, 16);
    Fling(fx, S::Leaf, at, WHITE, 12, 4.0f, 7.0f, radius * 0.8f, radius * 1.6f, 0.0f, kTau, 60.0f, 0.6f, 0.9f, VfxLayer::Over, false, 6.0f);
    fx.Shake(0.3f);
    fx.Sound("beast/impact_heavy", at, 5, 1.0f, 0.0f);
}

// Armadillo R Burrow Eruption, underground: a mound of earth rolling along, cracks and clods.
void ArmadilloBurrowStep(EffectsSystem& fx, Vector2 at, float angle, float dt) {
    auto chance = [&](float perSecond) { return fx.RandomUnit() < perSecond * dt; };
    if (chance(26.0f)) Dust(fx, at, 34.0f, 2, kEarthDust);
    if (chance(16.0f)) GroundDecal(fx, S::EarthCracks, at, Rnd(fx, 22.0f, 32.0f), angle, WHITE, 2.0f, 0.7f);
    if (chance(26.0f)) Fling(fx, S::Debris, at, kRockBrown, 3, 2.0f, 4.5f, 70.0f, 160.0f, -kPi * 0.5f, 2.2f, 420.0f, 0.3f, 0.5f, VfxLayer::Over, false, 8.0f);
    if (chance(8.0f)) Fling(fx, S::EarthRock, at, WHITE, 1, 4.0f, 6.0f, 80.0f, 160.0f, -kPi * 0.5f, 1.6f, 440.0f, 0.4f, 0.6f, VfxLayer::Over, false, 7.0f);
}

// Burrow Eruption, the eruption: the ground bulges, then bursts; a cluster of spikes in the middle and lines
// of spikes racing out like a star, boulders and dust.
void ArmadilloEruption(EffectsSystem& fx, Vector2 at, float radius) {
    Glow(fx, at, radius * 0.7f, Color{246, 206, 128, 255}, 0.25f, 0.45f);
    Dust(fx, at, radius * 0.5f, 10, kEarthDust);
    CrackField(fx, at, radius * 0.7f, 6, 3.0f);
    fx.Sound("beast/dig", at, 4, 0.8f, 0.0f);
    {
        Beat beat(fx, 0.08f);
        Fling(fx, S::EarthRock, at, WHITE, 18, 5.0f, 9.0f, radius * 1.2f, radius * 2.0f, -kPi * 0.5f, 2.4f, 520.0f, 0.55f, 0.9f, VfxLayer::Over, false,
              7.0f);
        for (int k = 0; k < 3; ++k) {
            const float a = static_cast<float>(k) * kTau / 3.0f + Rnd(fx, -0.2f, 0.2f);
            const Vector2 p = Add(at, Scale(FromAngle(a), radius * 0.26f));
            RockSpike(fx, p, radius * Rnd(fx, 0.52f, 0.62f), LeanFrom(at, p, 0.4f), 1.0f);
        }
        Glow(fx, at, radius * 1.0f, Color{255, 226, 160, 255}, 0.16f, 0.6f);
        fx.Shake(0.32f);
        fx.Sound("earth/slam", at, 5, 1.0f, 0.0f);
        fx.Sound("beast/impact_heavy", at, 5, 0.9f, 0.0f);
    }
    const float rot = Rnd(fx, 0.0f, kTau);
    for (int line = 0; line < 6; ++line) {
        const float a = rot + static_cast<float>(line) * kTau / 6.0f;
        for (int j = 0; j < 3; ++j) {
            const Vector2 p = Add(at, Scale(FromAngle(a + Rnd(fx, -0.08f, 0.08f)), radius * (0.42f + 0.22f * static_cast<float>(j))));
            Beat beat(fx, 0.14f + 0.07f * static_cast<float>(j));
            RockSpike(fx, p, radius * (0.42f - 0.04f * static_cast<float>(j)), LeanFrom(at, p, 0.3f), 0.95f);
        }
    }
    Beat beat(fx, 0.16f);
    EarthFallout(fx, at, radius, 12);
}

// ---- Poison (deadly air) ----

// Scorpion R Venom Eruption: the ground dies under it (a dark stain, miasma rolling low), stingers stab up
// on a spiral, skulls of miasma rise one after another, then a great skull and a venom burst.
void ScorpionDeath(EffectsSystem& fx, Vector2 at, float radius, float duration) {
    GroundDecal(fx, S::SoftGlow, at, radius * 1.15f, 0.0f, kMiasma2, duration + 0.5f, 0.26f);
    Miasma(fx, at, radius, 16);
    Glow(fx, at, radius * 0.5f, Color{170, 230, 90, 255}, 0.3f, 0.3f);
    fx.Sound("beast/hiss", at, 4, 0.7f, 0.0f);
    const float rot = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < 10; ++i) {
        const float a = rot + static_cast<float>(i) * 2.4f;
        const Vector2 p = Add(at, Scale(FromAngle(a), radius * (0.25f + 0.6f * std::sqrt(static_cast<float>(i) / 9.0f))));
        Beat beat(fx, 0.05f + 0.05f * static_cast<float>(i));
        Mark(fx, S::Stinger, p, radius * 0.17f, -kPi * 0.5f + Rnd(fx, -0.4f, 0.4f), WHITE, 0.55f, VfxLayer::Over, 1.1f);
        GroundDecal(fx, S::Splash, p, radius * 0.1f, Rnd(fx, 0.0f, kTau), Color{110, 60, 160, 255}, duration, 0.6f);
        Fling(fx, S::Droplet, p, Color{190, 242, 96, 255}, 6, 2.5f, 4.5f, 90.0f, 190.0f, -kPi * 0.5f, 1.0f, 420.0f, 0.35f, 0.6f, VfxLayer::Over, true);
        ToxinSmoke(fx, p, 14.0f, 1);
        if (i % 3 == 0) fx.Sound("beast/sting", p, 3, 0.55f, 0.0f);
    }
    for (int k = 0; k < 5; ++k) {
        Beat beat(fx, 0.2f + 0.12f * static_cast<float>(k));
        DeathSkullRise(fx, Add(at, Scale(FromAngle(rot + 1.3f * static_cast<float>(k)), radius * Rnd(fx, 0.3f, 0.75f))), radius * 0.12f);
    }
    Beat beat(fx, 0.68f);
    DeathSkullRise(fx, at, radius * 0.24f);
    Fling(fx, S::Droplet, at, Color{190, 242, 96, 255}, 24, 3.0f, 5.5f, radius * 1.0f, radius * 1.8f, 0.0f, kTau, 280.0f, 0.4f, 0.7f, VfxLayer::Over, true);
    Miasma(fx, at, radius, 10);
    fx.Shake(0.15f);
    fx.Sound("poison/poison_orb_burst", at, 5, 0.8f, 0.0f);
}

// Tarantula R Silk Cocoon: a deathly gloom under the web, silk thrown out in three volleys, venom dripping,
// skulls of miasma rising out of the web.
void TarantulaDeath(EffectsSystem& fx, Vector2 at, float radius) {
    GroundDecal(fx, S::SoftGlow, at, radius * 1.15f, 0.0f, kMiasma2, 3.0f, 0.24f);
    Miasma(fx, at, radius, 8);
    for (int v = 1; v < 3; ++v) {
        Beat beat(fx, 0.15f * static_cast<float>(v));
        SilkThreads(fx, at, radius, 12);
        fx.Sound("beast/web", at, 3, 0.5f, 0.0f);
    }
    Fling(fx, S::Droplet, at, Color{190, 242, 96, 255}, 16, 2.5f, 4.5f, radius * 0.6f, radius * 1.2f, 0.0f, kTau, 300.0f, 0.4f, 0.7f, VfxLayer::Over, true);
    const float rot = Rnd(fx, 0.0f, kTau);
    for (int k = 0; k < 4; ++k) {
        Beat beat(fx, 0.25f + 0.1f * static_cast<float>(k));
        DeathSkullRise(fx, Add(at, Scale(FromAngle(rot + static_cast<float>(k) * kTau / 4.0f), radius * 0.55f)), radius * 0.12f);
    }
    Beat beat(fx, 0.62f);
    DeathSkullRise(fx, at, radius * 0.22f);
    Miasma(fx, at, radius * 0.8f, 8);
    fx.Shake(0.12f);
}

// Poison Dart Frog R Toxic Monsoon: the sky darkens over the storm, azure rot rolls low, skulls of toxin rise.
void FrogMonsoonDeath(EffectsSystem& fx, Vector2 at, float radius, float duration) {
    GroundDecal(fx, S::SoftGlow, at, radius * 1.15f, 0.0f, Color{14, 18, 44, 255}, duration, 0.22f);
    RollingCloud(fx, at, radius * 1.15f, 10, Color{70, 86, 120, 255}, Color{34, 40, 70, 255}, Color{14, 18, 34, 255}, 0.26f);
    for (int k = 0; k < 3; ++k) {
        Beat beat(fx, 0.15f + 0.15f * static_cast<float>(k));
        DeathSkullRise(fx, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * Rnd(fx, 0.1f, 0.5f))), radius * 0.14f, Color{170, 200, 255, 255});
    }
}

// Komodo R Primal Frenzy, the deadly finish: a black-green rot under the kill, a great skull rising.
void KomodoDeath(EffectsSystem& fx, Vector2 at, float radius) {
    GroundDecal(fx, S::SoftGlow, at, radius * 1.1f, 0.0f, Color{20, 24, 8, 255}, 3.0f, 0.26f);
    for (int k = 0; k < 3; ++k) {
        Beat beat(fx, 0.25f + 0.22f * static_cast<float>(k));
        DeathSkullRise(fx, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * Rnd(fx, 0.4f, 0.8f))), radius * 0.11f, Color{210, 230, 150, 255});
    }
    Beat beat(fx, 0.95f);
    DeathSkullRise(fx, at, radius * 0.26f, Color{210, 230, 150, 255});
    RollingCloud(fx, at, radius * 1.1f, 10, Color{90, 100, 44, 255}, Color{50, 56, 22, 255}, Color{20, 22, 10, 255}, 0.3f);
}
}  // namespace

void BeastCone(EffectsSystem& fx, const std::string& style, Element e, Vector2 origin, float angle, float spread, float range) {
    if (IsMythicFx(style)) { MythicCone(fx, style, origin, angle, spread, range); return; }
    const Pal p = PalOf(e);
    const std::string& id = g_signature;
    const Vector2 dir = FromAngle(angle);
    const Vector2 side{-dir.y, dir.x};
    auto at = [&](float rel, float dist) { return Add(origin, Scale(FromAngle(angle + rel * spread), range * dist)); };
    if (id == "bengal_tiger") {
        if (style == "maul") TigerMaul(fx, origin, angle, spread, range);
        else TigerSwipe(fx, origin, angle, range);
    } else if (id == "lion") {
        // Sun Roar: the burning mane is thrown down the fan with the roar, sunlight and flame on the gust.
        Travel(fx, S::ManeFlare, Add(origin, Scale(dir, range * 0.15f)), range * 0.2f, angle, range * 2.6f, 3.2f, WHITE, 0.6f,
               VfxLayer::Over, true, VfxBlend::Alpha, 1.0f, 1.6f);
        Gusts(fx, origin, angle, spread * 0.85f, range, Color{255, 226, 140, 255}, 14);
        FlameTongues(fx, Add(origin, Scale(dir, range * 0.2f)), 16, 10.0f, range * 0.04f, range * 0.07f, angle, spread * 0.8f,
                     range * 1.8f, range * 2.6f, 0.4f, 0.55f, -40.0f, 3.0f);
        Fling(fx, S::Star4, at(0.0f, 0.6f), Color{255, 236, 150, 255}, 10, 3.0f, 6.0f, 20.0f, 70.0f, angle, spread, -40.0f, 0.5f, 0.8f);
        for (float rel : {-0.3f, 0.0f, 0.3f}) ElementGround(fx, e, at(rel, 0.7f), range * 0.16f, 2.2f);
    } else if (style == "trumpet") {
        // Elephant: the blast blows dust and leaves down the fan.
        Gusts(fx, origin, angle, spread * 0.8f, range, Color{240, 226, 196, 255}, 12, 0.6f);
        VfxSpec gust;
        gust.sprite = S::Dust;
        gust.layer = VfxLayer::Under;
        gust.color0 = gust.color1 = gust.color2 = Color{214, 192, 150, 255};
        gust.alpha0 = 0.7f;
        gust.alpha1 = 0.4f;
        gust.alpha2 = 0.0f;
        gust.sizeMin = range * 0.06f;
        gust.sizeMax = range * 0.11f;
        gust.sizeEnd = 2.0f;
        gust.speedMin = range * 1.0f;
        gust.speedMax = range * 1.9f;
        gust.drag = 2.6f;
        gust.direction = angle;
        gust.spread = spread * 0.8f;
        gust.lifeMin = 0.45f;
        gust.lifeMax = 0.75f;
        gust.essential = true;
        fx.Emit(gust, Add(origin, Scale(dir, range * 0.15f)), 16);
        Fling(fx, S::Leaf, Add(origin, Scale(dir, range * 0.15f)), WHITE, 10, 4.0f, 7.0f, range * 1.2f, range * 2.2f, angle,
              spread * 0.8f, 0.0f, 0.5f, 0.8f, VfxLayer::Over, false, 7.0f);
        Fling(fx, S::Debris, Add(origin, Scale(dir, range * 0.3f)), Color{150, 120, 84, 255}, 6, 2.5f, 5.0f, range * 1.0f,
              range * 1.8f, angle, spread * 0.7f, 200.0f, 0.4f, 0.6f, VfxLayer::Over, false, 8.0f);
    } else {
        // The pet's own marks spread across the fan (tails sweep their element instead; the marks land on
        // the targets themselves, SkillSystem Cone).
        // Hair Flick: tufts, no silk; Tempest Wings: its own lightning.
        const int n = (style == "tail" || style == "spit" || style == "wing") ? 0 : spread > 1.9f ? 4 : 3;
        for (int i = 0; i < n; ++i) {
            const float rel = (static_cast<float>(i) + 0.5f) / static_cast<float>(n) - 0.5f;
            BeastSignatureHit(fx, e, at(rel * 0.8f, i % 2 == 0 ? 0.55f : 0.78f), angle + rel * spread, range * 0.17f, 1.3f);
        }
        if (style == "tail") {
            // A tail sweep: the element swept sideways across the fan, a gouge left on the ground.
            for (int i = 0; i < 9; ++i) {
                const float rel = static_cast<float>(i) / 8.0f - 0.5f;
                const Vector2 pt = at(rel * 0.9f, 0.62f + 0.1f * std::sin(static_cast<float>(i)));
                const float tangent = angle + rel * spread + kPi * 0.5f;
                if (e == Element::Ice) {
                    Fling(fx, S::IceSnow, pt, WHITE, 3, 3.0f, 6.0f, range * 0.8f, range * 1.4f, tangent, 0.6f, 30.0f, 0.4f, 0.6f);
                } else if (e == Element::Water) {
                    Fling(fx, S::Droplet, pt, Color{150, 176, 120, 255}, 3, 2.5f, 5.0f, range * 0.8f, range * 1.4f, tangent, 0.6f,
                          200.0f, 0.35f, 0.55f, VfxLayer::Over, true);
                } else {
                    Fling(fx, S::Droplet, pt, Color{196, 214, 90, 255}, 2, 2.5f, 4.5f, range * 0.6f, range * 1.2f, tangent, 0.6f,
                          240.0f, 0.35f, 0.55f, VfxLayer::Over, true);
                }
                if (i % 2 == 0) Dust(fx, pt, range * 0.2f, 1, e == Element::Ice ? Color{236, 246, 255, 255} : Color{186, 168, 130, 255});
            }
            // The sweep itself: crests / gusts / drool flung sideways across the whole fan.
            for (int i = 0; i < 6; ++i) {
                const float rel = static_cast<float>(i) / 5.0f - 0.5f;
                const Vector2 pt = at(rel * 0.85f, 0.45f + 0.25f * static_cast<float>(i % 2));
                const float tangent = angle + rel * spread + kPi * 0.5f;
                if (e == Element::Ice) {
                    Travel(fx, S::IceWind, pt, range * 0.13f, tangent, range * 1.6f, 3.0f, Color{236, 248, 255, 255}, 0.42f, VfxLayer::Over,
                           true, VfxBlend::Alpha, 0.85f, 1.5f);
                } else if (e == Element::Water) {
                    Travel(fx, S::WaterWave, pt, range * 0.1f, tangent, range * 1.4f, 3.0f, WHITE, 0.45f, VfxLayer::Over, true,
                           VfxBlend::Alpha, 0.95f, 1.3f);
                } else {
                    Fling(fx, S::Mist, pt, Color{150, 170, 70, 255}, 1, range * 0.06f, range * 0.1f, range * 0.6f, range * 1.0f, tangent, 0.4f,
                          -10.0f, 0.6f, 0.9f, VfxLayer::Over);
                }
            }
            if (e == Element::Ice) FrostMist(fx, at(0.0f, 0.6f), range * 0.9f, 7);
        } else if (style == "gore") {
            // Horn Toss: stone horns burst up along the charge line.
            for (float d : {0.35f, 0.6f, 0.85f}) {
                Mark(fx, S::EarthPillar, Add(origin, Scale(dir, range * d)), range * (0.1f + 0.06f * d), 0.0f, WHITE, 0.55f, VfxLayer::Over, 0.9f);
            }
            Fling(fx, S::Debris, at(0.0f, 0.6f), Color{150, 120, 84, 255}, 10, 3.0f, 7.0f, 120.0f, 260.0f, -kPi * 0.5f, 2.0f, 420.0f,
                  0.45f, 0.75f, VfxLayer::Over, false, 9.0f);
        } else if (style == "pincer" && id == "blue_crab" && g_ultimate) {
            CrabTidalPincers(fx, origin, angle, spread, range);
        } else if (style == "pincer" && id == "blue_crab") {
            // Tidal Pincers: two giant claws close over the fan, a wall of spray between them.
            for (float sign : {-1.0f, 1.0f}) {
                Mark(fx, S::Pincer, Add(at(0.0f, 0.62f), Scale(side, sign * range * 0.18f)), range * 0.2f, angle - sign * 0.55f,
                     WHITE, 0.5f, VfxLayer::Over, 1.0f);
            }
            for (float rel : {-0.35f, -0.12f, 0.12f, 0.35f}) Burst(fx, Element::Water, at(rel, 0.8f), range * 0.12f, 0.5f);
        } else if (style == "pincer") {
            // Scorpion Pincer Crush: sand thrown up where the pincers slam, venom beads on it.
            Dust(fx, at(0.0f, 0.6f), range * 0.6f, 10, Color{226, 200, 150, 255});
            for (float rel : {-0.25f, 0.25f}) GroundDecal(fx, S::Splash, at(rel, 0.7f), range * 0.12f, Rnd(fx, 0.0f, kTau), Color{150, 80, 210, 255}, 1.8f, 0.6f);
        } else if (style == "burrow") {
            // Dust Kick: a spray of dirt and clods down the fan.
            Gusts(fx, origin, angle, spread * 0.8f, range, Color{214, 186, 140, 255}, 8, 0.5f);
            Dust(fx, at(0.0f, 0.5f), range * 0.6f, 14, Color{196, 166, 120, 255});
            Fling(fx, S::Debris, Add(origin, Scale(dir, range * 0.2f)), Color{132, 100, 64, 255}, 14, 2.5f, 6.0f, range * 1.2f,
                  range * 2.2f, angle, spread * 0.8f, 260.0f, 0.4f, 0.65f, VfxLayer::Over, false, 9.0f);
        } else if (style == "wing") {
            EagleTempest(fx, origin, angle, spread, range);
        } else if (style == "spit") {
            HairFlick(fx, origin, angle, spread, range);
        } else if (id == "jaguar") {
            for (float rel : {-0.3f, 0.3f}) Forks(fx, at(rel, 0.65f), 4, range * 0.16f, 3.0f, 0.22f, Rnd(fx, 0.0f, kTau));
        }
        if (style != "spit" && style != "wing") {
            for (float rel : {-0.3f, 0.0f, 0.3f}) ElementGround(fx, e, at(rel, rel == 0.0f ? 0.75f : 0.55f), range * 0.15f, 2.0f);
        }
    }
    if (style == "ink") {
        for (int i = 0; i < 5; ++i) {
            const float a = angle + (static_cast<float>(i) / 4.0f - 0.5f) * spread * 0.8f;
            GroundDecal(fx, S::Puddle, Add(origin, Scale(FromAngle(a), range * 0.6f)), range * 0.16f, a, Color{40, 44, 86, 255}, 2.2f, 0.7f);
        }
    }
    if (style != "spit") Atmos(fx, e, Add(origin, Scale(dir, range * 0.6f)), range * 0.45f, 1.0f);  // Hair Flick has its own rust haze
    if (BeastHeavy(style) && id != "bengal_tiger") {
        Dust(fx, Add(origin, Scale(dir, range * 0.4f)), range * 0.5f, 8, DustTint(e));
        fx.Shake(0.07f);
    }
    (void)p;
    fx.Sound(BodySound(style), origin, 4, 0.85f, 0.08f);
    fx.Sound(ElementBigSound(e), Add(origin, Scale(dir, range * 0.5f)), 3, 0.55f, 0.08f);
}

// A blow that hits the ground (cracks, dust, debris). Energy and water bursts use EnergyBurst instead.
bool GroundBlow(const std::string& style, Element e) {
    if (Is(style, {"stomp", "quake", "maul", "gore", "charge", "burrow", "trunk", "frenzy", "pincer", "claw"})) return true;
    return style == "shell" && e != Element::Water;
}

// Element burst with no ground damage: forked arcs for lightning, splashes for water (no rings).
void EnergyBurst(EffectsSystem& fx, const std::string& style, Element e, Vector2 at, float radius, float life) {
    if (e == Element::Lightning) {
        RadialForks(fx, at, radius, 9, life);
        GroundDecal(fx, S::Scorch, at, radius * 0.45f, 0.0f, Color{60, 70, 110, 255}, life * 2.5f, 0.35f);
    } else if (e == Element::Water) {
        Fling(fx, S::Droplet, at, Color{176, 236, 255, 255}, 14, 2.5f, 5.0f, radius * 1.2f, radius * 2.2f, 0.0f, kTau, 200.0f, 0.35f, 0.55f,
              VfxLayer::Over, true);
    } else if (e == Element::Fire) {
        GroundDecal(fx, S::Scorch, at, radius * 0.9f, 0.0f, WHITE, life * 3.5f, 0.8f);
    }
    Eruption(fx, e, at, radius, 9, radius * 0.12f);
    if (style == "ink") GroundDecal(fx, S::Puddle, at, radius * 0.8f, 0.0f, Color{34, 38, 78, 255}, life * 3.0f, 0.6f);
}

void BeastPulse(EffectsSystem& fx, const std::string& style, Element e, Vector2 at, float radius) {
    if (IsMythicFx(style)) { MythicPulse(fx, style, at, radius); return; }
    const std::string& id = g_signature;
    if (id == "bengal_tiger") {
        TigerRoar(fx, at, radius);
    } else if (id == "polar_bear") {
        // Maul Slam: a huge frosted paw print and a crown of ice spikes bursting up round it.
        GroundDecal(fx, S::PawPrint, at, radius * 0.42f, Rnd(fx, -0.4f, 0.4f), Color{120, 186, 232, 255}, 2.6f, 0.75f);
        Eruption(fx, e, at, radius, 11, radius * 0.13f);
        GroundDecal(fx, S::IceFrost, at, radius * 0.95f, Rnd(fx, 0.0f, kTau), Color{210, 240, 255, 255}, 2.4f, 0.6f);
        Dust(fx, at, radius, 12, Color{236, 246, 255, 255});
        fx.Shake(0.1f);
    } else if (id == "sea_turtle") {
        // Tide Slam: the shell plates flash and the sea bursts up round the turtle.
        Mark(fx, S::HexShell, at, radius * 0.36f, 0.0f, WHITE, 0.55f, VfxLayer::Over, 1.15f, VfxBlend::Alpha, 0.9f);
        Eruption(fx, e, at, radius, 10, radius * 0.15f);
        for (int i = 0; i < 6; ++i) {
            Travel(fx, S::WaterWave, at, radius * 0.14f, static_cast<float>(i) * kTau / 6.0f + 0.3f, radius * 2.4f, 3.0f, WHITE, 0.5f,
                   VfxLayer::Over, true, VfxBlend::Alpha, 0.9f, 1.3f);
        }
        fx.Shake(0.08f);
    } else if (id == "boar") {
        // Trample: hoof prints churned all over, mud flying, dust.
        Prints(fx, S::HoofPrint, at, radius * 0.9f, 12, radius * 0.1f, Color{92, 66, 40, 255}, 2.4f);
        for (int i = 0; i < 4; ++i) {
            GroundDecal(fx, S::Splash, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * Rnd(fx, 0.3f, 0.8f))), radius * 0.16f,
                        Rnd(fx, 0.0f, kTau), Color{96, 70, 44, 255}, 2.0f, 0.6f);
        }
        Fling(fx, S::Debris, at, Color{110, 82, 52, 255}, 16, 3.0f, 7.0f, radius * 0.9f, radius * 2.0f, 0.0f, kTau, 380.0f, 0.4f, 0.7f,
              VfxLayer::Over, false, 9.0f);
        Dust(fx, at, radius, 16, Color{180, 150, 108, 255});
        fx.Shake(0.1f);
    } else if (id == "elephant") {
        // Earth Stomp: a titan footprint, the ground split and rock pillars thrown up round it.
        GroundDecal(fx, S::RoundPrint, at, radius * 0.3f, Rnd(fx, 0.0f, kTau), Color{88, 66, 42, 255}, 2.8f, 0.6f);
        CrackField(fx, at, radius, 6, 2.2f);
        Eruption(fx, e, at, radius, 8, radius * 0.14f);
        Dust(fx, at, radius, 16, Color{196, 172, 128, 255});
        Fling(fx, S::Leaf, at, WHITE, 8, 4.0f, 7.0f, radius * 0.8f, radius * 1.6f, 0.0f, kTau, 60.0f, 0.6f, 0.9f, VfxLayer::Over, false, 6.0f);
        fx.Shake(0.12f);
    } else if (id == "electric_eel") {
        // Discharge: a plasma ball swells on the eel and forks of lightning lash out to small plasma knots.
        Mark(fx, S::Plasma, at, radius * 0.3f, Rnd(fx, 0.0f, kTau), WHITE, 0.35f, VfxLayer::Over, 1.6f, VfxBlend::Additive, 0.95f);
        RadialForks(fx, at, radius, 8, 0.4f);
        for (int i = 0; i < 6; ++i) {
            const float a = static_cast<float>(i) * kTau / 6.0f + Rnd(fx, -0.3f, 0.3f);
            Mark(fx, S::Plasma, Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.7f, 0.95f))), radius * 0.08f, Rnd(fx, 0.0f, kTau), WHITE,
                 0.3f, VfxLayer::Over, 1.4f, VfxBlend::Additive, 0.9f);
        }
        GroundDecal(fx, S::Scorch, at, radius * 0.5f, 0.0f, Color{60, 70, 110, 255}, 1.6f, 0.4f);
        fx.Shake(0.08f);
    } else if (id == "poison_dart_frog") {
        FrogSecretion(fx, at, radius);
    } else if (GroundBlow(style, e)) {
        CrackField(fx, at, radius, 5, 1.6f);
        Eruption(fx, e, at, radius, 9, radius * 0.13f);
        Dust(fx, at, radius, 16, DustTint(e));
        fx.Shake(0.09f);
    } else {
        EnergyBurst(fx, style, e, at, radius, 0.45f);
        fx.Shake(0.07f);
    }
    if (id != "poison_dart_frog") Atmos(fx, e, at, radius * 0.7f, 1.3f);  // the frog has its own azure mist
    fx.Sound(BodySound(style), at, 4, 0.9f, 0.1f);
    fx.Sound(ElementBigSound(e), at, 3, 0.6f, 0.1f);
}

void BeastNova(EffectsSystem& fx, const std::string& style, Element e, Vector2 at, float radius) {
    if (IsMythicFx(style)) { MythicNova(fx, style, at, radius); return; }
    const std::string& id = g_signature;
    if (style == "web") {
        // Silk Cocoon: threads shot out all round (the web itself is drawn by the renderer, GroundZone::style 1).
        Glow(fx, at, radius * 0.9f, Color{248, 248, 252, 255}, 0.35f, 0.45f);
        SilkThreads(fx, at, radius, 22);
        if (g_ultimate && id == "tarantula") TarantulaDeath(fx, at, radius);
    } else if (id == "lion" && g_ultimate) {
        LionSunfall(fx, at, radius);
    } else if (id == "lion") {
        // Pride Sunfall: the lion's mane blazes up like the sun and sunbeams crash down round it.
        Mark(fx, S::ManeFlare, at, radius * 0.5f, Rnd(fx, 0.0f, kTau), WHITE, 0.75f, VfxLayer::Over, 1.45f);
        Glow(fx, at, radius * 0.7f, Color{255, 200, 90, 255}, 0.45f, 0.6f);
        const float rot = Rnd(fx, 0.0f, kTau);
        for (int i = 0; i < 8; ++i) {
            const float a = rot + static_cast<float>(i) * kTau / 8.0f;
            const Vector2 pt = Add(at, Scale(FromAngle(a), radius * (i % 2 == 0 ? 0.8f : 0.5f)));
            fx.Bolt(Vector2{pt.x + 30.0f, pt.y - 320.0f}, pt, Color{255, 150, 40, 255}, 12.0f, 0.3f);
            fx.Bolt(Vector2{pt.x + 30.0f, pt.y - 320.0f}, pt, Color{255, 244, 190, 255}, 5.0f, 0.26f);
            Mark(fx, S::FireBurst, pt, radius * 0.13f, Rnd(fx, 0.0f, kTau), WHITE, 0.35f, VfxLayer::Over, 1.3f);
            GroundDecal(fx, S::Scorch, pt, radius * 0.16f, Rnd(fx, 0.0f, kTau), WHITE, 2.6f, 0.7f);
            FlameTongues(fx, pt, 3, 6.0f, radius * 0.04f, radius * 0.07f, -kPi * 0.5f, 0.8f, 50.0f, 130.0f);
        }
        Embers(fx, at, radius * 0.7f, 24);
    } else if (id == "polar_bear" && g_ultimate) {
        PolarGlacier(fx, at, radius);
    } else if (id == "polar_bear") {
        // Glacier Crush: a giant print, two crowns of ice spikes, the ground frozen white.
        GroundDecal(fx, S::PawPrint, at, radius * 0.45f, Rnd(fx, -0.4f, 0.4f), Color{120, 186, 232, 255}, 3.0f, 0.8f);
        Eruption(fx, e, at, radius, 14, radius * 0.13f);
        Eruption(fx, e, at, radius * 0.5f, 7, radius * 0.11f);
        GroundDecal(fx, S::IceFrost, at, radius * 1.05f, Rnd(fx, 0.0f, kTau), Color{220, 244, 255, 255}, 3.0f, 0.7f);
        Dust(fx, at, radius, 20, Color{236, 246, 255, 255});
    } else if (id == "sea_turtle" && g_ultimate) {
        TurtleTide(fx, at, radius);
    } else if (id == "sea_turtle") {
        // Ancient Tide: the shell glows and a tide runs out on every side in crests and splashes.
        Mark(fx, S::HexShell, at, radius * 0.42f, 0.0f, WHITE, 0.7f, VfxLayer::Over, 1.2f, VfxBlend::Alpha, 0.95f);
        for (int i = 0; i < 10; ++i) {
            Travel(fx, S::WaterWave, at, radius * 0.13f, static_cast<float>(i) * kTau / 10.0f, radius * 2.8f, 3.0f, WHITE, 0.6f,
                   VfxLayer::Over, true, VfxBlend::Alpha, 0.95f, 1.4f);
        }
        Eruption(fx, e, at, radius, 12, radius * 0.13f);
    } else if (id == "octopus" && g_ultimate) {
        KrakenEmbrace(fx, e, at, radius);
    } else if (id == "octopus") {
        // Kraken Embrace: eight tentacles lash out with their suckers, ink spreads under them.
        const Pal p = PalOf(e);
        GroundDecal(fx, S::Splash, at, radius * 0.45f, Rnd(fx, 0.0f, kTau), Color{40, 44, 86, 255}, 2.6f, 0.5f);
        for (int i = 0; i < 8; ++i) {
            const float a = static_cast<float>(i) * kTau / 8.0f;
            Vector2 prev = Add(at, Scale(FromAngle(a), radius * 0.15f));
            for (int k = 1; k <= 5; ++k) {
                const float t = static_cast<float>(k) / 5.0f;
                const Vector2 pt = Add(at, Scale(FromAngle(a + 0.4f * std::sin(t * kPi)), radius * (0.15f + 0.8f * t)));
                fx.Bolt(prev, pt, p.dark, 16.0f - 10.0f * t, 0.5f);
                fx.Bolt(prev, pt, Color{232, 120, 170, 255}, 10.0f - 6.0f * t, 0.45f);
                if (k % 2 == 1) Mark(fx, S::Sucker, pt, 7.0f - 3.0f * t, a, Color{255, 200, 226, 255}, 0.5f);
                prev = pt;
            }
        }
        Fling(fx, S::Mist, at, Color{40, 44, 86, 255}, 8, 14.0f, 24.0f, 30.0f, 90.0f, 0.0f, kTau, -10.0f, 0.7f, 1.1f, VfxLayer::Under);
    } else if (id == "elephant" && g_ultimate) {
        TitanQuake(fx, at, radius);
    } else if (id == "elephant") {
        // Titan Quake: four giant footprints round the elephant, the ground cracked open, pillars thrust up.
        const float rot = Rnd(fx, 0.0f, kTau);
        for (int i = 0; i < 4; ++i) {
            const Vector2 pt = Add(at, Scale(FromAngle(rot + static_cast<float>(i) * kTau / 4.0f), radius * 0.4f));
            GroundDecal(fx, S::RoundPrint, pt, radius * 0.13f, Rnd(fx, 0.0f, kTau), Color{88, 66, 42, 255}, 3.0f, 0.55f);
        }
        CrackField(fx, at, radius, 8, 2.6f);
        Eruption(fx, e, at, radius, 12, radius * 0.13f);
        Dust(fx, at, radius, 22, Color{196, 172, 128, 255});
        Fling(fx, S::Leaf, at, WHITE, 10, 4.0f, 7.0f, radius * 0.8f, radius * 1.6f, 0.0f, kTau, 60.0f, 0.6f, 0.9f, VfxLayer::Over, false, 6.0f);
    } else if (id == "komodo_dragon") {
        KomodoFrenzy(fx, at, radius);
        if (g_ultimate) KomodoDeath(fx, at, radius);
    } else {
        if (GroundBlow(style, e)) {
            CrackField(fx, at, radius, 6, 2.0f);
            Dust(fx, at, radius, 20, DustTint(e));
        } else {
            EnergyBurst(fx, style, e, at, radius, 0.6f);
        }
        Eruption(fx, e, at, radius, 12, radius * 0.13f);
        BeastSignatureHit(fx, e, at, Rnd(fx, 0.0f, kTau), radius * 0.4f, 1.4f);
    }
    // The komodo rolls its own rot; the round 6 Ultimates carry their own air (Atmos here made a mist disc over them).
    const bool ownAir = g_ultimate && (id == "lion" || id == "polar_bear" || id == "sea_turtle" || id == "octopus" || id == "elephant");
    if (style != "web" && id != "komodo_dragon" && !ownAir) Atmos(fx, e, at, radius * 0.8f, 1.8f);
    fx.Shake(0.16f);
    fx.Sound(BodySound(style), at, 5, 1.0f, 0.1f);
    fx.Sound("beast/impact_heavy", at, 5, 0.9f, 0.1f);
    fx.Sound(ElementBigSound(e), at, 4, 0.8f, 0.1f);
}

void BeastZoneStart(EffectsSystem& fx, const std::string& style, Element e, Vector2 at, float radius, float duration) {
    if (IsMythicFx(style)) { MythicZoneStart(fx, style, at, radius, duration); return; }
    if (style == "web") {
        // The web is spun by the renderer (GroundZone::style 1); here: the silk thrown out, a soft thud.
        SilkThreads(fx, at, radius, 14);
        fx.Sound(BodySound(style), at, 4, 0.8f, 0.1f);
        return;
    }
    if (style == "spit" && e == Element::Fire) {
        SalamanderFirestorm(fx, at, radius, duration);
        return;
    }
    if (style == "croak") {
        // Toxic Monsoon: a croak booms over the area, the rain itself is FrogRainTick + the renderer.
        Gusts(fx, at, 0.0f, kTau, radius * 0.7f, Color{150, 190, 255, 255}, 12, 0.55f);
        ToxinSmoke(fx, at, radius * 0.18f, 5);
        fx.Sound("beast/croak", at, 4, 0.85f, 0.1f);
        fx.Sound("poison/toxic_pool_start", at, 3, 0.45f, 0.1f);
        if (g_ultimate) FrogMonsoonDeath(fx, at, radius, duration);
        return;
    }
    Eruption(fx, e, at, radius, 10, radius * 0.12f);
    const bool ownAir = g_ultimate && ((style == "bite" && e == Element::Water) || style == "quake" || style == "sting");
    if (!ownAir) Atmos(fx, e, at, radius * 0.8f, 1.5f);
    if (style == "bite" && e == Element::Water) {
        if (g_ultimate) CrocAmbush(fx, at, radius);
        // River Ambush: the crocodile's jaws snap shut in the middle of the churning water.
        Mark(fx, S::BiteMarks, at, radius * 0.4f, Rnd(fx, -0.3f, 0.3f), Color{150, 196, 110, 255}, 0.55f, VfxLayer::Over, 1.1f);
        for (int i = 0; i < 8; ++i) {
            Travel(fx, S::WaterWave, at, radius * 0.12f, static_cast<float>(i) * kTau / 8.0f, radius * 2.4f, 3.0f, WHITE, 0.55f,
                   VfxLayer::Over, true, VfxBlend::Alpha, 0.9f, 1.3f);
        }
    } else if (style == "quake") {
        if (g_ultimate) BoarQuake(fx, at, radius, duration);
        // Stampede Quake: a herd's hoof prints churned into the shaking ground.
        Prints(fx, S::HoofPrint, at, radius * 0.9f, 14, radius * 0.08f, Color{92, 66, 40, 255}, duration);
    } else if (style == "sting") {
        if (g_ultimate) ScorpionDeath(fx, at, radius, duration);
        // Venom Eruption: stingers stab up out of the sand.
        for (int i = 0; i < 5; ++i) {
            const Vector2 pt = Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * Rnd(fx, 0.2f, 0.8f)));
            Mark(fx, S::Stinger, pt, radius * 0.14f, -kPi * 0.5f + Rnd(fx, -0.4f, 0.4f), WHITE, 0.5f, VfxLayer::Over, 1.0f);
        }
    }
    for (int i = 0; i < 10; ++i) {
        const float a = static_cast<float>(i) * kTau / 10.0f;
        ElementBits(fx, e, Add(at, Scale(FromAngle(a), radius * 0.6f)), 3, radius * 0.1f, 120.0f, a, kTau);
    }
    if (style == "ink") {
        GroundDecal(fx, VfxSprite::Puddle, at, radius, 0.0f, Color{34, 38, 78, 255}, duration, 0.75f);
    } else if (e == Element::Fire) {
        GroundDecal(fx, VfxSprite::Scorch, at, radius * 0.95f, 0.0f, WHITE, duration + 0.5f, 0.85f);
    } else if (e == Element::Earth && style != "quake") {
        CrackField(fx, at, radius, 6, duration);
    } else if (e == Element::Water && style != "bite") {
        WetGround(fx, at, radius, 5, duration);
    }
    fx.Sound(BodySound(style), at, 4, 0.8f, 0.1f);
    fx.Sound(ElementBigSound(e), at, 3, 0.65f, 0.1f);
    if (e == Element::Lightning) fx.Sound("lightning/storm_charge", at, 4, 0.7f, 0.2f);
}

void BeastPool(EffectsSystem& fx, Element e, Vector2 at, float radius, float duration) {
    if (e == Element::Magma) { MagmaPool(fx, at, radius, duration); return; }
    if (e == Element::Venom) { VenomPool(fx, at, radius, duration); return; }
    const Pal p = PalOf(e);
    if (e == Element::Fire) GroundDecal(fx, VfxSprite::Scorch, at, radius, 0.0f, WHITE, duration + 0.4f, 0.85f);
    else if (e == Element::Poison) GroundDecal(fx, VfxSprite::Puddle, at, radius, 0.0f, WHITE, duration, 0.85f);
    else WetGround(fx, at, radius, 5, duration);
    (void)p;
    ElementBits(fx, e, at, 12, radius * 0.5f, 90.0f);
    fx.Sound(e == Element::Poison ? "poison/toxic_pool_start" : ElementBigSound(e), at, 3, 0.6f, 0.15f);
}

void BeastChain(EffectsSystem& fx, const std::string& style, Element e, Vector2 from, Vector2 to, bool last) {
    if (IsThunderFx(style)) { ThunderChain(fx, style, from, to, last); return; }
    if (IsVenomFx(style)) { VenomChain(fx, style, from, to, last); return; }
    const Pal p = PalOf(e);
    if (g_ultimate && g_signature == "african_wild_dog") PackBlitzBounce(fx, from, to, last);
    if (g_ultimate && g_signature == "snow_leopard") AvalancheBounce(fx, from, to, last);
    // The beast's path between targets (a speed streak), then a strike at each.
    fx.Bolt(from, to, p.dark, 9.0f, 0.22f);
    fx.Bolt(from, to, p.light, 4.0f, 0.18f);
    if (e == Element::Lightning) {
        const Vector2 d = Sub(to, from);
        const Vector2 side = Scale(Vector2{-d.y, d.x}, 0.18f);
        const Vector2 mid = Add(from, Scale(d, 0.5f));
        fx.Bolt(from, Add(mid, side), p.main, 2.0f, 0.16f);
        fx.Bolt(Add(mid, side), to, p.main, 2.0f, 0.16f);
    }
    BeastStrike(fx, style.empty() ? "claw" : style, e, from, to, 26.0f, last);
    if (e == Element::Lightning) {
        Mark(fx, S::Plasma, to, last ? 30.0f : 20.0f, Rnd(fx, 0.0f, kTau), WHITE, 0.28f, VfxLayer::Over, 1.5f, VfxBlend::Additive, 0.9f);
        Forks(fx, to, 4, 42.0f, 2.6f, 0.2f, Rnd(fx, 0.0f, kTau));
    } else if (e == Element::Ice) {
        IceExplosion(fx, to, last ? 34.0f : 24.0f, last ? 1.2f : 0.8f);
    }
    Atmos(fx, e, to, 40.0f, last ? 0.8f : 0.4f);
}

void BeastBite(EffectsSystem& fx, const std::string& style, Element e, Vector2 from, Vector2 to, float targetRadius) {
    if (IsMythicFx(style)) { MythicBite(fx, style, from, to, targetRadius); return; }
    const Pal p = PalOf(e);
    if (style == "skull") {
        // Jaguar Skull Crusher: a streak from where it sprang, a thunderbolt crashing onto the prey's head,
        // jaws closing with a crack of lightning through the skull.
        const Color blue{90, 170, 255, 255};
        const Color white{239, 252, 255, 255};
        if (LengthSq(Sub(to, from)) > 400.0f) {
            fx.Bolt(from, to, p.dark, 10.0f, 0.2f);
            fx.Bolt(from, to, white, 4.0f, 0.16f);
        }
        const Vector2 sky{to.x + Rnd(fx, -40.0f, 40.0f), to.y - 300.0f};
        fx.Bolt(sky, to, blue, 13.0f, 0.3f);
        fx.Bolt(sky, to, white, 5.0f, 0.26f);
        for (int i = 0; i < 5; ++i) {
            const float a = static_cast<float>(i) * kTau / 5.0f + Rnd(fx, -0.4f, 0.4f);
            fx.Bolt(to, Add(to, Scale(FromAngle(a), targetRadius * Rnd(fx, 1.4f, 2.4f))), blue, 3.5f, 0.2f);
        }
        VfxSpec flash;
        flash.sprite = VfxSprite::ElectricFlash;
        flash.layer = VfxLayer::Top;
        flash.essential = true;
        flash.speedMin = flash.speedMax = 0.0f;
        flash.sizeMin = flash.sizeMax = std::max(40.0f, targetRadius * 1.8f);
        flash.lifeMin = flash.lifeMax = 0.24f;
        flash.popIn = 0.1f;
        flash.sizeEnd = 1.3f;
        fx.Emit(flash, to, 1);
        GroundDecal(fx, VfxSprite::Scorch, to, targetRadius * 1.4f, Rnd(fx, 0.0f, kTau), Color{70, 90, 150, 255}, 1.6f, 0.5f);
        BeastStrike(fx, "bite", e, Sub(to, Scale(Normalize(Sub(to, from)), 20.0f)), to, std::max(30.0f, targetRadius * 1.3f), true);
        fx.Shake(0.13f);
        fx.Sound("lightning/thunder_strike", to, 5, 0.85f, 0.1f);
        return;
    }
    if (Is(style, {"tentacle", "tongue", "web"})) {
        // A lash from the pet to the target (and back).
        const Vector2 d = Sub(to, from);
        const Vector2 side = Scale(Normalize(Vector2{-d.y, d.x}), 14.0f);
        Vector2 prev = from;
        for (int k = 1; k <= 6; ++k) {
            const float t = static_cast<float>(k) / 6.0f;
            const Vector2 pt = Add(Add(from, Scale(d, t)), Scale(side, std::sin(t * kPi * 2.0f)));
            const Color c = style == "web" ? Color{240, 240, 236, 255} : p.main;
            fx.Bolt(prev, pt, p.dark, 9.0f - 4.0f * t, 0.3f);
            fx.Bolt(prev, pt, c, 5.0f - 2.5f * t, 0.28f);
            prev = pt;
        }
    }
    BeastStrike(fx, Is(style, {"tentacle", "tongue", "web"}) ? std::string("bite") : style, e, from, to,
                std::max(22.0f, targetRadius), true);
}

void BeastBuff(EffectsSystem& fx, const std::string& style, Element e, Vector2 at, float radius) {
    if (IsQuakeFx(style)) { QuakeBuff(fx, style, at, radius); return; }  // Stone Fortress, Fortress Shell
    const Pal p = PalOf(e);
    radius = std::min(radius, 120.0f);  // a buff wraps the pet, never the whole screen
    const std::string& id = g_signature;
    if (id == "african_wild_dog") {
        // Rally Howl: the pack's scorched prints circle the dog, embers rise with the howl.
        for (int i = 0; i < 8; ++i) {
            const float a = static_cast<float>(i) * kTau / 8.0f;
            GroundDecal(fx, S::PawPrint, Add(at, Scale(FromAngle(a), radius * 0.95f)), radius * 0.16f, a + kPi * 0.5f, Color{70, 34, 22, 255}, 2.4f, 0.6f);
        }
        Gusts(fx, at, -kPi * 0.5f, 1.6f, radius * 1.6f, Color{255, 200, 140, 255}, 8, 0.5f);
        Embers(fx, at, radius * 0.6f, 16);
    } else if (id == "lion") {
        // Lion's Guard: the burning mane flares up behind the lion.
        Mark(fx, S::ManeFlare, at, radius * 0.75f, Rnd(fx, 0.0f, kTau), WHITE, 0.8f, VfxLayer::Under, 1.3f);
        Embers(fx, at, radius * 0.6f, 14);
    } else if (id == "fire_salamander") {
        // Molten Regrowth: magma bubbles up through the skin and drips off, the ground smoulders.
        GroundDecal(fx, S::Scorch, at, radius * 0.9f, Rnd(fx, 0.0f, kTau), Color{120, 50, 26, 255}, 2.0f, 0.55f);
        Fling(fx, S::Droplet, at, Color{255, 128, 40, 255}, 10, 3.0f, 5.0f, 40.0f, 110.0f, -kPi * 0.5f, 2.4f, 300.0f, 0.4f, 0.6f,
              VfxLayer::Over, true);
        FlameTongues(fx, at, 8, radius * 0.5f, 6.0f, 10.0f, -kPi * 0.5f, 0.6f, 30.0f, 80.0f);
    } else if (id == "arctic_fox" || id == "snow_leopard") {
        // Whiteout / Snow Veil: a flurry of snow and frost mist wraps the cat or fox.
        Fling(fx, S::IceSnow, at, WHITE, 26, 3.0f, 6.0f, radius * 0.8f, radius * 1.8f, 0.0f, kTau, 20.0f, 0.6f, 1.0f);
        Fling(fx, S::IceMist, at, Color{230, 246, 255, 255}, 8, radius * 0.3f, radius * 0.45f, 20.0f, 60.0f, 0.0f, kTau, -10.0f, 0.7f, 1.1f,
              VfxLayer::Over);
        if (id == "snow_leopard") Fling(fx, S::Star4, at, Color{230, 248, 255, 255}, 8, 2.5f, 4.5f, 15.0f, 45.0f, 0.0f, kTau, -20.0f, 0.5f, 0.8f);
    } else if (id == "sea_turtle") {
        // Shell Fortress: the shell plates close round the turtle like a dome.
        Mark(fx, S::HexShell, at, radius * 0.75f, 0.0f, WHITE, 0.7f, VfxLayer::Over, 1.1f, VfxBlend::Alpha, 0.6f);
        Fling(fx, S::Droplet, at, Color{176, 244, 252, 255}, 8, 2.5f, 4.5f, 60.0f, 130.0f, -kPi * 0.5f, 2.6f, 260.0f, 0.35f, 0.55f,
              VfxLayer::Over, true);
    } else if (id == "blue_crab") {
        // Shell Guard: the crab raises both claws crossed in front, bubbles rise.
        Mark(fx, S::Pincer, Add(at, Vector2{-radius * 0.25f, -radius * 0.1f}), radius * 0.38f, -0.7f, WHITE, 0.6f, VfxLayer::Over, 1.0f);
        Mark(fx, S::Pincer, Add(at, Vector2{radius * 0.25f, -radius * 0.1f}), radius * 0.38f, kPi + 0.7f, WHITE, 0.6f, VfxLayer::Over, 1.0f);
        Fling(fx, S::Bubble1, at, Color{190, 232, 255, 255}, 10, 2.5f, 5.0f, 15.0f, 45.0f, -kPi * 0.5f, 2.0f, -70.0f, 0.5f, 0.9f);
    } else if (id == "boar") {
        // Mud Wallow: a puddle of mud under the boar, mud thrown off its back.
        GroundDecal(fx, S::Splash, at, radius * 1.0f, Rnd(fx, 0.0f, kTau), Color{96, 70, 44, 255}, 2.4f, 0.75f);
        Fling(fx, S::Droplet, at, Color{110, 82, 52, 255}, 14, 3.0f, 6.0f, 60.0f, 160.0f, -kPi * 0.5f, kTau, 340.0f, 0.4f, 0.7f,
              VfxLayer::Over, true);
        Dust(fx, at, radius, 6, Color{170, 140, 100, 255});
    } else if (id == "rhinoceros") {
        // Plated Guard: stone plates lock over the hide, grit falls off.
        Mark(fx, S::HexShell, at, radius * 0.7f, 0.0f, Color{196, 176, 140, 255}, 0.6f, VfxLayer::Over, 1.08f, VfxBlend::Alpha, 0.55f);
        Fling(fx, S::Debris, at, Color{150, 120, 84, 255}, 10, 2.5f, 5.0f, 40.0f, 110.0f, -kPi * 0.5f, kTau, 300.0f, 0.4f, 0.7f,
              VfxLayer::Over, false, 8.0f);
    } else if (id == "armadillo") {
        // Burrow: dirt thrown up, cracks where it digs in.
        Dust(fx, at, radius * 1.4f, 14, DustTint(e));
        GroundDecal(fx, S::EarthCracks, at, radius * 0.8f, 0.0f, WHITE, 1.2f, 0.7f);
        Fling(fx, S::Debris, at, Color{132, 100, 64, 255}, 10, 2.5f, 6.0f, 80.0f, 180.0f, -kPi * 0.5f, kTau, 360.0f, 0.4f, 0.7f,
              VfxLayer::Over, false, 8.0f);
    } else if (id == "jaguar") {
        // Bloodlust Roar: its rosettes blaze electric blue all round and lightning crackles off them.
        for (int i = 0; i < 7; ++i) {
            const float a = static_cast<float>(i) * kTau / 7.0f + Rnd(fx, -0.2f, 0.2f);
            Mark(fx, S::Rosette, Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.55f, 0.9f))), radius * 0.13f, Rnd(fx, 0.0f, kTau),
                 Color{60, 150, 240, 255}, 0.55f, VfxLayer::Over, 1.2f, VfxBlend::Alpha, 0.9f);
        }
        Forks(fx, at, 5, radius * 0.9f, 2.8f, 0.24f, Rnd(fx, 0.0f, kTau));
        Gusts(fx, at, 0.0f, kTau, radius * 1.5f, Color{200, 236, 255, 255}, 8, 0.45f);
    } else if (id == "golden_eagle" || id == "peregrine_falcon") {
        // Updraft / Tailwind: wind streaks spiral up and storm feathers lift off.
        Gusts(fx, at, -kPi * 0.5f, kTau, radius * 1.4f, Color{236, 244, 255, 255}, 12, 0.6f);
        Fling(fx, S::StormFeather, at, WHITE, id == "golden_eagle" ? 6 : 4, 6.0f, 9.0f, 30.0f, 80.0f, -kPi * 0.5f, 2.4f, -40.0f, 0.7f, 1.0f,
              VfxLayer::Over, false, 4.0f);
    } else if (id == "electric_eel") {
        // Eel Coil: the eel's body charges; a plasma knot and forks wrapping round it.
        Mark(fx, S::Plasma, at, radius * 0.45f, Rnd(fx, 0.0f, kTau), WHITE, 0.4f, VfxLayer::Over, 1.4f, VfxBlend::Additive, 0.8f);
        Forks(fx, at, 6, radius * 1.0f, 2.6f, 0.26f, Rnd(fx, 0.0f, kTau));
    } else if (id == "reindeer") {
        // Winter Coat: an aurora ribbon drapes over the reindeer, frost hoof prints round it.
        Mark(fx, S::Aurora, Add(at, Vector2{0.0f, -radius * 0.4f}), radius * 0.7f, 0.0f, WHITE, 0.8f, VfxLayer::Over, 1.2f, VfxBlend::Alpha, 0.85f);
        for (float sign : {-1.0f, 1.0f}) {
            GroundDecal(fx, S::HoofPrint, Add(at, Vector2{sign * radius * 0.6f, radius * 0.5f}), radius * 0.16f, -kPi * 0.5f, Color{150, 206, 236, 255}, 1.8f, 0.6f);
        }
    } else if (style == "burrow") {
        Dust(fx, at, radius * 1.4f, 14, DustTint(e));
        GroundDecal(fx, S::EarthCracks, at, radius * 0.8f, 0.0f, WHITE, 1.2f, 0.7f);
    }
    RisingMotes(fx, at, radius, p.light, p.main, 10);
    ElementBits(fx, e, at, 6, radius * 0.6f, 60.0f);
    Atmos(fx, e, at, radius * 0.8f, 0.7f);
    fx.Sound(BodySound(style), at, 3, 0.7f, 0.1f);
    fx.Sound("beast/buff", at, 3, 0.65f, 0.1f);
}

void BeastHeal(EffectsSystem& fx, Element e, Vector2 at, float radius) {
    const Pal p = PalOf(e);
    VfxSpec heart;
    heart.sprite = VfxSprite::Heart;
    heart.sizeMin = 5.0f;
    heart.sizeMax = 8.0f;
    heart.spawnRadius = radius * 0.7f;
    heart.speedMin = 10.0f;
    heart.speedMax = 30.0f;
    heart.gravity = -70.0f;
    heart.lifeMin = 0.6f;
    heart.lifeMax = 0.9f;
    heart.randomAngle = false;
    heart.essential = true;
    fx.Emit(heart, at, 5);
    Glow(fx, at, radius * 1.4f, Color{140, 255, 150, 255}, 0.4f, 0.55f);
    Wave(fx, at, radius * 0.4f, radius * 1.8f, 5.0f, p.light, 0.5f, 0.7f, VfxLayer::Over);
    fx.Sound("beast/heal", at, 3, 0.6f, 0.1f);
}

void BeastShield(EffectsSystem& fx, Element e, Vector2 at, float radius) {
    const Pal p = PalOf(e);
    Wave(fx, at, radius * 1.6f, radius * 1.2f, 6.0f, p.light, 0.45f, 0.9f, VfxLayer::Over);
    Glow(fx, at, radius * 1.3f, p.main, 0.4f, 0.5f);
    fx.Sound("beast/shield", at, 3, 0.6f, 0.15f);
}

// -------------------------------------------------------------------------------------------------
// Dashes / pounces
// -------------------------------------------------------------------------------------------------

void BeastDashStart(EffectsSystem& fx, const std::string& style, Element e, Vector2 at, float angle, bool leap) {
    if (IsMythicFx(style)) { MythicDashStart(fx, style, at, angle, leap); return; }
    const Pal p = PalOf(e);
    (void)angle;
    Dust(fx, at, leap ? 60.0f : 46.0f, leap ? 10 : 6, DustTint(e));
    Glow(fx, at, 30.0f, p.main, 0.18f, 0.4f);
    fx.Sound(leap ? "beast/leap" : "beast/charge_run", at, 4, 0.8f, 0.1f);
    fx.Sound(BodySound(style), at, 3, 0.55f, 0.1f);
    if (g_ultimate && g_signature == "peregrine_falcon") FalconLaunch(fx, at, angle);
    if (g_ultimate && g_signature == "jaguar") JaguarTakeoff(fx, at, angle);
    if (g_ultimate && g_signature == "arctic_fox") FoxFrostLaunch(fx, at, angle);
    if (g_ultimate && g_signature == "reindeer") ReindeerAurora(fx, at, angle);
    if (g_ultimate && g_signature == "rhinoceros") RhinoLaunch(fx, at, angle);
    if (g_ultimate && g_signature == "armadillo") {
        CrackField(fx, at, 60.0f, 4, 1.8f);
        Fling(fx, S::EarthRock, at, WHITE, 6, 4.0f, 7.0f, 120.0f, 220.0f, -kPi * 0.5f, 2.4f, 440.0f, 0.4f, 0.7f, VfxLayer::Over, false, 7.0f);
        fx.Shake(0.1f);
    }
}

void BeastDashStep(EffectsSystem& fx, const std::string& style, Element e, Vector2 at, float angle, bool leap, float dt,
                   float& accumulator) {
    if (IsMythicFx(style)) { MythicDashStep(fx, style, at, angle, leap, dt, accumulator); return; }
    const Pal p = PalOf(e);
    VfxSpec s;
    s.sprite = leap ? VfxSprite::SoftGlow : VfxSprite::Dust;
    s.layer = leap ? VfxLayer::Over : VfxLayer::Under;
    s.blend = leap ? VfxBlend::Additive : VfxBlend::Alpha;
    s.color0 = s.color1 = s.color2 = leap ? p.light : Color{214, 196, 160, 255};
    s.alpha0 = 0.7f;
    s.alpha1 = 0.4f;
    s.alpha2 = 0.0f;
    s.direction = angle + kPi;
    s.spread = 0.8f;
    s.speedMin = 20.0f;
    s.speedMax = 90.0f;
    s.sizeMin = leap ? 6.0f : 8.0f;
    s.sizeMax = leap ? 10.0f : 14.0f;
    s.sizeEnd = leap ? 0.3f : 1.8f;
    s.lifeMin = 0.25f;
    s.lifeMax = 0.5f;
    s.spawnRadius = 10.0f;
    if (leap && g_signature == "bengal_tiger") {
        s.sprite = S::Flame1;
        s.frames = 3;
        s.frameRate = 14.0f;
        s.blend = VfxBlend::Alpha;
        s.color0 = s.color1 = s.color2 = WHITE;
        s.alignToVelocity = true;
        s.gravity = -120.0f;
        s.sizeMin = 8.0f;
        s.sizeMax = 13.0f;
    }
    if (!leap && e == Element::Ice) s.color0 = s.color1 = s.color2 = Color{236, 246, 255, 255};  // snow kicked up, not sand
    fx.EmitRate(s, at, leap ? 70.0f : 55.0f, dt, accumulator);
    const Vector2 back = FromAngle(angle + kPi);
    const Vector2 side{-back.y, back.x};
    auto chance = [&](float perSecond) { return fx.RandomUnit() < perSecond * dt; };
    if (g_ultimate && g_signature == "peregrine_falcon") {
        FalconTrail(fx, at, angle, dt);
    } else if (g_ultimate && g_signature == "jaguar") {
        JaguarTrail(fx, at, angle, dt);
    } else if (g_ultimate && g_signature == "arctic_fox") {
        FoxFrostTrail(fx, at, angle, dt);
    } else if (g_ultimate && g_signature == "reindeer") {
        ReindeerStampedeStep(fx, at, angle, dt);
    } else if (g_ultimate && g_signature == "rhinoceros") {
        RhinoRuptureStep(fx, at, angle, dt);
    } else if (g_ultimate && g_signature == "armadillo") {
        ArmadilloBurrowStep(fx, at, angle, dt);
    } else if (g_signature == "reindeer" && style == "charge") {
        // Northern Stampede: ice crystals burst up on both sides of the track, frost hoof prints, a storm of ice dust.
        for (float sign : {-1.0f, 1.0f}) {
            if (chance(15.0f)) {
                const Vector2 pt = Add(at, Add(Scale(side, sign * Rnd(fx, 24.0f, 52.0f)), Scale(back, Rnd(fx, 0.0f, 20.0f))));
                Burst(fx, Element::Ice, pt, Rnd(fx, 16.0f, 26.0f), Rnd(fx, 1.1f, 1.5f));
            }
        }
        if (chance(10.0f)) GroundDecal(fx, S::HoofPrint, Add(at, Scale(side, Rnd(fx, -12.0f, 12.0f))), 12.0f, angle + kPi * 0.5f, Color{150, 206, 236, 255}, 2.2f, 0.6f);
        if (chance(24.0f)) FrostMist(fx, at, 60.0f, 1);
        if (chance(40.0f)) IceDust(fx, at, 30.0f, 3);
    } else if (e == Element::Ice) {
        if (chance(14.0f)) FrostMist(fx, at, 46.0f, 1);
        if (chance(30.0f)) IceDust(fx, at, 22.0f, 2);
    } else if (e == Element::Earth && !leap) {
        if (chance(9.0f)) GroundDecal(fx, S::EarthCracks, at, Rnd(fx, 18.0f, 28.0f), Rnd(fx, 0.0f, kTau), WHITE, 1.6f, 0.6f);
        if (chance(20.0f)) Fling(fx, S::Debris, at, Color{140, 112, 78, 255}, 2, 2.0f, 4.0f, 60.0f, 140.0f, -kPi * 0.5f, 2.0f, 400.0f, 0.3f, 0.5f,
                                 VfxLayer::Over, false, 8.0f);
    } else if (e == Element::Lightning) {
        if (chance(20.0f)) Forks(fx, at, 2, 26.0f, 2.0f, 0.14f, Rnd(fx, 0.0f, kTau));
    } else if (e == Element::Water) {
        if (chance(26.0f)) Fling(fx, S::Droplet, at, Color{176, 236, 255, 255}, 2, 2.5f, 4.0f, 60.0f, 130.0f, -kPi * 0.5f, 2.0f, 320.0f, 0.3f,
                                 0.5f, VfxLayer::Over, true);
    } else if (e == Element::Poison) {
        if (chance(10.0f)) Fling(fx, S::Mist, at, Color{170, 120, 210, 255}, 1, 10.0f, 16.0f, 5.0f, 20.0f, 0.0f, kTau, -10.0f, 0.6f, 0.9f,
                                 VfxLayer::Under);
    }
    float elementAcc = accumulator;  // element motes ride along at a lower rate
    if (static_cast<int>(elementAcc * 7.0f) % 3 == 0) ElementBits(fx, e, at, 1, 10.0f, 60.0f, angle + kPi, 1.0f);
    (void)style;
}

void BeastDashHit(EffectsSystem& fx, const std::string& style, Element e, Vector2 at) {
    if (IsMythicFx(style)) { MythicDashHit(fx, style, at); return; }
    BeastStrike(fx, style == "pounce" ? std::string("claw") : style, e, Sub(at, {20.0f, 0.0f}), at, 26.0f, false);
    // Every target run down by a charge takes the element's burst (Reindeer R: a big ice explosion).
    if (e == Element::Ice) {
        const bool stampede = g_signature == "reindeer" && style == "charge";
        IceExplosion(fx, at, stampede ? 40.0f : 28.0f, stampede ? 1.6f : 1.0f);
    } else if (e == Element::Earth) {
        Eruption(fx, e, at, 46.0f, 4, 14.0f);
        Atmos(fx, e, at, 36.0f, 0.5f);
    } else if (e == Element::Lightning) {
        Forks(fx, at, 4, 40.0f, 2.6f, 0.2f, Rnd(fx, 0.0f, kTau));
        Atmos(fx, e, at, 34.0f, 0.5f);
    } else {
        Atmos(fx, e, at, 34.0f, 0.5f);
    }
}

void BeastImpact(EffectsSystem& fx, const std::string& style, Element e, Vector2 at, float radius) {
    if (IsMythicFx(style)) { MythicImpact(fx, style, at, radius); return; }
    const Pal p = PalOf(e);
    if (g_ultimate && g_signature == "peregrine_falcon") {
        FalconThunderclap(fx, at, radius);
        return;
    }
    if (g_ultimate && g_signature == "jaguar") {
        JaguarAmbush(fx, at, radius);
        return;
    }
    if (g_ultimate && (g_signature == "arctic_fox" || g_signature == "reindeer" || g_signature == "rhinoceros" ||
                       g_signature == "armadillo")) {
        if (g_signature == "arctic_fox") FoxFrostfall(fx, at, radius);
        else if (g_signature == "reindeer") ReindeerFinale(fx, at, radius);
        else if (g_signature == "rhinoceros") RhinoEarthshaker(fx, at, radius);
        else ArmadilloEruption(fx, at, radius);
        fx.Sound("beast/land", at, 4, 0.9f, 0.1f);
        return;
    }
    if (e == Element::Lightning) {
        // A storm landing: lightning crashes down where the beast lands and forks across the ground.
        const Color blue{90, 170, 255, 255};
        const Color white{239, 252, 255, 255};
        const Vector2 sky{at.x + Rnd(fx, -30.0f, 30.0f), at.y - 340.0f};
        fx.Bolt(sky, at, blue, 15.0f, 0.32f);
        fx.Bolt(sky, at, white, 6.0f, 0.28f);
        for (int i = 0; i < 7; ++i) {
            const float a = static_cast<float>(i) * kTau / 7.0f + Rnd(fx, -0.3f, 0.3f);
            fx.Bolt(at, Add(at, Scale(FromAngle(a), radius * Rnd(fx, 0.7f, 1.0f))), blue, 4.0f, 0.26f);
        }
        GroundDecal(fx, VfxSprite::Scorch, at, radius * 0.6f, 0.0f, Color{60, 70, 110, 255}, 2.0f, 0.45f);
        Mark(fx, S::Plasma, at, radius * 0.3f, Rnd(fx, 0.0f, kTau), WHITE, 0.3f, VfxLayer::Over, 1.6f, VfxBlend::Additive, 0.9f);
        fx.Sound("lightning/thunder_strike", at, 5, 0.85f, 0.1f);
    }
    if (g_signature == "bengal_tiger") {
        // Blazing Pounce: the tiger lands claws first, a burning rake and a burst of flame round it.
        FlameRake(fx, at, radius * 0.6f, Rnd(fx, 0.0f, kTau), 0.45f);
        GroundDecal(fx, S::StripeScorch, at, radius * 0.45f, Rnd(fx, 0.0f, kTau), WHITE, 2.4f, 0.75f);
        FlameTongues(fx, at, 18, 8.0f, radius * 0.07f, radius * 0.11f, 0.0f, kTau, radius * 2.2f, radius * 2.8f, 0.35f, 0.5f, -60.0f, 3.3f);
        Embers(fx, at, radius * 0.4f, 12);
    } else if (e == Element::Ice) {
        IceExplosion(fx, at, std::min(60.0f, radius * 0.5f), g_signature == "reindeer" ? 1.8f : 1.3f);
        Eruption(fx, e, at, radius, 9, radius * 0.13f);
        BeastSignatureHit(fx, e, at, Rnd(fx, 0.0f, kTau), std::min(34.0f, radius * 0.3f), 1.2f);
    } else {
        if (e == Element::Earth) CrackField(fx, at, radius, 5, 1.8f);
        Eruption(fx, e, at, radius, 9, radius * 0.14f);
        BeastSignatureHit(fx, e, at, Rnd(fx, 0.0f, kTau), std::min(30.0f, radius * 0.3f), 1.2f);
    }
    Atmos(fx, e, at, radius * 0.7f, 1.3f);
    Dust(fx, at, radius, 14, DustTint(e));
    (void)p;
    fx.Shake(BeastHeavy(style) ? 0.14f : 0.08f);
    fx.Sound("beast/land", at, 4, 0.9f, 0.1f);
    fx.Sound(ElementBigSound(e), at, 3, 0.65f, 0.1f);
}

// -------------------------------------------------------------------------------------------------
// Ultimate wind-up and zone particles
// -------------------------------------------------------------------------------------------------

void BeastChargeStart(EffectsSystem& fx, const std::string& style, Element e, Vector2 at) {
    if (IsMythicFx(style)) { MythicChargeStart(fx, style, at); return; }
    const Pal p = PalOf(e);
    Glow(fx, at, 46.0f, p.main, 0.35f, 0.6f);
    if (g_signature == "bengal_tiger") {
        TigerSpirit(fx, Add(at, Vector2{0.0f, -40.0f}), 46.0f, -kPi * 0.5f, 50.0f, 1.0f, 0.5f, 0.75f);
        FlameTongues(fx, at, 10, 30.0f, 7.0f, 11.0f, -kPi * 0.5f, 1.2f, 30.0f, 90.0f, 0.3f, 0.45f);
    } else if (g_signature == "jaguar") {
        // The storm jaguar's face roars over it, lightning gathers.
        Travel(fx, S::SoftGlow, Add(at, Vector2{0.0f, -44.0f}), 66.0f, -kPi * 0.5f, 50.0f, 1.0f, Color{90, 170, 255, 255}, 0.45f,
               VfxLayer::Over, false, VfxBlend::Additive, 0.45f, 1.3f, 0.1f);
        Travel(fx, S::JaguarSpirit, Add(at, Vector2{0.0f, -44.0f}), 52.0f, -kPi * 0.5f, 50.0f, 1.0f, WHITE, 0.5f, VfxLayer::Top, false,
               VfxBlend::Alpha, 0.85f, 1.22f, 0.22f);
        Forks(fx, at, 5, 50.0f, 2.2f, 0.3f, Rnd(fx, 0.0f, kTau));
    } else if (g_signature == "golden_eagle" || g_signature == "peregrine_falcon") {
        Forks(fx, at, 5, 54.0f, 2.2f, 0.3f, Rnd(fx, 0.0f, kTau));
        Fling(fx, S::StormFeather, at, WHITE, 6, 6.0f, 9.0f, 30.0f, 80.0f, -kPi * 0.5f, 2.4f, -40.0f, 0.5f, 0.7f, VfxLayer::Over, false, 4.0f);
        fx.Sound("lightning/storm_charge", at, 4, 0.6f, 0.2f);
    } else if (g_signature == "fire_salamander") {
        FlameTongues(fx, at, 14, 36.0f, 8.0f, 12.0f, -kPi * 0.5f, 0.8f, 60.0f, 150.0f, 0.3f, 0.5f);
        Embers(fx, at, 36.0f, 10);
    } else if (g_signature == "lion") {
        Mark(fx, S::ManeFlare, at, 50.0f, Rnd(fx, 0.0f, kTau), WHITE, 0.4f, VfxLayer::Over, 1.3f);
        Glow(fx, at, 90.0f, kSunGold, 0.4f, 0.5f);
        Embers(fx, at, 40.0f, 12);
    } else if (e == Element::Fire) {
        FlameTongues(fx, at, 10, 30.0f, 7.0f, 11.0f, -kPi * 0.5f, 1.0f, 40.0f, 110.0f, 0.3f, 0.45f);
        Embers(fx, at, 30.0f, 8);
    } else if (e == Element::Ice) {
        FrostMist(fx, at, 70.0f, 3);
        IceDust(fx, at, 34.0f, 8);
        Gusts(fx, at, 0.0f, kTau, 90.0f, Color{230, 246, 255, 255}, 6, 0.4f);
    } else if (e == Element::Earth) {
        Dust(fx, at, 60.0f, 6, kEarthDust);
        Fling(fx, S::Debris, at, kRockBrown, 8, 2.0f, 4.0f, 50.0f, 120.0f, -kPi * 0.5f, 2.0f, 360.0f, 0.3f, 0.5f, VfxLayer::Over, false, 8.0f);
        CrackField(fx, at, 60.0f, 3, 1.2f);
    } else if (e == Element::Water) {
        Fling(fx, S::Droplet, at, kSprayBlue, 10, 2.5f, 4.5f, 60.0f, 140.0f, -kPi * 0.5f, 2.2f, 300.0f, 0.3f, 0.5f, VfxLayer::Over, true);
        Fling(fx, S::Bubble1, at, Color{190, 236, 255, 255}, 6, 3.0f, 5.0f, 10.0f, 40.0f, -kPi * 0.5f, 2.0f, -60.0f, 0.4f, 0.7f);
    } else if (e == Element::Poison) {
        Miasma(fx, at, 70.0f, 5);
        Fling(fx, S::Bubble1, at, WHITE, 5, 3.0f, 5.0f, 10.0f, 40.0f, -kPi * 0.5f, 2.0f, -60.0f, 0.4f, 0.7f);
    }
    fx.Sound("beast/charge_up", at, 5, 0.85f, 0.2f);
    if (Is(style, {"roar", "howl", "trumpet", "screech", "frenzy"})) fx.Sound(BodySound(style), at, 4, 0.7f, 0.2f);
}

void BeastCharge(EffectsSystem& fx, const std::string& style, Element e, Vector2 at, float radius, float progress, float dt,
                 float& accumulator) {
    if (IsMythicFx(style)) { MythicCharge(fx, style, at, radius, progress, dt, accumulator); return; }
    const Pal p = PalOf(e);
    VfxSpec s;  // soft motes drawn in (no streak sparks)
    s.sprite = VfxSprite::SoftGlow;
    s.blend = VfxBlend::Additive;
    s.color0 = p.light;
    s.color1 = p.main;
    s.color2 = p.main;
    s.alpha0 = 0.6f;
    s.alpha1 = 0.45f;
    s.alpha2 = 0.0f;
    s.spawnRadius = radius * (1.0f - 0.6f * progress);
    s.speedMin = 40.0f;
    s.speedMax = 120.0f;
    s.sizeMin = 4.0f;
    s.sizeMax = 7.0f;
    s.gravity = -40.0f;
    s.lifeMin = 0.2f;
    s.lifeMax = 0.4f;
    fx.EmitRate(s, at, 90.0f, dt, accumulator);
    (void)style;
}

void BeastZoneTick(EffectsSystem& fx, Element e, Vector2 at, float radius, float fade, float dt, float& accumulator) {
    if (e == Element::Magma) { MagmaFieldTick(fx, at, radius, fade, false, dt, accumulator); return; }
    if (e == Element::Glacial) { GlacialFieldTick(fx, at, radius, fade, false, dt, accumulator); return; }
    if (fade <= 0.05f) return;
    const Pal p = PalOf(e);
    VfxSpec s;
    switch (e) {
        case Element::Fire:
            s.sprite = VfxSprite::Flame1;
            s.frames = 3;
            s.frameRate = 12.0f;
            s.gravity = -90.0f;
            break;
        case Element::Water:
            s.sprite = VfxSprite::Bubble1;
            s.frames = 3;
            s.playOnce = true;
            s.gravity = -30.0f;
            break;
        case Element::Earth:
            s.sprite = VfxSprite::Dust;
            s.color0 = s.color1 = s.color2 = Color{196, 170, 128, 255};
            s.gravity = -20.0f;
            break;
        case Element::Lightning:
            s.sprite = VfxSprite::ElectricArc;
            s.blend = VfxBlend::Additive;
            break;
        default:
            s.sprite = VfxSprite::Mist;
            s.color0 = s.color1 = s.color2 = p.main;
            s.gravity = -20.0f;
            break;
    }
    s.alpha0 = 0.85f * fade;
    s.alpha1 = 0.6f * fade;
    s.alpha2 = 0.0f;
    s.spawnRadius = radius * 0.85f;
    s.speedMin = 5.0f;
    s.speedMax = 25.0f;
    s.sizeMin = 4.0f;
    s.sizeMax = 9.0f;
    s.lifeMin = 0.4f;
    s.lifeMax = 0.8f;
    fx.EmitRate(s, at, 10.0f + radius * 0.12f, dt, accumulator);
}

// -------------------------------------------------------------------------------------------------
// Signatures (owner review 2026-12-07)
// -------------------------------------------------------------------------------------------------

namespace {
const Color kBoltBlue{90, 170, 255, 255};
const Color kBoltWhite{239, 252, 255, 255};
const Color kAzure{47, 111, 224, 255};
const Color kAzureLight{120, 176, 255, 255};
const Color kFrogGold{255, 224, 74, 255};

// Jagged forks out of a point (a crack of lightning on contact).
void Forks(EffectsSystem& fx, Vector2 at, int count, float reach, float width, float life, float rot) {
    for (int i = 0; i < count; ++i) {
        const float a = rot + static_cast<float>(i) * kTau / static_cast<float>(count) + Rnd(fx, -0.3f, 0.3f);
        Vector2 prev = at;
        for (int k = 1; k <= 3; ++k) {
            const float t = static_cast<float>(k) / 3.0f;
            const Vector2 pt = Add(at, Scale(FromAngle(a + Rnd(fx, -0.35f, 0.35f)), reach * t));
            fx.Bolt(prev, pt, kBoltBlue, width * (1.2f - 0.5f * t), life);
            prev = pt;
        }
    }
}

float Hash01(int a, int b) {
    std::uint32_t h = static_cast<std::uint32_t>(a) * 374761393u + static_cast<std::uint32_t>(b) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return static_cast<float>(h & 0xFFFFFFu) / static_cast<float>(0xFFFFFF);
}

// The smoke that rises where the dart frog's toxin hits the ground (the owner liked it: kept).
void ToxinSmoke(EffectsSystem& fx, Vector2 at, float size, int count) {
    VfxSpec m;
    m.sprite = VfxSprite::Mist;
    m.layer = VfxLayer::Over;
    m.color0 = Color{150, 190, 255, 255};
    m.color1 = Color{110, 80, 200, 255};
    m.color2 = Color{70, 52, 140, 255};
    m.alpha0 = 0.55f;
    m.alpha1 = 0.32f;
    m.alpha2 = 0.0f;
    m.sizeMin = size * 0.7f;
    m.sizeMax = size;
    m.sizeEnd = 2.2f;
    m.spawnRadius = size * 0.3f;
    m.speedMin = 4.0f;
    m.speedMax = 16.0f;
    m.gravity = -46.0f;
    m.drag = 1.5f;
    m.lifeMin = 0.9f;
    m.lifeMax = 1.4f;
    fx.Emit(m, at, count);
}
}  // namespace

void StormTravel(EffectsSystem& fx, Vector2 at, Vector2 velocity, bool plasma, float dt, float& accumulator) {
    VfxSpec s;
    s.sprite = VfxSprite::ElectricArc;
    s.blend = VfxBlend::Additive;
    s.direction = std::atan2(velocity.y, velocity.x) + kPi;
    s.spread = 1.4f;
    s.speedMin = 20.0f;
    s.speedMax = 70.0f;
    s.sizeMin = plasma ? 4.0f : 3.0f;
    s.sizeMax = plasma ? 8.0f : 6.0f;
    s.sizeEnd = 0.3f;
    s.spinMin = -6.0f;
    s.spinMax = 6.0f;
    s.lifeMin = 0.1f;
    s.lifeMax = 0.24f;
    s.spawnRadius = plasma ? 8.0f : 5.0f;
    fx.EmitRate(s, at, plasma ? 46.0f : 30.0f, dt, accumulator);
}

void StormHit(EffectsSystem& fx, Vector2 at, bool plasma) {
    if (!plasma) {  // a storm feather: crackling forks only (the eagle / falcon mark is the feathers it sheds)
        Forks(fx, at, 4, 34.0f, 2.6f, 0.18f, Rnd(fx, 0.0f, kTau));
        Glow(fx, at, 20.0f, kBoltBlue, 0.14f, 0.45f);
        fx.Sound("lightning/zap", at, 1, 0.4f, 0.06f);
        return;
    }
    VfxSpec flash;
    flash.sprite = VfxSprite::ElectricFlash;
    flash.essential = true;
    flash.speedMin = flash.speedMax = 0.0f;
    flash.sizeMin = flash.sizeMax = plasma ? 26.0f : 20.0f;
    flash.lifeMin = flash.lifeMax = 0.2f;
    flash.popIn = 0.12f;
    flash.sizeEnd = 1.2f;
    fx.Emit(flash, at, 1);
    Forks(fx, at, plasma ? 5 : 3, plasma ? 46.0f : 34.0f, 2.6f, 0.16f, Rnd(fx, 0.0f, kTau));
    Glow(fx, at, plasma ? 34.0f : 24.0f, kBoltBlue, 0.16f, 0.6f);
    fx.Sound("lightning/zap", at, 1, plasma ? 0.5f : 0.4f, 0.06f);
}

void WebTravel(EffectsSystem& fx, Vector2 at, Vector2 velocity, float dt, float& accumulator) {
    VfxSpec s;
    s.sprite = VfxSprite::Spark;
    s.color0 = s.color1 = s.color2 = Color{240, 240, 246, 255};
    s.alpha0 = 0.7f;
    s.alpha1 = 0.4f;
    s.alpha2 = 0.0f;
    s.direction = std::atan2(velocity.y, velocity.x) + kPi;
    s.spread = 0.5f;
    s.alignToVelocity = true;
    s.stretch = 0.04f;
    s.speedMin = 30.0f;
    s.speedMax = 80.0f;
    s.sizeMin = 1.5f;
    s.sizeMax = 2.5f;
    s.lifeMin = 0.2f;
    s.lifeMax = 0.35f;
    fx.EmitRate(s, at, 24.0f, dt, accumulator);
}

void WebHit(EffectsSystem& fx, Vector2 at) {
    SilkThreads(fx, at, 40.0f, 12);
    GroundDecal(fx, VfxSprite::Ring, at, 26.0f, 0.0f, Color{240, 240, 246, 255}, 0.5f, 0.6f);
    fx.Sound("beast/web", at, 2, 0.5f, 0.06f);
}

void WebZoneTick(EffectsSystem& fx, Vector2 at, float radius, float fade, float dt, float& accumulator) {
    if (fade <= 0.05f) return;
    // Venom beads on the silk swell and drip: lime drops with a violet rim fall a little and burst.
    accumulator += dt * (2.0f + radius * 0.03f) * fade;
    while (accumulator >= 1.0f) {
        accumulator -= 1.0f;
        const float a = Rnd(fx, 0.0f, kTau);
        const Vector2 p = Add(at, Scale(FromAngle(a), radius * std::sqrt(Rnd(fx, 0.04f, 0.8f))));
        VfxSpec drop;
        drop.sprite = VfxSprite::Droplet;
        drop.color0 = drop.color1 = Color{190, 242, 96, 255};
        drop.color2 = Color{120, 60, 170, 255};
        drop.alpha0 = drop.alpha1 = 0.95f;
        drop.alpha2 = 0.0f;
        drop.direction = kPi * 0.5f;
        drop.spread = 0.2f;
        drop.speedMin = 10.0f;
        drop.speedMax = 20.0f;
        drop.gravity = 120.0f;
        drop.alignToVelocity = true;
        drop.randomAngle = false;
        drop.sizeMin = 2.5f;
        drop.sizeMax = 3.5f;
        drop.lifeMin = drop.lifeMax = 0.45f;
        fx.Emit(drop, p, 1);
        VfxSpec glint;
        glint.sprite = VfxSprite::Star4;
        glint.blend = VfxBlend::Additive;
        glint.color0 = glint.color1 = glint.color2 = Color{220, 255, 160, 255};
        glint.speedMin = glint.speedMax = 0.0f;
        glint.sizeMin = 3.0f;
        glint.sizeMax = 5.0f;
        glint.sizeEnd = 0.2f;
        glint.lifeMin = 0.3f;
        glint.lifeMax = 0.45f;
        fx.Emit(glint, Add(p, {Rnd(fx, -14.0f, 14.0f), Rnd(fx, -14.0f, 14.0f)}), 1);
    }
}

void SilkCocoon(EffectsSystem& fx, Vector2 at, float targetRadius, float life) {
    VfxSpec s;
    s.sprite = VfxSprite::SilkWrap;
    s.layer = VfxLayer::Over;
    s.essential = true;
    s.randomAngle = false;
    s.speedMin = s.speedMax = 0.0f;
    s.sizeMin = s.sizeMax = std::max(16.0f, targetRadius * 1.15f);
    s.sizeEnd = 1.0f;
    s.popIn = 0.12f;
    s.alpha0 = s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.lifeMin = s.lifeMax = std::max(0.5f, life);
    fx.Emit(s, at, 1);
    SilkThreads(fx, at, targetRadius * 1.5f, 8);
}

int FrogRain::Count(float radius) { return std::clamp(static_cast<int>(radius / 9.0f), 14, 30); }
float FrogRain::Period(int drop) { return 0.55f + 0.35f * Hash01(drop, 11); }
float FrogRain::Offset(int drop) { return Period(drop) * Hash01(drop, 29); }
float FrogRain::Seed(Vector2 center) { return std::fmod(std::fabs(center.x * 0.013f + center.y * 0.029f), 97.0f); }

Vector2 FrogRain::Spot(Vector2 center, float radius, int drop, int cycle) {
    const int seed = static_cast<int>(Seed(center) * 1000.0f);
    const float a = kTau * Hash01(drop * 131 + seed, cycle * 7 + 3);
    const float d = radius * 0.9f * std::sqrt(Hash01(drop * 71 + seed, cycle * 13 + 5));
    return Add(center, Scale(FromAngle(a), d));
}

void FrogRainTick(EffectsSystem& fx, Vector2 at, float radius, float age, float dt, float duration) {
    const int count = FrogRain::Count(radius);
    for (int k = 0; k < count; ++k) {
        const float period = FrogRain::Period(k);
        const float offset = FrogRain::Offset(k) + FrogRain::kStart;
        // Landing times: offset + n * period. Did one fall inside (age - dt, age]?
        const float n = std::floor((age - offset) / period);
        if (n < 0.0f) continue;
        const float landing = offset + n * period;
        if (landing <= age - dt || landing > duration - 0.35f) continue;
        const Vector2 spot = FrogRain::Spot(at, radius, k, static_cast<int>(n));
        ToxinSmoke(fx, spot, 12.0f, 2);
        VfxSpec splash;
        splash.sprite = VfxSprite::Droplet;
        splash.color0 = kAzureLight;
        splash.color1 = kAzure;
        splash.color2 = kAzure;
        splash.speedMin = 40.0f;
        splash.speedMax = 90.0f;
        splash.gravity = 200.0f;
        splash.alignToVelocity = true;
        splash.sizeMin = 2.0f;
        splash.sizeMax = 3.5f;
        splash.lifeMin = 0.2f;
        splash.lifeMax = 0.35f;
        fx.Emit(splash, spot, 3);
        if (Hash01(k, static_cast<int>(n)) < 0.25f) {
            VfxSpec gold = splash;
            gold.sprite = VfxSprite::Star4;
            gold.blend = VfxBlend::Additive;
            gold.color0 = gold.color1 = gold.color2 = kFrogGold;
            gold.gravity = 0.0f;
            gold.speedMin = gold.speedMax = 0.0f;
            gold.sizeMin = 4.0f;
            gold.sizeMax = 6.0f;
            fx.Emit(gold, spot, 1);
        }
        fx.Sound("beast/spit", spot, 1, 0.22f, 0.1f);
        if (Hash01(k + 7, static_cast<int>(n) + 3) < 0.07f) DeathSkullRise(fx, spot, 15.0f, Color{170, 200, 255, 255});  // round 6: deadly air
    }
}


// Living ground zones of the Base Pets (2026-12-08 round 2): GroundZone::style 3 river (Crocodile River Ambush),
// 4 quake (Wild Boar Stampede Quake), 5 venom (Scorpion Venom Eruption). Particles only; the ground is
// drawn by WorldRenderer::DrawBeastZone.
void BeastStyleZoneTick(EffectsSystem& fx, int style, Vector2 at, float radius, float fade, float dt) {
    if (fade <= 0.05f) return;
    const float area = std::max(0.6f, radius / 160.0f);
    auto chance = [&](float rate) { return fx.RandomUnit() < rate * area * fade * dt; };
    auto spot = [&](float inner) {
        const float a = Rnd(fx, 0.0f, kTau);
        const float d = radius * std::sqrt(Rnd(fx, inner, 0.92f));
        return Add(at, Scale(FromAngle(a), d));
    };
    if (style == 6) {  // salamander firestorm: flames lick up over the burnt ground, embers, pillars, whirls, smoke
        if (chance(30.0f)) FlameTongues(fx, spot(0.0f), 2, 6.0f, 9.0f, 15.0f, -kPi * 0.5f, 0.6f, 40.0f, 110.0f, 0.35f, 0.6f, -160.0f, 2.5f);
        if (chance(14.0f)) Embers(fx, spot(0.0f), 8.0f, 2);
        if (chance(1.3f)) FirePillar(fx, spot(0.1f), radius * 0.09f, 0.0f);
        if (chance(0.8f)) FireWhirlSpin(fx, spot(0.2f), radius * 0.12f, 1.4f);
        if (chance(1.5f)) Fling(fx, S::Smoke, spot(0.0f), Color{120, 106, 98, 255}, 1, 12.0f, 18.0f, 10.0f, 30.0f, -kPi * 0.5f, 0.8f, -40.0f, 1.0f, 1.5f);
        return;
    }
    if (style == 3) {  // murky river: bubbles, spurts, a snapping jaw now and then, low water mist, geysers
        if (chance(0.8f)) WaterSpout(fx, spot(0.15f), Rnd(fx, 50.0f, 70.0f), 0.7f);
        if (chance(14.0f)) Fling(fx, S::Bubble1, spot(0.0f), Color{150, 220, 240, 255}, 1, 4.0f, 7.0f, 4.0f, 14.0f, -kPi * 0.5f, 1.0f, -40.0f, 0.5f, 0.8f, VfxLayer::Under);
        if (chance(5.0f)) {
            const Vector2 p = spot(0.1f);
            Mark(fx, S::WaterSplash, p, Rnd(fx, 18.0f, 28.0f), Rnd(fx, 0.0f, kTau), WHITE, 0.45f, VfxLayer::Over, 1.35f);
            Fling(fx, S::Droplet, p, Color{176, 236, 255, 255}, 5, 2.5f, 4.5f, 70.0f, 160.0f, -kPi * 0.5f, 1.6f, 380.0f, 0.3f, 0.55f, VfxLayer::Over, true);
        }
        if (chance(1.4f)) {
            const Vector2 p = spot(0.15f);
            Mark(fx, S::BiteMarks, p, Rnd(fx, 34.0f, 44.0f), Rnd(fx, 0.0f, kTau), Color{236, 248, 255, 255}, 0.55f, VfxLayer::Over, 1.1f);
            Mark(fx, S::WaterSplash, p, 34.0f, 0.0f, WHITE, 0.4f, VfxLayer::Under, 1.5f);
            fx.Sound("beast/bite", p, 1, 0.18f, 0.1f);
        }
        if (chance(4.0f)) {
            VfxSpec m;
            m.sprite = S::Mist;
            m.layer = VfxLayer::Over;
            m.color0 = Color{170, 226, 240, 255};
            m.color1 = Color{96, 170, 200, 255};
            m.color2 = Color{60, 120, 150, 255};
            m.alpha0 = 0.32f;
            m.alpha1 = 0.2f;
            m.alpha2 = 0.0f;
            m.sizeMin = 26.0f;
            m.sizeMax = 42.0f;
            m.sizeEnd = 1.6f;
            m.speedMin = 4.0f;
            m.speedMax = 14.0f;
            m.gravity = -10.0f;
            m.lifeMin = 1.0f;
            m.lifeMax = 1.5f;
            fx.Emit(m, spot(0.0f), 1);
        }
    } else if (style == 4) {  // quake: dust kicked off the shaking ground, jumping pebbles, a spike of earth
        if (chance(0.9f)) RockSpike(fx, spot(0.15f), Rnd(fx, 44.0f, 62.0f), Rnd(fx, -0.25f, 0.25f), 0.8f);
        if (chance(10.0f)) Dust(fx, spot(0.0f), 10.0f, 1, Color{176, 146, 104, 255});
        if (chance(9.0f)) Fling(fx, S::Debris, spot(0.0f), Color{140, 110, 76, 255}, 2, 2.0f, 4.0f, 50.0f, 120.0f, -kPi * 0.5f, 1.2f, 420.0f, 0.25f, 0.45f, VfxLayer::Over, false, 8.0f);
        if (chance(1.6f)) {
            const Vector2 p = spot(0.1f);
            Burst(fx, Element::Earth, p, Rnd(fx, 26.0f, 36.0f), 0.6f);
            GroundDecal(fx, S::EarthCracks, p, Rnd(fx, 40.0f, 60.0f), Rnd(fx, 0.0f, kTau), WHITE, 1.4f, 0.6f);
            Dust(fx, p, 18.0f, 3, Color{176, 146, 104, 255});
        }
        if (chance(1.2f)) {
            const Vector2 p = spot(0.0f);
            GroundDecal(fx, S::HoofPrint, p, Rnd(fx, 22.0f, 28.0f), Rnd(fx, 0.0f, kTau), Color{92, 66, 40, 255}, 1.6f, 0.55f);
        }
    } else if (style == 5) {  // venom: geysers of lime venom out of violet pools, stingers stabbing up, skulls of miasma rising
        if (chance(0.45f)) DeathSkullRise(fx, spot(0.1f), Rnd(fx, 15.0f, 21.0f));
        if (chance(1.4f)) Miasma(fx, spot(0.0f), 50.0f, 2);
        if (chance(10.0f)) Fling(fx, S::Bubble1, spot(0.0f), WHITE, 1, 4.0f, 7.0f, 4.0f, 12.0f, -kPi * 0.5f, 1.0f, -40.0f, 0.45f, 0.7f, VfxLayer::Under);
        if (chance(2.6f)) {
            const Vector2 p = spot(0.1f);
            Mark(fx, S::Splash, p, Rnd(fx, 20.0f, 28.0f), Rnd(fx, 0.0f, kTau), WHITE, 0.6f, VfxLayer::Under, 1.2f);
            Fling(fx, S::Droplet, p, Color{190, 242, 96, 255}, 6, 2.5f, 4.5f, 90.0f, 190.0f, -kPi * 0.5f, 0.9f, 420.0f, 0.35f, 0.6f, VfxLayer::Over, true);
            ToxinSmoke(fx, p, 14.0f, 2);
        }
        if (chance(1.3f)) {
            const Vector2 p = spot(0.15f);
            Mark(fx, S::Stinger, p, Rnd(fx, 30.0f, 38.0f), -kPi * 0.5f + Rnd(fx, -0.5f, 0.5f), WHITE, 0.5f, VfxLayer::Over, 1.15f);
            Fling(fx, S::Droplet, p, Color{170, 100, 228, 255}, 3, 2.0f, 3.5f, 50.0f, 110.0f, -kPi * 0.5f, 1.4f, 300.0f, 0.3f, 0.5f, VfxLayer::Over, true);
        }
    }
}

}  // namespace elymon::vfx
