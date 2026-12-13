// Mythical Pets, VENOM batch (2026-12-13, docs/MYTHICAL_PETS_DESIGN.md §18): drawing that lives with the pet or the
// ground rather than in particles. The aura is poison seeping out of the body: violet-green fumes curling up, a
// stain of venom under it, glowing motes of venom drifting round the heads (Hydra), round the head and spine
// (Basilisk) or round the scorpion tail (Manticore). It swells while the pet attacks, casts or charges.
// Venom zones are corrosive matter on the ground: acid pools bubbling, ground eaten by acid with glowing edges, a
// toxic storm of gas, the grey ground pressed under the Basilisk's stare (never a disc or a ring).
#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "entities/Pet.h"
#include "gfx/Shapes.h"
#include "render/WorldRenderer.h"
#include "systems/CombatSystem.h"

namespace elymon {

using namespace elymon::math;

namespace {

constexpr Color kTox{132, 214, 64, 255};
constexpr Color kToxHi{214, 255, 140, 255};
constexpr Color kVio{150, 70, 214, 255};
constexpr Color kVioD{60, 22, 92, 255};
constexpr Color kGaze{120, 255, 120, 255};
constexpr Color kShadow{26, 14, 32, 255};

float Hash(float x, float y, int i) {
    const float h = std::sin(x * 12.9898f + y * 78.233f + static_cast<float>(i) * 37.719f) * 43758.5453f;
    return h - std::floor(h);
}

}  // namespace

void WorldRenderer::VenomEyeGlow(Vector2 at, float size, float strength, float time, int tone) {
    const float pulse = 0.88f + 0.12f * std::sin(time * 3.2f);
    const Color rim = tone == 1 ? kGaze : tone == 2 ? Color{255, 70, 50, 255} : Color{255, 214, 60, 255};
    const Color core = tone == 1 ? Color{220, 255, 200, 255} : tone == 2 ? Color{255, 180, 150, 255} : Color{255, 246, 190, 255};
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, at, size * (tone == 1 ? 3.0f : 2.4f) * pulse, 0.0f, gfx::WithAlpha(rim, 0.55f * strength));
    DrawVfxSprite(VfxSprite::SoftGlow, at, size * 1.0f, 0.0f, gfx::WithAlpha(core, 0.8f * strength));
    EndBlendMode();
}

void WorldRenderer::DrawVenomAura(const Pet& pet, Vector2 ground, float R, float time, float windup, float coil) {
    if (pet.IsKnockedOut()) return;
    const float surge = Clamp(0.5f + 0.6f * pet.attackAnim + 0.9f * pet.castAnim + 1.1f * windup + 0.5f * coil, 0.0f, 2.2f);
    const std::string& id = pet.Data() != nullptr ? pet.Data()->id : std::string();
    const bool hydra = id == "hydra";
    const bool manticore = id == "manticore";
    const Vector2 fwd = FromAngle(pet.facing);
    const float seed = static_cast<float>(id.size()) * 3.1f;

    // 1. A stain of venom under the body (an uneven acid patch, offset a little back), dark and soft.
    DrawVfxSprite(VfxSprite::SoftGlow, ground, R * 2.4f, 0.0f, gfx::WithAlpha(kShadow, 0.32f));
    DrawVfxSprite(VfxSprite::CorrodeMark, Sub(ground, Scale(fwd, R * 0.25f)), R * 1.5f, pet.facing * kRadToDeg + 30.0f,
                  gfx::WithAlpha(WHITE, 0.22f + 0.12f * std::min(1.0f, surge)));
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, Sub(ground, Scale(fwd, R * 0.2f)), R * 2.0f * (0.94f + 0.06f * std::sin(time * 1.9f)), 0.0f,
                  gfx::WithAlpha(manticore ? kVio : kTox, 0.1f * surge));
    EndBlendMode();

    // 2. Fumes curling up off the body: puffs that rise, swell and thin (violet with green lights).
    const int puffs = hydra ? 5 : 4;
    for (int i = 0; i < puffs; ++i) {
        const float fi = static_cast<float>(i);
        const float t = std::fmod(time * 0.42f + Hash(seed, fi, 8), 1.0f);
        const float a = Hash(seed, std::floor(time * 0.42f + Hash(seed, fi, 8)), i) * kTau;
        Vector2 base = Add(ground, Vector2{std::cos(a) * R * 0.8f, std::sin(a) * R * 0.4f});
        if (manticore && i < 2) base = Add(ground, Add(Scale(fwd, R * 0.4f), Vector2{0.0f, -R * 0.9f}));  // round the tail
        const Vector2 p = Add(base, Vector2{std::sin(time * 1.3f + fi) * R * 0.15f, -t * R * 1.0f});
        DrawVfxSprite(VfxSprite::ToxicCloud, p, R * (0.32f + 0.45f * t), (a + t) * kRadToDeg,
                      gfx::WithAlpha(WHITE, std::sin(kPi * t) * (0.3f + 0.12f * std::min(1.0f, surge))));
    }

    // 3. Glowing motes of venom drifting round the heads / the head and spine / the stinger.
    BeginBlendMode(BLEND_ADDITIVE);
    const int motes = hydra ? 8 : 6;
    for (int i = 0; i < motes; ++i) {
        const float fi = static_cast<float>(i);
        const float a = time * (0.9f + 0.3f * Hash(seed, fi, 2)) + kTau * fi / static_cast<float>(motes);
        Vector2 centre = Add(ground, Scale(fwd, R * (hydra ? 0.9f : 0.5f)));
        if (manticore) centre = Add(ground, Add(Scale(fwd, R * 0.5f), Vector2{0.0f, -R * 1.0f}));
        const float rad = R * (0.45f + 0.25f * Hash(seed, fi, 3));
        const Vector2 p{centre.x + std::cos(a) * rad, centre.y + std::sin(a) * rad * 0.5f - R * 0.3f * std::sin(time * 1.7f + fi)};
        const float tw = 0.5f + 0.5f * std::sin(time * 5.0f + fi * 2.1f);
        DrawVfxSprite(VfxSprite::SoftGlow, p, R * 0.13f * (0.8f + 0.4f * tw), 0.0f,
                      gfx::WithAlpha(manticore ? kVio : (id == "basilisk" ? kGaze : kTox), (0.35f + 0.25f * tw) * std::min(1.4f, surge)));
    }
    EndBlendMode();
}

