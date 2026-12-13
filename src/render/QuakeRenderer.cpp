// Mythical Pets, QUAKE batch (2026-12-11, docs/MYTHICAL_PETS_DESIGN.md §16): drawing that lives with the pet or
// the ground rather than in particles. The aura is the weight of a mountain: rocks (and, on the World Turtle,
// mineral crystals) circling the body, small glowing cracks opening under the feet, dust lifting off the body, a
// heavy shadow. It swells while the pet attacks, casts or charges (the rocks rise, the cracks glow). Quake zones
// are broken ground: cracks, rubble, plates of strata left standing, walls of stone round the World Turtle, a
// whirl of dust round the Gargoyle (never a disc or a ring).
#include <algorithm>
#include <array>
#include <cmath>

#include "core/MathUtils.h"
#include "entities/Pet.h"
#include "gfx/Shapes.h"
#include "render/WorldRenderer.h"
#include "systems/CombatSystem.h"

namespace elymon {

using namespace elymon::math;

namespace {

constexpr Color kGlow{255, 172, 62, 255};
constexpr Color kGlowHi{255, 228, 156, 255};
constexpr Color kShadow{34, 24, 16, 255};
constexpr Color kDust{204, 180, 146, 255};

float Hash(float x, float y, int i) {
    const float h = std::sin(x * 12.9898f + y * 78.233f + static_cast<float>(i) * 37.719f) * 43758.5453f;
    return h - std::floor(h);
}

}  // namespace

void WorldRenderer::QuakeEyeGlow(Vector2 at, float size, float strength, float time, int tone) {
    const float pulse = 0.9f + 0.1f * std::sin(time * 4.0f);  // a slow molten pulse, not a flicker
    const Color rim = tone == 1 ? Color{255, 190, 80, 255} : tone == 2 ? Color{255, 136, 40, 255} : Color{255, 196, 70, 255};
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, at, size * 2.5f * pulse, 0.0f, gfx::WithAlpha(rim, 0.6f * strength));
    DrawVfxSprite(VfxSprite::SoftGlow, at, size * 1.0f, 0.0f, gfx::WithAlpha(kGlowHi, 0.85f * strength));
    EndBlendMode();
}

