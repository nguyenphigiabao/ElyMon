// Mythical Pets, TIDAL batch (2026-12-10, docs/MYTHICAL_PETS_DESIGN.md): drawing that lives with the pet or
// the ground rather than in particles. The aura is a stormy sea held round the body (churning water under it,
// streams of water coiling round it, droplets and bubbles riding the streams, light on the crests) and swells
// while the pet attacks, casts or charges; the eyes glow (abyssal blue, Kraken amber, Hippocampus turquoise);
// Tidal zones are wet churned ground and whirlpools (never a disc or a ring); projectiles are water objects.
#include <cmath>

#include "core/MathUtils.h"
#include "entities/Pet.h"
#include "gfx/Shapes.h"
#include "render/WorldRenderer.h"
#include "systems/CombatSystem.h"

namespace elymon {

using namespace elymon::math;

namespace {

constexpr Color kFoam{232, 255, 255, 255};
constexpr Color kSpray{170, 230, 255, 255};
constexpr Color kAqua{80, 190, 240, 255};
constexpr Color kSea{40, 120, 200, 255};
constexpr Color kDeep{20, 60, 130, 255};
constexpr Color kAbyss{46, 140, 255, 255};
constexpr Color kTurq{79, 230, 214, 255};
constexpr Color kAmber{255, 179, 71, 255};

float Hash(float x, float y, int i) {
    const float h = std::sin(x * 12.9898f + y * 78.233f + static_cast<float>(i) * 37.719f) * 43758.5453f;
    return h - std::floor(h);
}

}  // namespace

void WorldRenderer::TidalEyeGlow(Vector2 at, float size, float strength, float time, int tone) {
    const float shimmer = 0.9f + 0.1f * std::sin(time * 5.0f) * std::sin(time * 3.1f + 1.0f);
    const Color rim = tone == 1 ? kAmber : tone == 2 ? kTurq : kAbyss;
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, at, size * 2.4f * shimmer, 0.0f, gfx::WithAlpha(rim, 0.55f * strength));
    DrawVfxSprite(VfxSprite::SoftGlow, at, size * 1.0f, 0.0f, gfx::WithAlpha(tone == 1 ? Color{255, 236, 190, 255} : kFoam, 0.8f * strength));
    EndBlendMode();
}

