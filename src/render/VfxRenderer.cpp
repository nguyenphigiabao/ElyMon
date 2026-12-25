// VFX v2 drawing (Phase 3.5H-D): textured particles, ground decals and shockwaves.
// Particles come from one atlas texture, so each layer is drawn in at most two batches
// (alpha, then additive) plus the ring geometry of shockwaves.
#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "gfx/Shapes.h"
#include "render/WorldRenderer.h"
#include "core/GameSession.h"
#include "systems/BeastVfx.h"
#include "systems/CombatSystem.h"
#include "systems/EffectsSystem.h"

namespace elymon {

using namespace elymon::math;

namespace {

Color Lerp3(Color a, Color b, Color c, float t) {
    return t < 0.5f ? gfx::Mix(a, b, t * 2.0f) : gfx::Mix(b, c, (t - 0.5f) * 2.0f);
}

float PopIn(float t) {  // easeOutBack: overshoots a little, then settles
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    const float x = t - 1.0f;
    return 1.0f + c3 * x * x * x + c1 * x * x;
}

float Lerp3(float a, float b, float c, float t) {
    return t < 0.5f ? a + (b - a) * t * 2.0f : b + (c - b) * (t - 0.5f) * 2.0f;
}

void BeginBlend(VfxBlend blend) {
    if (blend == VfxBlend::Additive) BeginBlendMode(BLEND_ADDITIVE);
}

void EndBlend(VfxBlend blend) {
    if (blend == VfxBlend::Additive) EndBlendMode();
}

// Upright sprites that stand on the ground pivot at their foot, not their centre.
float Pivot(VfxSprite s) {
    switch (s) {
        case VfxSprite::EarthPillar: return 0.88f;
        case VfxSprite::FrostSpike:
        case VfxSprite::StoneSpike:
        case VfxSprite::Geyser: return 0.94f;
        case VfxSprite::Tentacle: return 0.95f;
        case VfxSprite::LavaPillar: return 0.95f;
        case VfxSprite::VolcanoCone: return 0.86f;
        case VfxSprite::GlacialPillar: return 0.95f;
        case VfxSprite::GlacialBlock: return 0.93f;
        case VfxSprite::GlacialCrystals: return 0.9f;
        case VfxSprite::FrostBeam: return 0.94f;
        case VfxSprite::WaterSpout: return 0.96f;
        case VfxSprite::KrakenArm: return 0.95f;
        case VfxSprite::PressureBurst: return 0.94f;
        case VfxSprite::StormCyclone: return 0.95f;
        case VfxSprite::StonePillar: return 0.95f;  // Mythical Quake
        case VfxSprite::StrataPlate: return 0.9f;
        case VfxSprite::StoneWall: return 0.9f;
        case VfxSprite::PlagueSpike: return 0.94f;  // Mythical Venom
        case VfxSprite::CelestialSpireVerdant:
        case VfxSprite::CelestialSpireGlacial:
        case VfxSprite::CelestialSpireShadow:
        case VfxSprite::CelestialSpireSolar:
        case VfxSprite::CelestialSpireTidal:
        case VfxSprite::CelestialSpireMagma: return 0.89f;  // Celestials
        default: return 0.5f;
    }
}
}  // namespace

void WorldRenderer::DrawVfx(const EffectsSystem& effects, VfxLayer layer) {
    if (!vfxAtlas_.Ready()) return;
    const Texture2D& tex = vfxAtlas_.Texture();
    fields_.Draw(effects.Fields(), static_cast<int>(layer), view_, vfxTime_);

    if (layer == VfxLayer::Under) {  // shadows of thrown stones, drops and ice
        const Rectangle src = vfxAtlas_.Source(VfxSprite::SoftGlow);
        for (const Particle& p : effects.Particles()) {
            if (!p.alive || p.fall <= 0.0f || p.delay > 0.0f || p.z < 1.0f || p.size < 2.5f) continue;
            const float r = p.size * 1.5f, a = 0.42f * std::clamp(1.0f - p.z / 260.0f, 0.25f, 1.0f) * std::min(1.0f, p.life * 5.0f);
            DrawTexturePro(tex, src, {p.position.x + p.z * 0.16f, p.position.y + p.z * 0.10f + p.size * 0.4f, r * 2.0f, r * 1.3f}, {r, r * 0.65f}, 0.0f, gfx::WithAlpha(BLACK, a));
        }
    }

    for (VfxBlend blend : {VfxBlend::Alpha, VfxBlend::Additive}) {
        BeginBlend(blend);

        // Ground decals (scorch, frost, puddles...): fade in, hold, fade out over the last 35%.
        if (layer == VfxLayer::Ground) {
            for (const VfxDecal& d : effects.Decals()) {
                if (d.blend != blend || d.delay > 0.0f) continue;
                const float age = d.maxLife - d.life;
                const float in = d.fadeIn > 0.0f ? std::min(1.0f, age / d.fadeIn) : 1.0f;
                const float out = std::min(1.0f, d.life / std::max(0.01f, d.maxLife * 0.35f));
                const Color c = gfx::WithAlpha(d.color, d.alpha * in * out * static_cast<float>(d.color.a) / 255.0f);
                const Rectangle src = vfxAtlas_.Source(d.sprite);
                const float w = d.size * 2.0f * vfxAtlas_.Aspect(d.sprite);
                const float h = d.size * 2.0f;
                DrawTexturePro(tex, src, {d.position.x, d.position.y, w, h}, {w * 0.5f, h * 0.5f}, d.rotation * kRadToDeg, c);
            }
        }

        // Shockwaves: ring that grows fast then slows (easeOutCubic) and thins out.
        for (const VfxShockwave& w : effects.Shockwaves()) {
            if (w.layer != layer || w.blend != blend) continue;
            const float k = 1.0f - w.life / std::max(0.001f, w.maxLife);  // 0 -> 1
            const float e = 1.0f - (1.0f - k) * (1.0f - k) * (1.0f - k);
            const float r = w.radiusStart + (w.radiusEnd - w.radiusStart) * e;
            const float th = std::max(1.5f, w.thickness * (1.0f - k));
            const float a = w.alpha * (1.0f - k * k);
            float a0 = 0.0f, a1 = 360.0f;
            int segments = 72;
            if (w.arcSpread > 0.0f && w.arcSpread < kTau - 0.01f) {
                a0 = (w.arcCenter - w.arcSpread * 0.5f) * kRadToDeg;
                a1 = (w.arcCenter + w.arcSpread * 0.5f) * kRadToDeg;
                segments = std::max(8, static_cast<int>(72.0f * w.arcSpread / kTau));
            }
            DrawRing(w.position, std::max(0.0f, r - th), r, a0, a1, segments, gfx::WithAlpha(w.color, a));
            // Soft inner fringe.
            DrawRing(w.position, std::max(0.0f, r - th * 2.6f), std::max(0.0f, r - th), a0, a1, segments,
                     gfx::WithAlpha(w.color, a * 0.25f));
        }

        // Particles.
        for (const Particle& p : effects.Particles()) {
            if (!p.alive || p.sprite == VfxSprite::None || p.blend != blend || p.delay > 0.0f) continue;
            // Thrown matter flies over everyone and lies under them once it has landed.
            if ((p.fall > 0.0f && p.z < 12.0f && p.layer != VfxLayer::Ground ? VfxLayer::Under : p.layer) != layer) continue;
            const float t = 1.0f - p.life / std::max(0.001f, p.maxLife);  // 0 birth -> 1 death
            Color c = Lerp3(p.color, p.color1, p.color2, t);
            const float alpha = std::clamp(Lerp3(p.alpha0, p.alpha1, p.alpha2, t), 0.0f, 1.0f);
            c.a = static_cast<unsigned char>(static_cast<float>(c.a) * alpha);
            if (c.a == 0) continue;
            float size = p.size * (1.0f + (p.sizeEnd - 1.0f) * t);
            if (p.sprite == VfxSprite::EarthPillar) {
                // Cracks appear first, followed by each row of anchored rising rocks.
                const float age = p.maxLife - p.life;
                const float delay = (p.popIn - 0.15f) * 1.5f;
                size *= std::max(0.0f, PopIn(std::clamp((age - delay) / 0.18f, 0.0f, 1.0f)));
            } else if (p.popIn > 0.0f && t < p.popIn) size *= std::max(0.0f, PopIn(t / p.popIn));
            if (size <= 0.05f) continue;
            // Flipbook / variant: consecutive sprites starting at p.sprite.
            int frame = p.frame0;
            if (p.frames > 1 && p.frameRate > 0.0f) {
                frame = (p.frame0 + static_cast<int>((p.maxLife - p.life) * p.frameRate)) % p.frames;
            }
            const VfxSprite sprite = static_cast<VfxSprite>(static_cast<int>(p.sprite) + frame);
            Rectangle src = vfxAtlas_.Source(sprite);
            if (p.mirror) src.width = -src.width;
            float h = size * 2.0f;
            float w = h * vfxAtlas_.Aspect(sprite);
            float rotation = p.angle;
            if (p.alignToVelocity || p.stretch > 0.0f) {
                const Vector2 seen{p.velocity.x, p.velocity.y - (p.fall > 0.0f ? p.vz * 0.8f : 0.0f)};
                const float speed = Length(seen);
                if (speed > 1.0f) rotation = std::atan2(seen.y, seen.x);
                w *= 1.0f + p.stretch * speed;
            }
            if (sprite == VfxSprite::WaterWave) rotation += kPi * 0.5f;
            const float near = 1.0f + p.z * 0.0016f;  // higher = closer to the eye
            DrawTexturePro(tex, src, {p.position.x, p.position.y - p.z * 0.8f, w * near, h * near}, {w * near * 0.5f, h * near * Pivot(p.sprite)}, rotation * kRadToDeg, c);
        }

        EndBlend(blend);
    }
}
// =============================================================================================
// Fire (Red Fox, D3)
// =============================================================================================
void WorldRenderer::DrawVfxSprite(VfxSprite sprite, Vector2 position, float height, float rotationDeg, Color tint,
                                  Vector2 origin) const {
    if (!vfxAtlas_.Ready()) return;
    const Rectangle src = vfxAtlas_.Source(sprite);
    const float w = height * vfxAtlas_.Aspect(sprite);
    DrawTexturePro(vfxAtlas_.Texture(), src, {position.x, position.y, w, height}, {w * origin.x, height * origin.y},
                   rotationDeg, tint);
}

void WorldRenderer::DrawBody(const VfxField& body, float time) const {
    if (!fields_.Ready()) return;
    fields_.Begin(time);
    fields_.Put(body);
    fields_.End();
}

void WorldRenderer::DrawComet(Vector2 head, float angle, float radius, VfxRamp ramp, float time, float tail, float glow, float seed) const {
    VfxField f;
    f.shape = FieldShape::Comet;
    f.ramp = ramp;
    f.size = radius * 2.3f;
    f.aspect = tail;
    f.a = 0.85f;
    f.rotation = angle;
    f.position = Sub(head, Scale(FromAngle(angle), 0.52f * f.size * f.aspect));  // the shape's head sits ahead of its middle
    f.glow = glow;
    f.seed = seed;
    DrawBody(f, time);
}

void WorldRenderer::DrawFireProjectile(const Projectile& p, float time) {
    const bool ultimate = p.look == ProjectileLook::InfernoOrb;
    const bool big = p.look == ProjectileLook::Fireball || ultimate;
    const VfxRamp ramp = vfx::PetRamp(p.signature, VfxRamp::FoxFire);
    const float r = p.radius, angle = std::atan2(p.velocity.y, p.velocity.x), pulse = 1.0f + 0.07f * std::sin(time * 31.0f + p.position.x * 0.05f);
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, p.position, r * (big ? 4.2f : 3.4f) * pulse, 0.0f, gfx::WithAlpha(RampTone(ramp, 1), 0.5f));
    EndBlendMode();
    if (ultimate) DrawComet(p.position, angle, r * 1.75f * pulse, ramp, time * 0.8f, 2.3f, 0.45f, p.spin + 0.6f);  // a heavy mantle of fire
    DrawComet(p.position, angle, r * (big ? 1.25f : 1.15f) * pulse, ramp, time, big ? 2.1f : 2.5f, 0.65f, p.spin);
    DrawComet(p.position, angle, r * 0.72f, ramp, time * 1.6f, 1.7f, 0.95f, p.spin + 0.37f);
}

