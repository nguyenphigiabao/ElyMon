// Mythical Pets, THUNDER batch (2026-12-10, docs/MYTHICAL_PETS_DESIGN.md): drawing that lives with the pet or the
// ground rather than in particles. The aura is a small storm held round the body: lightning that keeps crackling
// along the wings and talons (Thunderbird), down the legs and spine with a band of lightning trailing as it runs
// (Raiju), down the legs and through the mane with wind and cloud round the wings (Storm Pegasus). It swells
// while the pet attacks, casts or charges. The eyes blaze; Thunder zones are storm-darkened, rain-wet or charged
// ground and a cyclone's whirl of debris (never a disc or a ring); the Thunderbird's quill crackles in flight.
// Lightning here is redrawn from a hashed seed that changes every few hundredths of a second, so it flickers.
#include <cmath>

#include "core/MathUtils.h"
#include "entities/Pet.h"
#include "gfx/Shapes.h"
#include "render/WorldRenderer.h"
#include "systems/CombatSystem.h"

namespace elymon {

using namespace elymon::math;

namespace {

constexpr Color kElec{255, 204, 82, 255};  // owner 2026-12-11: Thunder effects are gold
constexpr Color kWhite{255, 250, 228, 255};
constexpr Color kGold{255, 207, 58, 255};
constexpr Color kGoldHi{255, 241, 168, 255};
constexpr Color kStormBlue{226, 140, 28, 255};  // amber (was storm blue)
constexpr Color kWind{246, 234, 204, 255};

float Hash(float x, float y, int i) {
    const float h = std::sin(x * 12.9898f + y * 78.233f + static_cast<float>(i) * 37.719f) * 43758.5453f;
    return h - std::floor(h);
}

// A flickering jagged arc from a to b (recomputed from `seed`; change the seed to make it jump).
void Jag(Vector2 a, Vector2 b, float width, Color glow, Color core, float alpha, float seed, int segments = 7, float rough = 0.22f) {
    if (alpha <= 0.01f) return;
    const Vector2 d = Sub(b, a);
    const float len = Length(d);
    if (len < 2.0f) return;
    const Vector2 n{-d.y / len, d.x / len};
    Vector2 prev = a;
    for (int i = 1; i <= segments; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(segments);
        Vector2 p = Add(a, Scale(d, t));
        if (i < segments) p = Add(p, Scale(n, (Hash(seed, t, i) * 2.0f - 1.0f) * len * rough * std::sin(kPi * t) * 1.3f));
        DrawLineEx(prev, p, width * 2.6f, gfx::WithAlpha(glow, 0.3f * alpha));
        DrawLineEx(prev, p, width, gfx::WithAlpha(glow, alpha));
        DrawLineEx(prev, p, width * 0.42f, gfx::WithAlpha(core, alpha));
        prev = p;
    }
}

// The arc is "on" for part of each flicker window (lightning comes and goes).
float Flicker(float time, float rate, float seed, float duty) {
    const float w = time * rate + seed;
    const float phase = w - std::floor(w);
    const float on = Hash(std::floor(w), seed, 3) < duty ? 1.0f : 0.0f;
    return on * (phase < 0.6f ? 1.0f : (1.0f - phase) / 0.4f);
}

}  // namespace

void WorldRenderer::ThunderEyeGlow(Vector2 at, float size, float strength, float time, int tone) {
    const float shimmer = 0.88f + 0.12f * std::sin(time * 13.0f) * std::sin(time * 7.1f + 1.0f);  // a fierce flicker
    const Color rim = tone == 1 ? kGold : tone == 2 ? Color{150, 220, 255, 255} : Color{90, 200, 255, 255};
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, at, size * 2.6f * shimmer, 0.0f, gfx::WithAlpha(rim, 0.6f * strength));
    DrawVfxSprite(VfxSprite::SoftGlow, at, size * 1.0f, 0.0f, gfx::WithAlpha(tone == 1 ? kGoldHi : kWhite, 0.85f * strength));
    EndBlendMode();
}

