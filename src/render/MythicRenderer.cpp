// Mythical Pets: what is drawn with the pet or its ground rather than as an effect of its own (docs/MYTHICAL_PETS_DESIGN.md).
// The burning eyes, the warmth of the element under the body, the plain mark a lasting area leaves on the ground, the few
// things that stand in such an area, the projectiles. Everything that moves in them is the pet's art (systems/pets, Act::Tick
// / Aura / Fly).
#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "entities/Pet.h"
#include "gfx/Shapes.h"
#include "render/WorldRenderer.h"
#include "systems/BeastVfx.h"
#include "systems/CombatSystem.h"
#include "systems/VfxKit.h"

namespace elymon {

using namespace elymon::math;

namespace {

constexpr Color kElec{255, 204, 82, 255};  // Thunder is gold (owner, 2026-12-11)
constexpr Color kWhite{255, 250, 228, 255};
constexpr Color kGold{255, 207, 58, 255};
constexpr Color kGoldHi{255, 241, 168, 255};
constexpr Color kIce{127, 240, 255, 255};
constexpr Color kIceHi{232, 255, 255, 255};
constexpr Color kShade{34, 24, 16, 255};

struct Eyes {
    const char* id;
    Color rim, core;
    float beat;  // how fast they flicker
};
constexpr Eyes kEyes[] = {
    {"phoenix", {255, 130, 40, 255}, {255, 214, 110, 255}, 9.0f}, {"magma_chimera", {255, 130, 40, 255}, {255, 214, 110, 255}, 9.0f},
    {"cerberus", {255, 130, 40, 255}, {255, 214, 110, 255}, 9.0f}, {"yeti", kIce, kIceHi, 6.0f}, {"glacial_qilin", kIce, kIceHi, 6.0f}, {"frost_wyrm", kIce, kIceHi, 6.0f},
    {"leviathan", {46, 140, 255, 255}, kIceHi, 5.0f}, {"kraken", {255, 179, 71, 255}, {255, 236, 190, 255}, 5.0f}, {"hippocampus", {79, 230, 214, 255}, kIceHi, 5.0f},
    {"thunderbird", {90, 200, 255, 255}, kWhite, 13.0f}, {"raiju", kGold, kGoldHi, 13.0f}, {"storm_pegasus", {150, 220, 255, 255}, kWhite, 13.0f},
    {"behemoth", {255, 196, 70, 255}, {255, 228, 156, 255}, 4.0f}, {"world_turtle", {255, 190, 80, 255}, {255, 228, 156, 255}, 4.0f},
    {"gargoyle", {255, 136, 40, 255}, {255, 228, 156, 255}, 4.0f}, {"hydra", {255, 214, 60, 255}, {255, 246, 190, 255}, 3.2f},
    {"basilisk", {120, 255, 120, 255}, {220, 255, 200, 255}, 3.2f}, {"manticore", {255, 70, 50, 255}, {255, 180, 150, 255}, 3.2f},
};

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

void WorldRenderer::MythicEyeGlow(const std::string& petId, Vector2 at, float size, float strength, float time) {
    const auto eyes = std::find_if(std::begin(kEyes), std::end(kEyes), [&](const Eyes& e) { return petId == e.id; });
    if (eyes == std::end(kEyes)) return;
    const float flicker = 0.89f + 0.11f * std::sin(time * eyes->beat) * std::sin(time * eyes->beat * 0.59f + 1.0f);
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, at, size * 2.5f * flicker, 0.0f, gfx::WithAlpha(eyes->rim, 0.55f * strength));
    DrawVfxSprite(VfxSprite::SoftGlow, at, size * 1.0f, 0.0f, gfx::WithAlpha(eyes->core, 0.8f * strength));
    EndBlendMode();
}

// The element's warmth (or cold) under the body, swelling as it strikes, casts and gathers. The flames, feathers, drops
// and arcs round it are its art's Act::Aura.
void WorldRenderer::DrawMythicAura(const Pet& pet, Vector2 ground, float R, float time, float windup, float coil) {
    if (pet.IsKnockedOut() || pet.Data() == nullptr) return;
    const VfxRamp ramp = vfx::PetRamp(pet.Data()->id, VfxRamp::White);
    const float heat = Clamp(0.6f + 0.6f * pet.attackAnim + 0.8f * pet.castAnim + 1.1f * windup + 0.5f * coil, 0.0f, 2.2f);
    const Vector2 core = Sub(ground, Scale(FromAngle(pet.facing), R * 0.2f));
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, core, R * 2.7f * (0.95f + 0.05f * std::sin(time * 2.6f)), 0.0f, gfx::WithAlpha(RampTone(ramp, 1), 0.17f * heat));
    EndBlendMode();
}

