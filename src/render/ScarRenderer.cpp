// Ground that really breaks (Starfall Nova 2026-12-22, for every skill since the VFX Overhaul).
// The plates are the real ground, drawn by the ground shader at a new place: grass, trails, snow and sand break with
// it. Depth comes from walls, shadows and a slight perspective, not from a picture of a crack. Reads state only.
#include <algorithm>
#include <cmath>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/Shapes.h"
#include "render/NovaScar.h"
#include "render/WorldRenderer.h"
#include "rlgl.h"
#include "systems/CelestialSystem.h"
#include "systems/CelestialVfx.h"
#include "systems/WeaponVfx.h"

namespace elymon {

using namespace elymon::math;

namespace {

constexpr float kLift = 0.62f;       // how much height moves a point up the screen
constexpr Color kDeep{14, 16, 34, 255};
constexpr Color kStarBlue{64, 168, 255, 255};
constexpr Color kStarCyan{120, 232, 255, 255};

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
void Fill(const std::vector<Vector2>& poly, Vector2 shift, Color c) {
    for (std::size_t i = 1; i + 1 < poly.size(); ++i) Tri(Add(poly[0], shift), Add(poly[i], shift), Add(poly[i + 1], shift), c, c, c);
}

// The colour of broken earth, by biome.
Color SoilAt(const Terrain& t, Vector2 p) {
    float r = 0.0f, g = 0.0f, b = 0.0f, sum = 0.0f;
    for (int i = 0; i < kRegionCount; ++i) {
        const float w = t.BiomeWeight(p, static_cast<Biome>(i));
        const Color c = weaponvfx::Soil(static_cast<Biome>(i));
        r += w * c.r; g += w * c.g; b += w * c.b;
        sum += w;
    }
    sum = std::max(sum, 0.001f);
    return {static_cast<unsigned char>(r / sum), static_cast<unsigned char>(g / sum), static_cast<unsigned char>(b / sum), 255};
}

}  // namespace

float WorldRenderer::GroundKeeps(Vector2 p) const {
    float keep = 1.0f;
    for (const OpenScar& o : openScars_) {
        const Vector2 d = Sub(p, o.at);
        bool hit = false;
        if (o.line) {
            const Vector2 way = Sub(o.to, o.at);
            const float t = Clamp(Dot(d, way) / std::max(1.0f, Dot(way, way)), 0.0f, 1.0f);
            hit = DistanceSq(p, Lerp(o.at, o.to, t)) < o.edge * o.edge;
        } else {
            hit = Dot(d, d) < o.edge * o.edge;
            if (hit && o.arcSpread > 0.0f) {
                const float turn = std::atan2(d.y, d.x) - o.arcCenter;
                hit = std::fabs(std::atan2(std::sin(turn), std::cos(turn))) < o.arcSpread * 0.5f;
            }
        }
        if (hit) keep = std::min(keep, 1.0f - o.open);
    }
    return keep;
}

void WorldRenderer::DrawScars(const World& world, const RenderScene& scene, float time, const GroundWeather& weather) {
    openScars_.clear();
    const Terrain& land = world.GetTerrain();
    const auto solid = [&](Vector2 p) {
        return !land.Valid() || (land.MoveFree(p) > 0.0f && (land.Water(p) <= 0.0f || land.LiquidAt(p) == Terrain::Liquid::Ice));
    };
    if (scene.effects != nullptr) {
        const std::vector<VfxBreak>& breaks = scene.effects->Breaks();
        scars_.erase(std::remove_if(scars_.begin(), scars_.end(), [&](const NovaScar& s) {
            return std::none_of(breaks.begin(), breaks.end(), [&](const VfxBreak& b) { return b.seed == s.seed; });
        }), scars_.end());
        for (const VfxBreak& b : breaks) {
            if (b.delay > 0.0f) continue;
            const float reach = b.radius * 1.6f + (b.line ? Distance(b.position, b.to) : 0.0f);
            if (!RectsOverlap(view_, {b.position.x - reach, b.position.y - reach, reach * 2.0f, reach * 2.0f})) continue;
            auto known = std::find_if(scars_.begin(), scars_.end(), [&](const NovaScar& s) { return s.seed == b.seed; });
            if (known == scars_.end()) {
                ScarShape shape;
                shape.broken = b.radius;
                shape.reach = b.radius * 1.5f;
                shape.arcCenter = b.arcCenter;
                shape.arcSpread = b.arcSpread;
                shape.line = b.line;
                shape.to = b.to;
                // Plates about as large as the Nova's, never too few to read as broken ground.
                const float size = b.line ? Distance(b.position, b.to) / (b.radius * 0.62f) : b.radius * b.radius / 700.0f;
                static constexpr float kDetail[4] = {0.55f, 0.75f, 1.0f, 1.0f};
                const int most = b.arcSpread > 0.0f ? static_cast<int>(64.0f * std::min(2.6f, kTau / b.arcSpread)) : 64;  // a fan keeps only its part of them
                shape.plates = std::clamp(static_cast<int>(size * kDetail[scene.effects->Quality()]), b.line ? 6 : 13, most);
                shape.cracks = std::clamp(static_cast<int>((b.line ? 5.0f : 4.0f + b.radius / 26.0f) * kDetail[scene.effects->Quality()]), 3, 11);
                scars_.emplace_back();
                known = std::prev(scars_.end());
                known->Build(b.position, b.seed, shape, solid);
            }
            ScarLook look;
            look.age = b.age;
            look.broken = b.radius;
            look.how = {b.radius / 211.2f, b.force, b.life};
            const float heat = static_cast<float>(b.light.a) / 255.0f;
            look.light = Color{b.light.r, b.light.g, b.light.b, 255};
            look.lightHot = gfx::Mix(look.light, WHITE, 0.45f);
            look.heat = heat * (0.95f * std::exp(-b.age / 0.5f) + 0.62f * std::exp(-b.age / std::max(0.8f, b.life * 0.36f)));
            look.soil = b.soil.a > 0 ? Color{b.soil.r, b.soil.g, b.soil.b, 255} : land.Valid() ? SoilAt(land, b.position) : Color{126, 90, 60, 255};
            look.coat = b.coat;
            look.round = !b.line && (b.arcSpread <= 0.0f || b.arcSpread >= 2.0f * kPi - 0.01f);
            DrawScar(*known, look, time, weather);
            openScars_.push_back({b.position, b.to, b.radius * (b.line ? 1.0f : 0.95f), NovaScarOpen(b.age, b.life) * Seg(b.age, 0.0f, 0.05f), b.arcCenter, look.round ? 0.0f : b.arcSpread, b.line});
        }
    }
    if (scene.session == nullptr) return;
    DrawCrystalScars(*scene.session, land, time, weather);
    const GameSession::NovaBlast& n = scene.session->LastNova();
    if (n.age >= kNovaScarLife || !n.ground) return;
    const float R = GetWeaponDef(WeaponKind::StarfallGlaive).chargedAoe;
    if (!RectsOverlap(view_, {n.at.x - R * 1.2f, n.at.y - R * 1.2f, R * 2.4f, R * 2.4f})) return;
    if (novaScar_.seed != n.seed || novaScar_.at.x != n.at.x || novaScar_.at.y != n.at.y) novaScar_.Build(n.at, n.seed, R, solid);
    ScarLook look;
    look.age = n.age;
    look.broken = R * kNovaBroken;
    look.light = kStarBlue;
    look.lightHot = kStarCyan;
    // Starlight under the ground: white-hot at the burst, then a slow blue ember that breathes.
    look.heat = 0.95f * std::exp(-n.age / 0.55f) + 0.62f * std::exp(-n.age / 3.2f);
    look.soil = land.Valid() ? SoilAt(land, n.at) : Color{126, 90, 60, 255};
    DrawScar(novaScar_, look, time, weather);
    openScars_.push_back({n.at, n.at, look.broken, NovaScarOpen(n.age) * Seg(n.age, 0.0f, 0.05f), 0.0f, 0.0f, false});
}

// Celestial crystals (2026-12-27): the ground bursts under a crystal that breaks open, heaves and tears where its Celestial
// climbs out, and stays broken until the biome shifts. Read from the crystals themselves: no VFX budget can close them.
void WorldRenderer::DrawCrystalScars(const GameSession& session, const Terrain& land, float time, const GroundWeather& weather) {
    constexpr float kStays = 1.0e6f;
    static constexpr float kDetail[4] = {0.5f, 0.75f, 1.0f, 1.0f};
    const int quality = static_cast<int>(gfx_.quality);
    std::vector<NovaScar> seen;
    const auto draw = [&](Vector2 at, float broken, float seed, float age, float swell, Biome biome) {
        const float reach = broken * 1.6f;
        if (!RectsOverlap(view_, {at.x - reach, at.y - reach, reach * 2.0f, reach * 2.0f})) return;
        const auto known = std::find_if(crystalScars_.begin(), crystalScars_.end(), [&](const NovaScar& s) { return s.seed == seed && s.at.x == at.x && s.at.y == at.y; });
        if (known != crystalScars_.end()) {
            seen.push_back(std::move(*known));
            crystalScars_.erase(known);
        } else {
            ScarShape shape;
            shape.broken = broken;
            shape.reach = broken * 1.5f;
            shape.plates = std::clamp(static_cast<int>(broken * broken / 330.0f * kDetail[quality]), 14, 72);
            shape.cracks = std::clamp(static_cast<int>((4.0f + broken / 24.0f) * kDetail[quality]), 3, 11);
            seen.emplace_back();
            seen.back().Build(at, seed, shape, [&](Vector2 p) { return !land.Valid() || (land.MoveFree(p) > 0.0f && (land.Water(p) <= 0.0f || land.LiquidAt(p) == Terrain::Liquid::Ice)); });
        }
        const celestialvfx::Tint tint = celestialvfx::Of(biome);
        const float after = age - swell;
        ScarLook look;
        look.age = age;
        look.broken = broken;
        look.how = {broken / 211.2f, swell > 0.0f ? 1.0f : 0.8f, kStays, swell};
        look.light = tint.mid;
        look.lightHot = tint.light;
        // Its element glows up through the seams while it pushes, flares as it breaks out, and dies down.
        look.heat = after < 0.0f ? 0.75f * Seg(age, 0.0f, swell) * (0.85f + 0.15f * std::sin(age * 23.0f)) : 0.9f * std::exp(-after / 0.6f) + 0.45f * std::exp(-after / 3.0f);
        look.soil = land.Valid() ? SoilAt(land, at) : Color{126, 90, 60, 255};
        look.fill = Seg(after, 0.9f, 2.6f);
        DrawScar(seen.back(), look, time, weather);
        openScars_.push_back({at, at, broken * 0.95f, swell > 0.0f ? Seg(age, 0.0f, swell) : Seg(age, 0.0f, 0.05f), 0.0f, 0.0f, false});
    };
    for (const Crystal& c : session.Celestials().Crystals()) {
        if (c.state != Crystal::State::Awakened && c.state != Crystal::State::Defeated) continue;
        const auto tier = static_cast<std::size_t>(std::clamp(c.tier, 0, 2));
        const float age = c.state == Crystal::State::Awakened ? c.timer : 99.0f;  // the timer restarts on defeat
        draw(c.position, celestialvfx::kCraterRadius[tier], c.seed + 1.7f, age, 0.0f, c.biome);
        if (c.rise.x != 0.0f || c.rise.y != 0.0f) {
            draw(c.rise, celestialvfx::kRiseRadius[tier], c.seed + 9.0f, age, celestialvfx::kRiseSeconds[tier] * celestialvfx::kBreachAt, c.biome);
        }
    }
    crystalScars_ = std::move(seen);
}

void WorldRenderer::DrawScar(const NovaScar& scar, const ScarLook& look, float time, const GroundWeather& weather) const {
    const float age = look.age, R = look.broken / kNovaBroken;
    const float k = Clamp(look.how.scale * 1.25f, 0.42f, 1.0f);  // walls and shadows of smaller breaks
    const float open = NovaScarOpen(age, look.how.life);
    const float swell = look.how.swell;
    const float grown = swell > 0.0f ? 0.7f * Seg(age, 0.0f, swell) + 0.3f * EaseOut(Seg(age, swell, swell + 0.2f)) : EaseOut(Seg(age, 0.0f, 0.26f));
    const float there = std::min(1.0f, open * 2.5f);  // closing cracks narrow first, then fade
    const float heat = open * look.heat * (0.92f + 0.08f * std::sin(time * 5.0f));
    const float coat = static_cast<float>(look.coat.a) / 255.0f;
    const Color cover{look.coat.r, look.coat.g, look.coat.b, 255};
    const Color soil = gfx::Mix(look.soil, cover, coat * 0.7f), soilDark = gfx::Mix(soil, kDeep, 0.55f), soilLight = gfx::Mix(soil, WHITE, 0.22f);
    const Color ember = gfx::Mix(look.light, look.lightHot, Clamp(heat, 0.0f, 1.0f));

    // 1. Cracks running on through the ground that held: a far wall, darkness, then the light at the bottom of them all.
    for (int pass = 0; pass < (heat > 0.02f ? 2 : 1); ++pass) {
        if (pass == 1) BeginBlendMode(BLEND_ADDITIVE);
        for (const NovaScar::Crack& c : scar.cracks) {
            const std::size_t last = c.line.size() - 1;
            const float reach = std::max(0.01f, grown * static_cast<float>(last));
            auto width = [&](std::size_t i) { return c.width * open * grown * std::max(0.0f, 1.0f - static_cast<float>(i) / reach) + 0.4f; };
            const float side = c.line[last].x >= c.line[0].x ? -1.0f : 1.0f;  // far lip up the screen; one side per crack, so it never twists
            auto cross = [&](std::size_t i) {
                const Vector2 d = Normalize(Sub(c.line[std::min(i + 1, last)], c.line[i == 0 ? 0 : i - 1]));
                return Vector2{-d.y * side, d.x * side};
            };
            for (std::size_t i = 0; i < last && static_cast<float>(i) < reach; ++i) {
                const float part = std::min(1.0f, reach - static_cast<float>(i));
                const Vector2 p0 = c.line[i], p1 = Lerp(c.line[i], c.line[i + 1], part);
                const float w0 = width(i), w1 = width(i + 1);
                const Vector2 far0 = Add(p0, Scale(cross(i), w0)), far1 = Add(p1, Scale(cross(i + 1), w1));
                const Vector2 near0 = Sub(p0, Scale(cross(i), w0)), near1 = Sub(p1, Scale(cross(i + 1), w1));
                const Vector2 wall0 = Lerp(far0, near0, 0.48f), wall1 = Lerp(far1, near1, 0.48f);
                if (pass == 1) {
                    const Color glow = gfx::WithAlpha(ember, std::min(1.0f, heat * 1.1f)), off = gfx::WithAlpha(ember, 0.0f);
                    Quad(wall0, wall1, near1, near0, off, off, glow, glow);
                    continue;
                }
                const Color dark = gfx::WithAlpha(kDeep, there), wall = gfx::WithAlpha(soil, there), foot = gfx::WithAlpha(soilDark, there);
                Quad(far0, far1, near1, near0, dark, dark, dark, dark);
                Quad(far0, far1, wall1, wall0, wall, wall, foot, foot);
                DrawLineEx(near0, near1, 2.2f * std::max(0.6f, k), gfx::WithAlpha(soilLight, 0.75f * open * there));  // the near lip catches the light
            }
        }
        if (pass == 1) EndBlendMode();
    }

    // 2. The hole: every plate leaves its own shape behind, lit from below, deepest in the middle.
    const float dug = open * Seg(age, 0.0f, 0.05f);
    for (const NovaScar::Plate& p : scar.plates) {
        const Color pit = gfx::Mix(gfx::Mix(kDeep, soilDark, 0.2f + 0.5f * p.u), gfx::Mix(soilDark, soil, 0.25f + 0.35f * p.r[1]), 0.8f * look.fill);
        const Color floor = gfx::Mix(pit, ember, std::min(0.85f, heat * (0.95f - 0.6f * p.u)));
        Fill(p.poly, {0.0f, 0.0f}, gfx::WithAlpha(floor, dug));
    }
    for (const NovaScar::Edge& e : scar.rim) {  // the wall of the ground that held, seen at the far side
        const Vector2 mid{0.0f, 9.0f * k}, low{0.0f, 26.0f * k};
        const Color top = gfx::WithAlpha(soil, dug), half = gfx::WithAlpha(gfx::Mix(soil, soilDark, 0.6f), dug), none = gfx::WithAlpha(kDeep, 0.0f);
        Quad(e.a, e.b, Add(e.b, mid), Add(e.a, mid), top, top, half, half);
        Quad(Add(e.a, mid), Add(e.b, mid), Add(e.b, low), Add(e.a, low), half, half, none, none);
    }
    if (heat > 0.02f && look.round) {
        BeginBlendMode(BLEND_ADDITIVE);
        DrawCircleGradient(scar.at, R * 0.6f, gfx::WithAlpha(look.lightHot, std::min(0.85f, heat * 0.8f)), gfx::WithAlpha(look.light, 0.0f));
        EndBlendMode();
    }

    // 3. The plates, low ones first: shadow, walls, then the real ground on top.
    const Vector2 eye = GetScreenToWorld2D({GetScreenWidth() * 0.5f, GetScreenHeight() * 0.5f}, renderCamera_);
    struct Placed {
        const NovaScar::Plate* plate;
        NovaPlatePose pose;
        std::size_t first;  // its corners in `top` / `low`
    };
    std::vector<Placed> placed;
    std::vector<Vector2> top, low, src;  // drawn top and foot of every corner, and the ground it shows
    placed.reserve(scar.plates.size());
    top.reserve(scar.plates.size() * 14);
    low.reserve(scar.plates.size() * 14);
    src.reserve(scar.plates.size() * 14);
    for (const NovaScar::Plate& p : scar.plates) {
        const NovaPlatePose pose = PoseNovaPlate(p, age, look.how);
        placed.push_back({&p, pose, top.size()});
        const float thick = k * (17.0f + 13.0f * p.r[2]) * Clamp(std::max(pose.broken, pose.height / (12.0f * k)), 0.0f, 1.0f);  // no wall left once it is level again
        for (std::size_t i = 0; i < p.poly.size(); ++i) {
            const Vector2 v = Lerp(p.poly[i], p.centre, p.chip[i] * pose.broken);
            src.push_back(v);
            const Vector2 q = Scale(Rotate(Sub(v, p.centre), pose.turn), pose.size);
            const Vector2 ground = Add(Add(p.centre, pose.shift), q);
            auto lifted = [&](float h) {  // up the screen, and a little away from the middle of the view: nearer the eye
                const Vector2 k = Scale(Sub(ground, eye), h * 0.0007f);
                return Vector2{ground.x + k.x, ground.y + k.y - h * kLift};
            };
            const float h = pose.height + Dot(q, pose.tilt);
            top.push_back(lifted(h));
            low.push_back(lifted(h - thick));
        }
    }
    std::sort(placed.begin(), placed.end(), [](const Placed& a, const Placed& b) { return a.pose.height < b.pose.height; });
    static constexpr float kLevels[4] = {-1e6f, 30.0f, 58.0f, 1e6f};
    std::vector<GroundVertex> pieces;
    for (int level = 0; level < 3; ++level) {
        const auto in = [&](const Placed& q) { return q.pose.height >= kLevels[level] && q.pose.height < kLevels[level + 1]; };
        pieces.clear();
        for (const Placed& q : placed) {
            if (!in(q)) continue;
            const std::size_t count = q.plate->poly.size();
            const Vector2* t = &top[q.first];
            const Vector2* b = &low[q.first];
            if (q.pose.height > 3.0f) {  // the shadow slides out from under it as it rises
                const float h = q.pose.height;
                std::vector<Vector2> s(q.plate->poly);
                for (Vector2& v : s) v = Add(Add(q.plate->centre, q.pose.shift), Scale(Sub(v, q.plate->centre), 0.98f));
                Fill(s, {h * 0.22f + 3.0f, h * 0.30f + 4.0f}, Color{8, 10, 22, static_cast<unsigned char>(110.0f * open * Clamp(1.25f - h / 110.0f, 0.35f, 1.0f))});
            }
            const float lit = std::min(0.9f, heat * (1.15f - 0.55f * q.plate->u));
            Vector2 middle{0.0f, 0.0f};
            for (std::size_t i = 0; i < count; ++i) middle = Add(middle, Scale(t[i], 1.0f / static_cast<float>(count)));
            for (std::size_t i = 0; i < count; ++i) {
                const std::size_t j = (i + 1) % count;
                const Vector2 e = Sub(t[j], t[i]);
                const Vector2 out = Sub(Scale(Add(t[i], t[j]), 0.5f), middle);
                if (out.y < -0.45f * std::fabs(out.x) && q.pose.height < 30.0f) continue;  // hidden behind its own top
                // Turf, then darker earth with the light of the hole on it.
                const float side = 0.86f + 0.14f * Clamp(e.y / std::max(1.0f, Length(e)), -1.0f, 1.0f);
                const Color crust = gfx::Mix(kDeep, soil, side), deep = gfx::Mix(soilDark, ember, lit);
                const Vector2 mi = Lerp(t[i], b[i], 0.42f), mj = Lerp(t[j], b[j], 0.42f);
                Quad(t[i], t[j], mj, mi, crust, crust, soil, soil);
                Quad(mi, mj, b[j], b[i], gfx::Mix(soil, soilDark, 0.65f), gfx::Mix(soil, soilDark, 0.65f), deep, deep);
            }
            // Facing the light (top-left) or away from it.
            const float turned = Clamp((q.pose.tilt.x + q.pose.tilt.y) * 1.3f, -0.45f, 0.45f);
            const float shade = Clamp(1.0f - 0.10f * open * Seg(age, 0.0f, 0.1f) + std::min(0.0f, turned) * 0.9f - std::max(0.0f, -q.pose.height) * 0.014f - 0.09f * q.plate->r[3] * q.pose.broken, 0.45f, 1.0f);
            const auto tone = static_cast<unsigned char>(255.0f * shade);
            const Color tint{tone, tone, static_cast<unsigned char>(std::min(255.0f, tone * 1.03f)), 255};
            const Vector2* from = &src[q.first];
            Vector2 heart{0.0f, 0.0f};
            for (std::size_t i = 0; i < count; ++i) heart = Add(heart, Scale(from[i], 1.0f / static_cast<float>(count)));
            for (std::size_t i = 0; i < count; ++i) {
                const std::size_t j = (i + 1) % count;
                pieces.push_back({middle, heart, tint});
                pieces.push_back({t[i], from[i], tint});
                pieces.push_back({t[j], from[j], tint});
                pieces.push_back({t[j], from[j], tint});
            }
        }
        if (pieces.empty()) continue;
        if (!ground_.DrawPieces(pieces, time, weather)) {
            for (std::size_t i = 0; i + 3 < pieces.size(); i += 4) Tri(pieces[i].at, pieces[i + 1].at, pieces[i + 2].at, forest_.groundColor, forest_.groundColor, forest_.groundColor);
        }
        for (const Placed& q : placed) {  // frost, soot or slime lying on the plates
            if (coat <= 0.0f || !in(q)) continue;
            const std::size_t count = q.plate->poly.size();
            const Vector2* t = &top[q.first];
            Vector2 centre{0.0f, 0.0f};
            for (std::size_t i = 0; i < count; ++i) centre = Add(centre, Scale(t[i], 1.0f / static_cast<float>(count)));
            const Color edge = gfx::WithAlpha(cover, coat * q.pose.broken), heart = gfx::WithAlpha(gfx::Mix(cover, WHITE, 0.15f), coat * (0.45f + 0.4f * q.plate->r[0]) * q.pose.broken);
            for (std::size_t i = 0; i < count; ++i) Tri(centre, t[i], t[(i + 1) % count], heart, edge, edge);
        }
        for (const Placed& q : placed) {  // broken edges: a dark lip below, a lit one towards the light, a sheen when tipped to it
            if (!in(q)) continue;
            const std::size_t count = q.plate->poly.size();
            const Vector2* t = &top[q.first];
            const float edge = q.pose.broken * (1.0f - 0.55f * q.plate->u);
            Vector2 centre{0.0f, 0.0f};
            for (std::size_t k = 0; k < count; ++k) centre = Add(centre, Scale(t[k], 1.0f / static_cast<float>(count)));
            const float turned = Clamp((q.pose.tilt.x + q.pose.tilt.y) * 1.3f, 0.0f, 0.45f);
            if (turned > 0.03f) {
                const Color sheen = gfx::WithAlpha(WHITE, turned * 0.42f);
                for (std::size_t i = 0; i < count; ++i) Tri(centre, t[i], t[(i + 1) % count], sheen, sheen, sheen);
            }
            for (std::size_t i = 0; i < count; ++i) {
                const Vector2 a = t[i], c = t[(i + 1) % count], mid = Scale(Add(a, c), 0.5f);
                const Vector2 out = Normalize(Sub(mid, centre));
                const bool sunny = out.x + out.y < -0.15f;
                DrawLineEx(a, c, sunny ? 1.8f : 2.8f, sunny ? gfx::WithAlpha(gfx::Mix(soilLight, WHITE, 0.35f), 0.55f * edge) : gfx::WithAlpha(soilDark, 0.85f * edge));
            }
        }
    }
    // 4. While it is hot the light spills over the broken edges.
    if (heat > 0.05f && look.round) {
        BeginBlendMode(BLEND_ADDITIVE);
        DrawCircleGradient(scar.at, R * 0.72f, gfx::WithAlpha(look.light, std::min(0.30f, heat * 0.26f)), gfx::WithAlpha(look.light, 0.0f));
        EndBlendMode();
    }
}

}  // namespace elymon