void WorldRenderer::DrawThunderAura(const Pet& pet, Vector2 ground, float R, float time, float windup, float coil) {
    if (pet.IsKnockedOut()) return;
    const float surge = Clamp(0.55f + 0.6f * pet.attackAnim + 0.9f * pet.castAnim + 1.1f * windup + 0.5f * coil, 0.0f, 2.2f);
    const float facing = pet.facing;
    const std::string& id = pet.Data() != nullptr ? pet.Data()->id : std::string();
    const bool bird = id == "thunderbird";
    const bool raiju = id == "raiju";
    const Vector2 fwd = FromAngle(facing);
    const Vector2 side{-fwd.y, fwd.x};
    const float moving = Clamp(Length(pet.velocity) / 150.0f, 0.0f, 1.0f);
    const float seed = static_cast<float>(id.size()) * 1.7f;
    const float on = Clamp(surge, 0.0f, 1.3f);

    // 1. Storm light under and behind the body (soft, offset back; never a ring) and a darkened patch of ground.
    DrawVfxSprite(VfxSprite::SoftGlow, ground, R * 2.2f, 0.0f, gfx::WithAlpha(Color{30, 22, 10, 255}, 0.22f));
    BeginBlendMode(BLEND_ADDITIVE);
    const Vector2 core = Sub(ground, Scale(fwd, R * 0.25f));
    DrawVfxSprite(VfxSprite::SoftGlow, core, R * 2.3f * (0.92f + 0.08f * std::sin(time * 2.3f)), 0.0f,
                  gfx::WithAlpha(raiju ? Color{200, 150, 40, 255} : kStormBlue, 0.2f * surge));
    EndBlendMode();

    // 2. Little thunderclouds / wind wheeling round the body (Thunderbird clouds, Pegasus wind round the wings).
    if (!raiju) {
        const int n = 3;
        for (int i = 0; i < n; ++i) {
            const float a = time * (bird ? 0.9f : 1.3f) + kTau * static_cast<float>(i) / static_cast<float>(n) + seed;
            const float rad = R * (bird ? 1.25f : 1.15f) * (1.0f + 0.1f * windup);
            const Vector2 p{ground.x + std::cos(a) * rad, ground.y + std::sin(a) * rad * 0.45f - R * 0.35f};
            const float front = std::sin(a) > 0.0f ? 1.0f : 0.6f;
            if (bird) {
                DrawVfxSprite(VfxSprite::StormCloud, p, R * 0.42f, a * kRadToDeg * 0.2f, gfx::WithAlpha(WHITE, 0.55f * front));
                if (Flicker(time, 6.0f, seed + static_cast<float>(i) * 3.1f, 0.35f) > 0.0f) {  // a flash inside the cloud
                    BeginBlendMode(BLEND_ADDITIVE);
                    DrawVfxSprite(VfxSprite::SoftGlow, p, R * 0.5f, 0.0f, gfx::WithAlpha(kElec, 0.35f * Flicker(time, 6.0f, seed + static_cast<float>(i) * 3.1f, 0.35f)));
                    EndBlendMode();
                }
            } else {
                DrawVfxSprite(VfxSprite::IceWind, p, R * 0.34f, (a + kPi * 0.5f) * kRadToDeg, gfx::WithAlpha(kWind, 0.5f * front * std::min(1.0f, on)));
                DrawVfxSprite(VfxSprite::StormCloud, Add(p, Scale(side, R * 0.1f)), R * 0.26f, 0.0f, gfx::WithAlpha(WHITE, 0.35f * front));
            }
        }
    }

    // 3. Lightning that keeps crackling on the body (the arcs come and go).
    BeginBlendMode(BLEND_ADDITIVE);
    const float wr = R * (1.0f + 0.15f * windup);
    if (bird) {
        for (int s = -1; s <= 1; s += 2) {  // along each wing, root to tip, and down to the talons
            for (int k = 0; k < 2; ++k) {
                const float sd = seed + static_cast<float>(s * 7 + k * 13);
                const float f = Flicker(time, 9.0f + 3.0f * static_cast<float>(k), sd, 0.55f + 0.2f * on);
                const Vector2 root = Add(ground, Add(Scale(side, static_cast<float>(s) * wr * 0.45f), Scale(fwd, -R * 0.05f * static_cast<float>(k))));
                const Vector2 tip = Add(ground, Add(Scale(side, static_cast<float>(s) * wr * (1.45f + 0.35f * static_cast<float>(k))), Scale(fwd, -R * (0.25f + 0.3f * static_cast<float>(k)))));
                Jag(Sub(root, Vector2{0.0f, R * 0.3f}), Sub(tip, Vector2{0.0f, R * 0.3f}), R * 0.05f, kElec, kWhite, f * on,
                    std::floor(time * 18.0f) + sd, 8, 0.18f);
            }
        }
        const float ft = Flicker(time, 7.0f, seed + 40.0f, 0.45f);
        Jag(Add(ground, Scale(fwd, R * 0.25f)), Add(ground, Add(Scale(fwd, R * 0.4f), Vector2{0.0f, R * 0.35f})), R * 0.04f, kElec, kWhite, ft * on,
            std::floor(time * 20.0f) + seed, 5);
    } else if (raiju) {
        // Spine: tail to head, and down the four legs.
        const float fs = Flicker(time, 8.0f, seed, 0.6f + 0.2f * on);
        Jag(Sub(ground, Add(Scale(fwd, R * 0.85f), Vector2{0.0f, R * 0.25f})), Add(ground, Sub(Scale(fwd, R * 0.55f), Vector2{0.0f, R * 0.3f})),
            R * 0.05f, kGold, kGoldHi, fs * on, std::floor(time * 16.0f) + seed, 9, 0.14f);
        for (int leg = 0; leg < 4; ++leg) {
            const float fb = leg < 2 ? 0.45f : -0.45f;
            const float sg = leg % 2 == 0 ? -1.0f : 1.0f;
            const float f = Flicker(time, 10.0f, seed + static_cast<float>(leg) * 5.3f, 0.45f + 0.25f * on);
            const Vector2 hip = Add(ground, Add(Scale(fwd, R * fb), Scale(side, sg * R * 0.22f)));
            const Vector2 paw = Add(hip, Add(Scale(side, sg * R * 0.18f), Scale(fwd, R * 0.12f)));
            Jag(Sub(hip, Vector2{0.0f, R * 0.15f}), paw, R * 0.035f, leg % 2 ? kElec : kGold, leg % 2 ? kWhite : kGoldHi, f * on,
                std::floor(time * 22.0f) + static_cast<float>(leg), 5, 0.3f);
        }
        if (moving > 0.15f) {  // the band of lightning trailing behind it as it runs
            const float len = R * (1.2f + 1.6f * moving);
            for (int k = 0; k < 2; ++k) {
                const Vector2 a = Sub(ground, Add(Scale(fwd, R * 0.7f), Vector2{0.0f, R * 0.2f}));
                const Vector2 b = Add(Sub(a, Scale(fwd, len * (1.0f - 0.25f * static_cast<float>(k)))), Scale(side, (k ? 1.0f : -1.0f) * R * 0.25f));
                Jag(a, b, R * (0.07f - 0.02f * static_cast<float>(k)), k ? kElec : kGold, k ? kWhite : kGoldHi, moving * 0.9f,
                    std::floor(time * 24.0f) + static_cast<float>(k) * 9.0f, 9, 0.16f);
            }
            DrawVfxSprite(VfxSprite::SoftGlow, Sub(ground, Scale(fwd, R * 1.4f)), R * 1.4f, 0.0f, gfx::WithAlpha(kGold, 0.12f * moving));
        }
    } else {
        // Storm Pegasus: down the legs and through the mane.
        for (int leg = 0; leg < 4; ++leg) {
            const float fb = leg < 2 ? 0.42f : -0.38f;
            const float sg = leg % 2 == 0 ? -1.0f : 1.0f;
            const float f = Flicker(time, 8.0f, seed + static_cast<float>(leg) * 4.1f, 0.4f + 0.25f * on);
            const Vector2 knee = Add(ground, Add(Scale(fwd, R * fb), Scale(side, sg * R * 0.2f)));
            Jag(Sub(knee, Vector2{0.0f, R * 0.25f}), Add(knee, Vector2{0.0f, R * 0.15f}), R * 0.035f, kElec, kWhite, f * on,
                std::floor(time * 20.0f) + static_cast<float>(leg), 5, 0.3f);
        }
        const float fm = Flicker(time, 7.0f, seed + 20.0f, 0.5f + 0.2f * on);
        const Vector2 neck = Add(ground, Sub(Scale(fwd, R * 0.55f), Vector2{0.0f, R * 0.4f}));
        Jag(neck, Sub(neck, Add(Scale(fwd, R * 0.8f), Vector2{0.0f, R * 0.1f})), R * 0.045f, kElec, kWhite, fm * on, std::floor(time * 18.0f) + seed, 7);
        if (moving > 0.15f) DrawVfxSprite(VfxSprite::SoftGlow, Sub(ground, Scale(fwd, R * 1.3f)), R * 1.2f, 0.0f, gfx::WithAlpha(kElec, 0.1f * moving));
    }
    // 4. Glints of charge riding round the body, brighter while it surges.
    for (int i = 0; i < 5; ++i) {
        const float t = std::fmod(time * 0.9f + static_cast<float>(i) * 0.21f, 1.0f);
        const float a = static_cast<float>(i) * 2.39996f + time * 0.8f + seed;
        const Vector2 p{ground.x + std::cos(a) * R * 1.0f, ground.y + std::sin(a) * R * 0.5f - (0.3f + 0.6f * t) * R};
        DrawVfxSprite(VfxSprite::SoftGlow, p, R * (0.14f - 0.05f * t), 0.0f,
                      gfx::WithAlpha(raiju && i % 2 ? kGold : kElec, std::sin(kPi * t) * 0.6f * std::min(1.2f, surge)));
    }
    EndBlendMode();
}