void WorldRenderer::DrawFireZone(const GroundZone& z, float fade, float time) {
    // Hot ground under the flames (the flames themselves are effects).
    const float flicker = 0.86f + 0.14f * std::sin(time * 8.0f + z.position.x * 0.01f) * std::sin(time * 5.3f);
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, z.position, z.radius * 2.5f, 0.0f, gfx::WithAlpha(Color{255, 110, 40, 255}, 0.26f * fade * flicker));
    EndBlendMode();
    if (!z.small) DrawStain(z.position, z.radius, vfx::PetRamp(z.signature, z.visual == 6 ? VfxRamp::MoltenSkin : VfxRamp::FoxFire), fade);
}

void WorldRenderer::DrawBurning(Vector2 p, float radius, float time, bool inferno) {
    // Small flames dancing on the target (Burn), more and bigger for Inferno.
    const int n = inferno ? 5 : 3;
    if (inferno) {
        BeginBlendMode(BLEND_ADDITIVE);
        DrawVfxSprite(VfxSprite::SoftGlow, p, radius * 3.0f, 0.0f, gfx::WithAlpha(Color{255, 100, 30, 255}, 0.45f));
        EndBlendMode();
    }
    for (int i = 0; i < n; ++i) {
        const float k = n > 1 ? static_cast<float>(i) / static_cast<float>(n - 1) - 0.5f : 0.0f;
        const float t = std::fmod(time * 1.3f + static_cast<float>(i) * 0.37f, 1.0f);
        const Vector2 at{p.x + k * radius * 1.2f, p.y + radius * 0.35f - t * radius * 0.5f};
        const float h = radius * (inferno ? 0.75f : 0.55f) * (1.0f - 0.45f * t) * (0.9f + 0.15f * std::sin(time * 17.0f + static_cast<float>(i)));
        const int frame = (static_cast<int>(time * 15.0f) + i) % 3;
        const VfxSprite s = static_cast<VfxSprite>(static_cast<int>(VfxSprite::Flame1) + frame);
        DrawVfxSprite(s, at, h, -90.0f + k * 20.0f, gfx::WithAlpha(WHITE, 1.0f - t * t), {0.08f, 0.5f});
    }
}

