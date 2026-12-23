#include "render/WorldRenderer.h"
#include "systems/BeastVfx.h"
#include "systems/CombatSystem.h"
#include "systems/EffectsSystem.h"
#include "core/MathUtils.h"
#include "gfx/Shapes.h"
#include <algorithm>
#include <cmath>

namespace elymon {
using namespace math;

void WorldRenderer::DrawIceProjectile(const Projectile& p, float time) {
    const bool shard = p.look == ProjectileLook::Shard;
    const float a = std::atan2(p.velocity.y, p.velocity.x), angle = a * kRadToDeg;
    DrawComet(p.position, a, p.radius * (shard ? 0.95f : 0.7f), VfxRamp::OwlFrost, time, shard ? 3.0f : 2.6f, 0.55f, p.spin);  // the cold it drags
    DrawVfxSprite(shard ? VfxSprite::IceShard : VfxSprite::IceFeather, p.position, p.radius * (shard ? 2.2f : 1.9f), angle, WHITE);
    const Vector2 tip = Add(p.position, Scale(FromAngle(a), p.radius * (shard ? 1.5f : 1.1f)));
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::Star4, tip, (shard ? 13.0f : 8.0f) + 3.0f * std::sin(p.age * 26.0f), 0.0f, Color{225, 250, 255, 220});
    EndBlendMode();
}

void WorldRenderer::DrawIceZone(const GroundZone& z, float fade, float) {
    // Rime on the grass, no sheet of ice. What bursts out of it is an effect.
    DrawStain(z.position, z.radius, vfx::PetRamp(z.signature, VfxRamp::OwlFrost), fade);
    for (int i = 0; i < 6; ++i) {
        const float tw = std::fmod(z.age * 0.7f + static_cast<float>(i) * 0.23f, 1.0f), a = static_cast<float>(i) * 2.4f;
        DrawVfxSprite(VfxSprite::Star4, Add(z.position, {std::cos(a) * z.radius * 0.66f, std::sin(a) * z.radius * 0.66f}), 11.0f * std::sin(tw * kPi), 0.0f, gfx::WithAlpha(WHITE, 0.75f * fade));
    }
}

void WorldRenderer::DrawIced(Vector2 p, float radius, float time, bool frozen, float remaining) {
    const float fade = std::min(1.0f, remaining / 0.18f);
    if (frozen) {
        DrawVfxSprite(VfxSprite::IceShell, p, radius * 2.5f, 0.0f, gfx::WithAlpha(WHITE, fade));
        for (int i = 0; i < 3; ++i) {
            const float a = 0.5f + static_cast<float>(i) * 2.1f;
            const Vector2 at = Add(p, Scale(FromAngle(a), radius * 0.8f));
            DrawVfxSprite(VfxSprite::IceCluster1, at, radius * 0.65f, a * kRadToDeg + 90.0f, gfx::WithAlpha(WHITE, fade));
        }
    } else {
        DrawVfxSprite(VfxSprite::IceFrost, p, radius * 2.3f, 0.0f, gfx::WithAlpha(WHITE, 0.6f * fade));
        DrawVfxSprite(VfxSprite::IceMist, {p.x, p.y + radius * 0.5f}, radius * 0.7f, 0.0f, gfx::WithAlpha(WHITE, 0.4f * fade));
    }
    DrawVfxSprite(VfxSprite::IceSnow, {p.x + radius * 0.7f, p.y - radius * 0.65f}, frozen ? 12.0f : 8.0f,
                  time * 12.0f, gfx::WithAlpha(WHITE, fade * 0.8f));
}
}  // namespace elymon
