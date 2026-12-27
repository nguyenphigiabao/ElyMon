#include "render/NovaScar.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"

namespace elymon {

using namespace elymon::math;

namespace {

float Hash(float n) {
    const float s = std::sin(n * 127.1f + 3.7f) * 43758.5453f;
    return s - std::floor(s);
}

float Smooth(float t) {
    t = Clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// The part of `poly` nearer to `site` than to `other` (one Voronoi cut).
void Cut(std::vector<Vector2>& poly, Vector2 site, Vector2 other) {
    const Vector2 mid = Scale(Add(site, other), 0.5f), n = Sub(other, site);
    auto side = [&](Vector2 p) { return (p.x - mid.x) * n.x + (p.y - mid.y) * n.y; };
    std::vector<Vector2> out;
    out.reserve(poly.size() + 1);
    for (std::size_t i = 0; i < poly.size(); ++i) {
        const Vector2 a = poly[i], b = poly[(i + 1) % poly.size()];
        const float da = side(a), db = side(b);
        if (da <= 0.0f) out.push_back(a);
        if ((da < 0.0f && db > 0.0f) || (da > 0.0f && db < 0.0f)) out.push_back(Lerp(a, b, da / (da - db)));
    }
    poly.swap(out);
}

}  // namespace

void NovaScar::Build(Vector2 where, float newSeed, float radius, const std::function<bool(Vector2)>& solid) {
    ScarShape shape;
    shape.broken = radius * kNovaBroken;
    shape.reach = radius;
    Build(where, newSeed, shape, solid);
}

void NovaScar::Build(Vector2 where, float newSeed, const ScarShape& shape, const std::function<bool(Vector2)>& solid) {
    at = where;
    seed = newSeed;
    plates.clear();
    rim.clear();
    cracks.clear();
    // Sites on a jittered sunflower: small plates in the middle, larger ones outside. The last ring only shapes the edge.
    const int kPlates = shape.plates, kGhosts = shape.line ? shape.plates : std::max(12, shape.plates * 26 / 64);
    const float broken = shape.broken, radius = shape.reach;
    const Vector2 along = shape.line ? Sub(shape.to, where) : Vector2{0.0f, 0.0f};
    const float length = Length(along);
    const Vector2 axis = length > 1.0f ? Scale(along, 1.0f / length) : Vector2{1.0f, 0.0f}, across{-axis.y, axis.x};
    const bool fan = shape.arcSpread > 0.0f && shape.arcSpread < 2.0f * kPi - 0.01f;
    auto inside = [&](Vector2 p) {  // a fan breaks only in front of the blow
        if (!fan) return true;
        const Vector2 d = Sub(p, where);
        float turn = std::atan2(d.y, d.x) - shape.arcCenter;
        turn = std::atan2(std::sin(turn), std::cos(turn));
        return Length(d) > broken * 0.12f && std::fabs(turn) < shape.arcSpread * 0.5f;
    };
    std::vector<Vector2> sites;
    for (int i = 0; shape.line && i < kPlates + kGhosts; ++i) {  // a furrow: rows across the way, the outer rows only shape the edge
        const float f = static_cast<float>(i);
        const bool ghost = i >= kPlates;
        const float x = ghost ? (std::floor((f - static_cast<float>(kPlates)) * 0.5f) + Hash(seed + f * 1.9f)) * 2.0f / static_cast<float>(kGhosts) * 1.1f - 0.05f
                              : (f + 0.3f + 0.4f * Hash(seed + f * 1.9f)) / static_cast<float>(kPlates);
        const float side = i % 2 == 0 ? 1.0f : -1.0f;
        const float w = ghost ? side * (1.15f + 0.3f * Hash(seed + f * 2.7f)) : side * (0.10f + 0.72f * Hash(seed + f * 2.7f));
        sites.push_back(Add(at, Add(Scale(axis, x * length), Scale(across, w * broken))));
    }
    if (shape.line) {  // both ends come to a point
        for (const float x : {-0.09f, 1.09f}) {
            for (const float w : {-0.5f, 0.5f}) {
                sites.push_back(Add(at, Add(Scale(axis, x * length + (x < 0.0f ? -0.2f : 0.2f) * broken), Scale(across, w * broken))));
            }
        }
    }
    for (int i = 0; !shape.line && i < kPlates + kGhosts; ++i) {
        const float f = static_cast<float>(i);
        const bool ghost = i >= kPlates;
        const float r = ghost ? broken * (1.08f + 0.16f * Hash(seed + f * 1.9f))
                              : broken * std::pow((f + 0.4f) / static_cast<float>(kPlates), 0.6f) * (0.94f + 0.12f * Hash(seed + f * 1.9f));
        const float a = (ghost ? f * 2.0f * kPi / static_cast<float>(kGhosts) : f * 2.39996f) + (Hash(seed + f * 2.7f) - 0.5f) * (ghost ? 0.12f : 0.5f);
        sites.push_back(Add(at, Scale(FromAngle(a), r)));
    }
    for (int i = 0; i < kPlates; ++i) {
        const Vector2 s = sites[static_cast<std::size_t>(i)];
        if (!solid(s) || !inside(s)) continue;
        const float k = shape.line ? broken * 2.2f : radius * 0.4f;
        Plate p;
        p.poly = {{s.x - k, s.y - k}, {s.x - k, s.y + k}, {s.x + k, s.y + k}, {s.x + k, s.y - k}};
        for (std::size_t j = 0; j < sites.size() && p.poly.size() >= 3; ++j) {
            if (static_cast<int>(j) != i) Cut(p.poly, s, sites[j]);
        }
        if (p.poly.size() < 3) continue;
        for (const Vector2& v : p.poly) p.centre = Add(p.centre, Scale(v, 1.0f / static_cast<float>(p.poly.size())));
        if (shape.line) {
            const Vector2 d = Sub(p.centre, at);
            const float off = Dot(d, across), way = Clamp(Dot(d, axis) / std::max(1.0f, length), 0.0f, 1.0f);
            p.u = Clamp(std::fabs(off) / broken, 0.0f, 1.0f);
            p.away = Normalize(Add(Scale(across, off < 0.0f ? -1.0f : 1.0f), Scale(axis, 0.35f)));
            p.start = 0.02f + way * std::min(0.30f, length / 1500.0f);  // it runs along with the charge
        } else {
            p.u = Clamp(Distance(p.centre, at) / broken, 0.0f, 1.0f);
            p.away = p.u > 0.02f ? Normalize(Sub(p.centre, at)) : Vector2{0.0f, 0.0f};
            p.start = 0.02f + p.u * 0.09f;  // the blow travels outwards
        }
        if (p.u > 0.74f && Hash(seed + static_cast<float>(i) * 7.7f) < 0.42f) continue;  // held: a ragged outline
        for (std::size_t k2 = 0; k2 < p.r.size(); ++k2) p.r[k2] = Hash(seed + static_cast<float>(i) * 3.31f + static_cast<float>(k2) * 17.3f);
        plates.push_back(std::move(p));
    }
    // An edge no other plate shares is where the whole ground begins; its wall is seen when it lies on the far side.
    for (std::size_t i = 0; i < plates.size(); ++i) {
        const std::vector<Vector2>& q = plates[i].poly;
        for (std::size_t e = 0; e < q.size(); ++e) {
            const Vector2 a = q[e], b = q[(e + 1) % q.size()], mid = Scale(Add(a, b), 0.5f);
            if (mid.y > plates[i].centre.y - 2.0f) continue;
            bool shared = false;
            for (std::size_t j = 0; j < plates.size() && !shared; ++j) {
                if (j == i || DistanceSq(plates[j].centre, mid) > radius * radius * 0.1f) continue;
                const std::vector<Vector2>& o = plates[j].poly;
                for (std::size_t f = 0; f < o.size() && !shared; ++f) {
                    shared = DistanceSq(Scale(Add(o[f], o[(f + 1) % o.size()]), 0.5f), mid) < 1.0f;
                }
            }
            if (!shared) rim.push_back({a, b});
        }
    }
    // Broken edges are not straight: extra corners along them, each chipped off a little.
    for (Plate& p : plates) {
        std::vector<Vector2> rough;
        for (std::size_t e = 0; e < p.poly.size(); ++e) {
            const Vector2 a = p.poly[e], b = p.poly[(e + 1) % p.poly.size()];
            const int parts = std::clamp(static_cast<int>(Distance(a, b) / 15.0f), 1, 4);
            for (int k = 0; k < parts; ++k) {
                const float g = seed + a.x * 0.31f + a.y * 0.17f + static_cast<float>(k) * 5.3f + p.centre.x;
                const float at01 = (static_cast<float>(k) + (k == 0 ? 0.0f : 0.5f * (Hash(g) - 0.5f))) / static_cast<float>(parts);
                rough.push_back(Lerp(a, b, at01));
                p.chip.push_back((k == 0 ? 0.13f : 0.17f) * Hash(g * 1.7f));
            }
        }
        p.poly.swap(rough);
    }
    // Cracks run on through the ground that held, some of them fork.
    const int kCracks = shape.cracks;
    const float thin = Clamp(broken / 211.2f, 0.35f, 1.0f);
    for (int i = 0; i < kCracks; ++i) {
        const float f = static_cast<float>(i) + 50.0f;
        float a = (static_cast<float>(i) + 0.7f * Hash(seed + f)) * 2.0f * kPi / static_cast<float>(kCracks);
        Crack c;
        c.width = (12.0f + 9.0f * Hash(seed + f * 1.3f)) * thin;
        Vector2 p = Add(at, Scale(FromAngle(a), broken * 0.68f));  // its root lies under the plates
        if (shape.line) {  // off to both sides, leaning the way of the charge
            const float side = i % 2 == 0 ? 1.0f : -1.0f;
            p = Add(at, Add(Scale(axis, length * (static_cast<float>(i) + 0.6f) / static_cast<float>(kCracks)), Scale(across, side * broken * 0.5f)));
            a = std::atan2(axis.y, axis.x) + side * (0.65f + 0.5f * Hash(seed + f));
        } else if (fan) {
            a = shape.arcCenter + ((static_cast<float>(i) + 0.5f) / static_cast<float>(kCracks) - 0.5f) * shape.arcSpread * 0.95f;
            p = Add(at, Scale(FromAngle(a), broken * 0.68f));
        }
        const int steps = 7 + static_cast<int>(4.0f * Hash(seed + f * 2.1f));
        for (int s = 0; s <= steps && solid(p); ++s) {
            c.line.push_back(p);
            const float g = f * 7.0f + static_cast<float>(s);
            a += (Hash(seed + g) - 0.5f) * (s < 3 ? 0.3f : 1.1f);
            p = Add(p, Scale(FromAngle(a), (shape.line ? broken * 2.4f : radius) * (0.045f + 0.035f * Hash(seed + g * 1.7f))));
        }
        if (c.line.size() < 3) continue;
        if (i % 2 == 0 && c.line.size() >= 6) {
            Crack fork;
            fork.width = c.width * 0.55f;
            Vector2 q = c.line[c.line.size() / 2 + 1];
            float b = a + (Hash(seed + f * 5.0f) < 0.5f ? -0.9f : 0.9f);
            for (int s = 0; s < 4 && solid(q); ++s) {
                fork.line.push_back(q);
                b += (Hash(seed + f * 9.0f + static_cast<float>(s)) - 0.5f) * 0.9f;
                q = Add(q, Scale(FromAngle(b), radius * 0.05f));
            }
            if (fork.line.size() >= 3) cracks.push_back(std::move(fork));
        }
        cracks.push_back(std::move(c));
    }
}

float NovaScarOpen(float age, float life) {
    const float close = std::min(2.4f, life * 0.42f);
    return 1.0f - Smooth((age - (life - close)) / (close / 1.2f));
}

namespace {
NovaPlatePose PoseHeavedPlate(const NovaScar::Plate& plate, float age, const ScarForce& how) {
    NovaPlatePose out;
    if (age <= 0.0f) return out;
    const auto& r = plate.r;
    const float u = plate.u, broken = 211.2f * how.scale;
    const Vector2 own = FromAngle(r[1] * 2.0f * kPi), away = u > 0.02f ? plate.away : own;
    // Heaving: a dome of loose plates, from the middle outwards, trembling harder and harder.
    const float k = Clamp(age / how.swell, 0.0f, 1.0f), felt = Smooth(k * 1.7f - u * 0.7f);
    const float burst = age - how.swell - 0.10f * u;
    const float held = 1.0f - Smooth(burst / 0.14f);
    const float dome = 0.20f * broken * how.force * felt * (1.0f - u * u);
    const float shiver = felt * (0.4f + k) * 2.4f * std::sin(age * (34.0f + 9.0f * r[0]) + r[1] * 40.0f);
    if (burst <= 0.0f) {
        out.height = dome + shiver;
        out.tilt = Add(Scale(away, -0.34f * u * felt), Scale(own, 0.07f * felt * std::sin(age * 27.0f + r[2] * 30.0f)));
        out.turn = 0.10f * (r[0] - 0.5f) * felt;
        out.size = 1.0f - (0.05f + 0.06f * r[2]) * felt;
        out.broken = 0.75f * felt;
        return out;
    }
    // Bursting: the middle goes up highest and comes down on the rim, the rim is shouldered aside.
    const float high = std::min(150.0f, broken * how.force * (0.50f + 0.65f * r[0]) * (1.0f - 0.72f * u));
    const float flight = 0.36f + high * 0.0048f, s = Clamp(burst / flight, 0.0f, 1.0f);
    const float open = NovaScarOpen(age, how.life);
    float air = high * 4.0f * s * (1.0f - s);
    if (burst > flight) {  // one small hop on landing
        const float h = Clamp((burst - flight) / 0.2f, 0.0f, 1.0f);
        air = high * 0.08f * 4.0f * h * (1.0f - h);
    }
    const bool core = u < 0.58f;
    const float go = core ? (0.70f + 0.40f * r[2] - u) * broken : (0.04f + 0.06f * r[2]) * broken;
    const float rest = core ? 7.0f + 9.0f * r[0] : Lerp(15.0f, 2.0f, (u - 0.58f) / 0.42f) * std::min(1.0f, how.scale * 1.6f);
    out.height = air + (rest * s + (dome + shiver) * held) * open;
    out.shift = Scale(away, go * s * open);
    const float side = r[3] < 0.5f ? -1.0f : 1.0f;
    out.turn = side * (core ? 0.5f + 1.3f * r[0] : 0.12f * r[1]) * s * open;
    out.tilt = Add(Scale(away, (core ? 0.10f - 0.30f * r[2] : -(0.14f + 0.22f * r[2])) * s * open), Scale(own, std::sin(kPi * s) * (core ? 0.75f : 0.25f)));
    out.size = 1.0f - (core ? 0.16f + 0.12f * r[0] : 0.05f) * open;
    out.broken = open;
    return out;
}
}  // namespace

NovaPlatePose PoseNovaPlate(const NovaScar::Plate& plate, float age, const ScarForce& how) {
    if (how.swell > 0.0f) return PoseHeavedPlate(plate, age, how);
    NovaPlatePose out;
    const float t = age - plate.start;
    if (t <= 0.0f) return out;
    const auto& r = plate.r;
    // Thrown highest half-way out; the middle, under the blow itself, is only pressed down.
    const float bell = std::sin(kPi * Clamp((plate.u - 0.16f) / 1.02f, 0.0f, 1.0f));
    const float high = 88.0f * how.scale * how.force * bell * bell * (0.45f + 0.9f * r[0]);
    const float flight = 0.34f + high * 0.0052f;
    const float s = Clamp(t / flight, 0.0f, 1.0f);
    float air = high * 4.0f * s * (1.0f - s);
    if (t > flight) {  // one small hop on landing
        const float h = Clamp((t - flight) / 0.2f, 0.0f, 1.0f);
        air = high * 0.1f * 4.0f * h * (1.0f - h);
    }
    const float open = NovaScarOpen(age - 0.35f * r[3] * std::min(1.0f, how.life / 9.0f), how.life);  // they do not all close together
    const float rest = Smooth(s * 1.15f) * open;
    // Where it stays: a sunken middle, a raised rim round it, almost level at the edge.
    const float bowl = plate.u < 0.36f ? Lerp(-22.0f, 19.0f, Smooth((plate.u - 0.16f) / 0.20f)) : Lerp(19.0f, 0.5f, Smooth((plate.u - 0.36f) / 0.6f));
    const Vector2 away = plate.away;
    const float deep = how.scale * std::min(1.25f, how.force);
    out.height = air + (bowl + (r[1] - 0.5f) * 13.0f * bell) * deep * rest;
    out.shift = Scale(away, (air * 0.16f) + (3.0f + 9.0f * r[2]) * how.scale * bell * rest);
    const float side = r[3] < 0.5f ? -1.0f : 1.0f;
    out.turn = side * ((0.03f + 0.13f * r[1]) * bell * rest + 0.5f * r[0] * bell * std::sin(kPi * s));
    // The rim leans outwards; in the air every plate also rolls its own way.
    const float roll = std::sin(kPi * s) * 0.55f * bell;
    out.tilt = Add(Scale(away, -(0.14f + 0.24f * r[2]) * bell * rest),
                   Scale(FromAngle(r[1] * 2.0f * kPi), roll));
    out.size = 1.0f - (Lerp(0.15f, 0.015f, plate.u) + 0.05f * r[0]) * rest;  // wide gaps in the middle, hairlines outside
    out.broken = rest;
    return out;
}

}  // namespace elymon
