// Mythical Pets, MAGMA batch (owner spec 2026-12-09, docs/MYTHICAL_PETS_DESIGN.md): presentation of Phoenix,
// Magma Chimera and Cerberus. Visual only, own RNG (EffectsSystem). Every skill is staged in beats with
// EffectsSystem::SetEmitDelay: prepare (cracks glow, pressure), cast (the body part / spirit), impact (eruption,
// debris, shake), aftermath (lava, smoke, embers). Lava and fire are the energy group (flat sprites + a thin
// additive glow, no ink); basalt is the solid group (inked sprites). Main shapes are `essential`.
#include "systems/MythicVfx.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BossVfx.h"
#include "systems/EffectsSystem.h"

namespace elymon::vfx {

using namespace elymon::math;

namespace {

constexpr Color kWhiteHot{255, 246, 200, 255};
constexpr Color kGold{255, 210, 90, 255};
constexpr Color kOrange{255, 138, 30, 255};
constexpr Color kLava{226, 64, 28, 255};
constexpr Color kCrimson{154, 30, 20, 255};
constexpr Color kAsh{58, 46, 48, 255};
constexpr float kUp = -kPi * 0.5f;

float Rnd(EffectsSystem& fx, float lo, float hi) { return lo + (hi - lo) * fx.RandomUnit(); }

// RAII: emit everything inside `seconds` later (restores the outer delay).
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

void Light(EffectsSystem& fx, Vector2 at, float size, Color c, float life, float alpha = 0.7f, VfxLayer layer = VfxLayer::Over) {
    // Heat light stays a glow under the fire, never a white-out over the screen: additive light only up to
    // the Over layer, and softer than the callers ask (the first lab shots washed the area out to white).
    if (layer == VfxLayer::Top) layer = VfxLayer::Over;
    alpha *= 0.6f;
    size = std::min(size, 420.0f);
    VfxSpec s;
    s.sprite = VfxSprite::SoftGlow;
    s.blend = VfxBlend::Additive;
    s.layer = layer;
    s.color0 = s.color1 = s.color2 = c;
    s.alpha0 = alpha;
    s.alpha1 = alpha * 0.55f;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = 1.3f;
    s.speedMin = s.speedMax = 0.0f;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, 1);
}

// One sprite standing still (spirit, claw rake, fang mark, pillar, volcano), popping in and fading out.
void Still(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float rotationRad, float life, VfxLayer layer,
           float sizeEnd = 1.1f, float popIn = 0.2f, float alpha = 1.0f, Color tint = WHITE) {
    VfxSpec s;
    s.sprite = sprite;
    s.layer = layer;
    s.color0 = s.color1 = tint;
    s.color2 = Color{static_cast<unsigned char>(tint.r * 0.8f), static_cast<unsigned char>(tint.g * 0.7f),
                     static_cast<unsigned char>(tint.b * 0.7f), 255};
    s.alpha0 = alpha;
    s.alpha1 = alpha;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = sizeEnd;
    s.popIn = popIn;
    s.speedMin = s.speedMax = 0.0f;
    s.randomAngle = false;
    s.direction = rotationRad;
    s.alignToVelocity = false;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    VfxSpec t = s;
    fx.Emit(t, at, 1, rotationRad);
}

// Sprites that must face a direction: Emit with alignToVelocity and a tiny speed in that direction.
void Facing(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float angle, float life, VfxLayer layer,
            float sizeEnd = 1.1f, float popIn = 0.2f, float alpha = 1.0f, float speed = 0.01f) {
    VfxSpec s;
    s.sprite = sprite;
    s.layer = layer;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{220, 190, 180, 255};
    s.alpha0 = alpha;
    s.alpha1 = alpha;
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

void Decal(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float rotation, float life, float alpha = 0.95f,
           VfxBlend blend = VfxBlend::Alpha) {
    VfxDecal d;
    d.sprite = sprite;
    d.blend = blend;
    d.position = at;
    d.size = size;
    d.rotation = rotation;
    d.color = WHITE;
    d.alpha = alpha;
    d.life = d.maxLife = life;
    d.fadeIn = 0.12f;
    fx.Decal(d);
}

// Glowing magma fissure in the ground (decal) with a little heat over it.
void Crack(EffectsSystem& fx, Vector2 at, float size, float rotation, float life) {
    Decal(fx, VfxSprite::MagmaCrack, at, size, rotation, life);
    Light(fx, at, size * 0.45f, kLava, std::min(life, 0.8f), 0.3f, VfxLayer::Under);
}

// A lava gobbet shower (liquid: arcs up and falls back, flat sprites).
void Gobbets(EffectsSystem& fx, Vector2 at, int count, float speed, float direction = kUp, float spread = 2.2f, float size = 6.0f) {
    VfxSpec s;
    s.sprite = VfxSprite::LavaBlob;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{170, 90, 80, 255};
    s.alpha0 = s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.sizeMin = size * 0.6f;
    s.sizeMax = size * 1.3f;
    s.sizeEnd = 0.6f;
    s.speedMin = speed * 0.45f;
    s.speedMax = speed;
    s.direction = direction;
    s.spread = spread;
    s.gravity = 620.0f;
    s.drag = 0.6f;
    s.lifeMin = 0.45f;
    s.lifeMax = 0.8f;
    s.alignToVelocity = true;
    s.essential = true;
    fx.Emit(s, at, count);
}

// Red-hot basalt chunks (solid group: inked sprite), tumbling.
void Rocks(EffectsSystem& fx, Vector2 at, int count, float speed, float direction = kUp, float spread = kTau, float size = 7.0f) {
    VfxSpec s;
    s.sprite = VfxSprite::VolcanicRock;
    s.layer = VfxLayer::Over;
    s.color0 = WHITE;
    s.color1 = Color{200, 170, 170, 255};
    s.color2 = Color{120, 100, 104, 255};
    s.alpha0 = s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.sizeMin = size * 0.6f;
    s.sizeMax = size * 1.4f;
    s.sizeEnd = 0.8f;
    s.speedMin = speed * 0.4f;
    s.speedMax = speed;
    s.direction = direction;
    s.spread = spread;
    s.gravity = 700.0f;
    s.drag = 0.5f;
    s.spinMin = -7.0f;
    s.spinMax = 7.0f;
    s.lifeMin = 0.5f;
    s.lifeMax = 0.9f;
    s.essential = true;
    fx.Emit(s, at, count);
}

// Heavy dark volcanic smoke low on the ground (never a disc: a few drifting puffs).
void Smoke(EffectsSystem& fx, Vector2 at, float radius, int count) { bossvfx::AshSmoke(fx, at, radius, count); }

// A lava fountain standing on the ground (`height` = drawn height) with its splash, gobbets and glow.
void Pillar(EffectsSystem& fx, Vector2 at, float height, float life = 0.75f, bool sound = true) {
    Still(fx, VfxSprite::LavaPillar, at, height * 0.5f, 0.0f, life, VfxLayer::Over, 1.08f, 0.22f);
    Light(fx, Add(at, {0.0f, -height * 0.35f}), height * 0.55f, kOrange, life * 0.8f, 0.45f);
    Gobbets(fx, Add(at, {0.0f, -height * 0.6f}), fx.Extras() ? 9 : 5, height * 2.4f, kUp, 1.9f, 4.0f + height * 0.03f);
    bossvfx::Flames(fx, at, height * 0.18f, 4, kUp, 0.9f);
    bossvfx::Cinders(fx, Add(at, {0.0f, -height * 0.5f}), height * 0.2f, 6);
    Decal(fx, VfxSprite::LavaPool, at, height * 0.22f, Rnd(fx, 0.0f, kTau), life + 1.4f, 0.9f);
    if (sound) fx.Sound("mythic/eruption", at, 4, 0.55f, 0.05f);
}

// The heart of a magma explosion: fire burst peak, light, lava, rock, smoke, scorch and cracks.
// `light`: the small repeated blasts (volcano bombs) keep less smoke and fewer cracks so the area stays readable.
void MagmaBlast(EffectsSystem& fx, Vector2 at, float radius, float shake, const char* sound = "mythic/explosion", bool light = false) {
    VfxSpec peak;
    peak.sprite = VfxSprite::FireBurst;
    peak.layer = VfxLayer::Over;
    peak.color0 = peak.color1 = WHITE;
    peak.color2 = Color{200, 110, 80, 255};
    peak.alpha0 = peak.alpha1 = 1.0f;
    peak.alpha2 = 0.0f;
    peak.sizeMin = peak.sizeMax = radius * 0.55f;
    peak.sizeEnd = 1.5f;
    peak.popIn = 0.25f;
    peak.speedMin = peak.speedMax = 0.0f;
    peak.spinMin = 0.6f;
    peak.spinMax = 1.2f;
    peak.lifeMin = peak.lifeMax = 0.42f;
    peak.essential = true;
    fx.Emit(peak, at, 1);
    Light(fx, at, radius * 1.4f, kOrange, 0.5f, 0.75f, VfxLayer::Top);
    Light(fx, at, radius * 0.6f, kWhiteHot, 0.22f, 0.9f, VfxLayer::Top);
    bossvfx::LavaBurst(fx, at, radius * 0.5f, fx.Extras() ? 16 : 9);
    Gobbets(fx, at, fx.Extras() ? 14 : 8, radius * 3.0f, kUp, kTau, 5.0f + radius * 0.02f);
    Rocks(fx, at, fx.Extras() ? 10 : 6, radius * 3.2f, kUp, kTau, 6.0f + radius * 0.02f);
    bossvfx::Flames(fx, at, radius * 0.6f, fx.Extras() ? 14 : 8, kUp, kTau);
    if (!light || fx.RandomUnit() < 0.35f) Smoke(fx, at, radius * 0.7f, light ? 1 : (fx.Extras() ? 8 : 4));
    bossvfx::Cinders(fx, at, radius * 0.6f, fx.Extras() ? 18 : 9);
    Decal(fx, VfxSprite::Scorch, at, radius * 0.75f, Rnd(fx, 0.0f, kTau), 4.0f, 0.75f);
    for (int i = 0; i < (light ? 1 : 3); ++i) Crack(fx, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * 0.3f)), radius * 0.55f, Rnd(fx, 0.0f, kTau), 3.5f);
    if (shake > 0.0f) fx.Shake(shake);
    if (sound != nullptr) fx.Sound(sound, at, 4, 0.9f, 0.04f);
}

