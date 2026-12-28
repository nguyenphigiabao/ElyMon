#include "ui/SettingsMenu.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "core/InputManager.h"

namespace elymon {

namespace {
constexpr float kMinUiScale = 0.8f;
constexpr float kMaxUiScale = 1.3f;
constexpr float kUiScaleStep = 0.1f;

float StepScale(float value, float dir) {
    const float next = std::round((value + dir * kUiScaleStep) * 10.0f) / 10.0f;
    return std::clamp(next, kMinUiScale, kMaxUiScale);
}

// Keyboard navigation follows the two columns, then Back.
enum Row {
    kDisplay = 0,
    kFps,
    kUnlock,
    kScale,
    kCasting,
    kDiscord,
    kAntiAlias,
    kVfx,
    kShake,
    kShakeIntensity,
    kMaster,
    kSfx,
    kMusic,
    kLighting,
    kKeys,
    kBack,
    kRowCount
};
}  // namespace

SettingsMenu::Action SettingsMenu::Draw(ui::Context& ctx, InputManager& input, GameSettings& settings,
                                        bool fullscreen, bool msaaAvailable) {
    if (page_ == Page::Keys) return DrawKeys(ctx, input);
    if (page_ == Page::Graphics) return DrawGraphics(ctx, input, settings.graphics);
    ui::DimScreen(ctx, 0.5f);

    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);
    const float rowH = ctx.S(54.0f);
    const float gap = ctx.S(12.0f);
    const float sectionH = ctx.S(36.0f);
    const float panelW = ctx.S(1180.0f);
    const float panelH = ctx.S(120.0f) + sectionH * 2.0f + 7.0f * (rowH + gap) + rowH + ctx.S(40.0f);
    const Rectangle panel{W * 0.5f - panelW * 0.5f, H * 0.5f - panelH * 0.5f, panelW, panelH};
    ui::DrawPanel(panel, ctx.S(24.0f), ctx.S(2.5f), ui::theme::kPanelSolid);
    ui::DrawTextCentered(*ctx.titleFont, "Settings", {W * 0.5f, panel.y + ctx.S(54.0f)}, ctx.S(52.0f), ui::theme::kGold,
                         ui::theme::kOutline, ctx.S(3.0f));

    if (input.IsPressed(elymon::Action::MenuDown)) focus_ = (focus_ + 1) % kRowCount;
    if (input.IsPressed(elymon::Action::MenuUp)) focus_ = (focus_ + kRowCount - 1) % kRowCount;
    const bool confirm = input.IsPressed(elymon::Action::MenuConfirm);
    const bool left = input.IsPressed(elymon::Action::MenuLeft);
    const bool right = input.IsPressed(elymon::Action::MenuRight);

    Action result = Action::None;
    const float colW = (panel.width - ctx.S(120.0f)) * 0.5f;
    const float colX[2] = {panel.x + ctx.S(40.0f), panel.x + ctx.S(80.0f) + colW};
    const float controlW = ctx.S(250.0f);
    const float labelSize = ctx.S(24.0f);
    const float top = panel.y + ctx.S(104.0f);

    // Each row: column, y. The right column has a second section header (Audio) before Master volume.
    auto rowRect = [&](int row) -> Rectangle {
        const int col = row >= kAntiAlias ? 1 : 0;
        const int index = col == 0 ? row : row - kAntiAlias;
        float y = top + sectionH + static_cast<float>(index) * (rowH + gap);
        if (row >= kMaster) y += sectionH;
        return {colX[col] + colW - controlW, y, controlW, rowH};
    };
    auto label = [&](int row, const char* text) {
        const Rectangle r = rowRect(row);
        const int col = row >= kAntiAlias ? 1 : 0;
        const Color c = focus_ == row ? ui::theme::kGold : ui::theme::kText;
        ui::DrawTextOutlined(*ctx.font, text, {colX[col], r.y + (rowH - labelSize) * 0.5f}, labelSize, c,
                             ui::theme::kOutline, ctx.S(2.0f));
        if (CheckCollisionPointRec(ctx.mouse, {colX[col], r.y, colW, rowH})) focus_ = row;
    };
    auto section = [&](float x, float y, const char* text) {
        ui::DrawTextOutlined(*ctx.font, text, {x, y + ctx.S(4.0f)}, ctx.S(20.0f), ui::theme::kGold, ui::theme::kOutline,
                             ctx.S(1.5f));
        DrawRectangleRec({x, y + ctx.S(30.0f), colW, ctx.S(2.0f)}, ui::theme::kBorder);
    };
    section(colX[0], top, "General");
    section(colX[1], top, "Graphics");
    section(colX[1], rowRect(kMaster).y - sectionH - gap * 0.5f, "Audio");

