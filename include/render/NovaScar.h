#pragma once

#include <array>
#include <functional>
#include <vector>

#include "raylib.h"

namespace elymon {

// The ground Starfall Nova breaks (2026-12-22): plates cut from the real ground, thrown up by the burst, dropped
// back as a cratered rim, closed again at the end. Geometry only (no drawing), so the tests can check it.
// Since the VFX Overhaul every skill can break ground this way (VfxBreak): round, in a fan, or as a furrow.
struct ScarShape {
    float broken = 211.2f;  // the plates reach this far (a furrow: its half width)
    float reach = 320.0f;   // the cracks run on to here
    int plates = 64;
    int cracks = 11;
    float arcCenter = 0.0f, arcSpread = 0.0f;  // radians; > 0: only this fan
    Vector2 to{0.0f, 0.0f};
    bool line = false;      // a furrow from `where` to `to`
};

struct NovaScar {
    struct Plate {
        std::vector<Vector2> poly;  // world position of its outline when the ground is whole
        std::vector<float> chip;    // how far each corner broke off towards the centre (fraction)
        Vector2 centre{0.0f, 0.0f};
        float u = 0.0f;             // 0 in the middle .. 1 at the edge of the broken ground
        Vector2 away{0.0f, 0.0f};   // the way the blow pushes it
        float start = 0.0f;         // seconds until the blow reaches it
        std::array<float, 4> r{};   // its own random numbers, 0..1
    };
    struct Edge {
        Vector2 a{0.0f, 0.0f}, b{0.0f, 0.0f};  // the ground stops here
    };
    struct Crack {
        std::vector<Vector2> line;  // from the broken ground outwards
        float width = 8.0f;
    };
    Vector2 at{0.0f, 0.0f};
    float seed = -1.0f;
    std::vector<Plate> plates;
    std::vector<Edge> rim;          // only the edges whose wall faces the viewer (the far side)
    std::vector<Crack> cracks;

    // `solid(p)`: is there ground at p (water and lava do not break). `radius` = the reach of the Nova.
    void Build(Vector2 where, float newSeed, float radius, const std::function<bool(Vector2)>& solid);
    void Build(Vector2 where, float newSeed, const ScarShape& shape, const std::function<bool(Vector2)>& solid);
};

// Where one plate is `age` seconds after the burst.
struct NovaPlatePose {
    Vector2 shift{0.0f, 0.0f};  // over the ground
    float height = 0.0f;        // above (+) or below (-) it
    float turn = 0.0f;          // radians
    Vector2 tilt{0.0f, 0.0f};   // height gained per unit along x / y
    float size = 1.0f;
    float broken = 0.0f;        // 0 whole .. 1 broken off (chipped corners, dark edges)
};
// How hard and how long: the defaults are Starfall Nova itself.
struct ScarForce {
    float scale = 1.0f;  // size of the broken ground next to the Nova's
    float force = 1.0f;  // height of the throw, depth of the hole
    float life = 9.0f;
    // > 0: broken from below by something climbing out (a Celestial, 2026-12-27). The ground heaves up for this long,
    // then its middle is flung out on to the rim and a pit stays open.
    float swell = 0.0f;
};
NovaPlatePose PoseNovaPlate(const NovaScar::Plate& plate, float age, const ScarForce& how = {});

// The scar lasts this long; the plates are back in place at the end, so it disappears without a cut.
inline constexpr float kNovaScarLife = 9.0f;
// 1 while the ground is broken, down to 0 as it closes.
float NovaScarOpen(float age, float life = kNovaScarLife);
inline constexpr float kNovaBroken = 0.66f;  // the broken ground reaches this part of the Nova's radius

}  // namespace elymon
