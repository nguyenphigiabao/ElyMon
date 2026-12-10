// Mythical Pets, GLACIAL batch (2026-12-10, docs/MYTHICAL_PETS_DESIGN.md): drawing that lives with the pet or
// the target rather than in particles. The aura is layered (frost spreading under the feet, crystals orbiting
// and catching the light, snow streaming round the body, a cold bloom) and swells while the pet attacks, casts
// or charges; the eyes glow ice-blue; Glacial zones are frozen ground with ice slabs and frost cracks (no disc);
// projectiles are ice objects (rime shard, frost orb, frost lance); the Glacial freeze is an ice tomb.
#include <cmath>

#include "core/MathUtils.h"
#include "entities/Pet.h"
#include "gfx/Shapes.h"
#include "render/WorldRenderer.h"
#include "systems/CombatSystem.h"

namespace elymon {

using namespace elymon::math;

namespace {

constexpr Color kCyan{127, 240, 255, 255};
constexpr Color kIce{150, 210, 255, 255};
constexpr Color kCore{232, 255, 255, 255};
constexpr Color kBlue{70, 130, 210, 255};

float Hash(float x, float y, int i) {
    const float h = std::sin(x * 12.9898f + y * 78.233f + static_cast<float>(i) * 37.719f) * 43758.5453f;
    return h - std::floor(h);
}

}  // namespace

void WorldRenderer::GlacialEyeGlow(Vector2 at, float size, float strength, float time) {
    const float shimmer = 0.9f + 0.1f * std::sin(time * 6.0f) * std::sin(time * 3.7f + 1.0f);
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, at, size * 2.4f * shimmer, 0.0f, gfx::WithAlpha(kCyan, 0.5f * strength));
    DrawVfxSprite(VfxSprite::SoftGlow, at, size * 1.0f, 0.0f, gfx::WithAlpha(kCore, 0.8f * strength));
    EndBlendMode();
}

void WorldRenderer::DrawGlacialAura(const Pet& pet, Vector2 ground, float R, float time, float windup, float coil) {
    if (pet.IsKnockedOut()) return;
    const float cold = Clamp(0.55f + 0.6f * pet.attackAnim + 0.9f * pet.castAnim + 1.1f * windup + 0.5f * coil, 0.0f, 2.2f);
    const float facing = pet.facing;
    const float seed = static_cast<float>(pet.Data() != nullptr ? pet.Data()->id.size() : 3);

    // 1. Frost spreading under the feet: a few patches of rime turning slowly, breathing.
    for (int i = 0; i < 3; ++i) {
        const float a = time * (0.08f + 0.04f * static_cast<float>(i)) * (i % 2 == 0 ? 1.0f : -1.0f) + static_cast<float>(i) * 2.1f + seed;
        const float breathe = 0.6f + 0.25f * std::sin(time * 1.8f + static_cast<float>(i) * 1.7f);
        const Vector2 at = Add(ground, Scale(FromAngle(a * 1.7f), R * 0.3f));
        DrawVfxSprite(VfxSprite::FrozenGround, at, R * (0.75f + 0.18f * static_cast<float>(i)), a * kRadToDeg,
                      gfx::WithAlpha(WHITE, Clamp(breathe * 0.4f * cold, 0.0f, 0.7f)));
    }
    if (cold > 0.9f) {  // frost cracks run out while it strikes and casts
        for (int i = 0; i < 3; ++i) {
            const float a = facing + static_cast<float>(i) * 2.09f + seed;
            DrawVfxSprite(VfxSprite::FrostCrack, Add(ground, Scale(FromAngle(a), R * 0.7f)), R * 0.7f, a * kRadToDeg,
                          gfx::WithAlpha(WHITE, Clamp((cold - 0.9f) * 0.6f, 0.0f, 0.7f)));
        }
    }
    BeginBlendMode(BLEND_ADDITIVE);
    // 2. A cold bloom, soft and offset to the back (never a ring).
    const Vector2 core = Sub(ground, Scale(FromAngle(facing), R * 0.2f));
    DrawVfxSprite(VfxSprite::SoftGlow, core, R * 2.4f * (0.92f + 0.08f * std::sin(time * 2.3f)), 0.0f, gfx::WithAlpha(kBlue, 0.14f * cold));
    // 3. Crystal glints orbiting the body on a tilted path (a helix of light points, staggered).
    const int glints = 8;
    for (int i = 0; i < glints; ++i) {
        const float t = std::fmod(time * 0.4f + static_cast<float>(i) / static_cast<float>(glints), 1.0f);
        const float a = static_cast<float>(i) * 2.39996f + time * 0.9f;
        const Vector2 p{ground.x + std::cos(a) * R * 1.05f, ground.y + std::sin(a) * R * 0.5f - (0.3f + 0.9f * t) * R};
        const float alpha = std::sin(kPi * t) * 0.8f * std::min(1.0f, cold);
        DrawVfxSprite(VfxSprite::SoftGlow, p, R * (0.14f - 0.05f * t), 0.0f, gfx::WithAlpha(i % 3 == 0 ? kCore : kCyan, alpha));
    }
    EndBlendMode();
    // 4. Ice crystals circling close to the ground (solid, inked) - they form, catch the light and melt away.
    const int crystals = 4;
    for (int i = 0; i < crystals; ++i) {
        const float t = std::fmod(time * 0.25f + static_cast<float>(i) / static_cast<float>(crystals), 1.0f);
        const float a = facing + kPi * 0.5f + t * kTau * (i % 2 == 0 ? 1.0f : -1.0f);
        const Vector2 p{ground.x + std::cos(a) * R * 1.0f, ground.y + std::sin(a) * R * 0.6f - R * 0.15f};
        const float alpha = std::sin(kPi * t) * std::min(1.0f, 0.6f + 0.4f * cold);
        DrawVfxSprite(VfxSprite::IceShard, p, R * 0.17f * (0.8f + 0.3f * cold), (a + time) * kRadToDeg, gfx::WithAlpha(WHITE, alpha));
    }
}

