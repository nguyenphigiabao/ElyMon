// Ground raised on the water by Magma / Glacial / Quake Mythicals (owner 2026-12-19): glassy obsidian with glowing
// cracks that cool, thick milky ice with frost and glints, heaved earth with stones. Each slab has a darker side
// (thickness), grows in, then cools / melts / sinks away.
#include <algorithm>
#include <array>
#include <cmath>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/Shapes.h"
#include "render/WorldRenderer.h"

namespace elymon {

using namespace math;

namespace {
constexpr int kSides = 12;

float Hash01(std::uint32_t seed, int i) {
    std::uint32_t h = seed * 747796405u + static_cast<std::uint32_t>(i) * 2891336453u + 0x9E3779B9u;
    h ^= h >> 16;
    h *= 2246822519u;
    h ^= h >> 13;
    return static_cast<float>(h & 0xFFFFu) / 65535.0f;
}

// Both windings: rlgl may cull one of them.
void Tri(Vector2 a, Vector2 b, Vector2 c, Color col) {
    DrawTriangle(a, b, c, col);
    DrawTriangle(a, c, b, col);
}

void Fill(Vector2 c, const std::array<Vector2, kSides>& p, Color col) {
    for (int i = 0; i < kSides; ++i) Tri(c, p[static_cast<std::size_t>(i)], p[static_cast<std::size_t>((i + 1) % kSides)], col);
}

void Outline(const std::array<Vector2, kSides>& p, float width, Color col) {
    for (int i = 0; i < kSides; ++i) DrawLineEx(p[static_cast<std::size_t>(i)], p[static_cast<std::size_t>((i + 1) % kSides)], width, col);
}

std::array<Vector2, kSides> Shape(Vector2 c, float r, float angle, std::uint32_t seed, float jag, float scale = 1.0f) {
    std::array<Vector2, kSides> p{};
    for (int i = 0; i < kSides; ++i) {
        const float a = angle + kTau * (static_cast<float>(i) + 0.3f * (Hash01(seed, i) - 0.5f)) / kSides;
        const float rr = r * scale * (1.0f - jag + jag * Hash01(seed + 7u, i));
        p[static_cast<std::size_t>(i)] = Add(c, Scale(FromAngle(a), rr));
    }
    return p;
}

Color Dim(Color c, float a) { return Color{c.r, c.g, c.b, static_cast<unsigned char>(Clamp(c.a * a, 0.0f, 255.0f))}; }
}  // namespace

void WorldRenderer::DrawWaterPlatforms(const GameSession& session, float time) {
    using PW = GameSession::PetWater;
    for (const GameSession::WaterPlatform& w : session.WaterPlatforms()) {
        if (!CheckCollisionCircleRec(w.position, w.radius * 1.4f, view_)) continue;
        const float meltStart = w.life - w.melt;
        const float grow = std::min(1.0f, w.age / 0.22f);
        const float pop = grow < 1.0f ? grow * (1.0f + 0.25f * std::sin(grow * 3.14159f)) : 1.0f;  // a little overshoot
        const float melt = Clamp((w.age - meltStart) / std::max(0.05f, w.melt), 0.0f, 1.0f);
        const float a = 1.0f - melt;
        const float r = w.radius * pop * (w.kind == PW::Ice ? 1.0f - 0.35f * melt : 1.0f - 0.15f * melt);
        const Vector2 c = w.position;
        const float jag = w.kind == PW::Obsidian ? 0.32f : w.kind == PW::Ice ? 0.2f : 0.26f;
        const float thick = r * 0.14f * (w.kind == PW::Earth ? 1.0f - 0.8f * melt : 1.0f);  // earth sinks as it goes
        const Vector2 low{c.x, c.y + thick};
        const auto top = Shape(c, r, w.angle, w.seed, jag);
        const auto side = Shape(low, r, w.angle, w.seed, jag);

        // Foam where the slab meets the water; on lava a molten glow and a bright seam round it.
        const auto foam = Shape(low, r * 1.1f, w.angle, w.seed, jag);
        if (w.lava) {
            const float flick = 0.8f + 0.2f * std::sin(time * 6.0f + static_cast<float>(w.seed % 31u));
            DrawCircleV(c, r * 1.3f, Dim(Color{255, 120, 30, 80}, a * flick));
            Outline(foam, 4.0f, Dim(Color{255, 186, 70, 210}, a * flick));
        } else {
            Outline(foam, 3.0f, Dim(Color{240, 252, 255, 120}, a));
        }

        if (w.kind == PW::Cobble) {  // Tidal: rounded sea-worn cobbles packed on a bed of dark gravel
            Fill(low, side, Dim(Color{40, 38, 44, 255}, a));
            Fill(c, top, Dim(Color{70, 72, 80, 255}, a));
            for (int i = 0; i < 9; ++i) {
                const float ring = i == 0 ? 0.0f : (i < 4 ? 0.42f : 0.72f);
                const Vector2 st = Add(c, Scale(FromAngle(w.angle + static_cast<float>(i) * 2.4f + Hash01(w.seed + 21u, i)),
                                                r * ring * (0.85f + 0.3f * Hash01(w.seed + 23u, i))));
                const float sr = r * (i == 0 ? 0.3f : 0.2f + 0.08f * Hash01(w.seed + 25u, i)) * (1.0f - 0.3f * melt);
                const Color tone = gfx::Mix(Color{118, 132, 146, 255}, Color{164, 152, 132, 255}, Hash01(w.seed + 27u, i));
                DrawCircleV({st.x, st.y + sr * 0.35f}, sr, Dim(Color{34, 30, 36, 255}, a));
                DrawCircleV(st, sr, Dim(tone, a));
                DrawCircleV({st.x - sr * 0.12f, st.y - sr * 0.14f}, sr * 0.7f, Dim(gfx::Mix(tone, WHITE, 0.18f), a));
                DrawCircleV({st.x - sr * 0.35f, st.y - sr * 0.38f}, sr * 0.22f, Dim(Color{240, 246, 250, 200}, a));  // wet glint
                DrawRing(st, sr - 1.2f, sr + 0.6f, 0.0f, 360.0f, 18, Dim(Color{43, 29, 26, 200}, a));
            }
            continue;
        }

        if (w.kind == PW::Obsidian) {
            const float hot = 1.0f - Clamp(w.age / 2.4f, 0.0f, 1.0f);
            DrawCircleV(c, r * 1.25f, Dim(Color{255, 110, 30, 70}, hot * a));  // glow on the water
            Fill(low, side, Dim(Color{18, 12, 24, 255}, a));
            Fill(c, top, Dim(Color{40, 32, 56, 255}, a));
            Fill(Add(c, {-r * 0.08f, -r * 0.08f}), Shape(c, r, w.angle, w.seed, jag, 0.62f), Dim(Color{58, 48, 82, 255}, a));
            // Glassy sheen streak.
            DrawLineEx(Add(c, {-r * 0.45f, -r * 0.15f}), Add(c, {-r * 0.05f, -r * 0.5f}), r * 0.09f, Dim(Color{170, 150, 220, 120}, a));
            // Cracks: molten orange while hot, then a dull violet.
            const Color crack = gfx::Mix(Color{86, 62, 112, 255}, Color{255, 150, 50, 255}, hot);
            for (int i = 0; i < kSides; i += 3) {
                const Vector2 mid = Add(c, Scale(Sub(top[static_cast<std::size_t>(i)], c), 0.45f + 0.2f * Hash01(w.seed + 3u, i)));
                DrawLineEx(Add(c, Scale(Sub(mid, c), 0.2f)), mid, 2.4f, Dim(crack, a));
                DrawLineEx(mid, Add(c, Scale(Sub(top[static_cast<std::size_t>(i)], c), 0.92f)), 1.6f, Dim(crack, a));
            }
            Outline(top, 2.2f + 1.8f * hot, Dim(gfx::Mix(Color{14, 10, 20, 255}, Color{255, 120, 40, 255}, hot), a));
        } else if (w.kind == PW::Ice) {
            Fill(low, side, Dim(Color{96, 150, 192, 235}, a));
            Fill(c, top, Dim(Color{205, 230, 246, 245}, a));
            Fill(Add(c, {-r * 0.06f, -r * 0.06f}), Shape(c, r, w.angle, w.seed, jag, 0.7f), Dim(Color{226, 242, 252, 255}, a));
            Fill(Add(c, {-r * 0.14f, -r * 0.16f}), Shape(c, r, w.angle + 0.5f, w.seed + 11u, 0.3f, 0.32f), Dim(Color{246, 252, 255, 255}, a));
            // White fracture lines and a frost rim.
            for (int i = 1; i < kSides; i += 4) {
                const Vector2 e = top[static_cast<std::size_t>(i)];
                const Vector2 m = Add(c, Scale(Sub(e, c), 0.5f));
                const Vector2 k = Add(m, Scale(FromAngle(w.angle + static_cast<float>(i)), r * 0.16f));
                DrawLineEx(Add(c, Scale(Sub(e, c), 0.12f)), k, 1.6f, Dim(Color{255, 255, 255, 200}, a));
                DrawLineEx(k, Add(c, Scale(Sub(e, c), 0.9f)), 1.3f, Dim(Color{255, 255, 255, 170}, a));
            }
            Outline(top, 2.4f, Dim(Color{120, 170, 210, 255}, a));
            Outline(Shape(c, r, w.angle, w.seed, jag, 0.94f), 1.6f, Dim(Color{255, 255, 255, 170}, a));
            // Glints that twinkle.
            for (int i = 0; i < 3; ++i) {
                const float tw = 0.5f + 0.5f * std::sin(time * 4.0f + static_cast<float>(w.seed % 97u) + static_cast<float>(i) * 2.1f);
                const Vector2 g = Add(c, Scale(FromAngle(w.angle + static_cast<float>(i) * 2.3f), r * (0.25f + 0.4f * Hash01(w.seed + 5u, i))));
                const float s = r * 0.08f * tw;
                DrawLineEx({g.x - s, g.y}, {g.x + s, g.y}, 1.5f, Dim(WHITE, a * tw));
                DrawLineEx({g.x, g.y - s}, {g.x, g.y + s}, 1.5f, Dim(WHITE, a * tw));
            }
        } else {
            Fill(low, side, Dim(Color{78, 52, 32, 255}, a));
            Fill(c, top, Dim(Color{132, 96, 60, 255}, a));
            Fill(Add(c, {r * 0.1f, r * 0.05f}), Shape(c, r, w.angle + 1.0f, w.seed + 13u, 0.35f, 0.55f), Dim(Color{156, 116, 74, 255}, a));
            // Cracks in the drying mud.
            for (int i = 0; i < kSides; i += 4) {
                const Vector2 e = top[static_cast<std::size_t>(i)];
                DrawLineEx(Add(c, Scale(Sub(e, c), 0.25f)), Add(c, Scale(Sub(e, c), 0.8f)), 1.8f, Dim(Color{86, 58, 34, 255}, a));
            }
            // Stones and a few grass tufts on it.
            for (int i = 0; i < 4; ++i) {
                const Vector2 st = Add(c, Scale(FromAngle(w.angle + static_cast<float>(i) * 1.7f), r * (0.2f + 0.45f * Hash01(w.seed + 9u, i))));
                const float sr = r * (0.1f + 0.08f * Hash01(w.seed + 17u, i));
                DrawCircleV({st.x, st.y + sr * 0.3f}, sr, Dim(Color{70, 66, 62, 255}, a));
                DrawCircleV(st, sr, Dim(Color{150, 146, 138, 255}, a));
                DrawCircleV({st.x - sr * 0.3f, st.y - sr * 0.35f}, sr * 0.4f, Dim(Color{196, 192, 184, 255}, a));
            }
            for (int i = 0; i < 2; ++i) {
                const Vector2 g = Add(c, Scale(FromAngle(w.angle + 0.8f + static_cast<float>(i) * 3.0f), r * 0.55f));
                for (int k = -1; k <= 1; ++k)
                    DrawLineEx(g, Add(g, {static_cast<float>(k) * r * 0.05f, -r * 0.13f}), 1.8f, Dim(Color{98, 146, 62, 255}, a));
            }
            Outline(top, 2.2f, Dim(Color{60, 40, 24, 255}, a));
        }
    }
}

}  // namespace elymon
