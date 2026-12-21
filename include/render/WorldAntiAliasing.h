#pragma once

#include "core/GameSettings.h"
#include "raylib.h"

namespace elymon {

// Anti-aliasing of the world layer (terrain, props, creatures, VFX).
//   MSAA: the window's 4x multisample framebuffer smooths shape edges as they are drawn.
//   FXAA: the world is drawn into a screen-sized texture, then filtered onto the screen.
//   Off:  multisampling is switched off for the world.
// The UI is always drawn afterwards straight to the screen (MSAA when the window has it),
// so text and icons never pass through FXAA.
class WorldAntiAliasing {
public:
    WorldAntiAliasing() = default;
    WorldAntiAliasing(const WorldAntiAliasing&) = delete;
    WorldAntiAliasing& operator=(const WorldAntiAliasing&) = delete;
    ~WorldAntiAliasing();

    void Init();  // after the window exists: reads the framebuffer sample count, builds the FXAA shader
    bool MsaaAvailable() const { return msaaSamples_ > 1; }
    int MsaaSamples() const { return msaaSamples_; }
    bool FxaaAvailable() const { return fxaa_.id != 0; }
    // What really runs for a wanted mode (MSAA falls back to FXAA when the framebuffer has no samples).
    AntiAliasing Effective(AntiAliasing wanted) const;

    void Begin(AntiAliasing wanted);  // inside BeginDrawing, before the world
    void End();                       // after the world, before the UI
    void Unload();

private:
    void SetMultisample(bool on);

    int msaaSamples_ = 0;
    Shader fxaa_{};
    int texelLoc_ = -1;
    RenderTexture2D target_{};
    AntiAliasing active_ = AntiAliasing::Msaa;
    bool begun_ = false;
};

}  // namespace elymon