// =============================================================================================
// Poison (Cobra, D4)
// =============================================================================================
namespace {
constexpr Color kLime{166, 224, 74, 255};
constexpr Color kLimeLight{200, 240, 112, 255};
constexpr Color kVioletC{122, 63, 192, 255};
constexpr Color kVioletDarkC{78, 36, 136, 255};
constexpr Color kMistTint{158, 112, 206, 255};
}  // namespace

void WorldRenderer::DrawVenomProjectile(const Projectile& p, float time) {
    const bool big = p.look == ProjectileLook::PoisonOrb;
    const float r = p.radius, angle = std::atan2(p.velocity.y, p.velocity.x), deg = angle * kRadToDeg;
    const VfxRamp ramp = vfx::PetRamp(p.signature, VfxRamp::CobraViolet);
    if (p.signature == "tarantula") {  // Urticating Hairs: barbed tufts, no venom ball
        for (int i = 0; i < 3; ++i) {
            const float a = angle + kPi * 0.5f, off = (static_cast<float>(i) - 1.0f) * r * 0.9f;
            const Vector2 at = Add(Add(p.position, Scale(FromAngle(a), off)), Scale(FromAngle(angle), -std::fabs(off) * 0.9f));
            DrawVfxSprite(VfxSprite::HairTuft, at, r * 2.1f, deg + std::sin(time * 13.0f + static_cast<float>(i)) * 16.0f, WHITE);
        }
        return;
    }
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, p.position, r * (big ? 3.4f : 2.8f), 0.0f, gfx::WithAlpha(RampTone(ramp, 2), 0.3f));
    EndBlendMode();
    DrawComet(p.position, angle, r * (big ? 1.2f : 1.1f), ramp, time, big ? 1.8f : 2.3f, 0.35f, p.spin);
    if (p.signature == "poison_dart_frog") DrawVfxSprite(VfxSprite::FrogDrop, p.position, r * 2.2f, deg, WHITE);
    if (!big) return;
    for (int i = 0; i < 4; ++i) {  // it boils inside
        const float t = std::fmod(time * 1.3f + static_cast<float>(i) * 0.27f, 1.0f);
        const Vector2 b{p.position.x + std::sin(static_cast<float>(i) * 2.1f + time * 3.0f) * r * 0.45f, p.position.y + r * 0.5f - t * r};
        DrawCircleV(b, r * (0.13f + 0.09f * t) + 1.2f, gfx::WithAlpha(RampTone(ramp, 0), 1.0f - t));
        DrawCircleV(b, r * (0.13f + 0.09f * t), gfx::WithAlpha(RampTone(ramp, 1), 1.0f - t));
    }
}

