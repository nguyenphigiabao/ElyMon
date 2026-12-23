#pragma once

#include <array>
#include <vector>

#include "core/GameSettings.h"
#include "raylib.h"
#include "systems/EnvironmentSystem.h"

namespace elymon {

// One light of the frame: a soft disc added to the light map. Colour alpha = its brightness.
struct WorldLight {
    Vector2 position{0.0f, 0.0f};
    float radius = 200.0f;
    Color color{255, 255, 255, 255};
};

// Everything the lighting / post pass needs about this frame (filled by WorldRenderer::MakePostFrame).
struct PostFrame {
    Camera2D camera{};
    float time = 0.0f;
    const EnvironmentState* env = nullptr;
    GraphicsOptions options;
    const std::vector<WorldLight>* lights = nullptr;
    Vector2 focus{0.5f, 0.5f};      // screen position (0..1) the fog stays thin around: the player
    Vector2 drift{0.0f, 0.0f};      // how far the wind has carried the fog and the clouds
    Vector4 wash{0.0f, 0.0f, 0.0f, 0.0f};  // the biome's own light over the picture: colour, amount
    float heat = 0.0f;              // hot air over the whole ground here, 0..1
    float hotLights = 0.0f;         // hot air over fire and lava only, 0..1
    std::array<Vector4, 6> rings{}; // shockwaves bending the picture: world position, radius, strength
};

// Lighting and post-processing of the world layer (2026-12-22, docs/ENVIRONMENT_DESIGN.md). It runs between the
// world and everything that must stay crisp: the finished world (any Anti-Aliasing mode) is copied once off the
// frame buffer, lights go into a small light map, bright pixels standing in light bloom, and one shader puts it all
// back: ambient light + lights, bloom, fog, colour grading, heat haze, vignette. Shaders are compiled once in Init
// and render textures made again only when the window or the quality changes. Any shader that fails to compile
// switches the pass off (Ready() == false) and the world is only tinted by the time of day, never a crash.
class WorldPost {
public:
    WorldPost() = default;
    ~WorldPost();
    WorldPost(const WorldPost&) = delete;
    WorldPost& operator=(const WorldPost&) = delete;

    void Init(const EnvironmentConfig& config);
    bool Ready() const { return ready_; }
    // Call with the finished world on the screen, outside BeginMode2D.
    void Apply(const PostFrame& frame);
    void Unload();

private:
    bool Resize(int quality);
    void DrawLights(const PostFrame& frame);
    void DrawBloom(const EnvironmentState& env);

    EnvironmentConfig config_;
    bool ready_ = false;
    Shader composite_{}, bright_{}, blur_{};
    Texture2D glow_{};               // a light's falloff
    RenderTexture2D scene_{}, light_{}, bloomA_{}, bloomB_{};
    int quality_ = -1;
    struct {
        int light, bloom, screen, view, time, ambient, gains, fog, drift, focus, grade, wash, heat, rings;
    } loc_{};
    int brightLight_ = -1, brightTexel_ = -1, brightCut_ = -1, brightAmbient_ = -1, blurStep_ = -1;
};

}  // namespace elymon