void WorldRenderer::DrawRaijuFlash(const Pet& pet, float R, float time) {
    // Flashstep: the Raiju is a bolt of gold lightning streaking along its path, a burst of light at its head.
    const Vector2 fwd = FromAngle(pet.facing);
    const Vector2 head = Add(pet.position, Scale(fwd, R * 0.8f));
    const Vector2 tail = Sub(pet.position, Scale(fwd, R * 2.6f));
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, pet.position, R * 3.2f, 0.0f, gfx::WithAlpha(kGold, 0.45f));
    Jag(tail, head, R * 0.22f, kGold, kGoldHi, 1.0f, std::floor(time * 40.0f), 9, 0.14f);
    Jag(Add(tail, Scale({-fwd.y, fwd.x}, R * 0.3f)), head, R * 0.08f, kElec, kWhite, 0.9f, std::floor(time * 40.0f) + 5.0f, 8, 0.22f);
    DrawVfxSprite(VfxSprite::SoftGlow, head, R * 1.2f, 0.0f, gfx::WithAlpha(kGoldHi, 0.9f));
    EndBlendMode();
    DrawVfxSprite(VfxSprite::ThunderBurst, head, R * 0.7f, time * 900.0f, gfx::WithAlpha(WHITE, 0.85f));
}

void WorldRenderer::DrawRaijuBolt(const Pet& pet, float bodyRadius, float time) {
    // Galloping over water with a rider: the Raiju becomes a thunder beast of golden lightning. Its outline,
    // spine, legs (still galloping), ears and tail are all jagged bolts redrawn 30 times a second, a glow
    // underneath, burning white eyes.
    const float R = bodyRadius * 1.5f;  // the storm form is bigger than the cat, so it shows round the rider
    const Vector2 fwd = FromAngle(pet.facing);
    const Vector2 side{-fwd.y, fwd.x};
    auto P = [&](float x, float y) { return Add(pet.position, Add(Scale(fwd, x * R), Scale(side, y * R))); };
    const float seed = std::floor(time * 30.0f);
    const float g = time * 16.0f;  // gallop
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, pet.position, R * 2.6f, 0.0f, gfx::WithAlpha(kGold, 0.2f));
    EndBlendMode();  // the bolts in normal blend: they stay gold instead of burning white over the sea
    // body outline: two flanks from the rump to the shoulders, the head round the front
    for (int s = -1; s <= 1; s += 2) {
        const float y = static_cast<float>(s);
        Jag(P(-0.85f, 0.12f * y), P(-0.35f, 0.42f * y), R * 0.045f, kGold, kWhite, 1.0f, seed + 1.0f * y, 4, 0.12f);
        Jag(P(-0.35f, 0.42f * y), P(0.35f, 0.38f * y), R * 0.045f, kGold, kWhite, 1.0f, seed + 2.0f * y, 5, 0.12f);
        Jag(P(0.35f, 0.38f * y), P(0.72f, 0.2f * y), R * 0.045f, kGold, kWhite, 1.0f, seed + 3.0f * y, 4, 0.12f);
        Jag(P(0.72f, 0.2f * y), P(1.15f, 0.12f * y), R * 0.04f, kGold, kWhite, 1.0f, seed + 4.0f * y, 4, 0.15f);
        Jag(P(0.82f, 0.18f * y), P(0.7f, 0.5f * y), R * 0.035f, kGold, kWhite, 0.95f, seed + 5.0f * y, 3, 0.15f);  // ear
        // legs reaching and pushing (front pair and back pair out of step)
        const float fl = std::sin(g + (s > 0 ? 0.0f : 0.6f));
        const float bl = std::sin(g + kPi + (s > 0 ? 0.0f : 0.6f));
        Jag(P(0.45f, 0.32f * y), P(0.55f + 0.42f * fl, 0.62f * y), R * 0.04f, kGold, kWhite, 0.95f, seed + 6.0f * y, 4, 0.15f);
        Jag(P(-0.55f, 0.32f * y), P(-0.6f + 0.42f * bl, 0.62f * y), R * 0.04f, kGold, kWhite, 0.95f, seed + 7.0f * y, 4, 0.15f);
        DrawVfxSprite(VfxSprite::SoftGlow, P(1.0f, 0.1f * y), R * 0.16f, 0.0f, gfx::WithAlpha(kWhite, 0.95f));  // eye
    }
    Jag(P(1.15f, -0.12f), P(1.15f, 0.12f), R * 0.04f, kGold, kWhite, 1.0f, seed + 8.0f, 3, 0.15f);  // muzzle
    Jag(P(-0.85f, 0.0f), P(1.05f, 0.0f), R * 0.06f, kGold, kWhite, 1.0f, seed + 9.0f, 9, 0.12f);   // spine, the core
    // the tail streams behind like a bolt
    Jag(P(-0.85f, 0.0f), P(-2.1f, 0.35f * std::sin(time * 7.0f)), R * 0.045f, kGold, kWhite, 1.0f, seed + 10.0f, 7, 0.22f);
    if (Flicker(time, 9.0f, pet.position.x * 0.01f, 0.6f) > 0.0f)  // a stray arc off the body now and then
        Jag(P(Hash(seed, 1.0f, 2) * 1.4f - 0.6f, 0.4f), P(Hash(seed, 2.0f, 3) * 1.4f - 0.9f, 0.95f), R * 0.025f, kElec, kWhite, 0.8f, seed + 11.0f, 4, 0.35f);
}