// The spec asks for magma shockwaves: one thin dark-orange front low on the ground, always with debris.
void HeatFront(EffectsSystem& fx, Vector2 at, float from, float to, float life) {
    // A blast of heat rolling out (no ring): tongues of fire and dust thrown outward from points round the
    // centre, staggered so the front reads uneven.
    const int n = fx.Extras() ? 14 : 9;
    const float phase = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < n; ++i) {
        const float a = phase + kTau * static_cast<float>(i) / static_cast<float>(n) + Rnd(fx, -0.2f, 0.2f);
        const float r = from + (to - from) * Rnd(fx, 0.25f, 0.55f);
        const Beat b(fx, life * 0.25f * Rnd(fx, 0.0f, 1.0f));
        const Vector2 p = Add(at, Scale(FromAngle(a), r));
        bossvfx::Flames(fx, p, 10.0f, 1, a, 0.5f);
        bossvfx::Dust(fx, Add(at, Scale(FromAngle(a), r * 1.15f)), 18.0f, 1);
    }
}

// Radial ring of fissures from a centre, each ending in a lava spurt.
void Fissures(EffectsSystem& fx, Vector2 at, float radius, int count, float life, bool spurts) {
    const float phase = Rnd(fx, 0.0f, kTau);
    for (int i = 0; i < count; ++i) {
        const float a = phase + kTau * static_cast<float>(i) / static_cast<float>(count) + Rnd(fx, -0.15f, 0.15f);
        for (int k = 1; k <= 2; ++k) {
            const Vector2 p = Add(at, Scale(FromAngle(a), radius * (0.28f + 0.34f * static_cast<float>(k))));
            Crack(fx, p, radius * (k == 1 ? 0.2f : 0.15f), a + Rnd(fx, -0.4f, 0.4f), life);
        }
        if (spurts) {
            const Beat b(fx, 0.05f * static_cast<float>(i % 4));
            const Vector2 end = Add(at, Scale(FromAngle(a), radius * 0.92f));
            Gobbets(fx, end, 3, 260.0f, kUp, 1.2f, 4.0f);
            bossvfx::Flames(fx, end, 10.0f, 2, kUp, 0.8f);
        }
    }
}

void Feathers(EffectsSystem& fx, Vector2 at, int count, float speed, float size) {
    VfxSpec s;
    s.sprite = VfxSprite::MagmaFeather;
    s.layer = VfxLayer::Over;
    s.color0 = s.color1 = WHITE;
    s.color2 = Color{200, 120, 90, 255};
    s.alpha0 = s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.sizeMin = size * 0.7f;
    s.sizeMax = size * 1.2f;
    s.sizeEnd = 0.6f;
    s.speedMin = speed * 0.4f;
    s.speedMax = speed;
    s.drag = 2.6f;
    s.gravity = 40.0f;
    s.alignToVelocity = true;
    s.lifeMin = 0.5f;
    s.lifeMax = 0.9f;
    s.essential = true;
    fx.Emit(s, at, count);
}

int Head(const std::string& fx) { return fx == "m_triple" ? 1 : 0; }

}  // namespace

bool IsGlacialFx(const std::string& fx) { return fx.size() > 2 && fx[0] == 'g' && fx[1] == '_'; }

bool IsMythicFx(const std::string& fx) {
    return fx.size() > 2 && (fx[0] == 'm' || fx[0] == 'g' || fx[0] == 't' || fx[0] == 's' || fx[0] == 'q' || fx[0] == 'v') && fx[1] == '_';
}

bool IsThunderFx(const std::string& fx) { return fx.size() > 2 && fx[0] == 's' && fx[1] == '_'; }

bool IsTidalFx(const std::string& fx) { return fx.size() > 2 && fx[0] == 't' && fx[1] == '_'; }

bool IsGlacialPet(const std::string& petId) { return petId == "yeti" || petId == "glacial_qilin" || petId == "frost_wyrm"; }

bool IsTidalPet(const std::string& petId) { return petId == "leviathan" || petId == "kraken" || petId == "hippocampus"; }

bool IsThunderPet(const std::string& petId) { return petId == "thunderbird" || petId == "raiju" || petId == "storm_pegasus"; }

bool IsQuakeFx(const std::string& fx) { return fx.size() > 2 && fx[0] == 'q' && fx[1] == '_'; }

bool IsQuakePet(const std::string& petId) { return petId == "behemoth" || petId == "world_turtle" || petId == "gargoyle"; }

bool IsVenomFx(const std::string& fx) { return fx.size() > 2 && fx[0] == 'v' && fx[1] == '_'; }

bool IsVenomPet(const std::string& petId) { return petId == "hydra" || petId == "basilisk" || petId == "manticore"; }

bool IsMythicPet(const std::string& petId) {
    return petId == "phoenix" || petId == "magma_chimera" || petId == "cerberus" || IsGlacialPet(petId) || IsTidalPet(petId) ||
           IsThunderPet(petId) || IsQuakePet(petId) || IsVenomPet(petId);
}

// ---------------------------------------------------------------------------------------------
// Personal hit marks
// ---------------------------------------------------------------------------------------------
void MythicSignatureHit(EffectsSystem& fx, const std::string& petId, Vector2 at, float angle, float size, float power) {
    if (IsGlacialPet(petId)) { GlacialSignatureHit(fx, petId, at, angle, size, power); return; }
    if (IsTidalPet(petId)) { TidalSignatureHit(fx, petId, at, angle, size, power); return; }
    if (IsThunderPet(petId)) { ThunderSignatureHit(fx, petId, at, angle, size, power); return; }
    if (IsQuakePet(petId)) { QuakeSignatureHit(fx, petId, at, angle, size, power); return; }
    if (IsVenomPet(petId)) { VenomSignatureHit(fx, petId, at, angle, size, power); return; }
    const float s = size * (0.8f + 0.3f * power);
    if (power >= 1.5f) {  // an exploding projectile (Magma Orb, Goat's Hellfire)
        MagmaBlast(fx, at, s * (petId == "phoenix" ? 2.6f : 1.9f), petId == "phoenix" ? 0.28f : 0.16f,
                   petId == "phoenix" ? "mythic/orb_burst" : "mythic/bolt_burst");
        return;
    }
    if (petId == "phoenix") {
        Facing(fx, VfxSprite::MagmaFeather, at, s * 0.85f, angle, 0.45f, VfxLayer::Over, 0.7f, 0.1f);
        Light(fx, at, s * 1.6f, kOrange, 0.3f, 0.6f);
        Gobbets(fx, at, 4, 220.0f, angle + kPi, 1.4f, 3.5f);
        bossvfx::Cinders(fx, at, s * 0.4f, 5);
        fx.Sound("mythic/feather_hit", at, 2, 0.6f, 0.05f);
    } else if (petId == "magma_chimera") {
        Still(fx, VfxSprite::MoltenClaw, at, s * 1.6f, angle - kPi * 0.25f, 0.42f, VfxLayer::Over, 1.05f, 0.12f);
        Rocks(fx, at, 4, 260.0f, angle, 1.6f, 5.0f);
        Gobbets(fx, at, 3, 220.0f, kUp, 1.6f, 4.0f);
        Light(fx, at, s * 1.6f, kOrange, 0.3f, 0.55f);
        fx.Sound("mythic/claw_hit", at, 2, 0.6f, 0.05f);
    } else {
        Still(fx, VfxSprite::MagmaFang, at, s * 1.1f, angle + kPi * 0.5f, 0.4f, VfxLayer::Over, 1.0f, 0.1f);
        Gobbets(fx, at, 3, 200.0f, kUp, 1.8f, 3.5f);
        Light(fx, at, s * 1.4f, kLava, 0.28f, 0.55f);
        fx.Sound("mythic/fang_hit", at, 2, 0.6f, 0.05f);
    }
}

