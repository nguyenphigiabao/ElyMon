// Player Equipment art (2026-12-14): the five armour sets as layered top-down sprites, plus their icons.
// Same language as the explorer (gfx/ProceduralArt.cpp): flat cel tones, overhead key light (centre lit, flanks
// shaded), one ink outline #2B1D1A; crystals are split into a lit and a shaded half. Each set has its own shapes,
// not a recolour: leather straps and goggles, knight lames and plume, royal crown, wings and cape, elemental
// crystal crest and visor, celestial crystal crown, wings and pauldrons.
#include "gfx/ArmorArt.h"

#include <cmath>
#include <functional>
#include <vector>

#include "core/MathUtils.h"
#include "gfx/ItemArt.h"
#include "gfx/ProceduralArt.h"
#include "gfx/Shapes.h"

namespace elymon {

using namespace elymon::math;
using namespace elymon::gfx;

namespace sprites {
std::string ArmorLayer(ArmorSet set, const char* part) {
    static const char* kNames[] = {"none", "leather", "knight", "guardian", "elemental", "celestial"};
    return std::string("player/armor/") + kNames[static_cast<int>(set)] + "_" + part;
}
}  // namespace sprites

namespace {

constexpr Color kInk{43, 29, 26, 255};

// A painter frame: coordinates in units `u` (the explorer's radius for world layers, the icon radius for icons).
struct F {
    const BakeCanvas& c;
    float u;
    float ink;        // outline width (art units)
    Vector2 light;    // where the light comes from, in frame units (world: the body centre; icons: top left)
    Vector2 P(float x, float y) const { return c.P(x * u, y * u); }
    Vector2 P(Vector2 v) const { return P(v.x, v.y); }
    float L(float r) const { return c.S(r * u); }
    float W(float w) const { return c.S(w); }
};

std::vector<Vector2> Map(const F& f, const std::vector<Vector2>& pts, int smooth) {
    std::vector<Vector2> out;
    out.reserve(pts.size());
    for (const Vector2& p : pts) out.push_back(f.P(p));
    return smooth > 0 ? SmoothClosed(out, smooth) : out;
}

// An inked plate with cel shading: a shaded rim, the base tone pulled towards the light, a small highlight.
std::vector<Vector2> Plate(const F& f, const std::vector<Vector2>& ptsR, Color base, int smooth = 0, float highlight = 0.38f) {
    const auto pts = Map(f, ptsR, smooth);
    const Vector2 c = Centroid(pts);
    FillFan(c, OffsetPolygon(pts, f.W(f.ink)), kInk);
    FillFan(c, pts, ShadowTone(base, 0.6f));
    const Vector2 toward = Add(c, Scale(Sub(f.P(f.light), c), 0.22f));
    FillFan(c, ScaleAbout(pts, toward, 0.8f), base);
    if (highlight > 0.0f) {
        const Vector2 hl = Add(c, Scale(Sub(f.P(f.light), c), 0.4f));
        FillFan(hl, ScaleAbout(pts, hl, highlight), LightTone(base, 0.55f));
    }
    return pts;
}

void Flat(const F& f, const std::vector<Vector2>& ptsR, Color color, int smooth = 0) {
    const auto pts = Map(f, ptsR, smooth);
    FillFan(Centroid(pts), pts, color);
}

std::vector<Vector2> Ellipse(float x, float y, float rx, float ry, float rot = 0.0f, int n = 28) {
    std::vector<Vector2> out;
    for (int i = 0; i < n; ++i) {
        const float a = kTau * static_cast<float>(i) / static_cast<float>(n);
        const Vector2 v{std::cos(a) * rx, std::sin(a) * ry};
        out.push_back({x + v.x * std::cos(rot) - v.y * std::sin(rot), y + v.x * std::sin(rot) + v.y * std::cos(rot)});
    }
    return out;
}

void Line(const F& f, float x0, float y0, float x1, float y1, float w, Color color, bool inked = false) {
    const Vector2 a = f.P(x0, y0), b = f.P(x1, y1);
    if (inked) {
        DrawLineEx(a, b, f.W(w + f.ink * 2.0f), kInk);
        DrawCircleV(a, f.W(w * 0.5f + f.ink), kInk);
        DrawCircleV(b, f.W(w * 0.5f + f.ink), kInk);
    }
    DrawLineEx(a, b, f.W(w), color);
    DrawCircleV(a, f.W(w * 0.5f), color);
    DrawCircleV(b, f.W(w * 0.5f), color);
}

void Spot(const F& f, float x, float y, float r, Color color, bool inked = false) {
    if (inked) DrawCircleV(f.P(x, y), f.L(r) + f.W(f.ink), kInk);
    DrawCircleV(f.P(x, y), f.L(r), color);
}

// A crystal: a kite from `base` to `tip`, the half facing the light lit, a glint near the tip.
void Crystal(const F& f, Vector2 base, Vector2 tip, float width, Color lit, Color shade) {
    const Vector2 d = Sub(tip, base);
    const float len = Length(d);
    if (len <= 0.0f) return;
    const Vector2 n{-d.y / len, d.x / len};
    const Vector2 waist = Add(base, Scale(d, 0.3f));
    const Vector2 s1 = Add(waist, Scale(n, width * 0.5f)), s2 = Sub(waist, Scale(n, width * 0.5f));
    const std::vector<Vector2> kite = Map(f, {base, s1, tip, s2}, 0);
    FillFan(Centroid(kite), OffsetPolygon(kite, f.W(f.ink)), kInk);
    // The side towards the light gets the lit tone.
    const bool firstLit = math::Dot(n, Sub(f.light, waist)) > 0.0f;
    FillTriangle(f.P(base), f.P(s1), f.P(tip), firstLit ? lit : shade);
    FillTriangle(f.P(base), f.P(tip), f.P(s2), firstLit ? shade : lit);
    const Vector2 g0 = Add(Add(base, Scale(d, 0.5f)), Scale(n, (firstLit ? 0.16f : -0.16f) * width));
    const Vector2 g1 = Add(Add(base, Scale(d, 0.82f)), Scale(n, (firstLit ? 0.05f : -0.05f) * width));
    DrawLineEx(f.P(g0), f.P(g1), f.W(f.ink * 0.55f), WHITE);
}

// Arc polyline (radians), for rims and energy lines.
void Arc(const F& f, float cx, float cy, float r, float a0, float a1, float w, Color color) {
    const int n = 18;
    for (int i = 0; i < n; ++i) {
        const float t0 = a0 + (a1 - a0) * static_cast<float>(i) / n, t1 = a0 + (a1 - a0) * static_cast<float>(i + 1) / n;
        DrawLineEx(f.P(cx + std::cos(t0) * r, cy + std::sin(t0) * r), f.P(cx + std::cos(t1) * r, cy + std::sin(t1) * r), f.W(w), color);
    }
}

// Set palettes.
struct Pal {
    Color base, dark, trim, accent, glow;
};
Pal PalOf(ArmorSet s) {
    switch (s) {
        case ArmorSet::Leather: return {{156, 100, 58, 255}, {110, 68, 40, 255}, {230, 196, 140, 255}, {96, 152, 78, 255}, {120, 196, 190, 255}};
        case ArmorSet::Knight: return {{184, 194, 208, 255}, {116, 126, 146, 255}, {44, 66, 132, 255}, {86, 116, 196, 255}, {255, 255, 255, 255}};
        case ArmorSet::Guardian: return {{240, 190, 66, 255}, {178, 124, 36, 255}, {244, 242, 234, 255}, {196, 38, 54, 255}, {90, 150, 255, 255}};
        case ArmorSet::Elemental: return {{156, 176, 212, 255}, {82, 96, 140, 255}, {138, 92, 222, 255}, {90, 200, 255, 255}, {120, 236, 255, 255}};
        case ArmorSet::Celestial: return {{230, 238, 255, 255}, {150, 168, 222, 255}, {255, 212, 110, 255}, {176, 140, 255, 255}, {170, 240, 255, 255}};
        default: return {WHITE, GRAY, WHITE, WHITE, WHITE};
    }
}
// Crystal tones: lit / shaded.
constexpr Color kCrysLit{206, 244, 255, 255}, kCrysShade{96, 160, 232, 255};
constexpr Color kAmethystLit{222, 196, 255, 255}, kAmethystShade{124, 82, 214, 255};

// ---------------------------------------------------------------------------------------------
// World layers (frame unit = the explorer's radius, facing +X)
// ---------------------------------------------------------------------------------------------
void Helmet(const F& f, ArmorSet s) {
    const Pal p = PalOf(s);
    switch (s) {
        case ArmorSet::Leather: {
            // Aviator cap over the back of the head, ear flaps with a chin strap, brass goggles pushed up.
            std::vector<Vector2> cap;
            for (int i = 0; i <= 20; ++i) {
                const float a = Lerp(1.30f, kTau - 1.30f, static_cast<float>(i) / 20.0f);
                cap.push_back({std::cos(a) * 1.05f, std::sin(a) * 1.05f});
            }
            for (Vector2 v : {Vector2{0.30f, -0.62f}, Vector2{0.24f, -0.2f}, Vector2{0.24f, 0.2f}, Vector2{0.30f, 0.62f}}) cap.push_back(v);
            Plate(f, cap, p.base, 1);
            Line(f, -0.96f, 0.0f, 0.18f, 0.0f, 2.0f, p.trim);  // stitched seam down the crown
            for (float y : {-1.0f, 1.0f}) {
                Arc(f, 0.0f, 0.0f, 0.72f, kPi * 0.62f * y + (y < 0 ? 0.0f : 0.0f), kPi * 0.95f * y, 1.6f, p.trim);
                Plate(f, Ellipse(-0.02f, 1.0f * y, 0.3f, 0.22f), p.dark, 0, 0.3f);
                Line(f, 0.12f, 0.98f * y, 0.42f, 0.72f * y, 3.2f, p.dark, true);  // chin strap
                Spot(f, 0.42f, 0.72f * y, 0.07f, Color{226, 186, 92, 255}, true);
            }
            Line(f, 0.16f, -0.86f, 0.16f, 0.86f, 4.0f, Color{70, 48, 34, 255}, true);  // goggle band
            for (float y : {-0.33f, 0.33f}) {
                Spot(f, 0.16f, y, 0.22f, Color{204, 156, 70, 255}, true);
                Spot(f, 0.16f, y, 0.15f, Color{88, 168, 170, 255});
                Spot(f, 0.11f, y - 0.05f, 0.05f, WHITE);
            }
            // A green feather tucked into the strap: the explorer's sprout colour.
            const auto leaf = MakeLeaf(f.P(-0.1f, -0.92f), kPi * 0.88f, f.L(0.95f), f.L(0.3f), 10);
            FillFan(Centroid(leaf), OffsetPolygon(leaf, f.W(f.ink * 0.7f)), kInk);
            FillFan(Centroid(leaf), leaf, p.accent);
            break;
        }
        case ArmorSet::Knight: {
            // Great helm: a full steel dome, a visor with an eye slit, a ridge and a long navy plume.
            Plate(f, Ellipse(0.0f, 0.0f, 1.08f, 1.08f, 0.0f, 40), p.base);
            Plate(f, {{0.30f, -0.8f}, {0.72f, -0.64f}, {1.0f, -0.26f}, {1.05f, 0.0f}, {1.0f, 0.26f}, {0.72f, 0.64f}, {0.30f, 0.8f}, {0.42f, 0.0f}},
                  Shade(p.base, 0.9f), 1, 0.3f);
            Flat(f, {{0.50f, -0.6f}, {0.62f, -0.6f}, {0.62f, 0.6f}, {0.50f, 0.6f}}, Color{24, 22, 30, 255});
            for (float y : {-0.22f, 0.0f, 0.22f}) Spot(f, 0.84f, y, 0.045f, Color{30, 28, 36, 255});
            Line(f, -1.0f, 0.0f, 0.98f, 0.0f, 5.0f, LightTone(p.base, 0.6f), true);
            for (int i = 0; i < 9; ++i) {
                const float a = kPi * 0.42f + kPi * 1.16f * static_cast<float>(i) / 8.0f;
                Spot(f, std::cos(a) * 0.93f, std::sin(a) * 0.93f, 0.055f, p.dark, true);
            }
            const auto plume = MakeLeaf(f.P(0.05f, 0.0f), kPi, f.L(1.95f), f.L(0.62f), 16);
            FillFan(Centroid(plume), OffsetPolygon(plume, f.W(f.ink)), kInk);
            FillFan(Centroid(plume), plume, p.trim);
            const auto inner = MakeLeaf(f.P(-0.1f, 0.0f), kPi, f.L(1.55f), f.L(0.3f), 12);
            FillFan(Centroid(inner), inner, p.accent);
            for (float t : {0.3f, 0.6f, 0.9f, 1.2f}) {
                Line(f, -t, 0.0f, -t - 0.28f, 0.2f, 1.6f, Shade(p.trim, 0.7f));
                Line(f, -t, 0.0f, -t - 0.28f, -0.2f, 1.6f, Shade(p.trim, 0.7f));
            }
            break;
        }
        case ArmorSet::Guardian: {
            // Royal helm: white-and-gold, open face with a gold nose guard, white wings, a gold crown on top.
            for (float y : {-1.0f, 1.0f}) {  // wings first (under the helm)
                for (int k = 0; k < 3; ++k) {
                    const float off = static_cast<float>(k) * 0.16f;
                    const auto feather = MakeLeaf(f.P(-0.1f - off, 0.82f * y), kPi + (0.62f - off * 0.6f) * y, f.L(0.95f - off * 0.9f),
                                                  f.L(0.28f), 10);
                    FillFan(Centroid(feather), OffsetPolygon(feather, f.W(f.ink)), kInk);
                    FillFan(Centroid(feather), feather, k == 0 ? p.trim : Shade(p.trim, 0.86f));
                }
            }
            std::vector<Vector2> helm;
            for (int i = 0; i <= 24; ++i) {
                const float a = Lerp(0.72f, kTau - 0.72f, static_cast<float>(i) / 24.0f);
                helm.push_back({std::cos(a) * 1.07f, std::sin(a) * 1.07f});
            }
            for (Vector2 v : {Vector2{0.4f, -0.62f}, Vector2{0.3f, -0.26f}, Vector2{0.3f, 0.26f}, Vector2{0.4f, 0.62f}}) helm.push_back(v);
            Plate(f, helm, p.trim, 1);
            Line(f, 0.24f, -0.64f, 0.42f, -0.62f, 5.0f, p.base, true);
            Line(f, 0.24f, 0.64f, 0.42f, 0.62f, 5.0f, p.base, true);
            Line(f, 0.22f, 0.0f, 0.94f, 0.0f, 5.5f, p.base, true);  // nose guard
            // Crown: five gold points rising from a band round the crown of the helm (seen from above).
            Arc(f, -0.16f, 0.0f, 0.56f, 0.0f, kTau, 7.0f, kInk);
            Arc(f, -0.16f, 0.0f, 0.56f, 0.0f, kTau, 4.6f, p.base);
            for (int i = 0; i < 5; ++i) {
                const float a = kTau * static_cast<float>(i) / 5.0f;
                Crystal(f, {-0.16f + std::cos(a) * 0.5f, std::sin(a) * 0.5f}, {-0.16f + std::cos(a) * 0.9f, std::sin(a) * 0.9f}, 0.3f,
                        LightTone(p.base, 0.6f), p.dark);
            }
            Spot(f, 0.52f, 0.0f, 0.1f, p.accent, true);  // brow gem
            Spot(f, 0.5f, -0.03f, 0.035f, WHITE);
            break;
        }
        case ArmorSet::Elemental: {
            // Crystal-crested helm with a glowing V visor and energy lines round the sides.
            Plate(f, Ellipse(0.0f, 0.0f, 1.06f, 1.06f, 0.0f, 40), p.base);
            for (float y : {-1.0f, 1.0f}) Plate(f, {{-0.1f, 0.78f * y}, {-0.62f, 0.86f * y}, {-0.86f, 0.52f * y}, {-0.36f, 0.5f * y}}, p.dark, 0, 0.2f);
            Plate(f, {{0.32f, -0.82f}, {0.86f, -0.56f}, {1.08f, 0.0f}, {0.86f, 0.56f}, {0.32f, 0.82f}, {0.5f, 0.0f}}, p.dark, 0, 0.25f);
            Line(f, 0.55f, -0.56f, 0.88f, 0.0f, 5.0f, p.accent);
            Line(f, 0.55f, 0.56f, 0.88f, 0.0f, 5.0f, p.accent);
            Line(f, 0.57f, -0.52f, 0.86f, 0.0f, 1.8f, WHITE);
            Line(f, 0.57f, 0.52f, 0.86f, 0.0f, 1.8f, WHITE);
            Arc(f, 0.0f, 0.0f, 0.8f, 1.1f, 2.5f, 2.2f, p.accent);
            Arc(f, 0.0f, 0.0f, 0.8f, -2.5f, -1.1f, 2.2f, p.accent);
            Crystal(f, {0.3f, 0.0f}, {-0.45f, 0.0f}, 0.32f, kAmethystLit, kAmethystShade);
            Crystal(f, {-0.2f, 0.0f}, {-1.12f, 0.0f}, 0.38f, kAmethystLit, kAmethystShade);
            Spot(f, 0.4f, 0.0f, 0.13f, p.accent, true);
            Spot(f, 0.37f, -0.03f, 0.05f, WHITE);
            break;
        }
        case ArmorSet::Celestial: {
            // A crown of long crystal spikes (a halo round the head), pearl dome, gold circlet, a crystal mask
            // with glowing eyes and a star on the brow. The silhouette is the widest of all helmets.
            const float spikes[][3] = {{1.55f, 1.8f, 0.36f}, {2.3f, 1.95f, 0.36f}, {kPi, 2.1f, 0.42f}};
            for (const auto& sp : spikes) {
                for (float sgn : {-1.0f, 1.0f}) {
                    if (sp[0] == kPi && sgn > 0.0f) continue;
                    const float a = sp[0] * sgn;
                    const bool violet = sp[0] == 2.3f;
                    Crystal(f, {std::cos(a) * 0.7f, std::sin(a) * 0.7f}, {std::cos(a) * sp[1], std::sin(a) * sp[1]}, sp[2],
                            violet ? kAmethystLit : kCrysLit, violet ? kAmethystShade : kCrysShade);
                }
            }
            Plate(f, Ellipse(0.0f, 0.0f, 1.04f, 1.04f, 0.0f, 40), p.base);
            for (int i = 0; i < 6; ++i) {  // faceted dome
                const float a0 = kTau * static_cast<float>(i) / 6.0f + 0.3f, a1 = a0 + kTau / 12.0f;
                FillTriangle(f.P(-0.08f, 0.0f), f.P(std::cos(a0) * 0.86f, std::sin(a0) * 0.86f), f.P(std::cos(a1) * 0.86f, std::sin(a1) * 0.86f),
                             i % 2 ? Color{196, 214, 255, 255} : Color{214, 200, 255, 255});
            }
            Arc(f, 0.0f, 0.0f, 0.92f, 0.85f, kTau - 0.85f, 5.0f, p.trim);
            Plate(f, {{0.38f, -0.64f}, {0.84f, -0.5f}, {1.06f, 0.0f}, {0.84f, 0.5f}, {0.38f, 0.64f}, {0.5f, 0.0f}}, Color{188, 226, 255, 255}, 0,
                  0.3f);
            Line(f, 0.5f, 0.0f, 1.04f, 0.0f, 1.6f, Color{120, 170, 230, 255});
            for (float y : {-1.0f, 1.0f}) {
                Line(f, 0.6f, 0.36f * y, 0.78f, 0.2f * y, 5.0f, Color{90, 214, 255, 255});
                Line(f, 0.61f, 0.34f * y, 0.77f, 0.21f * y, 2.0f, WHITE);
            }
            const auto star = MakeStar(f.P(0.16f, 0.0f), 4, f.L(0.3f), f.L(0.11f), 0.0f, 1.4f, 64);
            FillFan(Centroid(star), OffsetPolygon(star, f.W(f.ink)), kInk);
            FillFan(Centroid(star), star, p.trim);
            Spot(f, 0.16f, 0.0f, 0.07f, WHITE);
            break;
        }
        default: break;
    }
}

void Torso(const F& f, ArmorSet s) {
    const Pal p = PalOf(s);
    switch (s) {
        case ArmorSet::Leather: {
            // Explorer's pack (rolled blanket, lantern) and stitched leather shoulder pads with straps.
            Plate(f, {{-0.5f, -0.64f}, {-1.3f, -0.58f}, {-1.3f, 0.58f}, {-0.5f, 0.64f}}, p.base, 2);
            Flat(f, {{-0.9f, -0.5f}, {-1.24f, -0.46f}, {-1.24f, 0.46f}, {-0.9f, 0.5f}}, p.dark, 1);
            Line(f, -1.08f, -0.78f, -1.08f, 0.78f, 14.0f, Color{196, 170, 120, 255}, true);  // rolled blanket
            Line(f, -1.08f, -0.78f, -1.08f, 0.78f, 4.0f, Color{220, 198, 150, 255});
            for (float y : {-0.36f, 0.36f}) Line(f, -1.28f, y, -0.86f, y, 4.5f, p.dark);
            Spot(f, -1.2f, 0.0f, 0.09f, Color{226, 186, 92, 255}, true);
            Plate(f, {{-0.8f, -0.92f}, {-1.04f, -0.9f}, {-1.04f, -0.62f}, {-0.8f, -0.62f}}, Color{226, 186, 92, 255}, 0, 0.0f);  // lantern
            Spot(f, -0.92f, -0.77f, 0.08f, Color{255, 236, 150, 255});
            for (float y : {-1.0f, 1.0f}) {
                Line(f, -0.2f, 0.86f * y, -0.62f, 0.5f * y, 5.0f, p.dark, true);
                Plate(f, Ellipse(-0.06f, 1.0f * y, 0.44f, 0.31f, 0.15f * y), p.base);
                Arc(f, -0.06f, 1.0f * y, 0.27f, 0.0f, kTau, 1.4f, p.trim);
                Spot(f, 0.18f, 1.0f * y, 0.05f, Color{226, 186, 92, 255}, true);
            }
            break;
        }
        case ArmorSet::Knight: {
            // Navy tabard hanging behind, a riveted backplate, and three steel lames on each shoulder.
            Plate(f, {{-0.85f, -0.62f}, {-1.7f, -0.74f}, {-1.86f, 0.0f}, {-1.7f, 0.74f}, {-0.85f, 0.62f}}, p.trim, 1, 0.2f);
            Line(f, -1.18f, 0.0f, -1.7f, 0.0f, 6.0f, Color{230, 232, 240, 255});  // white cross on the tabard
            Line(f, -1.42f, -0.24f, -1.42f, 0.24f, 6.0f, Color{230, 232, 240, 255});
            Plate(f, {{-0.42f, -0.84f}, {-1.12f, -0.74f}, {-1.3f, 0.0f}, {-1.12f, 0.74f}, {-0.42f, 0.84f}}, p.base, 1);
            Line(f, -0.5f, 0.0f, -1.22f, 0.0f, 3.5f, LightTone(p.base, 0.5f));
            for (float y : {-0.6f, 0.6f}) Spot(f, -1.0f, y, 0.05f, p.dark, true);
            for (float y : {-1.0f, 1.0f}) {
                for (int k = 2; k >= 0; --k) {
                    const float kk = static_cast<float>(k);
                    Plate(f, Ellipse(-0.06f - 0.07f * kk, (0.9f + 0.17f * kk) * y, 0.52f - 0.06f * kk, 0.27f - 0.03f * kk, 0.1f * y), p.base, 0, 0.3f);
                    Spot(f, 0.2f - 0.08f * kk, (0.9f + 0.17f * kk) * y, 0.04f, p.dark);
                }
            }
            break;
        }
        case ArmorSet::Guardian: {
            // Big gold pauldrons with white trim, three flutes, spikes on the rim and a red gem; a white fur collar
            // (the cape is its own layer).
            Plate(f, Ellipse(-0.56f, 0.0f, 0.34f, 1.0f, 0.0f, 32), p.trim, 0, 0.3f);
            for (int i = 0; i < 9; ++i) Spot(f, -0.66f, -0.84f + 0.21f * static_cast<float>(i), 0.12f, Shade(p.trim, 0.9f));
            for (float y : {-1.0f, 1.0f}) {
                Plate(f, {{0.22f, 0.9f * y}, {0.02f, 1.62f * y}, {-0.64f, 1.58f * y}, {-0.74f, 0.92f * y}}, p.trim, 2, 0.3f);
                Plate(f, {{0.3f, 0.78f * y}, {0.1f, 1.44f * y}, {-0.58f, 1.42f * y}, {-0.66f, 0.8f * y}}, p.base, 2);
                for (float x : {0.04f, -0.2f, -0.44f}) Line(f, x, 0.94f * y, x - 0.04f, 1.34f * y, 1.6f, p.dark);
            }
            break;
        }
        case ArmorSet::Elemental: {
            // Angular silver backplate with a crystal spine and a glowing core; angular pauldrons with crystals.
            Crystal(f, {-0.66f, 0.0f}, {-1.48f, 0.0f}, 0.4f, kAmethystLit, kAmethystShade);
            Plate(f, {{-0.42f, -0.72f}, {-0.86f, -0.9f}, {-1.12f, -0.52f}, {-1.12f, 0.52f}, {-0.86f, 0.9f}, {-0.42f, 0.72f}}, p.base);
            Line(f, -0.5f, -0.66f, -1.04f, -0.46f, 2.2f, p.accent);
            Line(f, -0.5f, 0.66f, -1.04f, 0.46f, 2.2f, p.accent);
            Spot(f, -0.78f, 0.0f, 0.22f, p.dark, true);
            Spot(f, -0.78f, 0.0f, 0.16f, p.accent);
            Spot(f, -0.8f, -0.03f, 0.07f, WHITE);
            for (float y : {-1.0f, 1.0f}) {
                Plate(f, {{0.28f, 0.8f * y}, {0.1f, 1.3f * y}, {-0.16f, 1.44f * y}, {-0.5f, 1.36f * y}, {-0.64f, 0.84f * y}}, p.base);
                Line(f, 0.2f, 0.86f * y, 0.02f, 1.3f * y, 2.0f, p.accent);
                Crystal(f, {-0.06f, 1.05f * y}, {-0.36f, 1.2f * y}, 0.2f, kCrysLit, kCrysShade);
            }
            break;
        }
        case ArmorSet::Celestial: {
            // Crystal wings sweeping back, a pearl back plate with a golden star core, crystal-cluster pauldrons.
            const float wings[][5] = {{-0.6f, 0.34f, -2.15f, 1.28f, 0.44f}, {-0.55f, 0.6f, -1.6f, 1.6f, 0.34f}, {-0.7f, 0.12f, -2.2f, 0.56f, 0.36f}};
            for (int w = 0; w < 2; ++w) {
                for (float y : {-1.0f, 1.0f}) {
                    const bool violet = w == 1;
                    Crystal(f, {wings[w][0], wings[w][1] * y}, {wings[w][2], wings[w][3] * y}, wings[w][4], violet ? kAmethystLit : kCrysLit,
                            violet ? kAmethystShade : kCrysShade);
                }
            }
            Crystal(f, {-0.6f, 0.0f}, {-1.85f, 0.0f}, 0.42f, kCrysLit, kCrysShade);
            Plate(f, Ellipse(-0.62f, 0.0f, 0.42f, 0.8f, 0.0f, 32), p.base);
            Arc(f, -0.62f, 0.0f, 0.36f, -1.2f, 1.2f, 3.2f, p.trim);
            const auto star = MakeStar(f.P(-0.74f, 0.0f), 4, f.L(0.36f), f.L(0.13f), 0.0f, 1.4f, 64);
            FillFan(Centroid(star), OffsetPolygon(star, f.W(f.ink)), kInk);
            FillFan(Centroid(star), star, p.trim);
            Spot(f, -0.74f, 0.0f, 0.14f, p.glow, true);
            Spot(f, -0.76f, -0.03f, 0.06f, WHITE);
            for (float y : {-1.0f, 1.0f}) {
                Crystal(f, {-0.12f, 1.12f * y}, {-0.3f, 1.8f * y}, 0.36f, kAmethystLit, kAmethystShade);
                Plate(f, Ellipse(-0.08f, 1.0f * y, 0.48f, 0.32f, 0.12f * y), p.base);
                Arc(f, -0.08f, 1.0f * y, 0.3f, 0.0f, kTau, 3.0f, p.trim);
                Spot(f, -0.08f, 1.0f * y, 0.09f, p.glow, true);
            }
            break;
        }
        default: break;
    }
}

// Knight tabard tail and Guardian royal cape: their own layer, so they sway behind the explorer.
void Cape(const F& f, ArmorSet s) {
    const Pal p = PalOf(s);
    if (s == ArmorSet::Guardian) {
        Plate(f, {{-0.4f, -0.98f}, {-1.05f, -1.2f}, {-2.1f, -1.3f}, {-2.28f, 0.0f}, {-2.1f, 1.3f}, {-1.05f, 1.2f}, {-0.4f, 0.98f}}, p.accent, 2, 0.25f);
        for (float y : {-0.7f, 0.0f, 0.7f}) Line(f, -1.0f, y * 1.2f, -2.05f, y * 1.55f, 3.5f, Shade(p.accent, 0.7f));
        Arc(f, -0.4f, 0.0f, 1.75f, kPi - 0.62f, kPi + 0.62f, 5.0f, p.base);  // gold hem
        const auto sun = MakeStar(f.P(-1.45f, 0.0f), 8, f.L(0.38f), f.L(0.24f), 0.0f, 1.2f, 96);
        FillFan(Centroid(sun), OffsetPolygon(sun, f.W(f.ink)), kInk);
        FillFan(Centroid(sun), sun, p.base);
        Spot(f, -1.45f, 0.0f, 0.16f, p.trim, true);
        Spot(f, -1.45f, 0.0f, 0.08f, p.accent);
    }
}

// Pants: hip plates (tassets) at the sides and a skirt behind, under the torso.
void Tassets(const F& f, ArmorSet s) {
    const Pal p = PalOf(s);
    for (float y : {-1.0f, 1.0f}) {
        switch (s) {
            case ArmorSet::Leather:
                Plate(f, {{-0.36f, 0.82f * y}, {-0.5f, 1.24f * y}, {-0.86f, 1.18f * y}, {-0.82f, 0.8f * y}}, p.base, 1);
                Plate(f, {{-0.7f, 0.74f * y}, {-0.86f, 1.08f * y}, {-1.14f, 1.0f * y}, {-1.06f, 0.7f * y}}, p.dark, 1, 0.3f);
                Plate(f, {{-0.36f, 1.08f * y}, {-0.36f, 1.32f * y}, {-0.62f, 1.32f * y}, {-0.62f, 1.08f * y}}, Color{124, 96, 60, 255}, 0, 0.0f);
                Line(f, -0.36f, 1.12f * y, -0.62f, 1.12f * y, 2.0f, p.trim);
                break;
            case ArmorSet::Knight:
                Plate(f, {{-0.7f, 0.66f * y}, {-1.2f, 0.9f * y}, {-1.3f, 1.2f * y}, {-0.86f, 1.18f * y}}, p.trim, 1, 0.2f);
                for (int k = 0; k < 2; ++k) {
                    const float o = 0.24f * static_cast<float>(k);
                    Plate(f, {{-0.38f - o, 0.82f * y}, {-0.46f - o, 1.3f * y}, {-0.74f - o, 1.26f * y}, {-0.68f - o, 0.8f * y}}, p.base, 0, 0.3f);
                    Spot(f, -0.56f - o, 1.06f * y, 0.04f, p.dark, true);
                }
                break;
            case ArmorSet::Guardian:
                Plate(f, {{-0.72f, 0.62f * y}, {-1.26f, 0.84f * y}, {-1.36f, 1.18f * y}, {-0.9f, 1.2f * y}}, p.accent, 1, 0.2f);
                Plate(f, {{-0.34f, 0.8f * y}, {-0.4f, 1.36f * y}, {-0.86f, 1.32f * y}, {-0.8f, 0.78f * y}}, p.base, 1);
                Line(f, -0.38f, 1.3f * y, -0.84f, 1.27f * y, 3.0f, p.trim);
                Spot(f, -0.6f, 1.05f * y, 0.07f, p.accent, true);
                break;
            case ArmorSet::Elemental:
                Plate(f, {{-0.36f, 0.78f * y}, {-0.44f, 1.3f * y}, {-0.8f, 1.36f * y}, {-1.0f, 1.0f * y}, {-0.78f, 0.74f * y}}, p.base);
                Line(f, -0.42f, 0.86f * y, -0.5f, 1.24f * y, 2.0f, p.accent);
                Crystal(f, {-0.74f, 1.02f * y}, {-1.12f, 1.36f * y}, 0.22f, kAmethystLit, kAmethystShade);
                break;
            case ArmorSet::Celestial:
                Plate(f, {{-0.74f, 0.6f * y}, {-1.3f, 0.82f * y}, {-1.36f, 1.12f * y}, {-0.9f, 1.18f * y}}, p.accent, 1, 0.2f);
                Crystal(f, {-0.4f, 0.92f * y}, {-0.6f, 1.5f * y}, 0.28f, kCrysLit, kCrysShade);
                Crystal(f, {-0.62f, 0.9f * y}, {-1.02f, 1.42f * y}, 0.26f, kAmethystLit, kAmethystShade);
                Plate(f, Ellipse(-0.52f, 0.98f * y, 0.22f, 0.16f), p.base, 0, 0.3f);
                Spot(f, -0.52f, 0.98f * y, 0.06f, p.trim);
                break;
            default: break;
        }
    }
}

// One boot (the left foot), top-down, pointing +X; frame unit = 1 art unit (the foot is about 24 long).
void Boot(const F& f, ArmorSet s) {
    const Pal p = PalOf(s);
    switch (s) {
        case ArmorSet::Leather:
            Plate(f, {{-11.0f, -6.0f}, {4.0f, -7.0f}, {11.0f, -4.0f}, {12.0f, 0.0f}, {11.0f, 4.0f}, {4.0f, 7.0f}, {-11.0f, 6.0f}}, p.base, 2);
            Plate(f, {{-12.0f, -7.5f}, {-6.0f, -7.5f}, {-6.0f, 7.5f}, {-12.0f, 7.5f}}, p.dark, 1, 0.0f);
            for (float x : {-2.0f, 2.5f}) {
                Line(f, x - 2.0f, -3.0f, x + 2.0f, 3.0f, 1.6f, p.trim);
                Line(f, x - 2.0f, 3.0f, x + 2.0f, -3.0f, 1.6f, p.trim);
            }
            break;
        case ArmorSet::Knight:
            Plate(f, {{-11.0f, -6.5f}, {3.0f, -6.5f}, {11.0f, -3.5f}, {15.0f, 0.0f}, {11.0f, 3.5f}, {3.0f, 6.5f}, {-11.0f, 6.5f}}, p.base, 1);
            for (float x : {-4.0f, 1.0f, 6.0f}) Line(f, x, -5.6f, x + 1.0f, 5.6f, 1.6f, p.dark);
            Line(f, -11.5f, -7.0f, -11.5f, 7.0f, 4.0f, p.trim, true);
            break;
        case ArmorSet::Guardian:
            Plate(f, {{-14.0f, 5.0f}, {-20.0f, 12.0f}, {-8.0f, 8.0f}}, p.trim, 0, 0.0f);  // heel wing
            Plate(f, {{-11.0f, -6.5f}, {4.0f, -7.0f}, {11.0f, -4.0f}, {13.0f, 0.0f}, {11.0f, 4.0f}, {4.0f, 7.0f}, {-11.0f, 6.5f}}, p.trim, 2);
            Plate(f, {{3.0f, -6.6f}, {11.0f, -3.6f}, {13.0f, 0.0f}, {11.0f, 3.6f}, {3.0f, 6.6f}}, p.base, 1);
            Line(f, -11.0f, -6.8f, -11.0f, 6.8f, 3.5f, p.base, true);
            Spot(f, 6.5f, 0.0f, 1.8f, p.accent, true);
            break;
        case ArmorSet::Elemental:
            Crystal(f, {7.0f, 0.0f}, {19.0f, 0.0f}, 7.0f, kCrysLit, kCrysShade);
            Plate(f, {{-11.0f, -6.5f}, {3.0f, -7.0f}, {10.0f, -4.5f}, {11.0f, 0.0f}, {10.0f, 4.5f}, {3.0f, 7.0f}, {-11.0f, 6.5f}}, p.base, 1);
            Line(f, -9.0f, -4.5f, 8.0f, -3.0f, 1.6f, p.accent);
            Line(f, -9.0f, 4.5f, 8.0f, 3.0f, 1.6f, p.accent);
            Crystal(f, {-2.0f, 0.0f}, {4.0f, 0.0f}, 4.0f, kAmethystLit, kAmethystShade);
            break;
        case ArmorSet::Celestial:
            Crystal(f, {-6.0f, -3.0f}, {-20.0f, -7.0f}, 5.5f, kAmethystLit, kAmethystShade);
            Crystal(f, {-6.0f, 3.0f}, {-19.0f, 8.0f}, 5.0f, kCrysLit, kCrysShade);
            Plate(f, {{-11.0f, -6.5f}, {4.0f, -7.0f}, {11.0f, -4.0f}, {13.0f, 0.0f}, {11.0f, 4.0f}, {4.0f, 7.0f}, {-11.0f, 6.5f}}, p.base, 2);
            Crystal(f, {4.0f, 0.0f}, {16.0f, 0.0f}, 6.0f, kCrysLit, kCrysShade);
            Line(f, -10.0f, -6.6f, -10.0f, 6.6f, 3.2f, p.trim, true);
            break;
        default: break;
    }
}

// Gauntlets (hand radius 12, the knuckles towards +X), one per chestplate set.
void Gauntlet(const F& f, ArmorSet s) {
    const Pal p = PalOf(s);
    const Color cuff = s == ArmorSet::Leather ? p.dark : s == ArmorSet::Guardian ? p.trim : s == ArmorSet::Knight ? p.trim : p.base;
    Plate(f, {{-6.6f, -11.0f}, {-12.6f, -9.0f}, {-12.6f, 9.0f}, {-6.6f, 11.0f}}, cuff, 2, 0.0f);
    Plate(f, Ellipse(0.0f, 0.0f, 12.0f, 12.0f, 0.0f, 28), s == ArmorSet::Leather ? p.base : s == ArmorSet::Guardian ? p.base : p.base, 0, 0.32f);
    switch (s) {
        case ArmorSet::Leather: Line(f, 4.6f, -6.0f, 4.6f, 6.0f, 1.6f, p.trim); break;
        case ArmorSet::Knight:
            for (float x : {-2.0f, 3.0f}) Line(f, x, -9.5f, x, 9.5f, 1.6f, p.dark);
            break;
        case ArmorSet::Guardian:
            for (float x : {-2.0f, 3.0f}) Line(f, x, -9.0f, x, 9.0f, 1.6f, p.dark);
            break;
        case ArmorSet::Elemental: Crystal(f, {-4.0f, 0.0f}, {5.0f, 0.0f}, 6.0f, kCrysLit, kCrysShade); break;
        case ArmorSet::Celestial:
            Crystal(f, {-9.0f, -6.0f}, {-17.0f, -12.0f}, 4.5f, kAmethystLit, kAmethystShade);
            Crystal(f, {-9.0f, 6.0f}, {-17.0f, 12.0f}, 4.5f, kCrysLit, kCrysShade);
            Spot(f, 0.0f, 0.0f, 3.0f, p.glow, true);
            break;
        default: break;
    }
}

// ---------------------------------------------------------------------------------------------
// Icons (front views, unit = icon radius, light from the top left)
// ---------------------------------------------------------------------------------------------
void IconHelmet(const F& f, ArmorSet s) {
    const Pal p = PalOf(s);
    switch (s) {
        case ArmorSet::Leather:
            Plate(f, {{-0.78f, 0.3f}, {-0.7f, -0.42f}, {0.0f, -0.82f}, {0.7f, -0.42f}, {0.78f, 0.3f}, {0.5f, 0.2f}, {-0.5f, 0.2f}}, p.base, 2);
            for (float x : {-1.0f, 1.0f}) Plate(f, {{0.5f * x, 0.1f}, {0.8f * x, 0.2f}, {0.74f * x, 0.78f}, {0.48f * x, 0.66f}}, p.dark, 1, 0.2f);
            Line(f, -0.74f, -0.16f, 0.74f, -0.16f, 3.0f, Color{70, 48, 34, 255}, true);
            for (float x : {-0.3f, 0.3f}) {
                Spot(f, x, -0.18f, 0.24f, Color{204, 156, 70, 255}, true);
                Spot(f, x, -0.18f, 0.16f, Color{88, 168, 170, 255});
                Spot(f, x - 0.06f, -0.24f, 0.05f, WHITE);
            }
            Line(f, 0.0f, -0.8f, 0.0f, -0.42f, 1.4f, p.trim);
            break;
        case ArmorSet::Knight: {
            const auto plume = MakeLeaf(f.P(0.0f, -0.55f), -kPi * 0.5f - 0.5f, f.L(0.95f), f.L(0.36f), 12);
            FillFan(Centroid(plume), OffsetPolygon(plume, f.W(f.ink)), kInk);
            FillFan(Centroid(plume), plume, p.trim);
            Plate(f, {{-0.66f, 0.82f}, {-0.72f, -0.2f}, {-0.4f, -0.72f}, {0.4f, -0.72f}, {0.72f, -0.2f}, {0.66f, 0.82f}}, p.base, 1);
            Flat(f, {{-0.56f, -0.06f}, {0.56f, -0.06f}, {0.56f, 0.06f}, {-0.56f, 0.06f}}, Color{24, 22, 30, 255});
            Line(f, 0.0f, -0.7f, 0.0f, 0.8f, 2.4f, LightTone(p.base, 0.6f));
            for (float y : {0.3f, 0.48f}) for (float x : {-0.3f, -0.15f, 0.15f, 0.3f}) Spot(f, x, y, 0.035f, Color{30, 28, 36, 255});
            break;
        }
        case ArmorSet::Guardian:
            for (float x : {-1.0f, 1.0f}) {
                const auto w = MakeLeaf(f.P(0.6f * x, 0.0f), -kPi * 0.5f + 0.9f * x, f.L(0.7f), f.L(0.3f), 10);
                FillFan(Centroid(w), OffsetPolygon(w, f.W(f.ink)), kInk);
                FillFan(Centroid(w), w, p.trim);
            }
            Plate(f, {{-0.66f, 0.8f}, {-0.7f, -0.2f}, {-0.36f, -0.6f}, {0.36f, -0.6f}, {0.7f, -0.2f}, {0.66f, 0.8f}, {0.3f, 0.8f}, {0.26f, 0.1f},
                      {-0.26f, 0.1f}, {-0.3f, 0.8f}},
                  p.trim, 0);
            Line(f, 0.0f, -0.05f, 0.0f, 0.7f, 3.5f, p.base, true);
            Plate(f, {{-0.6f, -0.44f}, {-0.5f, -0.92f}, {-0.3f, -0.6f}, {0.0f, -0.98f}, {0.3f, -0.6f}, {0.5f, -0.92f}, {0.6f, -0.44f}}, p.base, 0);
            Spot(f, 0.0f, -0.5f, 0.11f, p.accent, true);
            break;
        case ArmorSet::Elemental:
            Crystal(f, {0.0f, -0.4f}, {0.0f, -1.0f}, 0.34f, kAmethystLit, kAmethystShade);
            Crystal(f, {-0.4f, -0.3f}, {-0.78f, -0.82f}, 0.26f, kCrysLit, kCrysShade);
            Crystal(f, {0.4f, -0.3f}, {0.78f, -0.82f}, 0.26f, kCrysLit, kCrysShade);
            Plate(f, {{-0.68f, 0.82f}, {-0.74f, -0.16f}, {-0.36f, -0.62f}, {0.36f, -0.62f}, {0.74f, -0.16f}, {0.68f, 0.82f}}, p.base, 1);
            Plate(f, {{-0.6f, 0.0f}, {0.6f, 0.0f}, {0.44f, 0.6f}, {0.0f, 0.8f}, {-0.44f, 0.6f}}, p.dark, 0, 0.2f);
            Line(f, -0.46f, 0.12f, 0.0f, 0.36f, 3.0f, p.accent);
            Line(f, 0.46f, 0.12f, 0.0f, 0.36f, 3.0f, p.accent);
            Spot(f, 0.0f, -0.24f, 0.1f, p.accent, true);
            break;
        case ArmorSet::Celestial:
            for (int i = -2; i <= 2; ++i) {
                const float a = -kPi * 0.5f + 0.42f * static_cast<float>(i);
                Crystal(f, {std::cos(a) * 0.4f, std::sin(a) * 0.4f - 0.1f}, {std::cos(a) * (i == 0 ? 1.12f : 0.95f), std::sin(a) * (i == 0 ? 1.12f : 0.95f) - 0.1f},
                        0.3f, i % 2 ? kAmethystLit : kCrysLit, i % 2 ? kAmethystShade : kCrysShade);
            }
            Plate(f, {{-0.66f, 0.84f}, {-0.72f, -0.12f}, {-0.36f, -0.52f}, {0.36f, -0.52f}, {0.72f, -0.12f}, {0.66f, 0.84f}}, p.base, 1);
            Line(f, -0.68f, -0.16f, 0.68f, -0.16f, 3.0f, p.trim, true);
            Plate(f, {{-0.5f, 0.04f}, {0.5f, 0.04f}, {0.4f, 0.6f}, {0.0f, 0.78f}, {-0.4f, 0.6f}}, Color{188, 226, 255, 255}, 0, 0.3f);
            for (float x : {-1.0f, 1.0f}) Line(f, 0.12f * x, 0.24f, 0.36f * x, 0.16f, 3.0f, Color{90, 214, 255, 255});
            Spot(f, 0.0f, -0.32f, 0.1f, p.trim, true);
            break;
        default: break;
    }
}

void IconChest(const F& f, ArmorSet s) {
    const Pal p = PalOf(s);
    const std::vector<Vector2> body{{-0.7f, -0.62f}, {-0.3f, -0.78f}, {0.0f, -0.58f}, {0.3f, -0.78f}, {0.7f, -0.62f},
                                    {0.62f, 0.1f}, {0.48f, 0.84f}, {-0.48f, 0.84f}, {-0.62f, 0.1f}};
    if (s == ArmorSet::Celestial) {
        for (float x : {-1.0f, 1.0f}) {
            Crystal(f, {0.72f * x, -0.6f}, {1.05f * x, -1.08f}, 0.3f, kCrysLit, kCrysShade);
            Crystal(f, {0.8f * x, -0.4f}, {1.18f * x, -0.6f}, 0.24f, kAmethystLit, kAmethystShade);
        }
    }
    if (s == ArmorSet::Guardian) for (float x : {-1.0f, 1.0f}) Crystal(f, {0.78f * x, -0.62f}, {1.06f * x, -0.98f}, 0.22f, LightTone(p.base, 0.5f), p.dark);
    Plate(f, body, s == ArmorSet::Guardian ? p.trim : p.base, 1);
    const Color pauldron = s == ArmorSet::Knight ? p.base : s == ArmorSet::Leather ? p.dark : s == ArmorSet::Guardian ? p.base : p.base;
    for (float x : {-1.0f, 1.0f}) Plate(f, Ellipse(0.72f * x, -0.5f, 0.34f, 0.26f, 0.3f * x), pauldron, 0, 0.3f);
    switch (s) {
        case ArmorSet::Leather:
            Line(f, -0.5f, -0.6f, 0.42f, 0.7f, 3.0f, p.dark, true);
            Spot(f, 0.0f, 0.06f, 0.09f, Color{226, 186, 92, 255}, true);
            Line(f, -0.5f, 0.5f, 0.5f, 0.5f, 2.6f, p.dark);
            break;
        case ArmorSet::Knight:
            Flat(f, {{-0.18f, -0.5f}, {0.18f, -0.5f}, {0.2f, 0.84f}, {-0.2f, 0.84f}}, p.trim);
            Line(f, 0.0f, -0.2f, 0.0f, 0.4f, 2.2f, WHITE);
            Line(f, -0.12f, -0.02f, 0.12f, -0.02f, 2.2f, WHITE);
            for (float y : {0.3f, 0.55f}) Line(f, -0.56f, y, -0.2f, y, 1.4f, p.dark);
            break;
        case ArmorSet::Guardian: {
            Line(f, -0.5f, 0.2f, 0.5f, 0.2f, 3.0f, p.base, true);
            const auto crest = MakeStar(f.P(0.0f, -0.14f), 6, f.L(0.3f), f.L(0.18f), 0.0f, 1.3f, 72);
            FillFan(Centroid(crest), OffsetPolygon(crest, f.W(f.ink)), kInk);
            FillFan(Centroid(crest), crest, p.base);
            Spot(f, 0.0f, -0.14f, 0.1f, p.accent, true);
            break;
        }
        case ArmorSet::Elemental:
            Line(f, -0.5f, -0.4f, -0.12f, -0.1f, 2.0f, p.accent);
            Line(f, 0.5f, -0.4f, 0.12f, -0.1f, 2.0f, p.accent);
            Line(f, 0.0f, 0.1f, 0.0f, 0.7f, 2.0f, p.accent);
            Spot(f, 0.0f, -0.06f, 0.2f, p.dark, true);
            Spot(f, 0.0f, -0.06f, 0.14f, p.accent);
            Spot(f, -0.04f, -0.1f, 0.05f, WHITE);
            break;
        case ArmorSet::Celestial: {
            const auto star = MakeStar(f.P(0.0f, -0.08f), 4, f.L(0.4f), f.L(0.14f), 0.0f, 1.4f, 64);
            FillFan(Centroid(star), OffsetPolygon(star, f.W(f.ink)), kInk);
            FillFan(Centroid(star), star, p.trim);
            Spot(f, 0.0f, -0.08f, 0.13f, p.glow, true);
            Spot(f, -0.03f, -0.11f, 0.05f, WHITE);
            Line(f, -0.44f, 0.5f, 0.44f, 0.5f, 2.4f, p.trim);
            break;
        }
        default: break;
    }
}

void IconPants(const F& f, ArmorSet s) {
    const Pal p = PalOf(s);
    const Color legs = s == ArmorSet::Guardian ? p.trim : s == ArmorSet::Knight ? p.base : p.base;
    Plate(f, {{-0.6f, -0.62f}, {0.6f, -0.62f}, {0.66f, 0.86f}, {0.14f, 0.86f}, {0.0f, -0.08f}, {-0.14f, 0.86f}, {-0.66f, 0.86f}}, legs, 0);
    Line(f, -0.62f, -0.64f, 0.62f, -0.64f, 4.5f, s == ArmorSet::Leather ? p.dark : s == ArmorSet::Knight ? p.trim : p.base, true);
    for (float x : {-1.0f, 1.0f}) {
        switch (s) {
            case ArmorSet::Leather: Plate(f, Ellipse(0.4f * x, 0.28f, 0.15f, 0.14f), p.dark, 0, 0.2f); break;
            case ArmorSet::Knight:
                Plate(f, Ellipse(0.4f * x, 0.28f, 0.2f, 0.16f), LightTone(p.base, 0.3f), 0, 0.3f);
                Line(f, 0.2f * x, -0.2f, 0.6f * x, -0.2f, 1.4f, p.dark);
                break;
            case ArmorSet::Guardian:
                Plate(f, {{0.16f * x, -0.5f}, {0.62f * x, -0.5f}, {0.6f * x, 0.0f}, {0.2f * x, 0.0f}}, p.base, 0, 0.3f);
                Spot(f, 0.4f * x, 0.3f, 0.09f, p.accent, true);
                break;
            case ArmorSet::Elemental:
                Crystal(f, {0.4f * x, 0.42f}, {0.4f * x, 0.1f}, 0.2f, kAmethystLit, kAmethystShade);
                Line(f, 0.22f * x, -0.4f, 0.5f * x, 0.82f, 1.6f, p.accent);
                break;
            case ArmorSet::Celestial:
                Crystal(f, {0.42f * x, -0.5f}, {0.9f * x, 0.1f}, 0.28f, x < 0 ? kAmethystLit : kCrysLit, x < 0 ? kAmethystShade : kCrysShade);
                Spot(f, 0.4f * x, 0.3f, 0.09f, p.glow, true);
                break;
            default: break;
        }
    }
}

void IconBoots(const F& f, ArmorSet s) {
    const Pal p = PalOf(s);
    for (int k = 0; k < 2; ++k) {  // back boot shaded, front boot in front
        const float o = k == 0 ? -0.24f : 0.16f;
        const float dy = k == 0 ? -0.12f : 0.06f;
        const Color c = k == 0 ? Shade(p.base, 0.82f) : p.base;
        if (s == ArmorSet::Celestial) Crystal(f, {o - 0.34f, dy - 0.5f}, {o - 0.7f, dy - 0.95f}, 0.24f, kCrysLit, kCrysShade);
        if (s == ArmorSet::Guardian) {
            const auto w = MakeLeaf(f.P(o - 0.3f, dy - 0.3f), -kPi * 0.8f, f.L(0.5f), f.L(0.22f), 8);
            FillFan(Centroid(w), OffsetPolygon(w, f.W(f.ink)), kInk);
            FillFan(Centroid(w), w, p.trim);
        }
        const std::vector<Vector2> boot{{o - 0.36f, dy - 0.72f}, {o + 0.12f, dy - 0.72f}, {o + 0.14f, dy + 0.3f}, {o + 0.64f, dy + 0.46f},
                                        {o + 0.68f, dy + 0.78f}, {o - 0.4f, dy + 0.78f}};
        Plate(f, boot, s == ArmorSet::Guardian ? p.trim : c, 0);
        switch (s) {
            case ArmorSet::Leather:
                for (float y : {-0.4f, -0.15f, 0.1f}) Line(f, o - 0.24f, dy + y, o + 0.04f, dy + y + 0.1f, 1.4f, p.trim);
                Line(f, o - 0.38f, dy - 0.62f, o + 0.14f, dy - 0.62f, 3.0f, p.dark);
                break;
            case ArmorSet::Knight:
                for (float x : {0.28f, 0.44f}) Line(f, o + x, dy + 0.38f, o + x, dy + 0.76f, 1.4f, p.dark);
                Line(f, o - 0.38f, dy - 0.6f, o + 0.14f, dy - 0.6f, 3.0f, p.trim);
                break;
            case ArmorSet::Guardian:
                Plate(f, {{o + 0.2f, dy + 0.34f}, {o + 0.64f, dy + 0.48f}, {o + 0.68f, dy + 0.78f}, {o + 0.2f, dy + 0.78f}}, p.base, 0, 0.3f);
                Line(f, o - 0.38f, dy - 0.62f, o + 0.14f, dy - 0.62f, 3.0f, p.base);
                break;
            case ArmorSet::Elemental:
                Crystal(f, {o + 0.4f, dy + 0.6f}, {o + 0.9f, dy + 0.62f}, 0.22f, kCrysLit, kCrysShade);
                Line(f, o - 0.3f, dy - 0.5f, o - 0.3f, dy + 0.6f, 1.6f, p.accent);
                break;
            case ArmorSet::Celestial:
                Line(f, o - 0.38f, dy - 0.6f, o + 0.14f, dy - 0.6f, 3.0f, p.trim);
                Spot(f, o + 0.34f, dy + 0.6f, 0.08f, p.glow, true);
                break;
            default: break;
        }
    }
}

void GuardianEmblem(const F& f) {
    const Pal p = PalOf(ArmorSet::Guardian);
    for (float x : {-1.0f, 1.0f}) {
        const auto w = MakeLeaf(f.P(0.36f * x, -0.1f), -kPi * 0.5f + 1.1f * x, f.L(0.75f), f.L(0.3f), 10);
        FillFan(Centroid(w), OffsetPolygon(w, f.W(f.ink)), kInk);
        FillFan(Centroid(w), w, p.trim);
    }
    Plate(f, {{-0.5f, -0.66f}, {0.5f, -0.66f}, {0.5f, 0.1f}, {0.0f, 0.86f}, {-0.5f, 0.1f}}, p.base, 1);
    Plate(f, {{-0.32f, -0.48f}, {0.32f, -0.48f}, {0.32f, 0.06f}, {0.0f, 0.56f}, {-0.32f, 0.06f}}, p.accent, 1, 0.3f);
    const auto star = MakeStar(f.P(0.0f, -0.08f), 5, f.L(0.22f), f.L(0.1f), -kPi * 0.5f, 1.2f, 60);
    FillFan(Centroid(star), star, p.base);
}

// HUD Shop button art: a little market stall (striped awning, counter, a coin).
void ShopStall(const F& f) {
    Plate(f, {{-0.7f, -0.1f}, {0.7f, -0.1f}, {0.7f, 0.78f}, {-0.7f, 0.78f}}, Color{176, 120, 72, 255}, 0);
    Flat(f, {{-0.5f, 0.06f}, {0.5f, 0.06f}, {0.5f, 0.5f}, {-0.5f, 0.5f}}, Color{92, 58, 40, 255});
    Plate(f, {{-0.86f, -0.24f}, {-0.6f, -0.74f}, {0.6f, -0.74f}, {0.86f, -0.24f}}, Color{236, 76, 72, 255}, 0, 0.0f);
    for (float x : {-0.42f, 0.0f, 0.42f}) Flat(f, {{x - 0.1f, -0.74f}, {x + 0.1f, -0.74f}, {x + 0.14f, -0.24f}, {x - 0.14f, -0.24f}}, Color{250, 240, 224, 255});
    for (int i = 0; i < 4; ++i) Spot(f, -0.64f + 0.43f * static_cast<float>(i), -0.2f, 0.14f, i % 2 ? Color{250, 240, 224, 255} : Color{236, 76, 72, 255}, true);
    Spot(f, 0.34f, 0.4f, 0.26f, Color{250, 204, 76, 255}, true);
    Spot(f, 0.3f, 0.36f, 0.1f, Color{255, 240, 170, 255});
    Plate(f, Ellipse(-0.26f, 0.42f, 0.2f, 0.16f), Color{150, 214, 100, 255}, 0, 0.3f);
}

// The Bestiary: a closed leather book with a paw print on its cover.
void Book(const F& f) {
    Plate(f, {{-0.62f, -0.74f}, {0.7f, -0.74f}, {0.7f, 0.8f}, {-0.62f, 0.8f}}, Color{244, 232, 204, 255}, 0, 0.0f);  // pages
    Plate(f, {{-0.7f, -0.82f}, {0.58f, -0.82f}, {0.58f, 0.68f}, {-0.7f, 0.68f}}, Color{122, 78, 176, 255}, 0, 0.0f);  // cover
    Flat(f, {{-0.7f, -0.82f}, {-0.46f, -0.82f}, {-0.46f, 0.68f}, {-0.7f, 0.68f}}, Color{82, 48, 128, 255});          // spine
    for (float y : {-0.52f, 0.36f}) Flat(f, {{-0.7f, y}, {-0.46f, y}, {-0.46f, y + 0.12f}, {-0.7f, y + 0.12f}}, Color{250, 204, 76, 255});
    const Color gold{255, 214, 96, 255};
    Flat(f, Ellipse(0.06f, 0.1f, 0.24f, 0.2f), gold);
    for (int i = 0; i < 4; ++i) {
        const float a = -kPi * 0.5f + (static_cast<float>(i) - 1.5f) * 0.55f;
        Spot(f, 0.06f + std::cos(a) * 0.42f, 0.1f + std::sin(a) * 0.4f, 0.1f, gold);
    }
}

SpriteDefinition Def(const std::string& id, float radius, float margin, float supersample, std::function<void(const BakeCanvas&)> painter) {
    SpriteDefinition d;
    d.id = id;
    d.baseRadius = radius;
    d.worldWidth = (radius + margin) * 2.0f;
    d.worldHeight = d.worldWidth;
    d.supersample = supersample;
    d.painter = std::move(painter);
    return d;
}

}  // namespace

void RegisterArmorArt(AssetManager& assets) {
    const float R = sprites::kPlayerBodyRadius;
    const float IR = sprites::kIconRadius;
    for (int i = 1; i <= kArmorSetCount; ++i) {
        const ArmorSet s = static_cast<ArmorSet>(i);
        auto world = [s, R](void (*paint)(const F&, ArmorSet)) {
            return [s, R, paint](const BakeCanvas& c) { paint(F{c, R, 3.4f, {0.0f, 0.0f}}, s); };
        };
        assets.Register(Def(sprites::ArmorLayer(s, "helmet"), R, 44.0f, 4.0f, world(Helmet)));
        assets.Register(Def(sprites::ArmorLayer(s, "torso"), R, 44.0f, 4.0f, world(Torso)));
        assets.Register(Def(sprites::ArmorLayer(s, "tassets"), R, 22.0f, 4.0f, world(Tassets)));
        if (s == ArmorSet::Guardian) assets.Register(Def(sprites::ArmorLayer(s, "cape"), R, 48.0f, 4.0f, world(Cape)));
        assets.Register(Def(sprites::ArmorLayer(s, "boot"), sprites::kBootRadius, 10.0f, 5.0f,
                            [s](const BakeCanvas& c) { Boot(F{c, 1.0f, 2.2f, {0.0f, -6.0f}}, s); }));
        assets.Register(Def(sprites::ArmorLayer(s, "hand"), sprites::kHandRadius, 8.0f, 5.0f,
                            [s](const BakeCanvas& c) { Gauntlet(F{c, 1.0f, 2.6f, {-3.0f, -3.0f}}, s); }));
        void (*icons[4])(const F&, ArmorSet) = {IconHelmet, IconChest, IconPants, IconBoots};
        for (int k = 0; k < 4; ++k) {
            const ItemId item = ArmorItem(s, kArmorSlots[static_cast<std::size_t>(k)]);
            auto paint = icons[k];
            assets.Register(Def(ItemSpriteId(item), IR, 6.0f, 5.0f, [s, IR, paint](const BakeCanvas& c) { paint(F{c, IR, 1.6f, {-1.0f, -1.2f}}, s); }));
        }
    }
    assets.Register(Def(ItemSpriteId(ItemId::GuardianEmblem), IR, 6.0f, 5.0f,
                        [IR](const BakeCanvas& c) { GuardianEmblem(F{c, IR, 1.6f, {-1.0f, -1.2f}}); }));
    assets.Register(Def(sprites::kShopButton, IR, 4.0f, 6.0f, [IR](const BakeCanvas& c) { ShopStall(F{c, IR, 1.6f, {-1.0f, -1.2f}}); }));
    assets.Register(Def(sprites::kBestiaryButton, IR, 4.0f, 6.0f, [IR](const BakeCanvas& c) { Book(F{c, IR, 1.6f, {-1.0f, -1.2f}}); }));
}

}  // namespace elymon