void WorldRenderer::DrawTidalAura(const Pet& pet, Vector2 ground, float R, float time, float windup, float coil) {
    if (pet.IsKnockedOut()) return;
    const float surge = Clamp(0.55f + 0.6f * pet.attackAnim + 0.9f * pet.castAnim + 1.1f * windup + 0.5f * coil, 0.0f, 2.2f);
    const float facing = pet.facing;
    const std::string& id = pet.Data() != nullptr ? pet.Data()->id : std::string();
    const bool kraken = id == "kraken";
    const bool horse = id == "hippocampus";
    const Color water = horse ? kTurq : kAqua;
    const Color deep = horse ? Color{20, 110, 120, 255} : kraken ? Color{40, 40, 110, 255} : kDeep;
    const float seed = static_cast<float>(id.size());
    const float moving = Clamp(Length(pet.velocity) / 150.0f, 0.0f, 1.0f);

    // 1. Churning water under the body: uneven wet patches turning slowly against each other, breathing.
    for (int i = 0; i < 3; ++i) {
        const float a = time * (0.12f + 0.05f * static_cast<float>(i)) * (i % 2 == 0 ? 1.0f : -1.0f) + static_cast<float>(i) * 2.1f + seed;
        const float breathe = 0.6f + 0.25f * std::sin(time * 1.6f + static_cast<float>(i) * 1.7f);
        const Vector2 at = Add(ground, Scale(FromAngle(a * 1.3f), R * 0.32f));
        DrawVfxSprite(VfxSprite::WetGround, at, R * (0.8f + 0.18f * static_cast<float>(i)), a * kRadToDeg,
                      gfx::WithAlpha(WHITE, Clamp(breathe * 0.45f * surge, 0.0f, 0.75f)));
    }
    if (surge > 1.0f) {  // a whirl opens under it while it casts and charges
        DrawVfxSprite(VfxSprite::Whirlpool, ground, R * (1.0f + 0.25f * windup), -time * 140.0f,
                      gfx::WithAlpha(WHITE, Clamp((surge - 1.0f) * 0.45f, 0.0f, 0.6f)));
    }
    BeginBlendMode(BLEND_ADDITIVE);
    // 2. Deep light offset to the back, soft (never a ring).
    const Vector2 core = Sub(ground, Scale(FromAngle(facing), R * 0.25f));
    DrawVfxSprite(VfxSprite::SoftGlow, core, R * 2.4f * (0.92f + 0.08f * std::sin(time * 1.9f)), 0.0f, gfx::WithAlpha(deep, 0.2f * surge));
    EndBlendMode();

    // 3. Streams of water coiling round the body: a few arcs of droplets on a tilted helix, each stream a chain
    //    of drops sliding along it (so it reads as flowing water, not a circle of dots).
    const int streams = kraken ? 2 : 3;
    for (int s = 0; s < streams; ++s) {
        const float dir = s % 2 == 0 ? 1.0f : -1.0f;
        const float tilt = 0.45f + 0.12f * static_cast<float>(s);
        const float rad = R * (0.95f + 0.16f * static_cast<float>(s)) * (1.0f + 0.12f * windup);
        const float head = time * (1.5f + 0.35f * static_cast<float>(s) + 0.8f * moving) * dir + static_cast<float>(s) * 2.3f + seed;
        const int drops = 9;
        for (int k = 0; k < drops; ++k) {
            const float lag = static_cast<float>(k) * 0.16f;
            const float a = head - dir * lag;
            const float lift = R * (0.35f + 0.25f * std::sin(a * 0.5f + static_cast<float>(s)));
            const Vector2 p{ground.x + std::cos(a) * rad, ground.y + std::sin(a) * rad * tilt - lift};
            const float fadeK = 1.0f - static_cast<float>(k) / static_cast<float>(drops);
            const float size = R * (0.11f * fadeK + 0.035f) * (0.85f + 0.3f * std::min(1.0f, surge));
            const float front = std::sin(a) > 0.0f ? 1.0f : 0.7f;  // the back half of the loop is dimmer (behind the body)
            DrawVfxSprite(VfxSprite::Droplet, p, size, (a + kPi * 0.5f * dir) * kRadToDeg,
                          gfx::WithAlpha(k == 0 ? kFoam : water, (0.35f + 0.55f * fadeK) * front * std::min(1.0f, surge)));
        }
    }
    // 4. Bubbles rising out of the churn and popping (the Kraken most of all) and droplets flicking off.
    const int bubbles = kraken ? 7 : 4;
    for (int i = 0; i < bubbles; ++i) {
        const float t = std::fmod(time * 0.55f + static_cast<float>(i) / static_cast<float>(bubbles), 1.0f);
        const float a = static_cast<float>(i) * 2.39996f + seed;
        const Vector2 p{ground.x + std::cos(a) * R * 0.8f, ground.y + std::sin(a) * R * 0.4f - t * R * 0.9f};
        const VfxSprite sprite = t > 0.85f ? VfxSprite::BubblePop : (i % 2 ? VfxSprite::Bubble1 : VfxSprite::Bubble2);
        DrawVfxSprite(sprite, p, R * (0.07f + 0.04f * t), 0.0f, gfx::WithAlpha(Color{200, 240, 255, 255}, std::sin(kPi * t) * 0.75f));
    }
    if (kraken) {  // small tentacles of water curling up out of the churn round the Kraken
        for (int i = 0; i < 3; ++i) {
            const float t = std::fmod(time * 0.32f + static_cast<float>(i) / 3.0f, 1.0f);
            const float a = facing + kPi + (static_cast<float>(i) - 1.0f) * 1.2f + 0.3f * std::sin(time * 0.7f + static_cast<float>(i));
            const Vector2 p = Add(ground, Scale(FromAngle(a), R * 1.05f));
            DrawVfxSprite(VfxSprite::Tentacle, p, R * 0.32f * std::sin(kPi * t), std::sin(time * 2.0f + static_cast<float>(i)) * 25.0f,
                          gfx::WithAlpha(Color{150, 200, 255, 255}, std::sin(kPi * t) * 0.55f));
        }
    }
    // 5. Light catching the crests of the water (glints on the stream heads), brighter while it surges.
    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < 5; ++i) {
        const float t = std::fmod(time * 0.8f + static_cast<float>(i) * 0.21f, 1.0f);
        const float a = static_cast<float>(i) * 2.39996f + time * 0.6f + seed;
        const Vector2 p{ground.x + std::cos(a) * R * 1.0f, ground.y + std::sin(a) * R * 0.5f - (0.3f + 0.6f * t) * R};
        DrawVfxSprite(VfxSprite::SoftGlow, p, R * (0.16f - 0.06f * t), 0.0f,
                      gfx::WithAlpha(i % 2 ? kFoam : water, std::sin(kPi * t) * 0.6f * std::min(1.2f, surge)));
    }
    if (!kraken) {  // abyssal light along the spine (Leviathan) / the turquoise wake behind the tail (Hippocampus)
        const Vector2 back = Sub(ground, Scale(FromAngle(facing), R * (horse ? 1.6f : 1.2f)));
        DrawVfxSprite(VfxSprite::SoftGlow, back, R * (0.9f + 0.4f * moving), 0.0f, gfx::WithAlpha(horse ? kTurq : kAbyss, 0.12f * surge));
    }
    EndBlendMode();
}