// ---------------------------------------------------------------------------------------------
// Basic attacks
// ---------------------------------------------------------------------------------------------
void MythicStrike(EffectsSystem& fx, const std::string& style, Vector2 from, Vector2 to, float petRadius, bool empowered) {
    if (IsGlacialFx(style)) { GlacialStrike(fx, style, from, to, petRadius, empowered); return; }
    if (IsTidalFx(style)) { TidalStrike(fx, style, from, to, petRadius, empowered); return; }
    if (IsThunderFx(style)) { ThunderStrike(fx, style, from, to, petRadius, empowered); return; }
    if (IsQuakeFx(style)) { QuakeStrike(fx, style, from, to, petRadius, empowered); return; }
    if (IsVenomFx(style)) { VenomStrike(fx, style, from, to, petRadius, empowered); return; }
    const float angle = std::atan2(to.y - from.y, to.x - from.x);
    if (style == "m_maul") {  // Chimera: anticipation sparks off the claws, then the rake lands
        Still(fx, VfxSprite::MoltenClaw, to, petRadius * (empowered ? 1.5f : 1.1f), angle - kPi * 0.25f, 0.45f, VfxLayer::Over, 1.05f, 0.12f);
        Rocks(fx, to, empowered ? 8 : 4, 300.0f, angle, 1.8f, 6.0f);
        Gobbets(fx, to, empowered ? 8 : 4, 260.0f, kUp, 1.8f, 4.5f);
        Light(fx, to, petRadius * 1.2f, kOrange, 0.32f, 0.6f);
        Smoke(fx, to, petRadius * 0.4f, 2);
        Decal(fx, VfxSprite::MagmaCrack, to, petRadius * 0.6f, angle, 2.2f);
        fx.Sound("mythic/maul", to, 2, 0.8f, 0.06f);
        if (empowered) fx.Shake(0.12f);
        return;
    }
    // Cerberus: one head bites (three at once when the passive procs).
    const int bites = empowered ? 3 : 1;
    for (int i = 0; i < bites; ++i) {
        const Beat b(fx, 0.05f * static_cast<float>(i));
        const Vector2 p = Add(to, Scale(FromAngle(angle + kPi * 0.5f), (static_cast<float>(i) - 1.0f) * (bites > 1 ? petRadius * 0.35f : 0.0f)));
        Still(fx, VfxSprite::MagmaFang, p, petRadius * (empowered ? 0.75f : 0.62f), angle + kPi * 0.5f, 0.42f, VfxLayer::Over, 1.0f, 0.1f);
        Gobbets(fx, p, 3, 220.0f, kUp, 1.8f, 4.0f);
    }
    Light(fx, to, petRadius * 1.1f, kLava, 0.3f, 0.55f);
    bossvfx::Cinders(fx, to, petRadius * 0.3f, 4);
    fx.Sound("mythic/bite", to, 2, 0.75f, 0.05f);
    if (empowered) {
        fx.Sound("mythic/growl", from, 3, 0.7f, 0.3f);
        fx.Shake(0.1f);
    }
}

void MythicShot(EffectsSystem& fx, const std::string& style, Vector2 at, float angle) {
    if (IsGlacialFx(style)) { GlacialShot(fx, style, at, angle); return; }
    if (IsTidalFx(style)) { TidalShot(fx, style, at, angle); return; }
    if (IsThunderFx(style)) { ThunderShot(fx, style, at, angle); return; }
    if (IsQuakeFx(style)) { QuakeShot(fx, style, at, angle); return; }
    if (IsVenomFx(style)) { VenomShot(fx, style, at, angle); return; }
    (void)style;
    Light(fx, at, 26.0f, kOrange, 0.22f, 0.7f);
    bossvfx::Flames(fx, at, 8.0f, 3, angle, 0.7f);
    bossvfx::Cinders(fx, at, 8.0f, 3);
    fx.Sound("mythic/feather_shot", at, 1, 0.55f, 0.05f);
}

// ---------------------------------------------------------------------------------------------
// Projectile skills (cast beat; the burst is the signature hit at power >= 1.5)
// ---------------------------------------------------------------------------------------------
void MythicCast(EffectsSystem& fx, const std::string& style, Vector2 at, float angle, float petRadius) {
    if (IsGlacialFx(style)) { GlacialCast(fx, style, at, angle, petRadius); return; }
    if (IsTidalFx(style)) { TidalCast(fx, style, at, angle, petRadius); return; }
    if (IsThunderFx(style)) { ThunderCast(fx, style, at, angle, petRadius); return; }
    if (IsQuakeFx(style)) { QuakeCast(fx, style, at, angle, petRadius); return; }
    if (IsVenomFx(style)) { VenomCast(fx, style, at, angle, petRadius); return; }
    if (style == "m_goat") {  // Chimera Q: the goat head on the back rears and spits
        const Vector2 head = Add(at, Scale(FromAngle(angle + kPi), petRadius * 1.0f));
        Light(fx, head, petRadius * 0.9f, kOrange, 0.3f, 0.7f);
        bossvfx::Flames(fx, at, petRadius * 0.25f, 6, angle, 0.9f);
        Smoke(fx, head, petRadius * 0.3f, 2);
        Gobbets(fx, at, 4, 300.0f, angle, 0.8f, 4.0f);
        fx.Sound("mythic/goat_bleat", head, 3, 0.75f, 0.2f);
        fx.Sound("mythic/bolt_cast", at, 3, 0.75f, 0.05f);
        return;
    }
    // Phoenix Q: a wing beat throws the orb; heat shimmers off the wings.
    const Vector2 side{-std::sin(angle), std::cos(angle)};
    for (float sg : {-1.0f, 1.0f}) {
        const Vector2 wing = Sub(at, Add(Scale(FromAngle(angle), petRadius * 0.9f), Scale(side, sg * petRadius * 1.2f)));
        bossvfx::Flames(fx, wing, petRadius * 0.25f, 4, angle, 0.6f);
    }
    Light(fx, at, petRadius * 1.3f, kOrange, 0.35f, 0.75f);
    Gobbets(fx, at, 5, 260.0f, angle, 1.0f, 4.5f);
    bossvfx::HeatHaze(fx, at, petRadius * 0.5f, 3);
    fx.Sound("mythic/wing_flap", at, 3, 0.7f, 0.1f);
    fx.Sound("mythic/orb_cast", at, 3, 0.8f, 0.05f);
}

void MagmaTravel(EffectsSystem& fx, Vector2 at, Vector2 velocity, float radius, bool feather, float dt, float& accumulator) {
    const float back = std::atan2(-velocity.y, -velocity.x);
    VfxSpec s;  // flame tongues streaming behind
    s.sprite = VfxSprite::Flame1;
    s.frames = 3;
    s.frameRate = 16.0f;
    s.color0 = WHITE;
    s.color1 = Color{255, 220, 190, 255};
    s.color2 = Color{150, 80, 70, 255};
    s.alpha2 = 0.0f;
    s.sizeMin = radius * 0.5f;
    s.sizeMax = radius * 0.9f;
    s.sizeEnd = 0.3f;
    s.speedMin = 30.0f;
    s.speedMax = 90.0f;
    s.direction = back;
    s.spread = 0.6f;
    s.lifeMin = 0.16f;
    s.lifeMax = 0.3f;
    s.alignToVelocity = true;
    s.spawnRadius = radius * 0.3f;
    fx.EmitRate(s, at, feather ? 50.0f : 70.0f, dt, accumulator);
    // Lava drips falling off the orb, embers, smoke (a cheap time-sliced extra emitter)
    if (fx.RandomUnit() < dt * (feather ? 10.0f : 22.0f)) {
        VfxSpec d;
        d.sprite = VfxSprite::LavaBlob;
        d.color0 = d.color1 = WHITE;
        d.color2 = Color{150, 70, 60, 255};
        d.alpha2 = 0.0f;
        d.sizeMin = 2.5f;
        d.sizeMax = feather ? 3.5f : 5.5f;
        d.speedMin = 20.0f;
        d.speedMax = 60.0f;
        d.direction = back;
        d.spread = 1.2f;
        d.gravity = 520.0f;
        d.alignToVelocity = true;
        d.lifeMin = 0.3f;
        d.lifeMax = 0.45f;
        fx.Emit(d, at, 1);
    }
    if (fx.RandomUnit() < dt * 14.0f) bossvfx::Cinders(fx, at, radius * 0.5f, 1);
    if (!feather && fx.RandomUnit() < dt * 8.0f) Smoke(fx, at, radius * 0.4f, 1);
}