void WorldRenderer::DrawGlacialZone(const GroundZone& z, float fade, float time) {
    // Frozen ground (no flat disc): uneven patches of rime and ice, slabs of ice sticking up, frost cracks
    // from the centre, crystals glinting. A trail patch (Glacial Dash) is one rime patch with a glint.
    const int patches = z.small ? 1 : 5 + static_cast<int>(z.radius / 60.0f);
    for (int i = 0; i < patches; ++i) {
        const float a = Hash(z.position.x, z.position.y, i) * kTau;
        const float d = z.small ? 0.0f : z.radius * (0.1f + 0.8f * std::sqrt(Hash(z.position.x, z.position.y, i + 17)));
        const Vector2 at = Add(z.position, Scale(FromAngle(a), d));
        const float size = z.small ? z.radius * 1.2f : z.radius * (0.22f + 0.22f * Hash(z.position.y, z.position.x, i));
        DrawVfxSprite(VfxSprite::FrozenGround, at, size, a * kRadToDeg, gfx::WithAlpha(WHITE, 0.85f * fade));
    }
    if (!z.small) {
        const int cracks = 5;
        for (int i = 0; i < cracks; ++i) {
            const float a = kTau * static_cast<float>(i) / static_cast<float>(cracks) + Hash(z.position.x, z.position.y, 40 + i);
            const Vector2 at = Add(z.position, Scale(FromAngle(a), z.radius * 0.5f));
            DrawVfxSprite(VfxSprite::FrostCrack, at, z.radius * 0.45f, a * kRadToDeg, gfx::WithAlpha(WHITE, 0.6f * fade));
        }
        const int slabs = 3 + static_cast<int>(z.radius / 120.0f);  // broken ice sticking up out of the ground
        for (int i = 0; i < slabs; ++i) {
            const float a = Hash(z.position.x, z.position.y, 70 + i) * kTau;
            const Vector2 at = Add(z.position, Scale(FromAngle(a), z.radius * (0.3f + 0.55f * Hash(z.position.y, z.position.x, 70 + i))));
            DrawVfxSprite(VfxSprite::IceCluster1, at, z.radius * (0.08f + 0.05f * Hash(at.x, at.y, i)), (a - kPi * 0.5f) * 10.0f,
                          gfx::WithAlpha(WHITE, 0.95f * fade));
        }
    }
    BeginBlendMode(BLEND_ADDITIVE);
    const int glints = z.small ? 1 : 5;
    for (int i = 0; i < glints; ++i) {
        const float phase = std::fmod(time * 0.7f + Hash(z.position.x, z.position.y, 90 + i), 1.0f);
        const float a = Hash(z.position.x, z.position.y, 100 + i) * kTau;
        const Vector2 at = z.small ? z.position : Add(z.position, Scale(FromAngle(a), z.radius * 0.7f * Hash(z.position.y, z.position.x, 100 + i)));
        DrawVfxSprite(VfxSprite::SoftGlow, at, (z.small ? z.radius : 22.0f) * (0.6f + 0.8f * phase), 0.0f,
                      gfx::WithAlpha(kCore, std::sin(kPi * phase) * 0.55f * fade));
    }
    DrawVfxSprite(VfxSprite::SoftGlow, z.position, z.radius * (z.small ? 2.0f : 1.7f), 0.0f, gfx::WithAlpha(kIce, (z.small ? 0.2f : 0.1f) * fade));
    EndBlendMode();
}

