#pragma once

#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace elymon {

// Visual detail of skill effects (particle counts, glow layers, decals). It never changes
// damage, hitboxes or ranges, and Low still shows every skill's main shape and area.
enum class VfxQuality { Low = 0, Medium = 1, High = 2, Ultra = 3 };
const char* VfxQualityName(VfxQuality quality);

// Anti-aliasing of the world layer (WorldAntiAliasing). The UI is never filtered.
enum class AntiAliasing { Off = 0, Fxaa = 1, Msaa = 2 };
const char* AntiAliasingName(AntiAliasing mode);

// Lighting, day & night, weather and post-processing (2026-12-22, docs/ENVIRONMENT_DESIGN.md). `quality` sets how
// much of each is drawn (VFX Quality above is about skill effects only); the switches turn one part off completely.
struct GraphicsOptions {
    VfxQuality quality = VfxQuality::High;
    bool lighting = true;
    bool bloom = true;
    bool shadows = true;
    bool fog = true;
    bool weather = true;
    bool particles = true;   // leaves, dust, fireflies, snowflakes, embers...
    bool post = true;        // colour grading, heat haze, vignette
    bool dayNight = true;    // off: always daytime
};

// Player-adjustable options. Saved to %LOCALAPPDATA%/ELYMON/settings.json (beside the save) when they change and on exit
// (owner request in Phase 3.5H-D, ahead of the full Save System of Phase 8).
struct GameSettings {
    bool showFps = true;
    bool unlockFps = false;
    bool showDebug = false;    // F3, not saved
    bool fullscreen = false;
    float uiScale = 1.0f;      // multiplier on top of the window layout scale
    // Pet skills: true = Quick Cast with Indicator (hold key, aim, release), false = instant Quick Cast.
    bool castWithIndicator = true;
    bool discordPresence = true;  // Discord Rich Presence (core/DiscordPresence)
    // Graphics
    AntiAliasing antiAliasing = AntiAliasing::Msaa;  // falls back to FXAA when the GPU gives no MSAA
    VfxQuality vfxQuality = VfxQuality::High;
    bool screenShake = true;
    float shakeIntensity = 0.7f;  // 0..1
    GraphicsOptions graphics;
    // Audio, 0..1
    float masterVolume = 0.8f;
    float sfxVolume = 1.0f;
    float musicVolume = 0.7f;
    // Settings > Advanced key bindings: only the changed actions (InputManager::ExportOverrides encoding).
    std::vector<std::pair<std::string, std::vector<int>>> keyBinds;
};

// Missing file or fields keep the current values; out-of-range values are clamped.
bool LoadSettings(const std::filesystem::path& path, GameSettings& settings);
bool SaveSettings(const std::filesystem::path& path, const GameSettings& settings);

}  // namespace elymon