// ---------------------------------------------------------------------------------------------
// Cone: Chimera Serpent Lash
// ---------------------------------------------------------------------------------------------
void MythicCone(EffectsSystem& fx, const std::string& style, Vector2 origin, float angle, float spread, float range) {
    if (IsGlacialFx(style)) { GlacialCone(fx, style, origin, angle, spread, range); return; }
    if (IsTidalFx(style)) { TidalCone(fx, style, origin, angle, spread, range); return; }
    if (IsThunderFx(style)) { ThunderCone(fx, style, origin, angle, spread, range); return; }
    if (IsQuakeFx(style)) { QuakeCone(fx, style, origin, angle, spread, range); return; }
    if (IsVenomFx(style)) { VenomCone(fx, style, origin, angle, spread, range); return; }
    (void)style;
    // Serpent Lash, in four beats.
    // Prepare: the serpent tail rears behind the Chimera and hisses, embers spit from its jaws.
    // Cast: the magma serpent's head strikes across the whole arc, a molten body whipping behind it, a wall
    //   of fire and lava thrown outward along its path, scorched ground and lava splashes left under it.
    // Impact: at the end of the arc the serpent bites down: a magma burst, rocks, a heavy shake.
    // Aftermath: a wave of heat rolls through the swept area; the scorched band keeps burning and smoking.
    const float a0 = angle - spread * 0.5f;
    const float band = range * 0.72f;
    const Vector2 rear = Add(origin, Scale(FromAngle(a0 - 0.35f), range * 0.32f));
    Facing(fx, VfxSprite::MagmaSerpent, rear, range * 0.2f, a0 + kPi * 0.5f, 0.12f, VfxLayer::Over, 1.15f, 0.3f, 0.9f);
    Gobbets(fx, rear, 4, 160.0f, a0, 0.8f, 4.0f);
    bossvfx::Cinders(fx, rear, 16.0f, 6);
    Light(fx, rear, 70.0f, kOrange, 0.25f, 0.5f);
    fx.Sound("mythic/hiss", origin, 3, 0.85f, 0.1f);

    const int n = fx.Extras() ? 15 : 11;
    const float sweep = 0.26f;
    const float lead = 0.07f;
    {
        const Beat b(fx, lead);
        fx.Sound("mythic/tail_lash", origin, 4, 1.0f, 0.05f);
        fx.Shake(0.15f);
    }
    for (int i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(n - 1);
        const float a = a0 + spread * t;
        const float tangent = a + kPi * 0.5f;
        const Beat b(fx, lead + sweep * t);
        const Vector2 p = Add(origin, Scale(FromAngle(a), band));
        const bool last = i == n - 1;
        // the striking head, drawn a little ahead along the path; the molten body stays behind it and fades
        if (!last) Facing(fx, VfxSprite::MagmaSerpent, p, range * 0.17f, tangent, 0.05f, VfxLayer::Top, 1.0f, 0.0f, 1.0f);
        Facing(fx, VfxSprite::LavaBlob, p, range * 0.12f, tangent, 0.32f, VfxLayer::Over, 0.55f, 0.0f, 0.95f);
        Facing(fx, VfxSprite::LavaBlob, Add(origin, Scale(FromAngle(a), band * 0.88f)), range * 0.07f, tangent, 0.26f, VfxLayer::Over, 0.5f, 0.0f, 0.9f);
        // fire and lava thrown outward off the whip
        bossvfx::Flames(fx, Add(origin, Scale(FromAngle(a), band * 1.08f)), range * 0.08f, fx.Extras() ? 4 : 3, a, 0.55f);
        Gobbets(fx, Add(origin, Scale(FromAngle(a), band * 1.05f)), fx.Extras() ? 4 : 3, 330.0f, a, 0.7f, 6.0f);
        bossvfx::Cinders(fx, p, 18.0f, 3);
        Light(fx, p, range * 0.38f, kOrange, 0.3f, 0.45f);
        // the ground it crossed: scorched band, small lava splashes near the outer edge
        Decal(fx, VfxSprite::Scorch, Add(origin, Scale(FromAngle(a + Rnd(fx, -0.05f, 0.05f)), band * Rnd(fx, 0.82f, 1.02f))),
              range * Rnd(fx, 0.16f, 0.22f), Rnd(fx, 0.0f, kTau), 3.5f, 0.55f);
        if (i % 2 == 0) {
            Decal(fx, VfxSprite::LavaPool, Add(origin, Scale(FromAngle(a), band * Rnd(fx, 0.95f, 1.15f))), range * Rnd(fx, 0.06f, 0.09f),
                  Rnd(fx, 0.0f, kTau), 2.6f, 0.9f);
        }
        if (i % 3 == 1) {
            Rocks(fx, p, 2, 300.0f, a, 0.7f, 6.0f);
            fx.Sound("mythic/lava_splash", p, 2, 0.55f, 0.08f);
        }
        if (i % 4 == 2) Smoke(fx, Add(origin, Scale(FromAngle(a), band * 0.9f)), range * 0.12f, 1);
        if (last) {
            // Impact: the serpent bites down at the end of the arc.
            Facing(fx, VfxSprite::MagmaSerpent, p, range * 0.2f, tangent + 0.35f, 0.34f, VfxLayer::Top, 1.12f, 0.1f, 1.0f);
            MagmaBlast(fx, Add(p, Scale(FromAngle(tangent), range * 0.12f)), range * 0.42f, 0.35f, "mythic/bite", true);
            bossvfx::Flames(fx, p, range * 0.16f, fx.Extras() ? 10 : 6, a, 1.4f);
            fx.Sound("mythic/explosion", p, 3, 0.75f, 0.05f);
        }
    }
    // Aftermath: a wave of heat rolls out through the swept area, then the band keeps smouldering.
    {
        const Beat b(fx, lead + sweep * 0.6f);
        const int m = fx.Extras() ? 12 : 8;
        for (int i = 0; i < m; ++i) {
            const float a = a0 + spread * Rnd(fx, 0.05f, 0.95f);
            const Beat w(fx, 0.12f * Rnd(fx, 0.0f, 1.0f));
            const Vector2 p = Add(origin, Scale(FromAngle(a), range * Rnd(fx, 0.35f, 0.65f)));
            bossvfx::Flames(fx, p, 12.0f, 2, a, 0.5f);
            bossvfx::Dust(fx, Add(p, Scale(FromAngle(a), 30.0f)), 16.0f, 1);
        }
        bossvfx::HeatHaze(fx, Add(origin, Scale(FromAngle(angle), band)), range * 0.4f, 4);
    }
    for (int k = 0; k < 4; ++k) {
        const Beat b(fx, lead + sweep + 0.18f + 0.22f * static_cast<float>(k));
        for (int i = 0; i < 3; ++i) {
            const float a = a0 + spread * Rnd(fx, 0.0f, 1.0f);
            const Vector2 p = Add(origin, Scale(FromAngle(a), band * Rnd(fx, 0.85f, 1.05f)));
            bossvfx::Flames(fx, p, 9.0f, 1, kUp, 0.5f);
            bossvfx::Cinders(fx, p, 14.0f, 2);
        }
        if (k % 2 == 0) Smoke(fx, Add(origin, Scale(FromAngle(a0 + spread * Rnd(fx, 0.2f, 0.8f)), band)), range * 0.14f, 1);
    }
}

// ---------------------------------------------------------------------------------------------
// Self pulse: Cerberus Hellfire Roar
// ---------------------------------------------------------------------------------------------
void MythicPulse(EffectsSystem& fx, const std::string& style, Vector2 at, float radius) {
    if (IsGlacialFx(style)) { GlacialPulse(fx, style, at, radius); return; }
    if (IsTidalFx(style)) { TidalPulse(fx, style, at, radius); return; }
    if (IsThunderFx(style)) { ThunderPulse(fx, style, at, radius); return; }
    if (IsQuakeFx(style)) { QuakePulse(fx, style, at, radius); return; }
    if (IsVenomFx(style)) { VenomPulse(fx, style, at, radius); return; }
    (void)style;
    // Three throats roar: the three heads in magma over the hound, then the ground answers.
    Still(fx, VfxSprite::HellMaw, Add(at, {0.0f, -radius * 0.45f}), radius * 0.42f, 0.0f, 0.8f, VfxLayer::Top, 1.25f, 0.25f, 0.95f);
    Light(fx, at, radius * 0.9f, kLava, 0.6f, 0.5f);
    fx.Sound("mythic/roar3", at, 4, 1.0f, 0.2f);
    {
        const Beat b(fx, 0.12f);
        HeatFront(fx, at, radius * 0.25f, radius * 1.02f, 0.45f);
        Fissures(fx, at, radius, 10, 3.5f, true);
        bossvfx::Flames(fx, at, radius * 0.5f, fx.Extras() ? 18 : 10, kUp, kTau);
        Rocks(fx, at, 8, radius * 2.6f, kUp, kTau, 6.0f);
        Smoke(fx, at, radius * 0.7f, 6);
        fx.Shake(0.35f);
        fx.Sound("mythic/rock_crack", at, 3, 0.8f, 0.05f);
    }
    {
        const Beat b(fx, 0.35f);
        bossvfx::Cinders(fx, at, radius * 0.8f, 14);
        bossvfx::HeatHaze(fx, at, radius * 0.6f, 5);
    }
}