void WorldRenderer::DrawThunderZone(const GroundZone& z, float fade, float time) {
    // small / style 3: charged ground (trails): scorched, crackling. style 1: the cyclone's base, debris whirling
    // round. A storm of strikes (Lightning Barrage, Wrath of the Storm): ground darkened under the clouds, wet
    // with rain (glints, rain splashes). Never a flat disc: soft shadow, scattered marks, moving bits.
    if (z.small || z.style == 3) {
        const float a = Hash(z.position.x, z.position.y, 1) * 360.0f;
        DrawVfxSprite(VfxSprite::LightningScorch, z.position, z.radius * 1.1f, a, gfx::WithAlpha(WHITE, 0.28f * fade));
        BeginBlendMode(BLEND_ADDITIVE);
        const float f = Flicker(time, 6.0f, z.position.x * 0.01f, 0.5f);
        DrawVfxSprite(VfxSprite::SoftGlow, z.position, z.radius * 1.4f, 0.0f, gfx::WithAlpha(kGold, (0.08f + 0.18f * f) * fade));
        EndBlendMode();
        return;
    }
    if (z.style == 1) {
        DrawVfxSprite(VfxSprite::SoftGlow, z.position, z.radius * 1.5f, 0.0f, gfx::WithAlpha(Color{30, 22, 10, 255}, 0.35f * fade));
        // debris and dust dragged round and in (a spiral of bits, never a ring)
        const int bits = 16;
        for (int i = 0; i < bits; ++i) {
            const float t = std::fmod(time * 0.45f + Hash(z.position.x, z.position.y, i), 1.0f);
            const float r = z.radius * (1.05f - 0.85f * t);
            const float a = Hash(z.position.y, z.position.x, i) * kTau + time * (2.0f + 3.0f * t);
            const Vector2 p{z.position.x + std::cos(a) * r, z.position.y + std::sin(a) * r * 0.55f};
            const VfxSprite s = i % 4 == 0 ? VfxSprite::Leaf : (i % 4 == 1 ? VfxSprite::Debris : VfxSprite::Dust);
            DrawVfxSprite(s, p, (i % 4 == 2 ? 14.0f : 7.0f) * (1.0f - 0.4f * t), a * kRadToDeg * 2.0f,
                          gfx::WithAlpha(i % 4 == 2 ? Color{180, 176, 190, 255} : WHITE, std::sin(kPi * t) * 0.85f * fade));
        }
        for (int i = 0; i < 4; ++i) {  // wind streaks circling low
            const float a = time * 3.0f + kTau * static_cast<float>(i) / 4.0f;
            const Vector2 p{z.position.x + std::cos(a) * z.radius * 0.8f, z.position.y + std::sin(a) * z.radius * 0.42f};
            DrawVfxSprite(VfxSprite::IceWind, p, z.radius * 0.3f, (a + kPi * 0.5f) * kRadToDeg, gfx::WithAlpha(kWind, 0.45f * fade));
        }
        return;
    }
    // Storm ground: soft dark shadow, rain splashes popping, wet glints, a scorch here and there from old strikes.
    DrawVfxSprite(VfxSprite::SoftGlow, z.position, z.radius * 1.4f, 0.0f, gfx::WithAlpha(Color{30, 22, 10, 255}, (z.style == 2 ? 0.4f : 0.3f) * fade));
    const int splashes = 8 + static_cast<int>(z.radius / 40.0f);
    for (int i = 0; i < splashes; ++i) {
        const float t = std::fmod(time * 2.2f + Hash(z.position.x, z.position.y, i), 1.0f);
        const float cyc = std::floor(time * 2.2f + Hash(z.position.x, z.position.y, i));
        const float a = Hash(cyc, static_cast<float>(i), 7) * kTau;
        const Vector2 p = Add(z.position, Scale(FromAngle(a), z.radius * std::sqrt(Hash(static_cast<float>(i), cyc, 9))));
        DrawVfxSprite(VfxSprite::WaterRipple, p, 6.0f + 10.0f * t, 0.0f, gfx::WithAlpha(Color{236, 220, 180, 255}, (1.0f - t) * 0.5f * fade));
    }
    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < 5; ++i) {
        const float phase = std::fmod(time * 0.7f + Hash(z.position.x, z.position.y, 100 + i), 1.0f);
        const float a = Hash(z.position.x, z.position.y, 110 + i) * kTau;
        const Vector2 p = Add(z.position, Scale(FromAngle(a), z.radius * 0.8f * Hash(z.position.y, z.position.x, 110 + i)));
        DrawVfxSprite(VfxSprite::SoftGlow, p, 20.0f * (0.6f + 0.8f * phase), 0.0f, gfx::WithAlpha(kElec, std::sin(kPi * phase) * 0.35f * fade));
    }
    EndBlendMode();
}