void WorldRenderer::DrawPoisonZone(const GroundZone& z, float fade, float) {
    DrawStain(z.position, z.radius, vfx::PetRamp(z.signature, VfxRamp::CobraViolet), fade);
}

void WorldRenderer::DrawPoisoned(Vector2 p, float radius, float time, int stacks) {
    // Toxic bubbles rising from the target (more with stacks), each swelling then popping.
    const int n = std::clamp(1 + stacks, 2, 4);
    if (stacks >= 3) {
        BeginBlendMode(BLEND_ADDITIVE);
        DrawVfxSprite(VfxSprite::SoftGlow, {p.x, p.y + radius * 0.3f}, radius * 2.4f, 0.0f, gfx::WithAlpha(kLime, 0.22f));
        EndBlendMode();
    }
    for (int i = 0; i < n; ++i) {
        const float t = std::fmod(time * 0.9f + static_cast<float>(i) / static_cast<float>(n), 1.0f);
        const Vector2 at{p.x + std::sin(static_cast<float>(i) * 2.3f + 0.7f) * radius * 0.55f, p.y + radius * 0.25f - t * radius};
        const VfxSprite s = t < 0.55f ? VfxSprite::Bubble1 : (t < 0.85f ? VfxSprite::Bubble2 : VfxSprite::BubblePop);
        const float h = radius * (0.34f + 0.18f * t);
        DrawVfxSprite(s, at, h, 0.0f, gfx::WithAlpha(WHITE, t > 0.85f ? (1.0f - t) / 0.15f : 1.0f));
    }
    // A venom drip hanging under the target.
    const float drip = 0.7f + 0.3f * std::sin(time * 3.0f + p.x * 0.01f);
    DrawVfxSprite(VfxSprite::VenomBlob, {p.x + radius * 0.3f, p.y + radius * 0.7f}, radius * 0.3f * drip, 90.0f, WHITE, {0.3f, 0.5f});
}