    auto toggle = [&](int row, int anim, const char* text, const std::string& value, const char* tip) {
        label(row, text);
        const bool clicked = ui::Button(ctx, rowRect(row), value, anims_[static_cast<std::size_t>(anim)], focus_ == row,
                                        true, tip, 22.0f);
        const bool hit = clicked || (focus_ == row && (confirm || left || right));
        if (hit) ctx.sound = ui::Sound::Click;
        return hit;
    };

    // General
    if (toggle(kDisplay, 0, "Display Mode", fullscreen ? "Fullscreen" : "Windowed",
               "F11 or Alt+Enter also switches the display mode.")) {
        result = Action::ToggleFullscreen;
    }
    if (toggle(kFps, 1, "Show FPS", settings.showFps ? "On" : "Off", nullptr)) settings.showFps = !settings.showFps;
    if (toggle(kUnlock, 10, "Unlock FPS", settings.unlockFps ? "On" : "Off",
               "Let the game render as fast as your computer allows.")) settings.unlockFps = !settings.unlockFps;
    {
        label(kScale, "Interface Scale");
        const Rectangle r = rowRect(kScale);
        const float small = rowH;
        if (ui::Button(ctx, {r.x, r.y, small, rowH}, "-", anims_[2], false, settings.uiScale > kMinUiScale + 0.001f,
                       nullptr, 28.0f) ||
            (focus_ == kScale && left)) {
            settings.uiScale = StepScale(settings.uiScale, -1.0f);
            ctx.sound = ui::Sound::Click;
        }
        if (ui::Button(ctx, {r.x + r.width - small, r.y, small, rowH}, "+", anims_[3], false,
                       settings.uiScale < kMaxUiScale - 0.001f, nullptr, 28.0f) ||
            (focus_ == kScale && right)) {
            settings.uiScale = StepScale(settings.uiScale, 1.0f);
            ctx.sound = ui::Sound::Click;
        }
        const std::string value = std::to_string(static_cast<int>(std::lround(settings.uiScale * 100.0f))) + "%";
        ui::DrawTextCentered(*ctx.font, value, {r.x + r.width * 0.5f, r.y + rowH * 0.5f}, ctx.S(24.0f),
                             focus_ == kScale ? ui::theme::kGoldLight : ui::theme::kText, ui::theme::kOutline,
                             ctx.S(2.0f));
    }
    if (toggle(kCasting, 7, "Skill Casting", settings.castWithIndicator ? "Indicator" : "Instant",
               settings.castWithIndicator ? "Hold Q/E/F/R to aim with an indicator, release to cast."
                                          : "Q/E/F/R cast immediately at the mouse cursor.")) {
        settings.castWithIndicator = !settings.castWithIndicator;
    }
    if (toggle(kDiscord, 14, "Discord Rich Presence", settings.discordPresence ? "On" : "Off",
               "Shows what you are doing in ELYMON on your Discord profile. Needs the Discord desktop app.")) {
        settings.discordPresence = !settings.discordPresence;
    }