// ---------------------------------------------------------------------------------------------
// Novas: Phoenix Rebirth, Cerberus Gates of Hell
// ---------------------------------------------------------------------------------------------
void MythicNova(EffectsSystem& fx, const std::string& style, Vector2 at, float radius) {
    if (IsGlacialFx(style)) { GlacialNova(fx, style, at, radius); return; }
    if (IsTidalFx(style)) { TidalNova(fx, style, at, radius); return; }
    if (IsThunderFx(style)) { ThunderNova(fx, style, at, radius); return; }
    if (IsQuakeFx(style)) { QuakeNova(fx, style, at, radius); return; }
    if (IsVenomFx(style)) { VenomNova(fx, style, at, radius); return; }
    if (style == "m_rebirth") {
        // Cast: a column of fire swallows the Phoenix, then the firebird spirit spreads its wings.
        Pillar(fx, at, radius * 0.85f, 0.9f, false);
        bossvfx::Flames(fx, at, radius * 0.15f, 16, kUp, 0.7f);
        Light(fx, at, radius * 0.8f, kOrange, 0.8f, 0.6f, VfxLayer::Under);
        fx.Sound("mythic/phoenix_cry", at, 5, 1.0f, 0.3f);
        fx.Sound("mythic/rebirth", at, 5, 1.0f, 0.3f);
        {
            const Beat b(fx, 0.14f);
            Facing(fx, VfxSprite::PhoenixSpirit, Add(at, {0.0f, -radius * 0.2f}), radius * 0.5f, kUp, 1.1f, VfxLayer::Top, 2.0f, 0.3f, 0.95f, 2.0f);
            Light(fx, at, radius * 1.0f, kGold, 0.5f, 0.45f, VfxLayer::Under);
            fx.Shake(0.55f);
            Feathers(fx, at, fx.Extras() ? 22 : 12, radius * 4.0f, 9.0f);
        }
        for (int w = 0; w < 3; ++w) {  // three waves of fire rolling out
            const Beat b(fx, 0.18f + 0.16f * static_cast<float>(w));
            const float r = radius * (0.35f + 0.3f * static_cast<float>(w));
            for (int i = 0; i < 12; ++i) {  // uneven tongues of fire (jittered: a wave, not a ring)
                const float a = kTau * static_cast<float>(i) / 12.0f + 0.26f * static_cast<float>(w) + Rnd(fx, -0.18f, 0.18f);
                bossvfx::Flames(fx, Add(at, Scale(FromAngle(a), r * Rnd(fx, 0.75f, 1.2f))), Rnd(fx, 10.0f, 20.0f), 2, a, 0.6f);
            }
            fx.Sound("mythic/fire_wave", at, 3, 0.7f, 0.05f);
        }
        // Aftermath: magma rains back down across the area and the ground stays scorched.
        for (int i = 0; i < 12; ++i) {
            const Beat b(fx, 0.45f + 0.06f * static_cast<float>(i));
            const float a = Rnd(fx, 0.0f, kTau);
            const Vector2 p = Add(at, Scale(FromAngle(a), radius * std::sqrt(Rnd(fx, 0.08f, 0.95f))));
            Gobbets(fx, p, 4, 200.0f, kUp, 1.4f, 5.0f);
            Decal(fx, VfxSprite::LavaPool, p, Rnd(fx, 18.0f, 30.0f), Rnd(fx, 0.0f, kTau), 3.5f, 0.9f);
            if (i % 3 == 0) fx.Sound("mythic/lava_splash", p, 2, 0.5f, 0.08f);
        }
        Decal(fx, VfxSprite::Scorch, at, radius * 0.9f, 0.0f, 5.0f, 0.6f);
        return;
    }
    // Gates of Hell: the earth tears open, giant lava pillars erupt one after another across the area.
    Still(fx, VfxSprite::HellMaw, Add(at, {0.0f, -radius * 0.22f}), radius * 0.2f, 0.0f, 1.0f, VfxLayer::Over, 1.2f, 0.3f, 0.75f);
    fx.Sound("mythic/roar3", at, 5, 1.0f, 0.2f);
    fx.Sound("mythic/hellgate", at, 5, 1.0f, 0.3f);
    Fissures(fx, at, radius, 7, 5.0f, false);
    HeatFront(fx, at, radius * 0.15f, radius, 0.55f);
    fx.Shake(0.45f);
    const float phase = Rnd(fx, 0.0f, kTau);
    const int pillars = fx.Extras() ? 16 : 11;
    for (int i = 0; i < pillars; ++i) {  // a spiral of eruptions from the hound outward
        const float t = static_cast<float>(i) / static_cast<float>(pillars - 1);
        const float a = phase + t * kTau * 1.6f;
        const Vector2 p = Add(at, Scale(FromAngle(a), radius * (0.25f + 0.68f * t)));
        const Beat b(fx, 0.12f + 0.055f * static_cast<float>(i));
        Pillar(fx, p, Rnd(fx, 150.0f, 210.0f), 0.8f, i % 3 == 0);
        Rocks(fx, p, 3, 340.0f, kUp, 2.4f, 6.0f);
        if (i % 4 == 0) fx.Shake(0.18f);
    }
    {
        const Beat b(fx, 0.12f + 0.055f * static_cast<float>(pillars) + 0.05f);
        MagmaBlast(fx, at, radius * 0.6f, 0.6f, "mythic/explosion_big");
        HeatFront(fx, at, radius * 0.3f, radius * 1.1f, 0.5f);
        Smoke(fx, at, radius * 0.8f, 10);
    }
}

// ---------------------------------------------------------------------------------------------
// Ground zones: Phoenix Eruption, Chimera Volcanic Eruption
// ---------------------------------------------------------------------------------------------
void MythicZoneStart(EffectsSystem& fx, const std::string& style, Vector2 at, float radius, float duration) {
    if (IsGlacialFx(style)) { GlacialZoneStart(fx, style, at, radius, duration); return; }
    if (IsTidalFx(style)) { TidalZoneStart(fx, style, at, radius, duration); return; }
    if (IsThunderFx(style)) { ThunderZoneStart(fx, style, at, radius, duration); return; }
    if (IsQuakeFx(style)) { QuakeZoneStart(fx, style, at, radius, duration); return; }
    if (IsVenomFx(style)) { VenomZoneStart(fx, style, at, radius, duration); return; }
    if (style == "m_volcano") {
        // Prepare: the ground bulges and splits; cast: a volcano heaves out and erupts; the bombs follow (ticks).
        Fissures(fx, at, radius, 6, duration + 0.6f, false);
        fx.Sound("mythic/rumble", at, 4, 1.0f, 0.2f);
        Smoke(fx, at, radius * 0.4f, 4);
        {
            const Beat b(fx, 0.2f);
            Still(fx, VfxSprite::VolcanoCone, at, radius * 0.42f, 0.0f, duration + 0.2f, VfxLayer::Over, 1.0f, 0.12f);
            Decal(fx, VfxSprite::LavaPool, at, radius * 0.38f, 0.0f, duration + 0.8f, 0.95f);
            Pillar(fx, Add(at, {0.0f, -radius * 0.32f}), radius * 0.9f, 1.0f, false);
            MagmaBlast(fx, at, radius * 0.5f, 0.6f, "mythic/volcano");
            Rocks(fx, Add(at, {0.0f, -radius * 0.3f}), 14, radius * 3.4f, kUp, 2.6f, 8.0f);
            Smoke(fx, Add(at, {0.0f, -radius * 0.4f}), radius * 0.5f, 10);
        }
        {
            // Sound (2026-12-10, the owner wanted it more explosive and relentless): the eruption's roll of
            // explosions keeps going for most of the duration, over thick lava boiling hard.
            const Beat b(fx, 0.2f);
            fx.Sound("mythic/volcano_roar", at, 5, 1.0f, 0.0f);
            fx.Sound("mythic/explosion_big", at, 4, 0.85f, 0.05f);
        }
        for (int k = 0; k < 3; ++k) {  // the crater keeps spitting through the duration, each time a blast chain
            const Beat b(fx, 0.9f + 0.9f * static_cast<float>(k));
            Pillar(fx, Add(at, {0.0f, -radius * 0.32f}), radius * 0.6f, 0.7f, false);
            Smoke(fx, Add(at, {0.0f, -radius * 0.45f}), radius * 0.35f, 4);
            fx.Sound("mythic/blast_chain", at, 4, 0.85f, 0.06f);
            fx.Sound("mythic/eruption", at, 3, 0.6f, 0.08f);
            fx.Shake(0.2f);
        }
        {
            const int glugs = static_cast<int>(duration * 2.5f);  // big bubbles bursting here and there in the lava
            for (int i = 0; i < glugs; ++i) {
                const Beat b(fx, 0.5f + (duration - 0.6f) * (static_cast<float>(i) + Rnd(fx, 0.0f, 0.8f)) / static_cast<float>(glugs));
                const Vector2 p = Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * std::sqrt(Rnd(fx, 0.05f, 0.8f))));
                fx.Sound("mythic/lava_glug", p, 2, 0.55f, 0.12f);
            }
        }
        fx.SoundLoop("mythic/boil", at, duration, 3, 0.55f);
        fx.SoundLoop("mythic/lava_boil", at, duration, 3, 0.7f);
        return;
    }
    // Phoenix Eruption: cracks run out, then the vent blows.
    Fissures(fx, at, radius, 6, duration + 0.4f, false);
    fx.Sound("mythic/rock_crack", at, 3, 0.8f, 0.05f);
    {
        const Beat b(fx, 0.16f);
        Pillar(fx, at, radius * 1.5f, 0.9f, false);
        for (int i = 0; i < 4; ++i) {
            const float a = kTau * static_cast<float>(i) / 4.0f + 0.4f;
            const Beat c(fx, 0.04f * static_cast<float>(i));
            Pillar(fx, Add(at, Scale(FromAngle(a), radius * 0.55f)), radius * 0.8f, 0.6f, false);
        }
        MagmaBlast(fx, at, radius * 0.7f, 0.4f, "mythic/eruption_big");
        Decal(fx, VfxSprite::LavaPool, at, radius * 0.6f, Rnd(fx, 0.0f, kTau), duration + 0.6f, 0.95f);
    }
    fx.SoundLoop("mythic/boil", at, duration, 3, 0.5f);
}

