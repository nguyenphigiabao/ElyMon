// Mythical Pets, MAGMA batch (2026-12-09, docs/MYTHICAL_PETS_DESIGN.md): drawing that lives with the pet
// rather than in particles. The aura is several layers (glowing fissures under the feet, lava flowing round
// the body, embers spiralling up, a heat bloom) and swells while the pet attacks, casts or charges; the eyes
// burn; magma zones are a molten floor with crust plates and fissures; magma projectiles are molten objects
// (feather, crusted orb, gobbet). Particles (smoke, haze, per-head fire, drips) come from MythicVfx.
#include <cmath>

#include "core/MathUtils.h"
#include "entities/Pet.h"
#include "gfx/Shapes.h"
#include "render/WorldRenderer.h"
#include "systems/CombatSystem.h"

namespace elymon {

using namespace elymon::math;

namespace {

constexpr Color kLavaOrange{255, 130, 40, 255};
constexpr Color kLavaRed{230, 70, 30, 255};
constexpr Color kGold{255, 214, 110, 255};

// Stable per-zone pseudo random numbers (layout of pools and fissures does not flicker).
float Hash(float x, float y, int i) {
    const float h = std::sin(x * 12.9898f + y * 78.233f + static_cast<float>(i) * 37.719f) * 43758.5453f;
    return h - std::floor(h);
}

}  // namespace

void WorldRenderer::MythicEyeGlow(Vector2 at, float size, float strength, float time) {
    const float flicker = 0.88f + 0.12f * std::sin(time * 9.0f) * std::sin(time * 5.3f + 1.0f);
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, at, size * 2.4f * flicker, 0.0f, gfx::WithAlpha(kLavaOrange, 0.55f * strength));
    DrawVfxSprite(VfxSprite::SoftGlow, at, size * 1.0f, 0.0f, gfx::WithAlpha(kGold, 0.8f * strength));
    EndBlendMode();
}

void WorldRenderer::DrawMythicAura(const Pet& pet, Vector2 ground, float R, float time, float windup, float coil) {
    if (pet.IsKnockedOut()) return;
    // How hard the aura burns: idle smoulder, flares on strikes and casts, roars through an Ultimate charge.
    const float heat = Clamp(0.55f + 0.6f * pet.attackAnim + 0.9f * pet.castAnim + 1.1f * windup + 0.5f * coil, 0.0f, 2.2f);
    const float facing = pet.facing;
    const float seed = static_cast<float>(pet.Data() != nullptr ? pet.Data()->id.size() : 3);

    // 1. Fissures glowing in the ground under the feet: three cracks turning slowly, breathing.
    for (int i = 0; i < 3; ++i) {
        const float a = time * (0.12f + 0.05f * static_cast<float>(i)) * (i % 2 == 0 ? 1.0f : -1.0f) + static_cast<float>(i) * 2.1f + seed;
        const float breathe = 0.55f + 0.25f * std::sin(time * 2.2f + static_cast<float>(i) * 1.7f);
        const Vector2 at = Add(ground, Scale(FromAngle(a * 1.7f), R * 0.25f));
        DrawVfxSprite(VfxSprite::MagmaCrack, at, R * (0.95f + 0.2f * static_cast<float>(i)), a * kRadToDeg,
                      gfx::WithAlpha(WHITE, Clamp(breathe * 0.45f * heat, 0.0f, 0.75f)));
    }
    BeginBlendMode(BLEND_ADDITIVE);
    // 2. Heat bloom: soft, offset toward the back (the body is hottest at the core), never a ring.
    const Vector2 core = Sub(ground, Scale(FromAngle(facing), R * 0.25f));
    DrawVfxSprite(VfxSprite::SoftGlow, core, R * 2.6f * (0.9f + 0.1f * std::sin(time * 3.1f)), 0.0f,
                  gfx::WithAlpha(kLavaRed, 0.16f * heat));
    // 3. Embers spiralling up around the body (a helix, staggered, rising and fading).
    const int embers = 9;
    for (int i = 0; i < embers; ++i) {
        const float t = std::fmod(time * 0.55f + static_cast<float>(i) / static_cast<float>(embers), 1.0f);
        const float a = static_cast<float>(i) * 2.39996f + time * 1.4f;
        const Vector2 p{ground.x + std::cos(a) * R * (0.7f + 0.3f * t), ground.y + std::sin(a) * R * 0.45f - t * R * 1.4f};
        const float alpha = std::sin(kPi * t) * 0.85f * std::min(1.0f, heat);
        DrawVfxSprite(VfxSprite::SoftGlow, p, R * (0.16f - 0.08f * t), 0.0f, gfx::WithAlpha(i % 3 == 0 ? kGold : kLavaOrange, alpha));
    }
    EndBlendMode();
    // 4. Lava running round the body: molten gobbets sliding along a loop at the flanks, close to the ground.
    const int streams = 4;
    for (int i = 0; i < streams; ++i) {
        const float t = std::fmod(time * 0.35f + static_cast<float>(i) / static_cast<float>(streams), 1.0f);
        const float a = facing + kPi * 0.5f + t * kTau * (i % 2 == 0 ? 1.0f : -1.0f);
        const Vector2 p{ground.x + std::cos(a) * R * 0.95f, ground.y + std::sin(a) * R * 0.62f};
        const float tangent = a + (i % 2 == 0 ? kPi * 0.5f : -kPi * 0.5f);
        const float alpha = std::sin(kPi * t) * std::min(1.0f, 0.6f + 0.4f * heat);
        DrawVfxSprite(VfxSprite::LavaBlob, p, R * 0.2f * (0.8f + 0.3f * heat), tangent * kRadToDeg, gfx::WithAlpha(WHITE, alpha));
    }
}