void WorldRenderer::DrawTidalZone(const GroundZone& z, float fade, float time) {
    // style 1 Maelstrom / 2 Tidal Prison: a whirlpool turning on churned wet ground; 3 Crushing Tentacles and
    // the trails: wet churned ground; 4 the flood left by Wrath of the Deep; a storm zone (Kraken's Wrath):
    // the sea boiling up through the ground. Never a flat disc: uneven wet patches, foam, glints.
    const bool whirl = z.style == 1 || z.style == 2;
    const int patches = z.small ? 1 : 4 + static_cast<int>(z.radius / 60.0f);
    for (int i = 0; i < patches; ++i) {
        const float a = Hash(z.position.x, z.position.y, i) * kTau;
        const float d = z.small ? 0.0f : z.radius * (0.1f + 0.8f * std::sqrt(Hash(z.position.x, z.position.y, i + 17)));
        const Vector2 at = Add(z.position, Scale(FromAngle(a), d));
        const float size = z.small ? z.radius * 1.2f : z.radius * (0.24f + 0.24f * Hash(z.position.y, z.position.x, i));
        const float drift = whirl ? time * 0.4f : 0.0f;  // the wet patches are dragged round by the whirl
        DrawVfxSprite(VfxSprite::WetGround, whirl ? Add(z.position, Scale(FromAngle(a + drift), d)) : at, size, (a + drift) * kRadToDeg,
                      gfx::WithAlpha(WHITE, 0.85f * fade));
    }
    if (whirl && z.strikes > 0) {
        // Kraken's Wrath (owner 2026-12-11: the whirlpool was too small): a giant maelstrom pit opens across the
        // whole zone (growing out over 0.6 s), a second layer of it turning faster inside, the small whirlpool
        // racing at the eye.
        const float u = std::clamp((z.duration - z.remaining) / 0.6f, 0.0f, 1.0f);
        const float grow = 0.35f + 0.65f * (1.0f - (1.0f - u) * (1.0f - u));
        DrawVfxSprite(VfxSprite::KrakenMaelstrom, z.position, z.radius * 2.1f * grow, -time * 55.0f, gfx::WithAlpha(WHITE, 0.92f * fade));
        DrawVfxSprite(VfxSprite::KrakenMaelstrom, z.position, z.radius * 1.3f * grow, -time * 95.0f + 70.0f, gfx::WithAlpha(WHITE, 0.35f * fade));
        DrawVfxSprite(VfxSprite::Whirlpool, z.position, z.radius * 0.6f * grow, -time * 210.0f, gfx::WithAlpha(WHITE, 0.75f * fade));
    } else if (whirl) {
        const float spin = z.style == 1 ? 160.0f : 110.0f;
        DrawVfxSprite(VfxSprite::Whirlpool, z.position, z.radius * 1.0f, -time * spin, gfx::WithAlpha(WHITE, 0.85f * fade));
        DrawVfxSprite(VfxSprite::Whirlpool, z.position, z.radius * 0.6f, -time * spin * 1.6f + 40.0f, gfx::WithAlpha(WHITE, 0.6f * fade));
    } else if (z.style == 4 || z.strikes > 0) {
        const int waves = 4;  // swell crests rolling over the flooded ground (separate crests, uneven distances)
        for (int i = 0; i < waves; ++i) {
            const float t = std::fmod(time * 0.35f + static_cast<float>(i) / static_cast<float>(waves), 1.0f);
            const float a = Hash(z.position.x, z.position.y, 60 + i) * kTau;
            const Vector2 at = Add(z.position, Scale(FromAngle(a), z.radius * (0.2f + 0.6f * t)));
            DrawVfxSprite(VfxSprite::WaterWave, at, z.radius * 0.22f, (a + kPi * 0.5f) * kRadToDeg, gfx::WithAlpha(WHITE, std::sin(kPi * t) * 0.55f * fade));
        }
    }
    if (!z.small) {  // foam caught on the ground
        const int foam = 6;
        for (int i = 0; i < foam; ++i) {
            const float t = std::fmod(time * 0.5f + Hash(z.position.x, z.position.y, 80 + i), 1.0f);
            const float a = Hash(z.position.x, z.position.y, 90 + i) * kTau + (whirl ? time * 0.8f : 0.0f);
            const Vector2 at = Add(z.position, Scale(FromAngle(a), z.radius * (0.25f + 0.6f * Hash(z.position.y, z.position.x, 90 + i))));
            DrawVfxSprite(VfxSprite::Bubble1, at, 9.0f + 6.0f * t, 0.0f, gfx::WithAlpha(kSpray, std::sin(kPi * t) * 0.7f * fade));
        }
    }
    BeginBlendMode(BLEND_ADDITIVE);
    const int glints = z.small ? 1 : 5;
    for (int i = 0; i < glints; ++i) {
        const float phase = std::fmod(time * 0.8f + Hash(z.position.x, z.position.y, 100 + i), 1.0f);
        const float a = Hash(z.position.x, z.position.y, 110 + i) * kTau + (whirl ? time * 1.2f : 0.0f);
        const Vector2 at = z.small ? z.position : Add(z.position, Scale(FromAngle(a), z.radius * 0.7f * Hash(z.position.y, z.position.x, 110 + i)));
        DrawVfxSprite(VfxSprite::SoftGlow, at, (z.small ? z.radius : 22.0f) * (0.6f + 0.8f * phase), 0.0f,
                      gfx::WithAlpha(kFoam, std::sin(kPi * phase) * 0.5f * fade));
    }
    DrawVfxSprite(VfxSprite::SoftGlow, z.position, z.radius * (z.small ? 2.0f : 1.6f), 0.0f,
                  gfx::WithAlpha(z.style == 2 ? Color{90, 70, 170, 255} : kSea, (z.small ? 0.2f : 0.12f) * fade));
    EndBlendMode();
}