void MagmaPool(EffectsSystem& fx, Vector2 at, float radius, float duration) {
    Decal(fx, VfxSprite::LavaPool, at, radius * 0.85f, Rnd(fx, 0.0f, kTau), duration + 0.4f, 0.95f);
    Crack(fx, at, radius * 0.9f, Rnd(fx, 0.0f, kTau), duration + 0.4f);
    Gobbets(fx, at, 5, 160.0f, kUp, 1.6f, 4.0f);
    bossvfx::Steam(fx, at, radius * 0.5f, 3);
    fx.Sound("mythic/lava_splash", at, 3, 0.6f, 0.05f);
    fx.SoundLoop("mythic/boil", at, duration, 2, 0.4f);
}

void MagmaFieldTick(EffectsSystem& fx, Vector2 at, float radius, float fade, bool small, float dt, float& accumulator) {
    if (fade <= 0.01f) return;
    // Bubbles bursting (gobbets hopping up), flame licks, embers, a little smoke and heat.
    const float area = small ? 0.5f : std::clamp(radius / 120.0f, 0.6f, 2.6f);
    VfxSpec lick;
    lick.sprite = VfxSprite::Flame1;
    lick.frames = 3;
    lick.frameRate = 14.0f;
    lick.color0 = WHITE;
    lick.color1 = Color{255, 220, 190, 255};
    lick.color2 = Color{150, 80, 70, 255};
    lick.alpha0 = fade;
    lick.alpha1 = fade * 0.9f;
    lick.alpha2 = 0.0f;
    lick.sizeMin = small ? 7.0f : 9.0f;
    lick.sizeMax = small ? 12.0f : 17.0f;
    lick.sizeEnd = 0.4f;
    lick.speedMin = 30.0f;
    lick.speedMax = 80.0f;
    lick.direction = kUp;
    lick.spread = 0.6f;
    lick.gravity = -90.0f;
    lick.lifeMin = 0.3f;
    lick.lifeMax = 0.55f;
    lick.alignToVelocity = true;
    lick.spawnRadius = radius * 0.8f;
    fx.EmitRate(lick, at, 10.0f * area * fade, dt, accumulator);
    if (fx.RandomUnit() < dt * 5.0f * area * fade) {
        const Vector2 p = Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * std::sqrt(fx.RandomUnit()) * 0.8f));
        Gobbets(fx, p, 2, 120.0f, kUp, 1.2f, 3.0f);
    }
    if (fx.RandomUnit() < dt * 4.0f * area * fade) bossvfx::Cinders(fx, at, radius * 0.7f, 1);
    if (!small && fx.RandomUnit() < dt * 1.6f * area * fade) Smoke(fx, at, radius * 0.6f, 1);
    if (!small && fx.Extras() && fx.RandomUnit() < dt * 1.2f * area * fade) bossvfx::HeatHaze(fx, at, radius * 0.6f, 1);
}

void MagmaBomb(EffectsSystem& fx, Vector2 at, float size) {
    // A burning rock falls out of the sky (0.3 s), then lands in a lava splash.
    VfxSpec rock;
    rock.sprite = VfxSprite::VolcanicRock;
    rock.layer = VfxLayer::Top;
    rock.color0 = rock.color1 = rock.color2 = WHITE;
    rock.alpha0 = rock.alpha1 = rock.alpha2 = 1.0f;
    rock.sizeMin = rock.sizeMax = 13.0f * size;
    rock.speedMin = rock.speedMax = 700.0f;
    rock.direction = kPi * 0.5f + 0.25f;
    rock.spread = 0.0f;
    rock.drag = 0.0f;
    rock.spinMin = 4.0f;
    rock.spinMax = 8.0f;
    rock.lifeMin = rock.lifeMax = 0.28f;
    rock.essential = true;
    fx.Emit(rock, Add(at, {-std::cos(rock.direction) * 196.0f, -196.0f}), 1);
    VfxSpec trail = rock;  // its fire tail
    trail.sprite = VfxSprite::SoftGlow;
    trail.blend = VfxBlend::Additive;
    trail.color0 = trail.color1 = trail.color2 = kOrange;
    trail.alpha0 = 0.7f;
    trail.alpha2 = 0.3f;
    trail.sizeMin = trail.sizeMax = 22.0f * size;
    fx.Emit(trail, Add(at, {-std::cos(rock.direction) * 196.0f, -196.0f}), 1);
    const Beat b(fx, 0.28f);
    MagmaBlast(fx, at, 70.0f * size, 0.08f * size, nullptr, true);
    fx.Sound("mythic/bomb", at, 3, 0.8f, 0.07f);
    if (size >= 1.0f || fx.RandomUnit() < 0.35f) fx.Sound("mythic/explosion", at, 2, 0.45f, 0.1f);
}

// ---------------------------------------------------------------------------------------------
// Bites: Cerberus Triple Bite
// ---------------------------------------------------------------------------------------------
void MythicBite(EffectsSystem& fx, const std::string& style, Vector2 from, Vector2 to, float targetRadius) {
    if (IsGlacialFx(style)) { GlacialBite(fx, style, from, to, targetRadius); return; }
    if (IsTidalFx(style)) { TidalBite(fx, style, from, to, targetRadius); return; }
    if (IsThunderFx(style)) { ThunderBite(fx, style, from, to, targetRadius); return; }
    if (IsQuakeFx(style)) { QuakeBite(fx, style, from, to, targetRadius); return; }
    if (IsVenomFx(style)) { VenomBite(fx, style, from, to, targetRadius); return; }
    (void)style;
    const float angle = std::atan2(to.y - from.y, to.x - from.x);
    // The lunge leaves a smear of embers; the first head bites.
    for (int i = 0; i < 5; ++i) bossvfx::Cinders(fx, Lerp(from, to, static_cast<float>(i) / 5.0f), 12.0f, 2);
    Still(fx, VfxSprite::MagmaFang, to, std::max(30.0f, targetRadius * 1.1f), angle + kPi * 0.5f - 0.3f, 0.45f, VfxLayer::Over, 1.0f, 0.1f);
    Gobbets(fx, to, 5, 240.0f, kUp, 1.8f, 4.5f);
    Light(fx, to, targetRadius * 1.8f, kLava, 0.3f, 0.6f);
    fx.Sound("mythic/lunge", from, 3, 0.7f, 0.1f);
    fx.Sound("mythic/bite", to, 3, 0.85f, 0.02f);
    fx.Shake(0.08f);
}

void MythicFollowUpBite(EffectsSystem& fx, const std::string& style, int index, Vector2 from, Vector2 to, float targetRadius) {
    if (IsThunderFx(style)) { ThunderFollowUp(fx, style, index, from, to, targetRadius); return; }
    if (IsQuakeFx(style)) { QuakeFollowUp(fx, style, index, from, to, targetRadius); return; }
    if (IsVenomFx(style)) { VenomFollowUp(fx, style, index, from, to, targetRadius); return; }
    const float angle = std::atan2(to.y - from.y, to.x - from.x);
    const bool last = index >= 2;
    const float tilt = index == 1 ? 0.35f : 0.0f;
    Still(fx, VfxSprite::MagmaFang, to, std::max(30.0f, targetRadius * (last ? 1.5f : 1.15f)), angle + kPi * 0.5f + tilt, 0.5f,
          VfxLayer::Over, 1.0f, 0.1f);
    Gobbets(fx, to, last ? 10 : 5, last ? 320.0f : 240.0f, kUp, 2.0f, 5.0f);
    Light(fx, to, targetRadius * (last ? 2.6f : 1.8f), last ? kOrange : kLava, 0.35f, 0.7f);
    fx.Sound("mythic/bite", to, 3, last ? 1.0f : 0.85f, 0.02f);
    if (last) {  // the third head clamps down: magma bursts out of the wound
        MagmaBlast(fx, to, std::max(60.0f, targetRadius * 2.2f), 0.25f, "mythic/explosion");
        fx.Sound("mythic/growl", from, 3, 0.8f, 0.1f);
    } else {
        fx.Shake(0.07f);
    }
}

