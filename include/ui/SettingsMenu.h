#pragma once

#include <array>

#include "core/GameSettings.h"
#include "ui/UI.h"

namespace elymon {

class InputManager;

// Settings screen, two columns:
//   General  - display mode, FPS counter, interface scale, skill casting mode, Discord Rich Presence
//   Graphics - VFX quality, screen shake on/off and intensity
//   Audio    - master / SFX / music volume sliders (applied immediately)
//   Lighting & Weather page - graphics quality and the switches of GraphicsOptions
//   Key Bindings (Advanced page) - rebind every game key except Esc
// The caller saves the settings when the screen closes and on exit.
class SettingsMenu {
public:
    enum class Action { None, Back, ToggleFullscreen, KeysChanged };

    void Reset() {
        focus_ = 0;
        page_ = Page::Main;
        capturing_ = -1;
    }
    bool OnSubPage() const { return page_ != Page::Main; }
    void OpenKeys() { page_ = Page::Keys; }
    void OpenGraphics() { page_ = Page::Graphics; }
    // msaaAvailable: the window framebuffer has samples (otherwise MSAA is not offered).
    Action Draw(ui::Context& ctx, InputManager& input, GameSettings& settings, bool fullscreen, bool msaaAvailable);

private:
    enum class Page { Main, Graphics, Keys };
    Action DrawKeys(ui::Context& ctx, InputManager& input);
    Action DrawGraphics(ui::Context& ctx, InputManager& input, GraphicsOptions& options);

    int focus_ = 0;
    Page page_ = Page::Main;
    int capturing_ = -1;       // action waiting for a key, -1 = none
    bool captureArmed_ = false;  // false on the frame the capture starts (that click is not the new binding)
    std::array<ui::ButtonAnim, 15> anims_{};
    std::array<ui::ButtonAnim, 10> graphicsAnims_{};
    std::array<ui::ButtonAnim, 40> keyAnims_{};
    std::array<bool, 4> dragging_{};  // shake intensity, master, sfx, music
};

}  // namespace elymon