void WorldRenderer::DrawTidalProjectile(const Projectile& p, float time) {
    const float r = p.radius;
    const float angle = std::atan2(p.velocity.y, p.velocity.x);
    const bool spear = p.look == ProjectileLook::TideSpear;
    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < p.trailCount; ++i) {  // a streak of sea water along the recent path
        const float t = static_cast<float>(i + 1) / static_cast<float>(p.trail.size());
        const Color c = gfx::Mix(spear ? kFoam : kAbyss, spear ? kTurq : kDeep, t);
        DrawVfxSprite(VfxSprite::SoftGlow, p.trail[static_cast<std::size_t>(i)], r * (spear ? 2.0f : 2.8f) * (1.0f - 0.7f * t), 0.0f,
                      gfx::WithAlpha(c, 0.45f * (1.0f - t)));
    }
    DrawVfxSprite(VfxSprite::SoftGlow, p.position, r * (spear ? 3.0f : 3.8f) * (1.0f + 0.06f * std::sin(time * 15.0f)), 0.0f,
                  gfx::WithAlpha(spear ? kTurq : kAbyss, 0.5f));
    EndBlendMode();
    if (spear) {
        DrawVfxSprite(VfxSprite::TideSpear, p.position, r * 2.4f, angle * kRadToDeg, WHITE);
    } else {
        // The Kraken's abyssal ink: a ball of dark sea water churning round a deep-blue light.
        DrawVfxSprite(VfxSprite::WaterOrb, p.position, r * 1.7f, time * 200.0f + p.spin * 40.0f, Color{120, 110, 200, 255});
        DrawVfxSprite(VfxSprite::Bubble2, Add(p.position, Scale(FromAngle(time * 9.0f), r * 0.6f)), r * 0.45f, 0.0f, gfx::WithAlpha(kSpray, 0.8f));
        BeginBlendMode(BLEND_ADDITIVE);
        DrawVfxSprite(VfxSprite::SoftGlow, p.position, r * 1.1f, 0.0f, gfx::WithAlpha(kAbyss, 0.8f));
        EndBlendMode();
    }
}

}  // namespace elymon