    // Graphics
    {
        label(kAntiAlias, "Anti-Aliasing");
        // Without MSAA on this GPU the saved MSAA choice runs as FXAA (WorldAntiAliasing::Effective).
        AntiAliasing shown = settings.antiAliasing;
        if (shown == AntiAliasing::Msaa && !msaaAvailable) shown = AntiAliasing::Fxaa;
        const bool clicked = ui::Button(ctx, rowRect(kAntiAlias), AntiAliasingName(shown), anims_[12],
                                        focus_ == kAntiAlias, true,
                                        "Smooths jagged edges in the world. MSAA 4x: sharpest. FXAA: lighter filter. "
                                        "Menus and text are never filtered.",
                                        22.0f);
        const int modes = msaaAvailable ? 3 : 2;
        int a = std::min(static_cast<int>(shown), modes - 1);
        if (clicked || (focus_ == kAntiAlias && (confirm || right))) a = (a + 1) % modes;
        if (focus_ == kAntiAlias && left) a = (a + modes - 1) % modes;
        if (static_cast<AntiAliasing>(a) != shown) {
            settings.antiAliasing = static_cast<AntiAliasing>(a);
            ctx.sound = ui::Sound::Click;
        }
    }
    {
        label(kVfx, "VFX Quality");
        const bool clicked = ui::Button(ctx, rowRect(kVfx), VfxQualityName(settings.vfxQuality), anims_[4], focus_ == kVfx,
                                        true, "Amount of particles, glow and decals. Never changes damage or skill areas.",
                                        22.0f);
        int q = static_cast<int>(settings.vfxQuality);
        if (clicked || (focus_ == kVfx && (confirm || right))) q = (q + 1) % 4;
        if (focus_ == kVfx && left) q = (q + 3) % 4;
        if (q != static_cast<int>(settings.vfxQuality)) ctx.sound = ui::Sound::Click;
        settings.vfxQuality = static_cast<VfxQuality>(q);
    }
    if (toggle(kShake, 8, "Screen Shake", settings.screenShake ? "On" : "Off",
               "Camera shake on explosions, ground slams and Ultimates (visual only).")) {
        settings.screenShake = !settings.screenShake;
    }
    auto slider = [&](int row, const char* text, float& value, bool& drag) {
        label(row, text);
        const Rectangle r = rowRect(row);
        const float valueW = ctx.S(64.0f);
        ui::Slider(ctx, {r.x - valueW * 0.2f, r.y, r.width - valueW, rowH}, value, drag, focus_ == row,
                   focus_ == row && left, focus_ == row && right);
        const std::string pct = std::to_string(static_cast<int>(std::lround(value * 100.0f))) + "%";
        ui::DrawTextCentered(*ctx.font, pct, {r.x + r.width - valueW * 0.45f, r.y + rowH * 0.5f}, ctx.S(22.0f),
                             focus_ == row ? ui::theme::kGoldLight : ui::theme::kText, ui::theme::kOutline, ctx.S(1.5f));
    };
    slider(kShakeIntensity, "Shake Intensity", settings.shakeIntensity, dragging_[0]);
    slider(kMaster, "Master Volume", settings.masterVolume, dragging_[1]);
    slider(kSfx, "SFX Volume", settings.sfxVolume, dragging_[2]);
    slider(kMusic, "Music Volume", settings.musicVolume, dragging_[3]);

    // Lighting & Weather, Key Bindings, then Back
    {
        const float bw = ctx.S(330.0f);
        const float y = panel.y + panel.height - rowH - ctx.S(28.0f);
        const Rectangle g{W * 0.5f - bw * 1.5f - ctx.S(16.0f), y, bw, rowH};
        const Rectangle k{W * 0.5f - bw * 0.5f, y, bw, rowH};
        const Rectangle r{W * 0.5f + bw * 0.5f + ctx.S(16.0f), y, bw, rowH};
        if (CheckCollisionPointRec(ctx.mouse, g)) focus_ = kLighting;
        if (CheckCollisionPointRec(ctx.mouse, k)) focus_ = kKeys;
        if (CheckCollisionPointRec(ctx.mouse, r)) focus_ = kBack;
        if (ui::Button(ctx, g, "Lighting & Weather", anims_[13], focus_ == kLighting, true,
                       "Graphics quality, lighting, day & night, weather and post-processing.", 24.0f) ||
            (focus_ == kLighting && confirm)) {
            page_ = Page::Graphics;
            ctx.sound = ui::Sound::Click;
            focus_ = 0;
            return Action::None;
        }
        if (ui::Button(ctx, k, "Advanced: Key Bindings", anims_[11], focus_ == kKeys, true, "Change the key of every action.", 24.0f) ||
            (focus_ == kKeys && confirm)) {
            page_ = Page::Keys;
            ctx.sound = ui::Sound::Click;
            capturing_ = -1;
            focus_ = 0;
            return Action::None;
        }
        if (ui::Button(ctx, r, "Back", anims_[9], focus_ == kBack) || (focus_ == kBack && confirm)) result = Action::Back;
    }
    return result;
}

