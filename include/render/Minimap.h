#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core/Config.h"
#include "raylib.h"
#include "world/World.h"

namespace elymon {

class World;
class GameSession;
namespace ui {
struct Context;
}

// Phase 4A-1 minimap (temporary, top-right under the region badge): the terrain baked once into a
// small texture (meadow, groves, trees, trails, water, the dense forest past the edge) plus
// markers for the camp, the Training Ground, the pet and the player. The full World Map (M)
// arrives in Phase 4A-2.
void DrawEventIcon(Vector2 center, float size, Color color, float time);  // the burst that marks a world event

class Minimap {
public:
    Minimap() = default;
    ~Minimap();
    Minimap(const Minimap&) = delete;
    Minimap& operator=(const Minimap&) = delete;

    void Init(const World& world, const TerrainConfig& config);

    // Phase 4A rotation: the map picture of a layout. Pure CPU work (worker thread safe): `trees` are
    // the canopy centres / radii of that layout's ecology.
    struct Picture {
        std::vector<Color> pixels;
        int width = 0;
        int height = 0;
    };
    struct TreeDot {
        Vector2 position;
        float radius;
    };
    static Picture Bake(const Terrain& terrain, Rectangle bounds, const TerrainConfig& config, const BiomeAssignment& assignment,
                        const std::vector<TreeDot>& trees);
    static std::vector<TreeDot> TreesOf(const std::vector<WorldProp>& props);
    void Upload(const Picture& picture);
    // Phase 4H: a new picture of the same size goes up a band of rows per frame (the 40 800^2 map's
    // picture is 2550^2: one upload at the end of a biome shift stalled a frame). Call once per frame.
    void UploadQueued(Picture picture);
    void Pump();
    void Unload();
    bool Ready() const { return texture_.id != 0; }

    struct Markers {
        Vector2 player{0.0f, 0.0f};
        float playerFacing = 0.0f;
        bool hasPet = false;
        Vector2 pet{0.0f, 0.0f};
        Vector2 camp{0.0f, 0.0f};
        Vector2 training{0.0f, 0.0f};
        bool hasTraining = false;
        // 2026-12-14: bosses (Main = the shrine, or the boss itself while it is up; Sub = while one roams) and the waypoint.
        struct BossMark {
            Vector2 position;
            Color color;
            bool main;
            bool awake;  // a Main Boss that is up (not just its shrine)
            std::string name;  // shown on the World Map
        };
        std::vector<BossMark> bosses;
        // NPCs & Quests (2026-12-16): quest givers of discovered biomes; state 0 Locked .. 4 Finished (QuestState).
        struct NpcMark {
            Vector2 position;
            int state;
            Color color;
            std::string name;
        };
        std::vector<NpcMark> npcs;
        // World Events: where it is (a storm covers its biome: no area), and the cores / motes lying about.
        struct EventMark {
            bool on = false;
            Vector2 position{0.0f, 0.0f};
            float radius = 0.0f;
            Color color{255, 255, 255, 255};
            std::string name;
            std::vector<Vector2> pieces;
        } event;
        std::vector<Vector2> chests;  // placed Storage Chests (owner 2026-12-19)
        bool hasWaypoint = false;
        Vector2 waypoint{0.0f, 0.0f};
    };
    // Bosses of discovered biomes, as the World Map shows them.
    static void AddBosses(Markers& markers, const World& world, const GameSession& session);
    // `area` in screen pixels; `span` = world units shown across the map at zoom 1.
    void Draw(const ui::Context& ctx, Rectangle area, const Markers& markers, float span) const;

    // 2026-12-14: zoom (mouse wheel, centred on the cursor) and a view that drifts back to the player
    // once the mouse leaves the map. Both conversions use the same view as Draw, at any zoom.
    static constexpr float kMinZoom = 0.5f;
    static constexpr float kMaxZoom = 4.0f;
    void UpdateView(Rectangle area, Vector2 player, float span, Vector2 mouse, float wheel, float dt);
    void SetZoom(float zoom);  // dev / tests: jump straight to a zoom
    void ZoomBy(float factor);  // the + / - buttons (smooth, about the centre)
    // The round minimap's + (which 0) and - (1) buttons on the rim: centre (and radius) in screen pixels.
    static Vector2 ZoomButton(Rectangle area, int which, float* radius = nullptr);
    float Zoom() const { return zoom_; }
    Vector2 ScreenToWorld(Rectangle area, Vector2 player, float span, Vector2 screen) const;
    Vector2 WorldToScreen(Rectangle area, Vector2 player, float span, Vector2 world) const;

    // Phase 4A-2 World Map (M): the whole world, unexplored land under fog, biome names and markers.
    // Returns true when the close button was clicked.
    void UpdateFog(const std::vector<std::uint8_t>& explored, int columns, int revision);
    bool DrawWorldMap(ui::Context& ctx, const World& world, const GameSession& session, const Markers& markers) const;
    // The World Map's picture on screen, and a point on it in world coordinates (click -> waypoint, 2026-12-15).
    static Rectangle WorldMapArea(const ui::Context& ctx);
    Vector2 WorldMapToWorld(const ui::Context& ctx, Rectangle bounds, Vector2 screen) const;
    // 2026-12-22: wheel zoom on the World Map (x1 whole world .. x8), about the cursor. Reset when the map opens.
    static constexpr float kMapMaxZoom = 8.0f;
    void ResetWorldMap() { mapZoom_ = 1.0f; mapCentre_ = {0.5f, 0.5f}; }
    void SetWorldMapView(float zoom, Vector2 centre) { mapZoom_ = zoom < 1.0f ? 1.0f : zoom > kMapMaxZoom ? kMapMaxZoom : zoom; mapCentre_ = centre; }  // dev
    void ZoomWorldMap(const ui::Context& ctx, float wheel);
    float WorldMapZoom() const { return mapZoom_; }
    // The part of the world shown, as fractions of the world (x, y, width, height in 0..1).
    Rectangle WorldMapView() const;

private:
    Texture2D texture_{};
    Texture2D fog_{};
    int fogRevision_ = -1;
    int fogColumns_ = 0;
    float unitsPerPixel_ = 16.0f;
    float zoom_ = 1.0f;
    float targetZoom_ = 1.0f;
    Vector2 offset_{0.0f, 0.0f};  // view centre - player (world units)
    Vector2 anchor_{0.0f, 0.0f};  // screen point the wheel zoomed about
    bool anchored_ = false;
    float mapZoom_ = 1.0f;
    Vector2 mapCentre_{0.5f, 0.5f};  // World Map view centre, fractions of the world
    Picture queued_;
    int queuedRow_ = 0;
};

}  // namespace elymon