// ---------------------------------------------------------------------------------------------
// Dashes: Phoenix Flame Wings (dive), Chimera Molten Pounce (leap), Cerberus Infernal Charge
// ---------------------------------------------------------------------------------------------
void MythicDashStart(EffectsSystem& fx, const std::string& style, Vector2 at, float angle, bool leap) {
    if (IsGlacialFx(style)) { GlacialDashStart(fx, style, at, angle, leap); return; }
    if (IsTidalFx(style)) { TidalDashStart(fx, style, at, angle, leap); return; }
    if (IsThunderFx(style)) { ThunderDashStart(fx, style, at, angle, leap); return; }
    if (IsQuakeFx(style)) { QuakeDashStart(fx, style, at, angle, leap); return; }
    if (IsVenomFx(style)) { VenomDashStart(fx, style, at, angle, leap); return; }
    (void)leap;
    if (style == "m_dive") {
        bossvfx::Flames(fx, at, 30.0f, 12, kUp, 1.6f);
        Feathers(fx, at, 6, 260.0f, 7.0f);
        Light(fx, at, 90.0f, kOrange, 0.35f, 0.65f);
        fx.Sound("mythic/wing_flap", at, 3, 0.85f, 0.05f);
        fx.Sound("mythic/phoenix_cry", at, 4, 0.7f, 0.4f);
        fx.Sound("mythic/dive", at, 4, 0.8f, 0.1f);
        return;
    }
    if (style == "m_triple") {  // the lunge of Triple Bite (blink onto the prey)
        Smoke(fx, at, 30.0f, 2);
        bossvfx::Cinders(fx, at, 24.0f, 6);
        return;
    }
    // Pounce / charge: the paws dig in, stone cracks under them.
    Decal(fx, VfxSprite::MagmaCrack, at, 50.0f, angle, 2.2f);
    Rocks(fx, at, 5, 220.0f, angle + kPi, 1.4f, 5.0f);
    Smoke(fx, at, 40.0f, 3);
    bossvfx::Dust(fx, at, 40.0f, 4);
    fx.Sound(style == "m_charge" ? "mythic/charge" : "mythic/pounce", at, 4, 0.85f, 0.1f);
    if (style == "m_charge") fx.Sound("mythic/growl", at, 3, 0.7f, 0.3f);
}

void MythicDashStep(EffectsSystem& fx, const std::string& style, Vector2 at, float angle, bool leap, float dt, float& accumulator) {
    if (IsGlacialFx(style)) { GlacialDashStep(fx, style, at, angle, leap, dt, accumulator); return; }
    if (IsTidalFx(style)) { TidalDashStep(fx, style, at, angle, leap, dt, accumulator); return; }
    if (IsThunderFx(style)) { ThunderDashStep(fx, style, at, angle, leap, dt, accumulator); return; }
    if (IsQuakeFx(style)) { QuakeDashStep(fx, style, at, angle, leap, dt, accumulator); return; }
    if (IsVenomFx(style)) { VenomDashStep(fx, style, at, angle, leap, dt, accumulator); return; }
    (void)leap;
    accumulator += dt;
    const float back = angle + kPi;
    if (style == "m_dive") {  // a comet of fire: flame stream + afterimages of the firebird
        bossvfx::Flames(fx, at, 18.0f, 2, back, 0.5f);
        if (accumulator >= 0.06f) {
            accumulator = 0.0f;
            Facing(fx, VfxSprite::PhoenixSpirit, at, 46.0f, angle, 0.22f, VfxLayer::Under, 0.9f, 0.0f, 0.55f);
            bossvfx::Cinders(fx, at, 20.0f, 3);
        }
        return;
    }
    if (style == "m_charge") {  // lava sprays off the paws, claws scrape stone
        if (accumulator >= 0.045f) {
            accumulator = 0.0f;
            Gobbets(fx, at, 2, 180.0f, back, 1.4f, 4.5f);
            bossvfx::Flames(fx, at, 16.0f, 2, back, 0.6f);
            Rocks(fx, at, 1, 160.0f, back, 1.2f, 4.0f);
            Smoke(fx, at, 18.0f, 1);
            fx.Sound("mythic/claw_scrape", at, 2, 0.5f, 0.12f);
        }
        return;
    }
    // pounce: drips of lava and smoke falling off the arc
    if (accumulator >= 0.05f) {
        accumulator = 0.0f;
        Gobbets(fx, at, 1, 60.0f, kPi * 0.5f, 0.6f, 4.5f);
        bossvfx::Cinders(fx, at, 18.0f, 2);
        Smoke(fx, at, 16.0f, 1);
    }
}

void MythicDashHit(EffectsSystem& fx, const std::string& style, Vector2 at) {
    if (IsGlacialFx(style)) { GlacialDashHit(fx, style, at); return; }
    if (IsTidalFx(style)) { TidalDashHit(fx, style, at); return; }
    if (IsThunderFx(style)) { ThunderDashHit(fx, style, at); return; }
    if (IsQuakeFx(style)) { QuakeDashHit(fx, style, at); return; }
    if (IsVenomFx(style)) { VenomDashHit(fx, style, at); return; }
    (void)style;
    Gobbets(fx, at, 4, 220.0f, kUp, 1.8f, 4.5f);
    Rocks(fx, at, 2, 220.0f, kUp, kTau, 5.0f);
    Light(fx, at, 50.0f, kLava, 0.3f, 0.6f);
    fx.Sound("mythic/charge_hit", at, 3, 0.8f, 0.05f);
}

void MythicImpact(EffectsSystem& fx, const std::string& style, Vector2 at, float radius) {
    if (IsGlacialFx(style)) { GlacialImpact(fx, style, at, radius); return; }
    if (IsTidalFx(style)) { TidalImpact(fx, style, at, radius); return; }
    if (IsThunderFx(style)) { ThunderImpact(fx, style, at, radius); return; }
    if (IsQuakeFx(style)) { QuakeImpact(fx, style, at, radius); return; }
    if (IsVenomFx(style)) { VenomImpact(fx, style, at, radius); return; }
    if (style == "m_dive") {  // the firebird hits: ring of six eruptions, magma spray, scorched ground
        MagmaBlast(fx, at, radius * 0.8f, 0.45f, "mythic/eruption_big");
        for (int i = 0; i < 6; ++i) {
            const Beat b(fx, 0.04f + 0.035f * static_cast<float>(i));
            const float a = kTau * static_cast<float>(i) / 6.0f;
            Pillar(fx, Add(at, Scale(FromAngle(a), radius * 0.62f)), radius * 0.85f, 0.55f, false);
        }
        Feathers(fx, at, 10, radius * 3.0f, 7.0f);
        HeatFront(fx, at, radius * 0.2f, radius, 0.35f);
        return;
    }
    if (style == "m_pounce") {  // Chimera lands: the armour slams stone, a magma shockwave, rocks heave
        MagmaBlast(fx, at, radius * 0.75f, 0.5f, "mythic/slam");
        Fissures(fx, at, radius, 7, 3.0f, true);
        HeatFront(fx, at, radius * 0.25f, radius * 1.05f, 0.4f);
        Rocks(fx, at, 12, radius * 3.0f, kUp, kTau, 8.0f);
        bossvfx::Dust(fx, at, radius * 0.8f, 8);
        return;
    }
    if (style == "m_charge") {  // the end of the Infernal Charge explodes
        MagmaBlast(fx, at, radius * 0.8f, 0.5f, "mythic/explosion_big");
        HeatFront(fx, at, radius * 0.2f, radius, 0.4f);
        Fissures(fx, at, radius * 0.8f, 6, 2.5f, false);
        return;
    }
    MagmaBlast(fx, at, radius * 0.6f, 0.2f);  // Triple Bite blink and anything else
}

// ---------------------------------------------------------------------------------------------
// Ultimate wind-ups
// ---------------------------------------------------------------------------------------------
void MythicChargeStart(EffectsSystem& fx, const std::string& style, Vector2 at) {
    if (IsGlacialFx(style)) { GlacialChargeStart(fx, style, at); return; }
    if (IsTidalFx(style)) { TidalChargeStart(fx, style, at); return; }
    if (IsThunderFx(style)) { ThunderChargeStart(fx, style, at); return; }
    if (IsQuakeFx(style)) { QuakeChargeStart(fx, style, at); return; }
    if (IsVenomFx(style)) { VenomChargeStart(fx, style, at); return; }
    fx.Sound("mythic/pressure", at, 5, 0.9f, 0.3f);
    if (style == "m_rebirth") {
        fx.Sound("mythic/wing_flap", at, 4, 0.8f, 0.1f);
        Light(fx, at, 140.0f, kGold, 0.6f, 0.5f);
    } else if (style == "m_hellgate") {
        fx.Sound("mythic/growl", at, 4, 0.9f, 0.1f);
        fx.Sound("mythic/rumble", at, 4, 0.9f, 0.1f);
        Fissures(fx, at, 120.0f, 5, 1.2f, false);
    } else {  // volcano: the ground at the target point groans
        fx.Sound("mythic/rumble", at, 4, 1.0f, 0.1f);
        Fissures(fx, at, 120.0f, 5, 1.2f, false);
        Smoke(fx, at, 60.0f, 4);
    }
}