SettingsMenu::Action SettingsMenu::DrawGraphics(ui::Context& ctx, InputManager& input, GraphicsOptions& o) {
    using elymon::Action;
    ui::DimScreen(ctx, 0.35f);  // lighter than the other pages: the world behind shows what a switch does
    struct Switch {
        const char* label;
        bool GraphicsOptions::*value;
        const char* tip;
    };
    static constexpr Switch kSwitches[] = {
        {"Dynamic Lighting", &GraphicsOptions::lighting, "Crystals, lava, skills, bosses and Mythical pets light up what is around them."},
        {"Bloom", &GraphicsOptions::bloom, "Soft glow around bright magic. Needs Dynamic Lighting."},
        {"Shadows", &GraphicsOptions::shadows, "Soft shadows under characters, trees, rocks and buildings."},
        {"Fog Effects", &GraphicsOptions::fog, "Drifting fog in some biomes and weathers. It always stays thin around you."},
        {"Weather Effects", &GraphicsOptions::weather, "Rain, storms, snow, ash and heat haze, with their sounds."},
        {"Environmental Particles", &GraphicsOptions::particles, "Leaves, butterflies, fireflies, dust and embers."},
        {"Post-processing", &GraphicsOptions::post, "Colour grading, heat shimmer and a light vignette."},
        {"Day & Night Cycle", &GraphicsOptions::dayNight, "A day lasts 15 minutes. Off: always daytime."}};
    constexpr int kSwitchCount = static_cast<int>(std::size(kSwitches));
    constexpr int kBackRow = kSwitchCount + 1;
    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);
    const float rowH = ctx.S(52.0f);
    const float gap = ctx.S(10.0f);
    const float panelW = ctx.S(760.0f);
    const float panelH = ctx.S(120.0f) + static_cast<float>(kSwitchCount + 1) * (rowH + gap) + rowH + ctx.S(46.0f);
    const Rectangle panel{W * 0.5f - panelW * 0.5f, H * 0.5f - panelH * 0.5f, panelW, panelH};
    ui::DrawPanel(panel, ctx.S(24.0f), ctx.S(2.5f), ui::theme::kPanelSolid);
    ui::DrawTextCentered(*ctx.titleFont, "Lighting & Weather", {W * 0.5f, panel.y + ctx.S(54.0f)}, ctx.S(46.0f), ui::theme::kGold,
                         ui::theme::kOutline, ctx.S(3.0f));
    if (input.IsPressed(Action::MenuDown)) focus_ = (focus_ + 1) % (kBackRow + 1);
    if (input.IsPressed(Action::MenuUp)) focus_ = (focus_ + kBackRow) % (kBackRow + 1);
    const bool confirm = input.IsPressed(Action::MenuConfirm);
    const bool left = input.IsPressed(Action::MenuLeft);
    const bool right = input.IsPressed(Action::MenuRight);
    // One row: label on the left, its button on the right. Returns -1 / +1 for a step back / forward, 0 for none.
    auto row = [&](int index, const char* text, const char* value, const char* tip) {
        const float x = panel.x + ctx.S(44.0f), w = panel.width - ctx.S(88.0f);
        const float y = panel.y + ctx.S(104.0f) + static_cast<float>(index) * (rowH + gap);
        if (CheckCollisionPointRec(ctx.mouse, {x, y, w, rowH})) focus_ = index;
        const bool focused = focus_ == index;
        const float size = ctx.S(24.0f);
        ui::DrawTextOutlined(*ctx.font, text, {x, y + (rowH - size) * 0.5f}, size, focused ? ui::theme::kGold : ui::theme::kText,
                             ui::theme::kOutline, ctx.S(2.0f));
        const float bw = ctx.S(230.0f);
        const bool clicked = ui::Button(ctx, {x + w - bw, y, bw, rowH}, value, graphicsAnims_[static_cast<std::size_t>(index)], focused, true, tip, 22.0f);
        const int step = clicked || (focused && (confirm || right)) ? 1 : focused && left ? -1 : 0;
        if (step != 0) ctx.sound = ui::Sound::Click;
        return step;
    };
    const int step = row(0, "Graphics Quality", VfxQualityName(o.quality),
                         "How many lights, raindrops and particles are drawn, and how fine the glow is. Skill effects have their own VFX Quality.");
    o.quality = static_cast<VfxQuality>((static_cast<int>(o.quality) + step + 4) % 4);
    for (int i = 0; i < kSwitchCount; ++i) {
        bool& value = o.*kSwitches[i].value;
        if (row(i + 1, kSwitches[i].label, value ? "On" : "Off", kSwitches[i].tip) != 0) value = !value;
    }
    const float bw = ctx.S(280.0f);
    const Rectangle back{W * 0.5f - bw * 0.5f, panel.y + panel.height - rowH - ctx.S(26.0f), bw, rowH};
    if (CheckCollisionPointRec(ctx.mouse, back)) focus_ = kBackRow;
    if (ui::Button(ctx, back, "Back", graphicsAnims_[9], focus_ == kBackRow, true, nullptr, 24.0f) || (focus_ == kBackRow && confirm) ||
        IsKeyPressed(KEY_ESCAPE)) {
        page_ = Page::Main;
        focus_ = kLighting;
        ctx.sound = ui::Sound::Back;
    }
    return SettingsMenu::Action::None;
}