void WorldRenderer::DrawQuakeAura(const Pet& pet, Vector2 ground, float R, float time, float windup, float coil) {
    if (pet.IsKnockedOut()) return;
    const float surge = Clamp(0.5f + 0.6f * pet.attackAnim + 0.9f * pet.castAnim + 1.1f * windup + 0.5f * coil, 0.0f, 2.2f);
    const std::string& id = pet.Data() != nullptr ? pet.Data()->id : std::string();
    const bool turtle = id == "world_turtle";
    const bool gargoyle = id == "gargoyle";
    const Vector2 fwd = FromAngle(pet.facing);
    const float seed = static_cast<float>(id.size()) * 2.3f;

    // 1. A heavy shadow and a faint seismic glow under the body (soft, offset back; never a ring).
    DrawVfxSprite(VfxSprite::SoftGlow, ground, R * 2.4f, 0.0f, gfx::WithAlpha(kShadow, 0.3f));
    // 2. Small cracks under the feet that glow while it fights (fixed to the pet, they breathe with the surge).
    for (int i = 0; i < 3; ++i) {
        const float a = pet.facing + kPi * 0.5f + kTau * static_cast<float>(i) / 3.0f + Hash(seed, 1.0f, i) * 0.6f;
        const Vector2 p = Add(ground, Scale(FromAngle(a), R * (0.75f + 0.2f * Hash(seed, 2.0f, i))));
        DrawVfxSprite(VfxSprite::SeismicCrack, p, R * 0.4f, a * kRadToDeg, gfx::WithAlpha(WHITE, 0.4f + 0.2f * std::min(1.0f, surge)));
    }
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, Sub(ground, Scale(fwd, R * 0.2f)), R * 2.0f * (0.94f + 0.06f * std::sin(time * 1.7f)), 0.0f,
                  gfx::WithAlpha(kGlow, 0.12f * surge));
    EndBlendMode();

    // 3. Rocks (and crystals on the World Turtle) circling the body, rising and tumbling; they lift higher in a fight.
    const int n = turtle ? 6 : gargoyle ? 4 : 5;
    const float lift = R * (0.35f + 0.25f * std::min(1.0f, surge) + 0.3f * windup);
    for (int i = 0; i < n; ++i) {
        const float fi = static_cast<float>(i);
        const float a = time * (gargoyle ? 0.8f : 0.55f) * (i % 2 ? 1.0f : 0.85f) + kTau * fi / static_cast<float>(n) + seed;
        const float rad = R * (1.2f + 0.15f * Hash(seed, fi, 4)) * (1.0f + 0.12f * windup);
        const float bob = std::sin(time * 1.6f + fi * 1.3f) * R * 0.08f;
        const Vector2 p{ground.x + std::cos(a) * rad, ground.y + std::sin(a) * rad * 0.5f - lift - bob};
        const float front = std::sin(a) > 0.0f ? 1.0f : 0.7f;
        const bool crystal = turtle && i % 2 == 1;
        const float size = R * (crystal ? 0.22f : 0.18f + 0.12f * Hash(seed, fi, 5));
        // its shadow on the ground
        DrawVfxSprite(VfxSprite::SoftGlow, Vector2{p.x, ground.y + std::sin(a) * rad * 0.5f}, size * 1.3f, 0.0f, gfx::WithAlpha(kShadow, 0.25f));
        DrawVfxSprite(crystal ? VfxSprite::QuakeCrystal : VfxSprite::QuakeBoulder, p, size, (time * (0.6f + 0.4f * Hash(seed, fi, 6)) + fi) * 40.0f,
                      gfx::WithAlpha(WHITE, front));
        if (crystal) {
            BeginBlendMode(BLEND_ADDITIVE);
            DrawVfxSprite(VfxSprite::SoftGlow, p, size * 1.6f, 0.0f, gfx::WithAlpha(Color{120, 230, 214, 255}, 0.3f * front));
            EndBlendMode();
        }
    }

    // 4. Dust lifting off the body / grit off the Gargoyle's wings (puffs that rise and thin out).
    for (int i = 0; i < 4; ++i) {
        const float t = std::fmod(time * 0.5f + Hash(seed, static_cast<float>(i), 8), 1.0f);
        const float a = Hash(seed, std::floor(time * 0.5f + Hash(seed, static_cast<float>(i), 8)), i) * kTau;
        const Vector2 p = Add(ground, Vector2{std::cos(a) * R * 0.9f, std::sin(a) * R * 0.45f - t * R * 0.8f});
        DrawVfxSprite(VfxSprite::DustCloud, p, R * (0.3f + 0.4f * t), a * kRadToDeg, gfx::WithAlpha(kDust, std::sin(kPi * t) * 0.35f));
    }
}