void WorldRenderer::DrawVenomZone(const GroundZone& z, float fade, float time) {
    if (fade <= 0.0f) return;
    const Vector2 c = z.position;
    const float R = z.radius;
    const float hx = c.x, hy = c.y;
    const float grow = Clamp(z.age / 0.35f, 0.0f, 1.0f);
    switch (z.style) {
        case venom_zone::kSpikes: return;  // the spikes are particles
        case venom_zone::kStorm: {
            // Eternal Venom: the ground flooded with venom and eaten away, pools bubbling, the storm's gloom.
            DrawVfxSprite(VfxSprite::SoftGlow, c, R * 2.6f, 0.0f, gfx::WithAlpha(kShadow, 0.35f * fade));
            DrawVfxSprite(VfxSprite::CorrodeMark, c, R * 1.9f * grow, Hash(hx, hy, 1) * 360.0f, gfx::WithAlpha(WHITE, 0.7f * fade));
            for (int i = 0; i < 7; ++i) {
                const float a = Hash(hx, hy, 10 + i) * kTau;
                const Vector2 p = Add(c, Scale(FromAngle(a), R * 0.75f * std::sqrt(Hash(hy, hx, 10 + i))));
                const float s = R * (0.28f + 0.14f * Hash(hx, hy, 20 + i)) * grow * (0.96f + 0.04f * std::sin(time * 2.0f + static_cast<float>(i)));
                DrawVfxSprite(VfxSprite::AcidPool, p, s, a * kRadToDeg, gfx::WithAlpha(WHITE, 0.85f * fade));
            }
            BeginBlendMode(BLEND_ADDITIVE);
            for (int i = 0; i < 5; ++i) {
                const float ph = std::fmod(time * 0.7f + Hash(hx, hy, 40 + i), 1.0f);
                const float a = Hash(hx, hy, 50 + i) * kTau;
                const Vector2 p = Add(c, Scale(FromAngle(a), R * 0.8f * Hash(hy, hx, 50 + i)));
                DrawVfxSprite(VfxSprite::SoftGlow, p, 50.0f * (0.6f + 0.8f * ph), 0.0f, gfx::WithAlpha(kTox, std::sin(kPi * ph) * 0.22f * fade));
            }
            EndBlendMode();
            // the storm's clouds wheeling slowly round over the ground
            for (int i = 0; i < 9; ++i) {
                const float fi = static_cast<float>(i);
                const float a = time * (0.5f + 0.15f * Hash(hx, hy, 60 + i)) + kTau * fi / 9.0f;
                const float rad = R * (0.35f + 0.55f * Hash(hy, hx, 60 + i));
                const Vector2 p{hx + std::cos(a) * rad, hy + std::sin(a) * rad * 0.6f - R * 0.12f};
                DrawVfxSprite(VfxSprite::ToxicCloud, p, R * 0.32f, (a + fi) * 30.0f, gfx::WithAlpha(WHITE, 0.42f * fade));
            }
            return;
        }
        case venom_zone::kStare: {
            // Death Stare: the ground greyed and eaten, faint green light pulsing up through it, the eye's shadow.
            DrawVfxSprite(VfxSprite::SoftGlow, c, R * 2.4f, 0.0f, gfx::WithAlpha(kShadow, 0.38f * fade));
            DrawVfxSprite(VfxSprite::CorrodeMark, c, R * 1.8f * grow, Hash(hx, hy, 2) * 360.0f, gfx::WithAlpha(Color{200, 220, 200, 255}, 0.7f * fade));
            for (int i = 0; i < 6; ++i) {
                const float a = Hash(hx, hy, 70 + i) * kTau;
                const Vector2 p = Add(c, Scale(FromAngle(a), R * 0.8f * std::sqrt(Hash(hy, hx, 70 + i))));
                DrawVfxSprite(VfxSprite::CorrodeMark, p, R * 0.3f * grow, a * kRadToDeg, gfx::WithAlpha(WHITE, 0.6f * fade));
            }
            BeginBlendMode(BLEND_ADDITIVE);
            const float pulse = 0.5f + 0.5f * std::sin(time * 3.0f);
            DrawVfxSprite(VfxSprite::SoftGlow, c, R * 1.6f, 0.0f, gfx::WithAlpha(kGaze, (0.08f + 0.06f * pulse) * fade));
            EndBlendMode();
            DrawVfxSprite(VfxSprite::GazeEye, Sub(c, Vector2{0.0f, R * 0.15f}), R * 0.42f, 0.0f, gfx::WithAlpha(WHITE, (0.16f + 0.08f * pulse) * fade));
            return;
        }
        case venom_zone::kCorrode:
        case venom_zone::kPlague: {
            // Corrosive Tail / Plague Execution: ground eaten by acid, small pools of venom bubbling in it.
            const bool plague = z.style == venom_zone::kPlague;
            DrawVfxSprite(VfxSprite::SoftGlow, c, R * 2.2f, 0.0f, gfx::WithAlpha(kShadow, 0.3f * fade));
            DrawVfxSprite(VfxSprite::CorrodeMark, c, R * 1.7f * grow, Hash(hx, hy, 3) * 360.0f, gfx::WithAlpha(WHITE, 0.75f * fade));
            const int pools = plague ? 6 : 5;
            for (int i = 0; i < pools; ++i) {
                const float a = Hash(hx, hy, 80 + i) * kTau;
                const Vector2 p = Add(c, Scale(FromAngle(a), R * 0.7f * std::sqrt(Hash(hy, hx, 80 + i))));
                DrawVfxSprite(VfxSprite::AcidPool, p, R * (0.2f + 0.1f * Hash(hx, hy, 90 + i)) * grow, a * kRadToDeg,
                              gfx::WithAlpha(plague ? Color{220, 190, 240, 255} : WHITE, 0.85f * fade));
            }
            BeginBlendMode(BLEND_ADDITIVE);
            DrawVfxSprite(VfxSprite::SoftGlow, c, R * 1.5f * (0.95f + 0.05f * std::sin(time * 2.4f)), 0.0f,
                          gfx::WithAlpha(plague ? kVio : kTox, 0.12f * fade));
            EndBlendMode();
            return;
        }
        default: {
            // An acid pool (spit, spikes, Venom Strike): the pool, slowly breathing, glinting.
            const float s = R * 2.1f * grow * (0.97f + 0.03f * std::sin(time * 2.2f + hx));
            DrawVfxSprite(VfxSprite::CorrodeMark, c, R * 2.4f * grow, Hash(hx, hy, 4) * 360.0f, gfx::WithAlpha(WHITE, 0.5f * fade));
            DrawVfxSprite(VfxSprite::AcidPool, c, s, Hash(hy, hx, 4) * 360.0f, gfx::WithAlpha(WHITE, 0.9f * fade));
            BeginBlendMode(BLEND_ADDITIVE);
            DrawVfxSprite(VfxSprite::SoftGlow, c, R * 1.6f, 0.0f, gfx::WithAlpha(kTox, 0.1f * fade));
            EndBlendMode();
            return;
        }
    }
}

