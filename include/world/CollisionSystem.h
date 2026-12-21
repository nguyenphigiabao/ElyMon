#pragma once

#include <vector>

#include "raylib.h"

namespace elymon {

class World;

struct CollisionResult {
    int tested = 0;    // collider pairs checked
    int contacts = 0;  // pushes applied
};

// Circle-vs-circle collision against the static world colliders, plus the
// world boundary. Entities slide along obstacles instead of stopping dead.
class CollisionSystem {
public:
    // How the terrain blocks: Ground (animals, bosses: water, lava and the border), Walker (the player and the pet:
    // they swim or, with DuckFeed Boots / a Pet Float, walk on water; only lava and the border block; 2026-12-05)
    // or Sea (sea creatures: land blocks), Over (lava crossers: only the border blocks; 2026-12-20).
    enum class Mode : unsigned char { Ground, Walker, Sea, Over };
    CollisionResult ResolveCircle(const World& world, Vector2& position, float radius, int iterations = 4, Mode mode = Mode::Ground);
    bool Overlaps(const World& world, Vector2 position, float radius, float tolerance = 0.0f);
    static void ClampToBounds(const World& world, Vector2& position, float radius);
    // Deep water / forest edge (Phase 4A). Returns true if the circle was moved.
    static bool PushOutOfTerrain(const World& world, Vector2& position, float radius, Mode mode = Mode::Ground);

private:
    std::vector<int> scratch_;
};

}  // namespace elymon