void WorldRenderer::DrawQuakeZone(const GroundZone& z, float fade, float time) {
    if (fade <= 0.0f) return;
    const Vector2 c = z.position;
    const float R = z.radius;
    const float hx = c.x, hy = c.y;
    switch (z.style) {
        case quake_zone::kFortress: {
            // Stone Fortress: slabs of rock grown out of the armour stand round the Behemoth and grind slowly round.
            const int n = 7;
            for (int i = 0; i < n; ++i) {
                const float a = time * 0.6f + kTau * static_cast<float>(i) / static_cast<float>(n);
                const float rad = R * 0.62f;
                const Vector2 p{hx + std::cos(a) * rad, hy + std::sin(a) * rad * 0.55f};
                const float rise = std::min(1.0f, z.age / 0.25f);
                DrawVfxSprite(VfxSprite::SoftGlow, p, R * 0.3f, 0.0f, gfx::WithAlpha(kShadow, 0.3f * fade));
                DrawVfxSprite(VfxSprite::StrataPlate, p, R * 0.42f * rise, std::sin(a) * 18.0f, gfx::WithAlpha(WHITE, fade), {0.5f, 0.9f});
            }
            BeginBlendMode(BLEND_ADDITIVE);
            DrawVfxSprite(VfxSprite::SoftGlow, c, R * 1.4f, 0.0f, gfx::WithAlpha(kGlow, 0.12f * fade));
            EndBlendMode();
            return;
        }
        case quake_zone::kShell: {
            // Fortress Shell: the stored force glows through the shell; crystals circle close; the ground cracks.
            const float pulse = 0.85f + 0.15f * std::sin(time * 6.0f);
            for (int i = 0; i < 5; ++i) {
                const float a = Hash(hx, hy, i) * kTau;
                DrawVfxSprite(VfxSprite::SeismicCrack, Add(c, Scale(FromAngle(a), R * 0.45f)), R * 0.5f, a * kRadToDeg,
                              gfx::WithAlpha(WHITE, 0.7f * fade));
            }
            BeginBlendMode(BLEND_ADDITIVE);
            DrawVfxSprite(VfxSprite::SoftGlow, c, R * 1.2f * pulse, 0.0f, gfx::WithAlpha(kGlow, 0.28f * fade));
            EndBlendMode();
            for (int i = 0; i < 5; ++i) {
                const float a = time * 1.4f + kTau * static_cast<float>(i) / 5.0f;
                const Vector2 p{hx + std::cos(a) * R * 0.42f, hy + std::sin(a) * R * 0.24f - R * 0.25f};
                DrawVfxSprite(VfxSprite::QuakeCrystal, p, R * 0.12f, a * 50.0f, gfx::WithAlpha(WHITE, fade));
            }
            return;
        }
        case quake_zone::kWalls: {
            // Earth Guardian: walls of stone standing in a ring round the World Turtle (separate slabs, broken gaps
            // at uneven spacing; drawn back to front). They rise at the start and crumble as it ends.
            const int n = 10;  // separate slabs with gaps between them (each ~0.4 R wide on a ~5 R ring)
            const float rise = Clamp(z.age / 0.35f, 0.0f, 1.0f);
            const float crumble = Clamp(z.remaining / 0.5f, 0.0f, 1.0f);
            DrawVfxSprite(VfxSprite::SoftGlow, c, R * 2.4f, 0.0f, gfx::WithAlpha(kShadow, 0.18f * fade));
            // back half first, then front half (so front walls overlap the back ones)
            for (int pass = 0; pass < 2; ++pass) {
                for (int i = 0; i < n; ++i) {
                    const float a = kTau * (static_cast<float>(i) + 0.3f * Hash(hx, hy, i)) / static_cast<float>(n);
                    const bool front = std::sin(a) > 0.0f;
                    if (front != (pass == 1)) continue;
                    const Vector2 p{hx + std::cos(a) * R, hy + std::sin(a) * R * 0.62f};
                    const float stagger = Clamp(rise * 1.6f - 0.6f * Hash(hy, hx, i), 0.0f, 1.0f);
                    const float h = R * (0.3f + 0.08f * Hash(hx, hy, 20 + i)) * stagger * (0.4f + 0.6f * crumble);
                    if (h < 2.0f) continue;
                    DrawVfxSprite(VfxSprite::SoftGlow, p, h * 0.8f, 0.0f, gfx::WithAlpha(kShadow, 0.3f * fade));
                    const float tilt = (Hash(hx, hy, 40 + i) - 0.5f) * 10.0f + (1.0f - crumble) * 16.0f * (i % 2 ? 1.0f : -1.0f);
                    DrawVfxSprite(VfxSprite::StoneWall, p, h, tilt, gfx::WithAlpha(WHITE, std::min(1.0f, fade * 1.4f)), {0.5f, 0.9f});
                }
            }
            return;
        }
        case quake_zone::kBroken: {
            // Continental Collapse: the battlefield left deformed. Plates of strata stand at angles, cracks
            // everywhere, rubble; the plates sink back as the zone ends. Amber light breathes in the deepest cracks.
            const int cracks = 8 + static_cast<int>(R / 40.0f);
            for (int i = 0; i < cracks; ++i) {
                const float a = Hash(hx, hy, i) * kTau;
                const Vector2 p = Add(c, Scale(FromAngle(a), R * std::sqrt(Hash(hy, hx, i))));
                DrawVfxSprite(VfxSprite::SeismicCrack, p, R * 0.3f, a * kRadToDeg, gfx::WithAlpha(WHITE, 0.75f * fade));
            }
            for (int i = 0; i < 6; ++i) {
                const float a = Hash(hx, hy, 60 + i) * kTau;
                DrawVfxSprite(VfxSprite::Rubble, Add(c, Scale(FromAngle(a), R * 0.8f * std::sqrt(Hash(hy, hx, 60 + i)))), R * 0.22f,
                              a * kRadToDeg, gfx::WithAlpha(Color{170, 150, 128, 255}, 0.8f * fade));
            }
            BeginBlendMode(BLEND_ADDITIVE);
            for (int i = 0; i < 5; ++i) {
                const float ph = std::fmod(time * 0.6f + Hash(hx, hy, 100 + i), 1.0f);
                const float a = Hash(hx, hy, 110 + i) * kTau;
                const Vector2 p = Add(c, Scale(FromAngle(a), R * 0.8f * Hash(hy, hx, 110 + i)));
                DrawVfxSprite(VfxSprite::SoftGlow, p, 34.0f * (0.6f + 0.8f * ph), 0.0f, gfx::WithAlpha(kGlow, std::sin(kPi * ph) * 0.3f * fade));
            }
            EndBlendMode();
            const int plates = 7 + static_cast<int>(R / 80.0f);
            const float sink = Clamp(z.remaining / 0.8f, 0.0f, 1.0f);
            for (int i = 0; i < plates; ++i) {
                const float a = Hash(hx, hy, 200 + i) * kTau;
                const Vector2 p = Add(c, Scale(FromAngle(a), R * (0.3f + 0.65f * Hash(hy, hx, 200 + i))));
                const float h = R * (0.16f + 0.1f * Hash(hx, hy, 220 + i)) * sink * Clamp((z.age - 0.5f) / 0.3f, 0.0f, 1.0f);
                if (h < 2.0f) continue;
                DrawVfxSprite(VfxSprite::SoftGlow, p, h * 0.9f, 0.0f, gfx::WithAlpha(kShadow, 0.28f * fade));
                DrawVfxSprite(VfxSprite::StrataPlate, p, h, (Hash(hy, hx, 240 + i) - 0.5f) * 40.0f, gfx::WithAlpha(WHITE, fade), {0.5f, 0.9f});
            }
            return;
        }
        case quake_zone::kDustWhirl: {
            // Earthen Wings: a whirl of stone dust and shards circling the spot (a spiral of bits, never a ring).
            DrawVfxSprite(VfxSprite::SoftGlow, c, R * 1.5f, 0.0f, gfx::WithAlpha(kShadow, 0.22f * fade));
            const int bits = 18;
            for (int i = 0; i < bits; ++i) {
                const float t = std::fmod(time * 0.5f + Hash(hx, hy, i), 1.0f);
                const float r = R * (1.0f - 0.7f * t);
                const float a = Hash(hy, hx, i) * kTau + time * (2.4f + 2.5f * t);
                const Vector2 p{hx + std::cos(a) * r, hy + std::sin(a) * r * 0.55f};
                const bool shard = i % 3 == 0;
                DrawVfxSprite(shard ? VfxSprite::RockShard : VfxSprite::DustCloud, p, shard ? 12.0f : R * 0.28f * (1.0f - 0.4f * t),
                              a * kRadToDeg * (shard ? 3.0f : 1.0f), gfx::WithAlpha(shard ? WHITE : kDust, std::sin(kPi * t) * (shard ? 0.95f : 0.5f) * fade));
            }
            return;
        }
        case quake_zone::kPillars: {
            DrawVfxSprite(VfxSprite::SoftGlow, c, R * 1.3f, 0.0f, gfx::WithAlpha(kShadow, 0.2f * fade));
            return;
        }
        case quake_zone::kHidden:
            return;
        case quake_zone::kRuins: {
            // The Ultimates' aftermath (owner 2026-12-13): the ground stays broken, rock and walls jut up out of it
            // (Behemoth: spires and boulders; World Turtle: plates of strata and broken walls; Gargoyle: tall pillars).
            // Each stone rises with the strikes (riseFrom .. riseFrom + riseSpan), stands, trembles a little, and sinks
            // back one after another at the end. Drawn back to front.
            const float since = z.age - z.riseFrom;
            if (since <= 0.0f) return;
            const float grow = Clamp(since / (z.riseSpan + 0.5f), 0.3f, 1.0f);
            DrawVfxSprite(VfxSprite::SoftGlow, c, R * 2.3f, 0.0f, gfx::WithAlpha(kShadow, 0.22f * fade * grow));
            const int cracks = 10 + static_cast<int>(R / 32.0f);
            for (int i = 0; i < cracks; ++i) {
                const float a = Hash(hx, hy, 300 + i) * kTau;
                const float d = R * std::sqrt(Hash(hy, hx, 300 + i));
                if (d > R * grow) continue;
                DrawVfxSprite(VfxSprite::SeismicCrack, Add(c, Scale(FromAngle(a), d)), R * 0.3f, a * kRadToDeg,
                              gfx::WithAlpha(Color{196, 168, 140, 255}, 0.8f * fade));
            }
            for (int i = 0; i < 8; ++i) {
                const float a = Hash(hx, hy, 360 + i) * kTau;
                const float d = R * 0.9f * std::sqrt(Hash(hy, hx, 360 + i));
                if (d > R * grow) continue;
                DrawVfxSprite(VfxSprite::Rubble, Add(c, Scale(FromAngle(a), d)), R * 0.2f, a * kRadToDeg,
                              gfx::WithAlpha(Color{170, 150, 128, 255}, 0.8f * fade));
            }
            BeginBlendMode(BLEND_ADDITIVE);  // amber light still breathing deep in the cracks, dimming as it cools
            const float cool = Clamp(1.0f - since / 8.0f, 0.35f, 1.0f);
            for (int i = 0; i < 6; ++i) {
                const float ph = std::fmod(time * 0.5f + Hash(hx, hy, 400 + i), 1.0f);
                const float a = Hash(hx, hy, 410 + i) * kTau;
                const Vector2 p = Add(c, Scale(FromAngle(a), R * 0.85f * Hash(hy, hx, 410 + i) * grow));
                DrawVfxSprite(VfxSprite::SoftGlow, p, 34.0f * (0.6f + 0.8f * ph), 0.0f,
                              gfx::WithAlpha(kGlow, std::sin(kPi * ph) * 0.28f * cool * fade));
            }
            EndBlendMode();
            const int variant = z.visual;
            const int n = std::min(24, (variant == 2 ? 7 : 10) + static_cast<int>(R / (variant == 2 ? 90.0f : 60.0f)));
            struct Stone { Vector2 p; float h; float tilt; VfxSprite sprite; Vector2 pivot; float tint; };
            std::array<Stone, 24> stones{};
            int count = 0;
            for (int i = 0; i < n; ++i) {
                const float u = Hash(hx, hy, 500 + i);
                const float rise = Clamp((since - z.riseSpan * u) / 0.22f, 0.0f, 1.0f);
                if (rise <= 0.0f) continue;
                const float sinkAt = z.remaining - 0.9f * Hash(hy, hx, 520 + i);  // they sink back one after another
                const float sink = Clamp(sinkAt / 0.7f, 0.0f, 1.0f);
                const float pop = rise < 1.0f ? rise * (1.0f + 0.18f * std::sin(kPi * rise)) : 1.0f;
                const float a = Hash(hx, hy, 540 + i) * kTau;
                const float d = R * (0.22f + 0.72f * Hash(hy, hx, 540 + i));
                Vector2 p = Add(c, Scale(FromAngle(a), d));
                const float settle = Clamp(1.0f - (since - z.riseSpan * u) / 0.5f, 0.0f, 1.0f);  // trembles as it lands
                p.x += std::sin(time * 40.0f + static_cast<float>(i)) * 2.0f * settle;
                const float v = Hash(hx, hy, 560 + i);
                Stone s;
                s.p = p;
                s.tilt = (Hash(hy, hx, 580 + i) - 0.5f) * 26.0f;
                s.pivot = {0.5f, 0.9f};
                s.tint = 0.9f + 0.1f * v;
                if (variant == 2) {  // Gargoyle: tall stone pillars
                    s.sprite = VfxSprite::StonePillar;
                    s.h = std::min(R * 0.8f, 250.0f) * (0.6f + 0.4f * v);
                    s.pivot = {0.5f, 0.95f};
                    s.tilt *= 0.4f;
                } else if (variant == 1) {  // World Turtle: strata plates and broken walls
                    s.sprite = i % 3 == 2 ? VfxSprite::StoneWall : VfxSprite::StrataPlate;
                    s.h = R * (i % 3 == 2 ? 0.2f : 0.24f) * (0.75f + 0.45f * v);
                } else {  // Behemoth: rock spires and boulders jutting up
                    s.sprite = i % 3 == 0 ? VfxSprite::StonePillar : i % 3 == 1 ? VfxSprite::QuakeBoulder : VfxSprite::StrataPlate;
                    s.h = R * (i % 3 == 0 ? 0.38f : i % 3 == 1 ? 0.2f : 0.22f) * (0.75f + 0.4f * v);
                    if (i % 3 == 0) s.pivot = {0.5f, 0.95f};
                }
                s.h *= pop * sink;
                if (s.h < 3.0f) continue;
                stones[static_cast<std::size_t>(count++)] = s;
            }
            std::sort(stones.begin(), stones.begin() + count, [](const Stone& l, const Stone& r) { return l.p.y < r.p.y; });
            for (int i = 0; i < count; ++i) {
                const Stone& s = stones[static_cast<std::size_t>(i)];
                DrawVfxSprite(VfxSprite::SoftGlow, s.p, s.h * 0.7f, 0.0f, gfx::WithAlpha(kShadow, 0.32f * fade));
                const unsigned char k = static_cast<unsigned char>(255.0f * s.tint);
                DrawVfxSprite(s.sprite, s.p, s.h, s.tilt, gfx::WithAlpha(Color{k, k, k, 255}, std::min(1.0f, fade * 1.5f)), s.pivot);
            }
            return;
        }
        default: {
            // Worldbreaker: the ground breaks under the quake. Cracks spread wider over time, rubble, glow pulsing.
            DrawVfxSprite(VfxSprite::SoftGlow, c, R * 1.5f, 0.0f, gfx::WithAlpha(kShadow, 0.3f * fade));
            const int cracks = 10 + static_cast<int>(R / 30.0f);
            const float grow = Clamp(z.age / 1.2f, 0.25f, 1.0f);
            for (int i = 0; i < cracks; ++i) {
                const float a = Hash(hx, hy, i) * kTau;
                const float d = R * std::sqrt(Hash(hy, hx, i));
                if (d > R * grow) continue;
                DrawVfxSprite(VfxSprite::SeismicCrack, Add(c, Scale(FromAngle(a), d)), R * 0.28f, a * kRadToDeg,
                              gfx::WithAlpha(WHITE, 0.8f * fade));
            }
            for (int i = 0; i < 6; ++i) {
                const float a = Hash(hx, hy, 60 + i) * kTau;
                const float jitter = std::sin(time * 30.0f + static_cast<float>(i)) * 1.5f;  // it trembles
                DrawVfxSprite(VfxSprite::Rubble, Add(c, Scale(FromAngle(a), R * 0.85f * std::sqrt(Hash(hy, hx, 60 + i)) + jitter)),
                              R * 0.2f, a * kRadToDeg, gfx::WithAlpha(Color{170, 150, 128, 255}, 0.8f * fade));
            }
            BeginBlendMode(BLEND_ADDITIVE);
            for (int i = 0; i < 6; ++i) {
                const float ph = std::fmod(time * 0.9f + Hash(hx, hy, 100 + i), 1.0f);
                const float a = Hash(hx, hy, 110 + i) * kTau;
                const Vector2 p = Add(c, Scale(FromAngle(a), R * 0.85f * Hash(hy, hx, 110 + i)));
                DrawVfxSprite(VfxSprite::SoftGlow, p, 30.0f * (0.6f + 0.8f * ph), 0.0f, gfx::WithAlpha(kGlow, std::sin(kPi * ph) * 0.32f * fade));
            }
            EndBlendMode();
            return;
        }
    }
}

}  // namespace elymon