void WorldRenderer::DrawGlacialProjectile(const Projectile& p, float time) {
    const float r = p.radius;
    const float angle = std::atan2(p.velocity.y, p.velocity.x);
    const bool orb = p.look == ProjectileLook::GlacialOrb;
    const bool lance = p.look == ProjectileLook::GlacialLance;
    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < p.trailCount; ++i) {  // a cold streak along the recent path
        const float t = static_cast<float>(i + 1) / static_cast<float>(p.trail.size());
        const Color c = gfx::Mix(kCore, kBlue, t);
        DrawVfxSprite(VfxSprite::SoftGlow, p.trail[static_cast<std::size_t>(i)], r * (orb ? 3.0f : 2.0f) * (1.0f - 0.7f * t), 0.0f,
                      gfx::WithAlpha(c, 0.45f * (1.0f - t)));
    }
    DrawVfxSprite(VfxSprite::SoftGlow, p.position, r * (orb ? 4.0f : 3.0f) * (1.0f + 0.06f * std::sin(time * 17.0f)), 0.0f,
                  gfx::WithAlpha(kCyan, 0.5f));
    EndBlendMode();
    if (lance) {
        DrawVfxSprite(VfxSprite::GlacialLance, p.position, r * 4.6f, angle * kRadToDeg, WHITE);
    } else if (orb) {
        // A frost orb: a cluster of crystals turning round a white-cold core.
        DrawVfxSprite(VfxSprite::IceCluster2, p.position, r * 2.0f, p.spin * 40.0f + time * 120.0f, WHITE);
        BeginBlendMode(BLEND_ADDITIVE);
        DrawVfxSprite(VfxSprite::SoftGlow, p.position, r * 1.2f, 0.0f, gfx::WithAlpha(kCore, 0.75f));
        EndBlendMode();
    } else {  // rime shard
        DrawVfxSprite(VfxSprite::IceShard, p.position, r * 2.4f, angle * kRadToDeg, WHITE);
    }
}

void WorldRenderer::DrawGlacialTomb(Vector2 p, float radius, float elapsed, float remaining) {
    // The Glacial freeze: a block of glacier ice closes over the body from the ground up (0.18 s), stands with
    // light sliding over it, and starts to crack in the last 0.6 s before it shatters (GlacialShatter).
    const float grow = Clamp(elapsed / 0.18f, 0.0f, 1.0f);
    const float size = radius * 3.1f * (0.6f + 0.4f * grow);
    const float shake = remaining < 0.6f ? std::sin(elapsed * 60.0f) * (0.6f - remaining) * 4.0f : 0.0f;
    const Vector2 at{p.x + shake, p.y + radius * 0.1f};
    DrawVfxSprite(VfxSprite::GlacialTomb, at, size, 0.0f, gfx::WithAlpha(WHITE, 0.9f * grow));
    if (remaining < 0.6f) {
        const float crack = 1.0f - remaining / 0.6f;
        DrawVfxSprite(VfxSprite::FrostCrack, {p.x + shake, p.y - radius * 0.1f}, radius * 1.1f, 35.0f, gfx::WithAlpha(WHITE, 0.9f * crack));
    }
    BeginBlendMode(BLEND_ADDITIVE);
    const float sweep = std::fmod(elapsed * 0.6f, 1.0f);  // a glint sliding up the ice
    DrawVfxSprite(VfxSprite::SoftGlow, {p.x - radius * 0.3f + shake, p.y + radius * 0.3f - sweep * radius * 1.4f}, radius * 0.6f, 0.0f,
                  gfx::WithAlpha(kCore, std::sin(kPi * sweep) * 0.6f * grow));
    DrawVfxSprite(VfxSprite::SoftGlow, {p.x, p.y}, radius * 2.0f, 0.0f, gfx::WithAlpha(kCyan, 0.16f * grow));
    EndBlendMode();
}

}  // namespace elymon
