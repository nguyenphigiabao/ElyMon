#include <cmath>
#include "render/WorldRenderer.h"
#include "systems/BeastVfx.h"
#include "systems/CombatSystem.h"
#include "combat/StatusEffects.h"
#include "core/MathUtils.h"
#include "gfx/Shapes.h"

namespace elymon {
using namespace math;
void WorldRenderer::DrawElementProjectile(const Projectile& p, float time) {
    const float a = std::atan2(p.velocity.y, p.velocity.x), r = p.radius;
    if (p.element == Element::Earth) {
        const bool boulder = p.homingUnit < 0;
        if (boulder) DrawVfxSprite(VfxSprite::SoftGlow, {p.position.x + 4.0f, p.position.y + r * 0.7f}, r * 2.6f, 0.0f, Color{20, 14, 8, 120});
        DrawVfxSprite(boulder ? VfxSprite::QuakeBoulder : VfxSprite::EarthRock, p.position, r * 2.5f, p.spin * 65.0f + p.age * 420.0f, WHITE);
        return;
    }
    const VfxRamp ramp = vfx::PetRamp(p.signature, VfxRamp::OtterBubble);
    if (p.look == ProjectileLook::TidalWave) {
        // The crest is as wide as the hit; behind it the body of the wave, foam torn off its lip.
        for (int layer = 0; layer < 3; ++layer) {
            VfxField f;
            f.shape = FieldShape::Front;
            f.ramp = layer == 1 ? VfxRamp::Foam : ramp;
            f.size = r * (layer == 2 ? 1.25f : 1.75f);
            f.position = Sub(p.position, Scale(FromAngle(a), f.size * (layer == 2 ? 1.0f : 0.78f)));
            f.rotation = a;
            f.a = layer == 1 ? 0.22f : 0.95f;
            f.b = 0.9f;
            f.c = 0.3f;
            f.age = layer == 2 ? 0.2f : 0.12f + 0.05f * std::sin(time * 9.0f);
            f.life = 1.0f;
            f.glow = 0.3f;
            f.alpha = layer == 2 ? 0.7f : 1.0f;
            f.seed = std::fmod(std::floor(time * 9.0f + static_cast<float>(layer)) * 0.173f, 1.0f) * 0.12f + 0.3f * static_cast<float>(layer);
            DrawBody(f, time);
        }
        return;
    }
    if (p.look == ProjectileLook::Bubble && p.signature != "octopus") {
        DrawVfxSprite(VfxSprite::WaterOrb, p.position, r * 2.6f * (1.0f + 0.06f * std::sin(time * 17.0f)), time * 30.0f, WHITE);
        return;
    }
    DrawComet(p.position, a, r * 1.15f, ramp, time, 2.4f, p.signature == "octopus" ? 0.05f : 0.45f, p.spin);
}

void WorldRenderer::DrawStormZone(const GroundZone& z, float fade, float time) {
    // Storm clouds turn slowly over the struck ground; their shadow and the crackle mark the area.
    DrawVfxSprite(VfxSprite::SoftGlow, z.position, z.radius * 2.35f, 0.0f, gfx::WithAlpha(Color{18, 34, 82, 255}, 0.42f * fade));
    for (int i = 0; i < 9; ++i) {
        const float a = kTau * static_cast<float>(i) / 9.0f + time * 0.3f;
        DrawVfxSprite(VfxSprite::StormCloud, Add(z.position, Scale(FromAngle(a), z.radius * (i % 2 == 0 ? 0.74f : 0.36f))), z.radius * (0.66f + 0.05f * std::sin(time * 1.7f + static_cast<float>(i))), 0.0f, gfx::WithAlpha(Color{120, 140, 186, 255}, fade * 0.5f));
        if ((static_cast<int>(time * 13.0f) + i) % 5 == 0) {
            DrawVfxSprite(VfxSprite::ElectricArc, Add(z.position, Scale(FromAngle(a), z.radius * 0.72f)), 46.0f, a * kRadToDeg + time * 90.0f, gfx::WithAlpha(WHITE, fade * 0.85f));
        }
    }
}

// A shield is a skin of moving energy, not a drawn circle.
void WorldRenderer::DrawShield(Vector2 p, float r, VfxRamp ramp, float time) const {
    VfxField f;
    f.shape = FieldShape::Dome;
    f.ramp = ramp;
    f.position = p;
    f.size = (r + 11.0f) / 0.86f;
    f.age = 0.4f;
    f.life = 1.0f;
    f.glow = 0.7f;
    f.alpha = 0.62f + 0.08f * std::sin(time * 3.0f);
    DrawBody(f, time);
}

void WorldRenderer::DrawElementStatus(const StatusEffects& s, Vector2 p, float r, float time, Element e) {
    if (e == Element::Water) {
        if (s.Has(StatusType::Shield)) {
            DrawShield(p, r, VfxRamp::OtterBubble, time);
        }
        if (s.Has(StatusType::Regeneration)) {
            const float t = std::fmod(time * 0.7f, 1.0f);
            DrawVfxSprite(VfxSprite::WaterRipple, p, r * (1.2f + t), 0, gfx::WithAlpha(WHITE, 1 - t));
            DrawVfxSprite(VfxSprite::WaterSplash, {p.x, p.y - r * t}, r * 0.5f, 0, gfx::WithAlpha(WHITE, 1 - t));
        }
    }
    if (e == Element::Earth && (s.Has(StatusType::Shield) || s.Has(StatusType::Fortify))) {
        for (int i = 0; i < 6; ++i) {
            const float a = time * 0.5f + i * kTau / 6;
            const Vector2 at = Add(p, {std::cos(a) * (r + 8), std::sin(a) * (r + 8)});
            DrawVfxSprite(VfxSprite::EarthRock, at, s.Has(StatusType::Shield) ? r * 0.8f : r * 0.45f, a * kRadToDeg, WHITE);
        }
    }
    if (e == Element::Lightning && (s.Has(StatusType::Haste) || s.Has(StatusType::Overcharge))) {
        const int n = s.Has(StatusType::Overcharge) ? 4 : 2;
        for (int i = 0; i < n; ++i) {
            const float a = std::floor(time * 12) * 0.7f + i * kTau / n;
            DrawVfxSprite(VfxSprite::ElectricArc, Add(p, Scale(FromAngle(a), r * 0.8f)), r * 1.2f, a * kRadToDeg, WHITE);
        }
    }
}
} // namespace elymon