// Storm Pegasus, Cyclone Wings: a 2D tornado standing upright on its foot, as the old version was (owner, 2026-12-23, 12-26). Drawn
// over whoever it caught and under the lightning. The body is one sprite in slices, so it snakes; its bands climb, so it turns.
void WorldRenderer::DrawCyclones(const GameSession& session, float time) {
    if (!vfxAtlas_.Ready()) return;
    for (const GroundZone& z : session.Combat().Zones()) {
        if (z.element != Element::Thunder || z.style != 1 || z.small) continue;
        const float in = Clamp(z.age / 0.28f, 0.0f, 1.0f), out = Clamp(z.remaining / 0.35f, 0.0f, 1.0f);
        const float R = z.radius, tall = R * 2.3f / 340.0f * (0.25f + 0.75f * in), wide = R * 2.3f / 340.0f * (0.45f + 0.55f * in) * (0.4f + 0.6f * out);
        const float shown = std::min(1.0f, in * 2.0f) * out;
        if (shown <= 0.0f) continue;
        const Vector2 foot{z.position.x, z.position.y + R * 0.27f};
        // `h`: 0 at the foot, 1 at the mouth. The outline is the sprite's (tools/gen_thunder_vfx_svg.py, storm_cyclone).
        const auto middle = [&](float h) { return Vector2{foot.x + R * 0.1f * h * std::sin(time * 3.6f - h * 3.4f), foot.y - h * 306.0f * tall}; };
        const auto half = [&](float h) { return (12.0f + 92.0f * std::pow(h, 1.5f)) * wide * (1.0f + 0.04f * std::sin(time * 8.0f - h * 7.0f)); };
        const auto debris = [&](bool front) {  // dragged round and in along a flat oval
            for (int i = 0; i < 18; ++i) {
                const float t = std::fmod(time * 0.5f + Hash(3.0f, 7.0f, i), 1.0f), r = R * (1.0f - 0.75f * t);
                const float a = Hash(5.0f, 11.0f, i) * kTau + time * (2.6f + 3.4f * t);
                if ((std::sin(a) > 0.0f) != front) continue;
                const Vector2 p{foot.x + std::cos(a) * r, foot.y + std::sin(a) * r * 0.36f - 60.0f * t * Hash(2.0f, 9.0f, i)};
                const VfxSprite bit = i % 3 == 0 ? VfxSprite::Leaf : VfxSprite::Debris;
                DrawVfxSprite(bit, p, R * 0.1f * (0.7f + 0.6f * Hash(4.0f, 6.0f, i)), a * kRadToDeg * 2.0f, gfx::WithAlpha(WHITE, std::sin(kPi * t) * shown));
            }
        };
        DrawVfxSprite(VfxSprite::SoftGlow, foot, R * 0.9f, 0.0f, gfx::WithAlpha(kShade, 0.5f * shown));
        debris(false);
        const Rectangle src = vfxAtlas_.Source(VfxSprite::StormCyclone);
        constexpr int kSlices = 28;
        const auto edge = [&](int i) { return foot.y + (static_cast<float>(i) / kSlices * 340.0f - 326.0f) * tall; };
        for (int i = 0; i < kSlices; ++i) {
            const float h = Clamp((326.0f - (static_cast<float>(i) + 0.5f) / kSlices * 340.0f) / 306.0f, 0.0f, 1.0f);
            const float w = 220.0f * half(h) / (12.0f + 92.0f * std::pow(h, 1.5f));
            const Rectangle cut{src.x, src.y + src.height * static_cast<float>(i) / kSlices, src.width, src.height / kSlices};
            DrawTexturePro(vfxAtlas_.Texture(), cut, {middle(h).x - w * 0.5f, edge(i), w, edge(i + 1) - edge(i)}, {0.0f, 0.0f}, 0.0f, gfx::WithAlpha(WHITE, 0.94f * shown));
        }
        // A stroke of wind, thin at both ends, through `at(0..1)`.
        const auto stroke = [&](const auto& at, float thick, Color c) {
            constexpr int kPoints = 13;
            std::array<Vector2, 2 * kPoints> strip;
            for (int k = 0; k < kPoints; ++k) {
                const float t = static_cast<float>(k) / (kPoints - 1);
                const Vector2 d = Normalize(Sub(at(t + 0.02f), at(t - 0.02f))), n = Scale({-d.y, d.x}, 0.5f * thick * std::sqrt(std::sin(kPi * t)) + 0.2f);
                strip[static_cast<std::size_t>(2 * k)] = Sub(at(t), n);
                strip[static_cast<std::size_t>(2 * k + 1)] = Add(at(t), n);
            }
            DrawTriangleStrip(strip.data(), static_cast<int>(strip.size()), c);
        };
        constexpr Color kWind[3] = {{156, 149, 134, 255}, {204, 200, 190, 255}, {238, 233, 218, 255}};
        // Round the open mouth: torn, never one clean rim.
        for (int i = 0; i < 7; ++i) {
            const float a = time * (4.2f + 0.5f * static_cast<float>(i % 3)) + 2.4f * static_cast<float>(i), wide01 = 0.62f + 0.09f * static_cast<float>(i);
            stroke([&](float t) {
                const float u = a + 1.9f * t;
                return Vector2{middle(1.0f).x + std::cos(u) * half(1.0f) * wide01, middle(1.0f).y + std::sin(u) * half(1.0f) * 0.16f * wide01 - 6.0f * t};
            }, R * (0.03f + 0.006f * static_cast<float>(i % 3)), gfx::WithAlpha(kWind[i % 3], 0.8f * shown));
        }
        // Bands of wind wrapped round the front, climbing, their ends flung off the sides; a bright gust races across each.
        constexpr int kBands = 11;
        for (int i = 0; i < kBands; ++i) {
            const float v = Hash(8.0f, 3.0f, i), h = std::fmod((static_cast<float>(i) + 0.4f * v) / kBands + time * 0.5f, 1.0f);
            const float a = std::min({1.0f, h * 8.0f, (1.0f - h) * 7.0f}) * shown, thick = std::max(3.0f, half(h) * (0.13f + 0.09f * v));
            const auto band = [&](float from, float to) {
                return [&, from, to](float t) {
                    const float u = Lerp(from, to, t), w = half(h);
                    return Vector2{middle(h).x + u * w, middle(h).y + w * (0.17f * std::sqrt(std::max(0.0f, 1.45f - u * u)) - 0.14f * u)};
                };
            };
            stroke(band(-1.02f - 0.14f * v, 1.16f - 0.1f * v), thick, gfx::WithAlpha(kWind[i % 2], 0.85f * a));
            const float u = std::fmod(time * 2.1f + 0.37f * static_cast<float>(i), 1.0f) * 2.8f - 1.4f;
            if (const float l = std::max(-1.05f, u - 0.45f), r = std::min(1.1f, u + 0.45f); r - l > 0.15f) stroke(band(l, r), thick * 0.55f, gfx::WithAlpha(kWind[2], 0.95f * a));
        }
        debris(true);
    }
}