SettingsMenu::Action SettingsMenu::DrawKeys(ui::Context& ctx, InputManager& input) {
    using elymon::Action;
    ui::DimScreen(ctx, 0.5f);
    std::vector<Action> list;
    for (int i = 0; i < static_cast<int>(Action::Count); ++i) {
        if (InputManager::Rebindable(static_cast<Action>(i))) list.push_back(static_cast<Action>(i));
    }
    const int count = std::min(static_cast<int>(list.size()), 38);  // keyAnims_ holds 38 rows + Reset + Back
    const int perCol = (count + 1) / 2;
    const ui::FitScale fit(ctx, 1220.0f, 260.0f + 41.0f * static_cast<float>(perCol));  // the panel and a small margin
    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);
    const float rowH = ctx.S(36.0f);
    const float gap = ctx.S(5.0f);
    const float panelW = ctx.S(1180.0f);
    const float panelH = ctx.S(150.0f) + static_cast<float>(perCol) * (rowH + gap) + ctx.S(90.0f);
    const Rectangle panel{W * 0.5f - panelW * 0.5f, H * 0.5f - panelH * 0.5f, panelW, panelH};
    ui::DrawPanel(panel, ctx.S(24.0f), ctx.S(2.5f), ui::theme::kPanelSolid);
    ui::DrawTextCentered(*ctx.titleFont, "Key Bindings", {W * 0.5f, panel.y + ctx.S(48.0f)}, ctx.S(46.0f), ui::theme::kGold,
                         ui::theme::kOutline, ctx.S(3.0f));
    ui::DrawTextCentered(*ctx.font,
                         capturing_ >= 0 ? "Press a key or mouse button for this action  (Esc cancels)"
                                         : "Click an action, then press its new key. A key already in use swaps places. Esc is fixed.",
                         {W * 0.5f, panel.y + ctx.S(96.0f)}, ctx.S(20.0f), capturing_ >= 0 ? ui::theme::kGoldLight : ui::theme::kTextMuted,
                         ui::theme::kOutline, ctx.S(1.5f));

    Action changed = Action::Count;
    if (capturing_ >= 0) {
        const Action target = list[static_cast<std::size_t>(capturing_)];
        if (IsKeyPressed(KEY_ESCAPE)) {
            capturing_ = -1;
            ctx.sound = ui::Sound::Back;
        } else if (const int key = GetKeyPressed(); key > 0) {
            if (input.Rebind(target, {InputBinding::Device::Keyboard, key})) changed = target;
            capturing_ = -1;
        } else if (captureArmed_) {
            for (int b = MOUSE_BUTTON_LEFT; b <= MOUSE_BUTTON_BACK; ++b) {
                if (!IsMouseButtonPressed(b)) continue;
                if (input.Rebind(target, {InputBinding::Device::Mouse, b})) changed = target;
                capturing_ = -1;
                break;
            }
        }
        captureArmed_ = true;
        ctx.mousePressed = false;  // the click that set the binding does not also press a button below
    } else {
        if (input.IsPressed(Action::MenuDown)) focus_ = (focus_ + 1) % (count + 2);
        if (input.IsPressed(Action::MenuUp)) focus_ = (focus_ + count + 1) % (count + 2);
    }
    const bool confirm = capturing_ < 0 && input.IsPressed(Action::MenuConfirm);
    const bool back = capturing_ < 0 && changed == Action::Count && IsKeyPressed(KEY_ESCAPE);

    const float colW = (panel.width - ctx.S(120.0f)) * 0.5f;
    const float top = panel.y + ctx.S(130.0f);
    const float keyW = ctx.S(220.0f);
    for (int i = 0; i < count; ++i) {
        const int col = i / perCol;
        const float x = panel.x + ctx.S(40.0f) + static_cast<float>(col) * (colW + ctx.S(40.0f));
        const float y = top + static_cast<float>(i % perCol) * (rowH + gap);
        const Action a = list[static_cast<std::size_t>(i)];
        const Rectangle labelRect{x, y, colW, rowH};
        if (capturing_ < 0 && CheckCollisionPointRec(ctx.mouse, labelRect)) focus_ = i;
        const bool focused = focus_ == i || capturing_ == i;
        ui::DrawTextOutlined(*ctx.font, InputManager::ActionLabel(a), {x, y + (rowH - ctx.S(21.0f)) * 0.5f}, ctx.S(21.0f),
                             focused ? ui::theme::kGold : ui::theme::kText, ui::theme::kOutline, ctx.S(1.5f));
        std::string keys;
        for (const InputBinding& b : input.Bindings(a)) keys += (keys.empty() ? "" : " / ") + InputManager::BindingName(b);
        if (keys.empty()) keys = "(none)";
        if (capturing_ == i) keys = "Press a key...";
        const Rectangle kr{x + colW - keyW, y, keyW, rowH};
        if ((ui::Button(ctx, kr, keys, keyAnims_[static_cast<std::size_t>(i)], focused, true, nullptr, 19.0f) || (focus_ == i && confirm)) &&
            capturing_ < 0) {
            capturing_ = i;
            captureArmed_ = false;
            ctx.sound = ui::Sound::Click;
        }
    }

    SettingsMenu::Action result = SettingsMenu::Action::None;
    if (changed != Action::Count) {
        result = SettingsMenu::Action::KeysChanged;
        ctx.sound = ui::Sound::Confirm;
    }
    const float bw = ctx.S(280.0f);
    const float by = panel.y + panel.height - rowH - ctx.S(30.0f);
    const Rectangle resetR{W * 0.5f - bw - ctx.S(10.0f), by, bw, rowH + ctx.S(8.0f)};
    const Rectangle backR{W * 0.5f + ctx.S(10.0f), by, bw, rowH + ctx.S(8.0f)};
    if (capturing_ < 0 && CheckCollisionPointRec(ctx.mouse, resetR)) focus_ = count;
    if (capturing_ < 0 && CheckCollisionPointRec(ctx.mouse, backR)) focus_ = count + 1;
    if (ui::Button(ctx, resetR, "Reset Defaults", keyAnims_[38], focus_ == count, true, nullptr, 24.0f) || (focus_ == count && confirm)) {
        input.ResetDefaults();
        ctx.sound = ui::Sound::Confirm;
        result = SettingsMenu::Action::KeysChanged;
    }
    if (ui::Button(ctx, backR, "Back", keyAnims_[39], focus_ == count + 1, true, nullptr, 24.0f) || (focus_ == count + 1 && confirm) || back) {
        page_ = Page::Main;
        focus_ = kKeys;
        ctx.sound = ui::Sound::Back;
    }
    return result;
}

}  // namespace elymon