void WorldRenderer::DrawVenomMythProjectile(const Projectile& p, float time) {
    const float r = p.radius;
    const float angle = std::atan2(p.velocity.y, p.velocity.x);
    const bool spike = p.look == ProjectileLook::VenomSpike;
    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < p.trailCount; ++i) {
        const float t = static_cast<float>(i + 1) / static_cast<float>(p.trail.size());
        DrawVfxSprite(VfxSprite::SoftGlow, p.trail[static_cast<std::size_t>(i)], r * (spike ? 1.4f : 2.2f) * (1.0f - 0.7f * t), 0.0f,
                      gfx::WithAlpha(spike ? kVio : kTox, 0.35f * (1.0f - t)));
    }
    DrawVfxSprite(VfxSprite::SoftGlow, p.position, r * (spike ? 2.2f : 3.0f) * (1.0f + 0.08f * std::sin(time * 18.0f)), 0.0f,
                  gfx::WithAlpha(spike ? kToxHi : kTox, 0.35f));
    EndBlendMode();
    if (spike) {
        DrawVfxSprite(VfxSprite::VenomSpike, p.position, r * 1.5f, angle * kRadToDeg, WHITE);
    } else {
        const float wobble = 1.0f + 0.08f * std::sin(time * 20.0f + p.spin);
        DrawVfxSprite(VfxSprite::VenomGlob, p.position, r * 2.4f * wobble, angle * kRadToDeg, WHITE);
    }
    (void)kVioD;
}

}  // namespace elymon