void WorldRenderer::DrawMythicZone(const GroundZone& z, float fade, float time) {
    if (fade <= 0.0f) return;
    const VfxRamp ramp = vfx::PetRamp(z.signature, VfxRamp::White);
    const Vector2 c = z.position;
    const float R = z.radius, hx = c.x, hy = c.y;
    // Stones going round the pet that wears them, larger and smaller, some nearer, some further out.
    const auto orbit = [&](VfxSprite stone, int count, float distance, float size, float speed) {
        const float in = Clamp(z.age / 0.3f, 0.0f, 1.0f);
        for (int i = 0; i < count; ++i) {
            const float a = time * speed + kTau * (static_cast<float>(i) + 0.4f * Hash(1.0f, 2.0f, i)) / static_cast<float>(count);
            const float d = distance * (0.85f + 0.3f * Hash(3.0f, 4.0f, i)) * (1.6f - 0.6f * in);
            const Vector2 foot{c.x + std::cos(a) * d, c.y + std::sin(a) * d * 0.72f};
            const float lift = R * 0.12f + 5.0f * std::sin(time * 3.0f + static_cast<float>(i));
            const float s = size * (0.7f + 0.6f * Hash(5.0f, 6.0f, i));
            DrawVfxSprite(VfxSprite::SoftGlow, foot, s * 1.2f, 0.0f, gfx::WithAlpha(kShade, 0.35f * fade));
            DrawVfxSprite(stone, {foot.x, foot.y - lift}, s, (a * 0.6f + static_cast<float>(i)) * kRadToDeg, gfx::WithAlpha(WHITE, fade));
        }
    };
    if (z.element == Element::Quake) {
        switch (z.style) {
            case quake_zone::kFortress: orbit(VfxSprite::QuakeBoulder, 9, R * 0.62f, R * 0.15f, 0.8f); return;
            case quake_zone::kShell: orbit(VfxSprite::QuakeCrystal, 7, R * 0.42f, R * 0.1f, 1.7f); return;
            case quake_zone::kWalls: {  // Earth Guardian: a rampart of boulders heaped along the edge, where nobody gets in
                const int n = 26;
                for (int pass = 0; pass < 2; ++pass) {  // the far side first
                    for (int i = 0; i < n; ++i) {
                        const float a = kTau * (static_cast<float>(i) + 0.5f * Hash(hx, hy, i)) / static_cast<float>(n);
                        if ((std::sin(a) > 0.0f) != (pass == 1)) continue;
                        const float in = Clamp((z.age - 0.012f * static_cast<float>(i)) / 0.16f, 0.0f, 1.0f), out = Clamp(z.remaining / 0.4f, 0.0f, 1.0f);
                        if (in <= 0.0f) continue;
                        const float s = R * (0.2f + 0.12f * Hash(hy, hx, i));
                        const Vector2 p = Add(c, Scale(FromAngle(a), R * (0.97f + 0.09f * Hash(hx, hy, 40 + i))));
                        DrawVfxSprite(VfxSprite::SoftGlow, {p.x, p.y + s * 0.35f}, s * 1.5f, 0.0f, gfx::WithAlpha(kShade, 0.45f * in * out));
                        DrawVfxSprite(VfxSprite::QuakeBoulder, {p.x, p.y - (1.0f - in) * 90.0f}, s, Hash(hx, hy, 80 + i) * 360.0f, gfx::WithAlpha(WHITE, in * out));
                    }
                }
                return;
            }
            case quake_zone::kRuins: {  // the blocks (World Turtle) and spikes (Gargoyle) thrust up by the Ultimate stand until it closes (owner, 2026-12-23)
                if (z.visual == 0) return;
                const bool spikes = z.visual == 2;
                const float since = z.age - z.riseFrom;
                struct Stone { Vector2 at; float size, tilt; VfxSprite sprite; };
                std::array<Stone, 20> stones;
                const int n = std::min(20, (spikes ? 9 : 11) + static_cast<int>(R / 60.0f));
                int count = 0;
                for (int i = 0; i < n; ++i) {
                    const float u = static_cast<float>(i) / static_cast<float>(n);  // from the middle outwards
                    const float rise = Clamp((since - z.riseSpan * u) / 0.2f, 0.0f, 1.0f), sink = Clamp((z.remaining - 0.8f * Hash(hy, hx, 520 + i)) / 0.5f, 0.0f, 1.0f);
                    if (rise * sink <= 0.02f) continue;
                    const float v = Hash(hx, hy, 560 + i), settle = Clamp(1.0f - (since - z.riseSpan * u) / 0.5f, 0.0f, 1.0f);
                    Stone& s = stones[static_cast<std::size_t>(count++)];
                    s.at = Add(c, Scale(FromAngle(2.4f * static_cast<float>(i) + hx), R * (0.34f + 0.58f * u)));
                    s.at.x += std::sin(time * 40.0f + static_cast<float>(i)) * 2.0f * settle;  // it trembles as it stops
                    s.sprite = spikes ? VfxSprite::StonePillar : i % 3 == 2 ? VfxSprite::StoneWall : VfxSprite::StrataPlate;
                    s.size = (spikes ? std::min(R * 0.42f, 112.0f) * (0.62f + 0.38f * v) : R * 0.2f * (0.78f + 0.42f * v)) * sink * (rise + 0.2f * std::sin(kPi * rise));
                    s.tilt = (Hash(hy, hx, 580 + i) - 0.5f) * (spikes ? 24.0f : 20.0f);
                }
                std::sort(stones.begin(), stones.begin() + count, [](const Stone& l, const Stone& r) { return l.at.y < r.at.y; });
                for (int i = 0; i < count; ++i) {
                    const Stone& s = stones[static_cast<std::size_t>(i)];
                    DrawVfxSprite(VfxSprite::SoftGlow, s.at, s.size * 0.8f, 0.0f, gfx::WithAlpha(kShade, 0.5f * fade));
                    DrawVfxSprite(s.sprite, s.at, s.size, s.tilt, gfx::WithAlpha(WHITE, std::min(1.0f, fade * 1.6f)), {0.5f, spikes ? 0.95f : 0.9f});
                }
                return;
            }
            default: return;  // the broken ground itself: the art's Shatter
        }
    }
    if (z.element == Element::Magma && !z.small) {  // lava (owner, 2026-12-23); the volcano's storm of rocks has a lake only in its middle
        VfxField lava = vfx::kit::LavaPool(ramp, c, R * (z.strikes > 0 ? 0.58f : 1.0f), std::max(0.1f, z.age + z.remaining));
        lava.age = z.age;
        lava.seed = std::fmod(std::fabs(hx * 0.013f + hy * 0.007f), 1.0f);
        if (z.strikes > 0) DrawStain(c, R, ramp, fade);
        DrawBody(lava, time);
        return;
    }
    DrawStain(c, R, ramp, fade);
    if (z.element == Element::Tidal && z.strikes > 0) {
        // Kraken's Wrath: a giant maelstrom opens over the whole area (owner, 2026-12-11), a second layer racing inside it.
        const float u = Clamp(z.age / 0.6f, 0.0f, 1.0f);
        const float grow = 0.35f + 0.65f * (1.0f - (1.0f - u) * (1.0f - u));
        DrawVfxSprite(VfxSprite::KrakenMaelstrom, c, R * 2.1f * grow, -time * 55.0f, gfx::WithAlpha(WHITE, 0.88f * fade));
        DrawVfxSprite(VfxSprite::KrakenMaelstrom, c, R * 1.3f * grow, -time * 95.0f + 70.0f, gfx::WithAlpha(WHITE, 0.35f * fade));
    }
}