void MythicCharge(EffectsSystem& fx, const std::string& style, Vector2 at, float radius, float progress, float dt, float& accumulator) {
    if (IsGlacialFx(style)) { GlacialCharge(fx, style, at, radius, progress, dt, accumulator); return; }
    if (IsTidalFx(style)) { TidalCharge(fx, style, at, radius, progress, dt, accumulator); return; }
    if (IsThunderFx(style)) { ThunderCharge(fx, style, at, radius, progress, dt, accumulator); return; }
    if (IsQuakeFx(style)) { QuakeCharge(fx, style, at, radius, progress, dt, accumulator); return; }
    if (IsVenomFx(style)) { VenomCharge(fx, style, at, radius, progress, dt, accumulator); return; }
    accumulator += dt;
    if (accumulator < 0.05f) return;
    accumulator = 0.0f;
    if (style == "m_rebirth") {  // fire spirals in and up into the bird
        for (int i = 0; i < 2; ++i) {
            const float a = progress * 9.0f + static_cast<float>(i) * kPi;
            const Vector2 p = Add(at, Scale(FromAngle(a), radius * (0.7f - 0.5f * progress)));
            bossvfx::Flames(fx, p, 10.0f, 2, a + kPi * 0.6f, 0.4f);
        }
        bossvfx::Cinders(fx, at, radius * 0.3f, 3);
        Light(fx, at, 60.0f + 120.0f * progress, kOrange, 0.12f, 0.35f);
        return;
    }
    // Hell gate / volcano: cracks glow brighter, the ground trembles, embers leak out of the seams.
    const Vector2 p = Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * Rnd(fx, 0.2f, 0.9f)));
    Gobbets(fx, p, 1, 140.0f, kUp, 1.0f, 3.5f);
    bossvfx::Cinders(fx, p, 20.0f, 2);
    if (fx.RandomUnit() < 0.4f) Smoke(fx, p, 20.0f, 1);
    if (fx.RandomUnit() < 0.3f) fx.Shake(0.05f + 0.1f * progress);
}

// ---------------------------------------------------------------------------------------------
// Evolution and the always-on aura
// ---------------------------------------------------------------------------------------------
void MythicEvolution(EffectsSystem& fx, Element element, Vector2 at, float radius) {
    if (element == Element::Glacial) { GlacialEvolution(fx, at, radius); return; }
    if (element == Element::Tidal) { TidalEvolution(fx, at, radius); return; }
    if (element == Element::Thunder) { ThunderEvolution(fx, at, radius); return; }
    if (element == Element::Quake) { QuakeEvolution(fx, at, radius); return; }
    if (element == Element::Venom) { VenomEvolution(fx, at, radius); return; }
    fx.Sound("mythic/evolve", at, 5, 1.0f, 0.5f);
    Light(fx, at, radius * 2.0f, kGold, 1.2f, 0.5f, VfxLayer::Under);
    Fissures(fx, at, radius * 2.4f, 10, 4.0f, true);
    {
        const Beat b(fx, 0.25f);
        Pillar(fx, at, radius * 3.0f, 1.1f, false);
        MagmaBlast(fx, at, radius * 1.4f, 0.6f, "mythic/explosion_big");
        HeatFront(fx, at, radius * 0.4f, radius * 3.0f, 0.6f);
    }
    for (int i = 0; i < 8; ++i) {
        const Beat b(fx, 0.35f + 0.05f * static_cast<float>(i));
        const float a = kTau * static_cast<float>(i) / 8.0f;
        Pillar(fx, Add(at, Scale(FromAngle(a), radius * 1.9f)), radius * 1.4f, 0.6f, i % 4 == 0);
    }
}

void MythicAuraTick(EffectsSystem& fx, const std::string& petId, Vector2 at, float radius, float facing, float moving,
                    float intensity, float dt, float& accumulator, float& soundTimer) {
    if (IsGlacialPet(petId)) { GlacialAuraTick(fx, petId, at, radius, facing, moving, intensity, dt, accumulator, soundTimer); return; }
    if (IsTidalPet(petId)) { TidalAuraTick(fx, petId, at, radius, facing, moving, intensity, dt, accumulator, soundTimer); return; }
    if (IsThunderPet(petId)) { ThunderAuraTick(fx, petId, at, radius, facing, moving, intensity, dt, accumulator, soundTimer); return; }
    if (IsQuakePet(petId)) { QuakeAuraTick(fx, petId, at, radius, facing, moving, intensity, dt, accumulator, soundTimer); return; }
    if (IsVenomPet(petId)) { VenomAuraTick(fx, petId, at, radius, facing, moving, intensity, dt, accumulator, soundTimer); return; }
    accumulator += dt * intensity;
    soundTimer -= dt;
    const Vector2 fwd = FromAngle(facing);
    const Vector2 side{-fwd.y, fwd.x};
    // Heavy footfalls (sound + a puff of ash and a hot print).
    if (moving > 0.3f && soundTimer <= 0.0f) {
        soundTimer = petId == "phoenix" ? 0.42f : 0.34f;
        fx.Sound(petId == "phoenix" ? "mythic/wing_flap" : "mythic/step", at, 1, petId == "phoenix" ? 0.3f : 0.45f, 0.2f);
        if (petId != "phoenix") {
            const float sg = fx.RandomUnit() < 0.5f ? -1.0f : 1.0f;
            const Vector2 paw = Add(at, Add(Scale(fwd, radius * Rnd(fx, -0.4f, 0.3f)), Scale(side, sg * radius * 0.35f)));
            Decal(fx, VfxSprite::MagmaCrack, paw, radius * 0.22f, facing, 1.1f, 0.7f);
            Smoke(fx, paw, radius * 0.15f, 1);
        }
    }
    if (accumulator < 0.05f) return;
    accumulator = 0.0f;
    // Embers rising off the body (a few; the steady helix of embers is drawn by the aura in MythicRenderer).
    if (fx.RandomUnit() < 0.3f) bossvfx::Cinders(fx, Add(at, Scale(FromAngle(Rnd(fx, 0.0f, kTau)), radius * 0.8f)), radius * 0.15f, 1);
    // Lava dripping off the body and sizzling on the ground.
    if (fx.RandomUnit() < 0.35f) {
        const Vector2 p = Add(at, Add(Scale(fwd, radius * Rnd(fx, -0.7f, 0.4f)), Scale(side, radius * Rnd(fx, -0.5f, 0.5f))));
        Gobbets(fx, Add(p, {0.0f, -radius * 0.3f}), 1, 40.0f, kPi * 0.5f, 0.4f, 3.0f);
    }
    if (fx.RandomUnit() < 0.18f) Smoke(fx, Sub(at, Scale(fwd, radius * 0.5f)), radius * 0.3f, 1);
    if (fx.Extras() && fx.RandomUnit() < 0.15f) bossvfx::HeatHaze(fx, at, radius * 0.5f, 1);
    if (petId == "phoenix") {  // flames licking off the wing tips and the tail
        for (float sg : {-1.0f, 1.0f}) {
            const Vector2 tip = Add(at, Add(Scale(side, sg * radius * 1.1f), Scale(fwd, -radius * 0.3f)));
            if (fx.RandomUnit() < 0.6f) bossvfx::Flames(fx, tip, 6.0f, 1, kUp, 0.7f);
        }
        if (fx.RandomUnit() < 0.5f) bossvfx::Flames(fx, Sub(at, Scale(fwd, radius * 1.1f)), 8.0f, 1, facing + kPi, 0.6f);
    } else if (petId == "cerberus") {  // each head breathes its own fire
        for (int h = -1; h <= 1; ++h) {
            const float ha = facing + static_cast<float>(h) * 0.5f;
            const Vector2 mouth = Add(at, Scale(FromAngle(ha), radius * 1.05f));
            if (fx.RandomUnit() < 0.35f) bossvfx::Flames(fx, mouth, 4.0f, 1, ha, 0.5f);
        }
    } else {  // Chimera: smoke from the goat's horns, embers off the serpent tail
        if (fx.RandomUnit() < 0.3f) Smoke(fx, Sub(at, Scale(fwd, radius * 0.4f)), radius * 0.12f, 1);
        if (fx.RandomUnit() < 0.3f) bossvfx::Flames(fx, Sub(at, Scale(fwd, radius * 1.4f)), 5.0f, 1, kUp, 0.6f);
    }
    (void)Head;
}

}  // namespace elymon::vfx
