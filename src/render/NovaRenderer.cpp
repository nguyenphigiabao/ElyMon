// Starfall Nova (Starfall Glaive, reworked 2026-12-22): the star that bursts over the ground it breaks
// (render/ScarRenderer). Reads state only.
#include <algorithm>
#include <cmath>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/Shapes.h"
#include "render/NovaScar.h"
#include "render/WorldRenderer.h"
#include "rlgl.h"
#include "systems/WeaponVfx.h"

namespace elymon {

using namespace elymon::math;

namespace {

constexpr Color kStarBlue{64, 168, 255, 255};
constexpr Color kStarCyan{120, 232, 255, 255};
constexpr Color kStarWhite{236, 252, 255, 255};
constexpr Color kStarGold{255, 214, 116, 255};
constexpr Color kStarViolet{126, 92, 255, 255};

float Hash(float n) {
    const float s = std::sin(n * 91.7f + 1.3f) * 43758.5453f;
    return s - std::floor(s);
}
float Seg(float t, float a, float b) { return Clamp((t - a) / (b - a), 0.0f, 1.0f); }
float EaseOut(float t) { return 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t); }

void Put(Vector2 p, Color c) {
    rlColor4ub(c.r, c.g, c.b, c.a);
    rlVertex2f(p.x, p.y);
}
// A triangle with a colour per corner, seen from both sides.
void Tri(Vector2 a, Vector2 b, Vector2 c, Color ca, Color cb, Color cc) {
    rlBegin(RL_TRIANGLES);
    Put(a, ca); Put(b, cb); Put(c, cc);
    Put(a, ca); Put(c, cc); Put(b, cb);
    rlEnd();
}
void Quad(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color ca, Color cb, Color cc, Color cd) {
    Tri(a, b, c, ca, cb, cc);
    Tri(a, c, d, ca, cc, cd);
}

}  // namespace