void WorldRenderer::DrawMythicProjectile(const Projectile& p, float time) {
    const VfxRamp ramp = vfx::PetRamp(p.signature, VfxRamp::White);
    const float r = p.radius, angle = std::atan2(p.velocity.y, p.velocity.x), pulse = 1.0f + 0.06f * std::sin(time * 27.0f + p.spin);
    struct Look { VfxSprite sprite; float size, tail, spin; };  // spin 0: it points where it flies
    const Look look = [&]() -> Look {
        switch (p.look) {
            case ProjectileLook::MagmaFeather: return {VfxSprite::MagmaFeather, 1.7f, 3.2f, 0.0f};
            case ProjectileLook::MagmaOrb: return {VfxSprite::None, 0.0f, 2.2f, 0.0f};
            case ProjectileLook::MagmaBolt: return {VfxSprite::VolcanicRock, 1.0f, 2.8f, 300.0f};
            case ProjectileLook::GlacialShard: return {VfxSprite::IceShard, 2.4f, 3.4f, 0.0f};
            case ProjectileLook::GlacialOrb: return {VfxSprite::IceCluster2, 1.9f, 2.6f, 130.0f};
            case ProjectileLook::GlacialLance: return {VfxSprite::GlacialLance, 4.4f, 3.6f, 0.0f};
            case ProjectileLook::AbyssOrb: return {VfxSprite::None, 0.0f, 2.4f, 0.0f};
            case ProjectileLook::TideSpear: return {VfxSprite::TideSpear, 2.6f, 3.4f, 0.0f};
            case ProjectileLook::ThunderQuill: return {VfxSprite::ThunderQuill, 2.6f, 3.4f, 0.0f};
            case ProjectileLook::VenomGlob: return {VfxSprite::VenomGlob, 2.1f, 2.4f, 0.0f};
            case ProjectileLook::VenomSpike: return {VfxSprite::VenomSpike, 1.8f, 3.2f, 0.0f};
            default: return {VfxSprite::None, 0.0f, 2.4f, 0.0f};
        }
    }();
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, p.position, r * 3.6f * pulse, 0.0f, gfx::WithAlpha(RampTone(ramp, 1), 0.42f));
    EndBlendMode();
    DrawComet(p.position, angle, r * (look.sprite == VfxSprite::None ? 1.3f : 0.95f) * pulse, ramp, time, look.tail, 0.5f, p.spin);
    if (look.sprite != VfxSprite::None) DrawVfxSprite(look.sprite, p.position, r * look.size * pulse, look.spin != 0.0f ? time * look.spin + p.spin * 40.0f : angle * kRadToDeg, WHITE);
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
                  gfx::WithAlpha(kIceHi, std::sin(kPi * sweep) * 0.6f * grow));
    DrawVfxSprite(VfxSprite::SoftGlow, {p.x, p.y}, radius * 2.0f, 0.0f, gfx::WithAlpha(kIce, 0.16f * grow));
    EndBlendMode();
}

}  // namespace elymon