void WorldRenderer::DrawCursed(Vector2 p, float radius, float time) {
    if (!vfxAtlas_.Ready()) return;
    // Violet mist wrapping around the cursed target.
    for (int i = 0; i < 3; ++i) {
        const float a = time * 1.6f + static_cast<float>(i) * 2.094f;
        const Vector2 at{p.x + std::cos(a) * radius * 0.9f, p.y + std::sin(a) * radius * 0.55f};
        DrawVfxSprite(VfxSprite::Mist, at, radius * 0.9f, a * kRadToDeg, gfx::WithAlpha(kMistTint, 0.35f));
    }
    // The cobra's slit eye watching over it, blinking now and then.
    const Vector2 eye{p.x, p.y - radius * 0.25f};  // on the body: the health bar sits above
    const float cycle = std::fmod(time + p.x * 0.003f, 2.4f);
    const float open = cycle < 0.16f ? std::fabs(cycle - 0.08f) / 0.08f : 1.0f;
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, eye, radius * 1.4f, 0.0f, gfx::WithAlpha(kVioletC, 0.3f));
    EndBlendMode();
    const float h = radius * 0.5f * std::max(0.1f, open);
    const float w = radius;
    DrawTexturePro(vfxAtlas_.Texture(), vfxAtlas_.Source(VfxSprite::CurseEye), {eye.x, eye.y, w, h}, {w * 0.5f, h * 0.5f}, 0.0f,
                   gfx::WithAlpha(WHITE, 0.85f));
}

