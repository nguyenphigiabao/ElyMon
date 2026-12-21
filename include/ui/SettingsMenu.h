#pragma once

#include <array>

#include "core/GameSettings.h"
#include "ui/UI.h"

namespace elymon {

class InputManager;

// Settings screen, two columns:
//   General  - display mode, FPS counter, interface scale, skill casting mode
//   Graphics - VFX quality, screen shake on/off and intensity
//   Audio    - master / SFX / music volume sliders (applied immediately)
//   Key Bindings (Advanced page) - rebind every game key except Esc
// The caller saves the settings when the screen closes and on exit.
class SettingsMenu {
public:
    enum class Action { None, Back, ToggleFullscreen, KeysChanged };

    void Reset() {
        focus_ = 0;
        keysPage_ = false;
        capturing_ = -1;
    }
    bool OnKeysPage() const { return keysPage_; }
    void OpenKeys() { keysPage_ = true; }
    // msaaAvailable: the window framebuffer has samples (otherwise MSAA is not offered).
    Action Draw(ui::Context& ctx, InputManager& input, GameSettings& settings, bool fullscreen, bool msaaAvailable);

private:
    Action DrawKeys(ui::Context& ctx, InputManager& input);

    int focus_ = 0;
    bool keysPage_ = false;
    int capturing_ = -1;       // action waiting for a key, -1 = none
    bool captureArmed_ = false;  // false on the frame the capture starts (that click is not the new binding)
    std::array<ui::ButtonAnim, 13> anims_{};
    std::array<ui::ButtonAnim, 40> keyAnims_{};
    std::array<bool, 4> dragging_{};  // shake intensity, master, sfx, music
};

}  // namespace elymon
