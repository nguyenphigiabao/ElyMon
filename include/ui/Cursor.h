#pragma once

#include "core/AssetManager.h"
#include "ui/UI.h"

namespace elymon::ui {

inline constexpr const char* kCursorSprite = "ui/cursor";              // assets/svg/ui/cursor.svg
inline constexpr const char* kCursorHoverSprite = "ui/cursor_hover";  // same outline, brighter
inline constexpr const char* kAttackBarSprite = "ui/attack_bar";           // gold crest + empty crystal blade
inline constexpr const char* kAttackBarFillSprite = "ui/attack_bar_fill";  // the lit blade, same frame

// ELYMON's own mouse cursor (2026-12-22): replaces the Windows one while the game window is focused and the mouse is
// over it. It only draws; ctx.mouse, clicks and hit boxes are untouched. Without its art the Windows cursor stays.
class Cursor {
public:
    void Init(const AssetManager& assets);
    // Call last in the frame, above everything. `always` (screenshots) draws it without touching the Windows cursor.
    void Draw(const Context& ctx, bool always);
    // Attack indicator: a small crystal blade under the cursor fills while the held item recovers (`ready` 0..1),
    // flashes once at 1 and disappears. Call before Draw.
    void DrawAttackBar(const Context& ctx, bool always, float ready);

private:
    Sprite normal_{}, bright_{}, bar_{}, barFill_{};
    float barFlash_ = 1.0f;  // 0..1 after the held item became ready; 1 = hidden
    float hover_ = 0.0f;  // over something clickable
    float press_ = 0.0f;  // left button held
    float pulse_ = 1.0f;  // 0..1 ring after a click on the UI; 1 = done
};

}  // namespace elymon::ui