void WorldRenderer::DrawPetrified(Vector2 p, float radius, float time, float duration, float remaining) {
    if (!vfxAtlas_.Ready()) return;
    const float age = duration - remaining;
    const float in = std::min(1.0f, age / 0.22f);
    // The stone shakes harder and harder before it breaks (break burst = gameplay event).
    const float end = remaining < 0.35f ? 1.0f - remaining / 0.35f : 0.0f;
    const Vector2 at{p.x + std::sin(time * 70.0f) * 2.4f * end, p.y + std::cos(time * 53.0f) * 1.6f * end};
    // Crystals sprouting along the top of the stone (behind the shell), staggered pop-in.
    const float crystalAngles[4] = {-150.0f, -112.0f, -64.0f, -28.0f};
    for (int i = 0; i < 4; ++i) {
        const float ci = std::clamp((age - 0.1f - 0.06f * static_cast<float>(i)) / 0.16f, 0.0f, 1.0f);
        if (ci <= 0.0f) continue;
        const float a = crystalAngles[i] * kDegToRad;
        const Vector2 base{at.x + std::cos(a) * radius * 0.92f, at.y + std::sin(a) * radius * 0.92f};
        const float h = radius * (i % 2 == 0 ? 0.85f : 0.65f) * PopIn(ci);
        DrawVfxSprite(VfxSprite::Crystal, base, h, crystalAngles[i] + 90.0f, WHITE, {0.5f, 0.85f});
    }
    // Stone shell: grows over the target (easeOutBack), unrotated (top-left light like the rocks).
    const float scale = 0.55f + 0.45f * PopIn(in);
    const float size = radius * 2.5f * scale;
    DrawVfxSprite(VfxSprite::PetrifyShell, at, size, 0.0f, gfx::WithAlpha(WHITE, std::min(1.0f, in * 3.0f)));
    // Cracks glowing with venom in the last half second.
    const float crack = std::clamp(1.0f - remaining / 0.5f, 0.0f, 1.0f);
    if (crack > 0.0f) DrawVfxSprite(VfxSprite::PetrifyCracks, at, size, 0.0f, gfx::WithAlpha(WHITE, crack));
    // Short venom flash while the stone forms.
    if (in < 1.0f) {
        BeginBlendMode(BLEND_ADDITIVE);
        DrawVfxSprite(VfxSprite::SoftGlow, at, radius * 3.0f, 0.0f, gfx::WithAlpha(kLime, 0.5f * (1.0f - in)));
        EndBlendMode();
    }
}