void WorldRenderer::DrawThunderProjectile(const Projectile& p, float time) {
    // The Thunderbird's quill: a storm feather with lightning crawling over it, a crackling streak behind.
    const float r = p.radius;
    const float angle = std::atan2(p.velocity.y, p.velocity.x);
    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < p.trailCount; ++i) {
        const float t = static_cast<float>(i + 1) / static_cast<float>(p.trail.size());
        DrawVfxSprite(VfxSprite::SoftGlow, p.trail[static_cast<std::size_t>(i)], r * 2.0f * (1.0f - 0.7f * t), 0.0f,
                      gfx::WithAlpha(gfx::Mix(kElec, kStormBlue, t), 0.4f * (1.0f - t)));
    }
    if (p.trailCount > 2) {
        const Vector2 back = p.trail[static_cast<std::size_t>(p.trailCount - 1)];
        Jag(back, p.position, r * 0.16f, kElec, kWhite, 0.85f, std::floor(time * 30.0f) + p.spin, 7, 0.2f);
    }
    DrawVfxSprite(VfxSprite::SoftGlow, p.position, r * 3.0f * (1.0f + 0.08f * std::sin(time * 25.0f)), 0.0f, gfx::WithAlpha(kElec, 0.45f));
    EndBlendMode();
    DrawVfxSprite(VfxSprite::ThunderQuill, p.position, r * 2.6f, angle * kRadToDeg, WHITE);
}

}  // namespace elymon