// The burst itself. under = the pressure front rolling over the ground, below everyone; otherwise the light above them.
void WorldRenderer::DrawNovaBlast(const GameSession& session, bool under) const {
    const GameSession::NovaBlast& n = session.LastNova();
    if (n.age > 0.8f) return;
    const float t = n.age, s0 = n.seed;
    const float R = GetWeaponDef(WeaponKind::StarfallGlaive).chargedAoe;
    if (under) {
        // Three uneven shells at different speeds: dark violet behind, blue, a thin white-hot edge in front.
        struct Shell { float start, life, reach, depth, alpha, rough; Color back, front; bool add; };
        static constexpr Shell kShells[4] = {
            {0.05f, 0.55f, 0.94f, 0.62f, 0.62f, 0.10f, {30, 20, 84, 255}, {74, 54, 190, 255}, false},
            {0.03f, 0.58f, 1.00f, 0.46f, 0.72f, 0.075f, {40, 90, 230, 255}, {70, 190, 255, 255}, true},
            {0.14f, 0.55f, 0.72f, 0.40f, 0.50f, 0.12f, {120, 70, 20, 255}, {255, 206, 104, 255}, true},
            {0.00f, 0.42f, 1.05f, 0.16f, 0.95f, 0.055f, {110, 226, 255, 255}, {240, 253, 255, 255}, true},
        };
        constexpr int kSteps = 84;
        for (int i = 0; i < 4; ++i) {
            const Shell& sh = kShells[i];
            const float k = Seg(t, sh.start, sh.start + sh.life);
            if (t <= sh.start || k >= 1.0f) continue;
            const float r = R * sh.reach * EaseOut(k), alpha = sh.alpha * std::min(1.0f, k * 10.0f) * (1.0f - k) * (1.0f - k);
            const float phase = s0 + static_cast<float>(i) * 2.1f;
            auto rough = [&](float a) {
                return std::sin(a * 5.0f + phase * 3.0f + t * 4.0f) * 0.45f + std::sin(a * 11.0f - phase * 5.0f - t * 6.0f) * 0.33f + std::sin(a * 23.0f + phase * 7.0f) * 0.22f;
            };
            if (sh.add) BeginBlendMode(BLEND_ADDITIVE);
            for (int j = 0; j < kSteps; ++j) {
                const float a0 = static_cast<float>(j) * 2.0f * kPi / kSteps, a1 = static_cast<float>(j + 1) * 2.0f * kPi / kSteps;
                auto ring = [&](float a, float in) {
                    const float edge = r * (1.0f + sh.rough * rough(a));
                    return Add(n.at, Scale(FromAngle(a), std::max(0.0f, edge - r * sh.depth * in * (1.0f + 0.5f * rough(a * 2.0f + 1.0f)))));
                };
                const Color f = gfx::WithAlpha(sh.front, alpha), m = gfx::WithAlpha(sh.back, alpha * 0.55f), z = gfx::WithAlpha(sh.back, 0.0f);
                Quad(ring(a0, 0.0f), ring(a1, 0.0f), ring(a1, 0.34f), ring(a0, 0.34f), f, f, m, m);
                Quad(ring(a0, 0.34f), ring(a1, 0.34f), ring(a1, 1.0f), ring(a0, 1.0f), m, m, z, z);
            }
            if (sh.add) EndBlendMode();
        }
        return;
    }
    BeginBlendMode(BLEND_ADDITIVE);
    // Rays of a bursting star: every one its own length, width and colour, racing outwards and thinning.
    constexpr int kRays = 38;
    for (int i = 0; i < kRays; ++i) {
        const float f = s0 + static_cast<float>(i) * 1.37f;
        const float life = 0.26f + 0.24f * Hash(f * 1.7f);
        const float k = t / life;
        if (k >= 1.0f) continue;
        const float a = (static_cast<float>(i) + 0.9f * Hash(f)) * 2.0f * kPi / kRays;
        const float len = R * (0.42f + 0.72f * Hash(f * 2.3f) * Hash(f * 3.1f) + 0.18f * Hash(f * 5.3f));
        const float tip = 30.0f + len * EaseOut(std::min(1.0f, k * 1.35f)), tail = 26.0f + (tip - 30.0f) * std::sqrt(k) * 0.80f;  // it leaves the middle at once
        const float w = (5.0f + 13.0f * Hash(f * 4.1f)) * (1.0f - k);
        const Color c = i % 5 == 1 ? kStarGold : i % 5 == 3 ? kStarViolet : kStarCyan;
        const Vector2 d = FromAngle(a), m{-d.y, d.x};
        const float body = Lerp(tail, tip, 0.22f);
        const Vector2 A = Add(n.at, Scale(d, tail)), B = Add(n.at, Scale(d, body)), T = Add(n.at, Scale(d, tip));
        const Vector2 L = Add(B, Scale(m, w)), Q = Sub(B, Scale(m, w));
        const Color hot = gfx::WithAlpha(kStarWhite, 0.95f * (1.0f - k * k)), edge = gfx::WithAlpha(c, 0.42f * (1.0f - k)), none = gfx::WithAlpha(c, 0.0f);
        Tri(A, L, B, none, edge, hot);
        Tri(A, B, Q, none, hot, edge);
        Tri(L, T, B, edge, none, hot);
        Tri(Q, B, T, edge, hot, none);
    }
    // The star itself: a flash that is gone before anyone can hide in it, and one long four-pointed flare.
    const float flash = 1.0f - Seg(t, 0.02f, 0.10f);
    if (flash > 0.0f) {
        DrawCircleGradient(n.at, R * (0.34f + 0.5f * Seg(t, 0.0f, 0.14f)), gfx::WithAlpha(kStarWhite, 0.85f * flash), gfx::WithAlpha(kStarBlue, 0.0f));
    }
    const float flare = 1.0f - Seg(t, 0.06f, 0.40f);
    if (flare > 0.0f) {
        for (int i = 0; i < 4; ++i) {
            const Vector2 d = FromAngle(static_cast<float>(i) * kPi * 0.5f), m{-d.y, d.x};
            const float len = R * (i % 2 == 0 ? 1.22f : 0.92f) * EaseOut(Seg(t, 0.0f, 0.09f)), w = 15.0f * flare;
            const Vector2 L = Add(n.at, Scale(m, w)), Q = Sub(n.at, Scale(m, w)), T = Add(n.at, Scale(d, len));
            const Color hot = gfx::WithAlpha(i % 2 == 0 ? kStarWhite : kStarGold, 0.8f * flare), none = gfx::WithAlpha(kStarCyan, 0.0f);
            Tri(L, T, n.at, none, none, hot);
            Tri(Q, n.at, T, none, hot, none);
        }
    }
    EndBlendMode();
}

}  // namespace elymon