void WorldRenderer::DrawChargeTelegraph(const GameSession& session, float time) {
    if (!session.HasPet()) return;
    const Pet& pet = session.ActivePet();
    if (!pet.Charging()) return;
    const SkillData* s = session.Skills().Skill(pet, static_cast<SkillSlot>(pet.chargeSlot));
    if (s == nullptr) return;
    const int r = std::max(0, pet.SkillRank(static_cast<SkillSlot>(pet.chargeSlot)) - 1);
    const float radius = s->Get("radius", r, 150.0f);
    const float progress = 1.0f - pet.chargeRemaining / std::max(0.01f, pet.chargeTotal);
    if (s->id == "tidal_surge") {
        const Vector2 side{-pet.chargeDirection.y, pet.chargeDirection.x};
        const Vector2 end = Add(pet.position, Scale(pet.chargeDirection, s->Get("range", r)));
        for (float sign : {-1.0f, 1.0f})
            DrawLineEx(Add(pet.position, Scale(side, s->Get("projectileRadius", r, 120) * sign)), Add(end, Scale(side, s->Get("projectileRadius", r, 120) * sign)), 2, Color{153,245,255,120});
        DrawVfxSprite(VfxSprite::WaterSplash, pet.position, 40 + 65 * progress, 0, WHITE);
        return;
    }
    if (s->id == "earthen_rupture") {
        const float range = s->Get("range", r);
        const float angle = std::atan2(pet.chargeDirection.y, pet.chargeDirection.x) * kRadToDeg;
        DrawCircleSector(pet.position, range, angle - s->Get("angle", r) * .5f, angle + s->Get("angle", r) * .5f, 32, Color{174,118,65,35});
        DrawRing(pet.position, range - 2, range, angle - s->Get("angle", r) * .5f, angle + s->Get("angle", r) * .5f, 32, Color{239,196,129,160});
        for (int i = -2; i <= 2; ++i) {
            const Vector2 at = Add(pet.position, Scale(FromAngle((angle + i * 14) * kDegToRad), range * 0.55f));
            DrawVfxSprite(VfxSprite::SeismicCrack, at, range * 0.62f * progress, angle + static_cast<float>(i) * 14.0f, Color{150, 110, 74, 130});
        }
        return;
    }
    if (s->id == "thunderstorm") {
        GroundZone zone; zone.position = pet.chargeAim; zone.radius = radius;
        DrawStormZone(zone, 0.4f + 0.6f * progress, time);
        return;
    }
    if (s->id == "glacial_bloom") {
        const Vector2 at = pet.position;
        DrawVfxSprite(VfxSprite::IceFrost, at, radius * 2.0f, 0.0f, gfx::WithAlpha(WHITE, 0.4f + 0.6f * progress));
        DrawVfxSprite(VfxSprite::IceSnow, at, radius * (0.7f - 0.3f * progress), 0.0f, gfx::WithAlpha(WHITE, 0.7f));
        DrawRing(at, radius - 2.0f, radius, 0.0f, 360.0f, 96, gfx::WithAlpha(Color{182, 246, 255, 255}, 0.7f));
        return;
    }
    if (s->id == "inferno") {
        const Vector2 dir = pet.chargeDirection;
        const Vector2 mouth = Add(pet.position, Scale(dir, pet.Radius()));
        const Vector2 side{-dir.y, dir.x};
        const float width = s->Get("projectileRadius", r, 28.0f);
        const Vector2 end = Add(pet.position, Scale(dir, s->Get("range", r, 620.0f)));
        for (float sign : {-1.0f, 1.0f}) {
            DrawLineEx(Add(mouth, Scale(side, width * sign)), Add(end, Scale(side, width * sign)), 1.5f,
                       gfx::WithAlpha(Color{255, 171, 67, 255}, 0.22f));
        }
        Projectile orb;
        orb.look = ProjectileLook::InfernoOrb; orb.position = mouth;
        orb.velocity = dir; orb.radius = width * (0.2f + 0.8f * progress);
        DrawFireProjectile(orb, time);
        return;
    }
    if (!s->fx.empty()) {
        // Base Pet Expansion: element-tinted telegraph of what the beast Ultimate will cover.
        const Color base = CombatSystem::ElementColor(s->element);
        const Color edge = CombatSystem::ElementAccent(s->element);
        const float pulse = 0.6f + 0.4f * std::sin(time * 30.0f);
        const float a = std::atan2(pet.chargeDirection.y, pet.chargeDirection.x);
        if (s->behavior == SkillBehavior::Cone) {
            const float range = s->Get("range", r, 300.0f);
            const float spread = s->Get("angle", r, 60.0f);
            const float a0 = a * kRadToDeg - spread * 0.5f, a1 = a * kRadToDeg + spread * 0.5f;
            DrawCircleSector(pet.position, range, a0, a1, 40, gfx::WithAlpha(base, 0.08f + 0.16f * progress));
            DrawRing(pet.position, range - 4.0f, range, a0, a1, 40, gfx::WithAlpha(edge, 0.55f + 0.4f * progress));
            const float inner = range * (1.0f - 0.8f * progress);
            DrawRing(pet.position, std::max(0.0f, inner - 3.0f), inner, a0, a1, 40, gfx::WithAlpha(edge, 0.7f * pulse));
            return;
        }
        if (s->behavior == SkillBehavior::Dash || s->behavior == SkillBehavior::Projectile) {
            const bool dash = s->behavior == SkillBehavior::Dash;
            // A dash shows where it will really go (it stops on its target: SkillSystem::PlanDash).
            const SkillSystem::DashPlan plan = dash ? session.Skills().PlanDash(pet, *s, r, pet.chargeAim, session.Units())
                                                    : SkillSystem::DashPlan{pet.chargeDirection, s->Get("range", r, 500.0f), -1};
            const float length = plan.distance;
            const Vector2 dirn = plan.direction;
            const float half = dash ? s->Get("pathWidth", r, 60.0f) * 0.5f : s->Get("projectileRadius", r, 20.0f);
            const Vector2 side{-dirn.y, dirn.x};
            const Vector2 end = Add(pet.position, Scale(dirn, length));
            const Vector2 fill = Add(pet.position, Scale(dirn, length * progress));
            for (float sign : {-1.0f, 1.0f}) {
                DrawLineEx(Add(pet.position, Scale(side, half * sign)), Add(end, Scale(side, half * sign)), 2.5f, gfx::WithAlpha(edge, 0.6f));
            }
            DrawLineEx(pet.position, fill, half * 2.0f, gfx::WithAlpha(base, 0.14f + 0.1f * pulse));
            const float impact = s->Get("impactRadius", r);
            if (impact > 0.0f) DrawRing(end, impact - 3.0f, impact, 0.0f, 360.0f, 64, gfx::WithAlpha(edge, 0.5f + 0.4f * progress));
            return;
        }
        const Vector2 at = s->behavior == SkillBehavior::GroundZone && s->targeting != SkillTargeting::SelfArea ? pet.chargeAim : pet.position;
        if (s->behavior == SkillBehavior::GroundZone && s->Has("strikes") && s->element == Element::Lightning) {
            GroundZone zone; zone.position = at; zone.radius = radius;
            DrawStormZone(zone, 0.4f + 0.6f * progress, time);
            return;
        }
        DrawCircleV(at, radius, gfx::WithAlpha(base, 0.07f + 0.14f * progress));
        DrawRing(at, radius - 4.0f, radius, 0.0f, 360.0f, 96, gfx::WithAlpha(edge, 0.55f + 0.35f * progress));
        const float inner = radius * (1.0f - 0.8f * progress);
        DrawRing(at, std::max(0.0f, inner - 3.0f), inner, 0.0f, 360.0f, 96, gfx::WithAlpha(edge, 0.7f * pulse));
        return;
    }
    if (s->targeting == SkillTargeting::Cone) {
        // Fan that will be sprayed (aim locked at the start): filling violet, lime edges, and an
        // arc sweeping in from the far edge as the venom is drawn to the mouth.
        const float range = s->Get("range", r, 300.0f);
        const float spread = s->Get("angle", r, 60.0f) * kDegToRad;
        Vector2 dir = Sub(pet.chargeAim, pet.position);
        const float a = LengthSq(dir) < 1.0f ? pet.facing : std::atan2(dir.y, dir.x);
        const float a0 = (a - spread * 0.5f) * kRadToDeg;
        const float a1 = (a + spread * 0.5f) * kRadToDeg;
        DrawCircleSector(pet.position, range, a0, a1, 40, gfx::WithAlpha(kVioletC, 0.1f + 0.16f * progress));
        DrawRing(pet.position, range - 4.0f, range, a0, a1, 40, gfx::WithAlpha(kLime, 0.6f + 0.35f * progress));
        DrawLineEx(pet.position, Add(pet.position, Scale(FromAngle(a - spread * 0.5f), range)), 3.0f, gfx::WithAlpha(kLime, 0.7f));
        DrawLineEx(pet.position, Add(pet.position, Scale(FromAngle(a + spread * 0.5f), range)), 3.0f, gfx::WithAlpha(kLime, 0.7f));
        const float inner = range * (1.0f - 0.8f * progress);
        DrawRing(pet.position, std::max(0.0f, inner - 3.0f), inner, a0, a1, 40,
                 gfx::WithAlpha(kLimeLight, 0.7f * (0.6f + 0.4f * std::sin(time * 30.0f))));
        return;
    }
    const Color fire{255, 120, 40, 255};
    // Area that will erupt: filling disc, solid edge, and a ring closing in on the pet.
    DrawCircleV(pet.position, radius, gfx::WithAlpha(fire, 0.08f + 0.14f * progress));
    DrawRing(pet.position, radius - 4.0f, radius, 0.0f, 360.0f, 96, gfx::WithAlpha(fire, 0.55f + 0.35f * progress));
    const float inner = radius * (1.0f - 0.8f * progress);
    DrawRing(pet.position, std::max(0.0f, inner - 3.0f), inner, 0.0f, 360.0f, 96,
             gfx::WithAlpha(Color{255, 220, 140, 255}, 0.7f * (0.6f + 0.4f * std::sin(time * 30.0f))));
}

}  // namespace elymon
