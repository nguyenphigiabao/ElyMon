#pragma once

#include <vector>

#include "core/Config.h"
#include "raylib.h"
#include "world/Terrain.h"

namespace elymon {

// What the weather does to the ground (all zero = the plain ground, as in the previews).
struct GroundWeather {
    Vector4 amounts{0.0f, 0.0f, 0.0f, 0.0f};  // wet, snow cover, falling rain, ground fog
    Vector3 fogColor{1.0f, 1.0f, 1.0f};
    Vector2 drift{0.0f, 0.0f};
    Vector4 glint{0.0f, 0.0f, 0.0f, 0.0f};    // light on water: colour, strength
};

// One corner of a piece of ground drawn away from where it belongs (Starfall Nova's broken plates).
struct GroundVertex {
    Vector2 at{0.0f, 0.0f};      // where it is drawn
    Vector2 source{0.0f, 0.0f};  // which point of the ground it shows
    Color tint{255, 255, 255, 255};
};

// Phase 4A ground: one shader pass draws the whole visible ground from the terrain grid
// (meadow tones, grove floor, dirt trails, shores, animated water, foam, the dark forest past
// the edge). The grid is uploaded once as a float texture when the world is generated;
// nothing is baked or loaded in the game loop. If the shader cannot be built, the old flat
// ground colour is drawn instead.
class TerrainRenderer {
public:

    TerrainRenderer() = default;
    ~TerrainRenderer();
    TerrainRenderer(const TerrainRenderer&) = delete;
    TerrainRenderer& operator=(const TerrainRenderer&) = delete;

    void Init(const Terrain& terrain, const TerrainConfig& config);
    void Unload();
    bool Ready() const { return ready_; }

    // Draws the ground of `worldArea` (inside BeginMode2D, world coordinates).
    void Draw(Rectangle worldArea, float time, const GroundWeather& weather) const;
    // Graphics Preview: draws the ground of `worldSource` into `dest` (any coordinates).
    // `preview`: draw with this biome layout instead of the world's (rotation preview).
    void DrawRegion(Rectangle worldSource, Rectangle dest, float time, const BiomeAssignment* preview = nullptr,
                    const GroundWeather& weather = {}) const;
    // Pieces of the real ground, four corners each (counter-clockwise on screen). False if there is no ground shader.
    bool DrawPieces(const std::vector<GroundVertex>& quads, float time, const GroundWeather& weather) const;

private:
    void Begin(float time, const BiomeAssignment* preview, const GroundWeather& weather) const;
    Texture2D grid_{};
    Texture2D weightsA_{};  // biome weights (Phase 4A-2)
    Texture2D weightsB_{};
    Shader shader_{};
    bool ready_ = false;
    float cell_ = 32.0f;
    int cols_ = 0;
    int rows_ = 0;
    int timeLoc_ = -1;
    int weightsALoc_ = -1;
    int weightsBLoc_ = -1;
    int assignOldLoc_ = -1;
    int assignNewLoc_ = -1;
    int shiftLoc_ = -1;
    int weatherLoc_ = -1, fogLoc_ = -1, driftLoc_ = -1, glintLoc_ = -1;
    const Terrain* terrain_ = nullptr;
};

}  // namespace elymon