void WorldRenderer::DrawMagmaZone(const GroundZone& z, float fade, float time) {
    // Molten floor (no flat disc): scorched ground, many small lava puddles of uneven size scattered over it
    // (crust plates turning slowly) and fissures from the centre. Trail patches (Infernal Charge) are one puddle.
    if (!z.small) {
        DrawVfxSprite(VfxSprite::Scorch, z.position, z.radius * 1.7f, Hash(z.position.x, z.position.y, 3) * 360.0f,
                      gfx::WithAlpha(WHITE, 0.5f * fade));
    }
    const int pools = z.small ? 1 : 6 + static_cast<int>(z.radius / 55.0f);
    for (int i = 0; i < pools; ++i) {
        const float a = Hash(z.position.x, z.position.y, i) * kTau;
        const float d = z.small ? 0.0f : z.radius * (0.12f + 0.78f * std::sqrt(Hash(z.position.x, z.position.y, i + 17)));
        const Vector2 at = Add(z.position, Scale(FromAngle(a), d));
        const float size = z.small ? z.radius * 1.1f : z.radius * (0.1f + 0.16f * Hash(z.position.y, z.position.x, i));
        const float spin = (time * 0.06f * (i % 2 == 0 ? 1.0f : -1.0f) + a) * kRadToDeg;
        DrawVfxSprite(VfxSprite::LavaPool, at, size, spin, gfx::WithAlpha(WHITE, 0.9f * fade));
    }
    if (!z.small) {
        const int cracks = 6;
        for (int i = 0; i < cracks; ++i) {
            const float a = kTau * static_cast<float>(i) / static_cast<float>(cracks) + Hash(z.position.x, z.position.y, 40 + i);
            const Vector2 at = Add(z.position, Scale(FromAngle(a), z.radius * 0.62f));
            const float pulse = 0.65f + 0.3f * std::sin(time * 3.0f + static_cast<float>(i));
            DrawVfxSprite(VfxSprite::MagmaCrack, at, z.radius * 0.36f, a * kRadToDeg, gfx::WithAlpha(WHITE, 0.8f * pulse * fade));
        }
    }
    BeginBlendMode(BLEND_ADDITIVE);
    const float pulse = 0.85f + 0.15f * std::sin(time * 4.0f + z.position.x * 0.01f);
    DrawVfxSprite(VfxSprite::SoftGlow, z.position, z.radius * (z.small ? 2.4f : 1.8f), 0.0f,
                  gfx::WithAlpha(kLavaOrange, (z.small ? 0.3f : 0.14f) * fade * pulse));
    EndBlendMode();
}

void WorldRenderer::DrawMagmaProjectile(const Projectile& p, float time) {
    const float r = p.radius;
    const float angle = std::atan2(p.velocity.y, p.velocity.x);
    const bool orb = p.look == ProjectileLook::MagmaOrb;
    // 1. Heat trail along the recent path (additive), 2. glow round the object.
    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < p.trailCount; ++i) {
        const float t = static_cast<float>(i + 1) / static_cast<float>(p.trail.size());
        const Color c = gfx::Mix(kGold, kLavaRed, t);
        DrawVfxSprite(VfxSprite::SoftGlow, p.trail[static_cast<std::size_t>(i)], r * (orb ? 3.0f : 2.2f) * (1.0f - 0.7f * t), 0.0f,
                      gfx::WithAlpha(c, 0.5f * (1.0f - t)));
    }
    DrawVfxSprite(VfxSprite::SoftGlow, p.position, r * (orb ? 4.2f : 3.0f) * (1.0f + 0.07f * std::sin(time * 23.0f)), 0.0f,
                  gfx::WithAlpha(kLavaOrange, 0.6f));
    EndBlendMode();
    if (p.look == ProjectileLook::MagmaFeather) {
        DrawVfxSprite(VfxSprite::MagmaFeather, p.position, r * 1.5f, angle * kRadToDeg, WHITE);
    } else if (orb) {
        // A molten ball: crust plates turning over a white-hot core.
        DrawVfxSprite(VfxSprite::LavaPool, p.position, r * 2.4f, p.spin * 40.0f + time * 90.0f, WHITE);
        BeginBlendMode(BLEND_ADDITIVE);
        DrawVfxSprite(VfxSprite::SoftGlow, p.position, r * 1.1f, 0.0f, gfx::WithAlpha(kGold, 0.7f));
        EndBlendMode();
    } else {  // Goat's Hellfire: a molten gobbet
        DrawVfxSprite(VfxSprite::LavaBlob, p.position, r * 1.6f, angle * kRadToDeg, WHITE);
    }
}

}  // namespace elymon
