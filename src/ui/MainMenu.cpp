#include "ui/MainMenu.h"

#include <algorithm>
#include <cmath>
#include <sstream>

#include "core/GameFiles.h"
#include "core/InputManager.h"
#include "core/MathUtils.h"
#include "core/Paths.h"
#include "gfx/Palette.h"
#include "gfx/Shapes.h"

#ifndef ELYMON_VERSION_STRING
#define ELYMON_VERSION_STRING "0.1.0"
#endif

namespace elymon {

using namespace elymon::math;

namespace {

constexpr int kItemCount = 5;  // four in the column, Credits small in the corner
constexpr int kCredits = 4;
constexpr const char* kLabels[kItemCount] = {"New Game", "Continue", "Settings", "Exit Game", "Credits"};

float EaseOutBack(float t) {
    t = Clamp(t, 0.0f, 1.0f);
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    return 1.0f + c3 * std::pow(t - 1.0f, 3.0f) + c1 * std::pow(t - 1.0f, 2.0f);
}

}  // namespace

void MainMenu::ResetIntro() {
    intro_ = 0.0f;
    focus_ = 0;
    confirm_ = false;
    credits_ = false;
}

MainMenu::Action MainMenu::DrawConfirm(ui::Context& ctx, const InputManager& input) {
    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);
    ui::DimScreen(ctx, 0.55f);
    const Rectangle panel{W * 0.5f - ctx.S(330.0f), H * 0.5f - ctx.S(150.0f), ctx.S(660.0f), ctx.S(300.0f)};
    ui::DrawPanel(panel, ctx.S(24.0f), ctx.S(2.5f), ui::theme::kPanelSolid);
    ui::DrawTextCentered(*ctx.titleFont, "Start a New Game?", {W * 0.5f, panel.y + ctx.S(54.0f)}, ctx.S(44.0f), ui::theme::kGold,
                         ui::theme::kOutline, ctx.S(3.0f));
    ui::DrawTextCentered(*ctx.font, "Your saved game will be replaced by the new one.", {W * 0.5f, panel.y + ctx.S(112.0f)},
                         ctx.S(22.0f), ui::theme::kText, ui::theme::kOutline, ctx.S(1.5f));
    ui::DrawTextCentered(*ctx.font, "(The previous save stays in the backup until the next save.)",
                         {W * 0.5f, panel.y + ctx.S(144.0f)}, ctx.S(18.0f), ui::theme::kTextMuted, ui::theme::kOutline,
                         ctx.S(1.5f));
    if (input.IsPressed(elymon::Action::MenuDown) || input.IsPressed(elymon::Action::MenuUp) ||
        IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_A) || IsKeyPressed(KEY_D)) {
        confirmFocus_ = 1 - confirmFocus_;
    }
    const float bw = ctx.S(270.0f);
    const float bh = ctx.S(62.0f);
    const float by = panel.y + panel.height - bh - ctx.S(34.0f);
    const Rectangle yes{W * 0.5f - bw - ctx.S(12.0f), by, bw, bh};
    const Rectangle no{W * 0.5f + ctx.S(12.0f), by, bw, bh};
    // Its New Game button lies under the menu's: the second half of a double click must not replace the save.
    confirmAge_ += ctx.dt;
    if (confirmAge_ < 0.5f) ctx.mousePressed = false;
    if (CheckCollisionPointRec(ctx.mouse, yes)) confirmFocus_ = 0;
    if (CheckCollisionPointRec(ctx.mouse, no)) confirmFocus_ = 1;
    bool accept = ui::Button(ctx, yes, "New Game", confirmAnims_[0], confirmFocus_ == 0);
    bool cancel = ui::Button(ctx, no, "Cancel", confirmAnims_[1], confirmFocus_ == 1);
    if (!accept && !cancel && input.IsPressed(elymon::Action::MenuConfirm)) (confirmFocus_ == 0 ? accept : cancel) = true;
    if (input.IsPressed(elymon::Action::MenuBack)) cancel = true;
    if (accept || cancel) {
        confirm_ = false;
        ctx.sound = accept ? ui::Sound::Confirm : ui::Sound::Back;
    }
    return accept ? Action::NewGame : Action::None;
}

void MainMenu::DrawCredits(ui::Context& ctx, const InputManager& input) {
    constexpr float kW = 1180.0f, kLine = 25.0f, kHeading = 46.0f, kText = 19.0f;
    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);
    if (creditsScale_ != ctx.scale) {
        creditsScale_ = ctx.scale;
        creditsLines_.clear();
        std::string text;
        if (!files::ReadText(Paths::Assets("text/credits.txt"), text)) text = "credits.txt is missing";
        std::istringstream in(text);
        for (std::string line; std::getline(in, line);) {
            if (line.rfind("# ", 0) == 0) creditsLines_.push_back({line.substr(2), true});
            else if (line.empty()) creditsLines_.push_back({});
            else for (std::string& part : ui::WrapText(*ctx.font, line, ctx.S(kText), ctx.S(kW - 110.0f))) creditsLines_.push_back({std::move(part)});
        }
    }
    ui::DimScreen(ctx, 0.6f);
    const float h = std::min(ctx.S(860.0f), H * 0.94f);
    const Rectangle panel{W * 0.5f - ctx.S(kW * 0.5f), (H - h) * 0.5f, ctx.S(kW), h};
    ui::DrawPanel(panel, ctx.S(24.0f), ctx.S(2.5f), ui::theme::kPanelSolid);
    ui::DrawTextCentered(*ctx.titleFont, "Credits", {W * 0.5f, panel.y + ctx.S(48.0f)}, ctx.S(46.0f), ui::theme::kGold, ui::theme::kOutline, ctx.S(3.0f));

    const Rectangle view{panel.x + ctx.S(44.0f), panel.y + ctx.S(92.0f), panel.width - ctx.S(88.0f), panel.height - ctx.S(190.0f)};
    float content = 0.0f;
    for (const CreditsLine& l : creditsLines_) content += l.heading ? kHeading : kLine;
    if (input.IsPressed(elymon::Action::MenuDown)) creditsScroll_.target += kLine * 6.0f;
    if (input.IsPressed(elymon::Action::MenuUp)) creditsScroll_.target -= kLine * 6.0f;
    ui::UpdateScroll(ctx, view, creditsScroll_, content, kLine * 3.0f);
    BeginScissorMode(static_cast<int>(view.x), static_cast<int>(view.y), static_cast<int>(view.width), static_cast<int>(view.height));
    float y = view.y - ctx.S(creditsScroll_.pos);
    for (const CreditsLine& l : creditsLines_) {
        const float rowH = ctx.S(l.heading ? kHeading : kLine);
        if (y + rowH > view.y && y < view.y + view.height && !l.text.empty()) {
            if (l.heading) ui::DrawTextOutlined(*ctx.font, l.text, {view.x, y + ctx.S(10.0f)}, ctx.S(26.0f), ui::theme::kGold, ui::theme::kOutline, ctx.S(1.5f));
            else ui::DrawTextOutlined(*ctx.font, l.text, {view.x, y}, ctx.S(kText), ui::theme::kText, ui::theme::kOutline, 0.0f);
        }
        y += rowH;
    }
    EndScissorMode();
    ui::DrawScrollbar({view.x + view.width + ctx.S(10.0f), view.y, ctx.S(8.0f), view.height}, creditsScroll_, content, view.height / ctx.scale);

    const Rectangle close{W * 0.5f - ctx.S(110.0f), panel.y + panel.height - ctx.S(78.0f), ctx.S(220.0f), ctx.S(54.0f)};
    if (ui::Button(ctx, close, "Close", creditsClose_, true) || input.IsPressed(elymon::Action::MenuBack) || input.IsPressed(elymon::Action::MenuConfirm)) {
        credits_ = false;
        ctx.sound = ui::Sound::Back;
    }
}

void MainMenu::DrawLogo(ui::Context& ctx, float appear) {
    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);
    const float bob = std::sin(ctx.time * 1.4f) * ctx.S(4.0f);
    const Vector2 center{W * 0.5f, H * 0.29f + bob - (1.0f - appear) * ctx.S(40.0f)};
    const unsigned char a = static_cast<unsigned char>(Clamp(appear, 0.0f, 1.0f) * 255.0f);

    // Six element orbs in an arc above the title.
    const Color elements[6] = {palette::kFire,  palette::kIce,       palette::kWater,
                               palette::kEarth, palette::kLightning, palette::kPoison};
    for (int i = 0; i < 6; ++i) {
        const float t = (static_cast<float>(i) - 2.5f) / 2.5f;  // -1..1
        const float angle = -kPi * 0.5f + t * 0.25f;
        const float pulse = 1.0f + 0.08f * std::sin(ctx.time * 3.0f + static_cast<float>(i));
        const Vector2 p = Add({center.x, center.y + ctx.S(900.0f)}, Scale(FromAngle(angle), ctx.S(1060.0f)));
        const float r = ctx.S(14.0f) * pulse * appear;
        DrawCircleV(p, r * 2.0f, gfx::WithAlpha(elements[i], 0.18f * appear));
        gfx::FillCircleOutlined(p, r, ctx.S(3.5f), gfx::WithAlpha(elements[i], appear),
                                gfx::WithAlpha(ui::theme::kOutline, appear));
        DrawCircleV({p.x - r * 0.35f, p.y - r * 0.35f}, r * 0.32f, gfx::WithAlpha(WHITE, 0.7f * appear));
    }

    const Font& font = *ctx.titleFont;
    const float size = ctx.S(168.0f);
    const char* title = "ELYMON";
    const Vector2 m = ui::MeasureText(font, title, size);
    const Vector2 pos{center.x - m.x * 0.5f, center.y - m.y * 0.5f};

    // Drop shadow, thick outline, then a two-tone gold fill (lighter upper half).
    ui::DrawTextOutlined(font, title, {pos.x, pos.y + ctx.S(10.0f)}, size, Color{0, 0, 0, static_cast<unsigned char>(a * 0.45f)},
                         Color{0, 0, 0, static_cast<unsigned char>(a * 0.45f)}, ctx.S(8.0f));
    ui::DrawTextOutlined(font, title, pos, size, Color{255, 196, 72, a}, Color{40, 24, 10, a}, ctx.S(8.0f));
    BeginScissorMode(0, static_cast<int>(pos.y), ctx.screenWidth, static_cast<int>(m.y * 0.52f));
    ui::DrawTextOutlined(font, title, pos, size, Color{255, 232, 150, a}, Color{0, 0, 0, 0}, 0.0f);
    EndScissorMode();

    const char* tagline = "Explore. Survive. Evolve.";
    ui::DrawTextCentered(*ctx.font, tagline, {center.x, center.y + m.y * 0.5f + ctx.S(26.0f)}, ctx.S(34.0f),
                         Color{255, 246, 226, a}, Color{22, 16, 10, a}, ctx.S(3.0f));
}

MainMenu::Action MainMenu::Draw(ui::Context& ctx, const InputManager& input, bool hasSaveGame) {
    intro_ = std::min(1.0f, intro_ + ctx.dt * 1.4f);
    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);

    // Vignette so the logo and buttons read clearly over the forest.
    DrawRectangleGradientV(0, 0, ctx.screenWidth, static_cast<int>(H * 0.5f), Color{8, 14, 6, 170},
                           Color{8, 14, 6, 60});
    DrawRectangleGradientV(0, static_cast<int>(H * 0.5f), ctx.screenWidth, static_cast<int>(H * 0.5f) + 1,
                           Color{8, 14, 6, 60}, Color{8, 14, 6, 200});

    DrawLogo(ctx, EaseOutBack(intro_));

    const bool modal = confirm_ || credits_;  // the open dialog owns the input
    const bool enabled[kItemCount] = {true, hasSaveGame, true, true, true};

    // Keyboard navigation (skips disabled entries).
    auto step = [&](int dir) {
        for (int i = 0; i < kItemCount; ++i) {
            focus_ = (focus_ + dir + kItemCount) % kItemCount;
            if (enabled[focus_]) break;
        }
    };
    if (!modal && input.IsPressed(elymon::Action::MenuDown)) step(1);
    if (!modal && input.IsPressed(elymon::Action::MenuUp)) step(-1);
    if (!enabled[focus_]) step(1);

    const float bw = ctx.S(380.0f);
    const float bh = ctx.S(66.0f);
    const float gap = ctx.S(18.0f);
    const float startY = H * 0.52f;
    Action result = Action::None;

    for (int i = 0; i < kItemCount; ++i) {
        const float appear = EaseOutBack(Clamp(intro_ * 1.6f - 0.15f * static_cast<float>(i), 0.0f, 1.0f));
        Rectangle r{W * 0.5f - bw * 0.5f + (1.0f - appear) * ctx.S(60.0f),
                    startY + static_cast<float>(i) * (bh + gap), bw, bh};
        if (i == kCredits) r = {W - ctx.S(24.0f + 150.0f), H - ctx.S(100.0f), ctx.S(150.0f), ctx.S(44.0f)};  // above the version
        if (!modal && CheckCollisionPointRec(ctx.mouse, r) && enabled[i]) focus_ = i;
        const char* tip = (i == 1 && !hasSaveGame) ? "No saved game found." : nullptr;
        if (ui::Button(ctx, r, kLabels[i], anims_[static_cast<std::size_t>(i)], focus_ == i, enabled[i], tip, i == kCredits ? 22.0f : 30.0f)) {
            result = static_cast<Action>(i + 1);
        }
    }
    if (!modal && result == Action::None && input.IsPressed(elymon::Action::MenuConfirm) && enabled[focus_]) {
        result = static_cast<Action>(focus_ + 1);
    }
    if (modal) result = Action::None;  // the dialog owns the input
    if (result == Action::NewGame && hasSaveGame) {
        OpenNewGameConfirm();  // replacing a save asks first
        result = Action::None;
        ctx.sound = ui::Sound::Click;
    }

    if (result == Action::Credits) {
        credits_ = true;
        creditsScroll_ = {};
        result = Action::None;
        ctx.sound = ui::Sound::Click;
    }

    noticeTime_ = std::max(0.0f, noticeTime_ - ctx.dt);
    if (noticeTime_ > 0.0f && !notice_.empty()) {
        const float a = std::min(1.0f, noticeTime_);
        ui::DrawTextCentered(*ctx.font, notice_, {W * 0.5f, startY + kCredits * (bh + gap) + ctx.S(16.0f)}, ctx.S(22.0f),
                             gfx::WithAlpha(Color{255, 190, 140, 255}, a), gfx::WithAlpha(ui::theme::kOutline, a), ctx.S(2.0f));
    }

    // Footer
    const std::string version = std::string("Version ") + ELYMON_VERSION_STRING + "  -  Fully Developed";
    const Vector2 vm = ui::MeasureText(*ctx.font, version, ctx.S(20.0f));
    ui::DrawTextOutlined(*ctx.font, version, {W - vm.x - ctx.S(24.0f), H - vm.y - ctx.S(18.0f)}, ctx.S(20.0f),
                         ui::theme::kTextMuted, ui::theme::kOutline, ctx.S(1.5f));
    ui::DrawTextOutlined(*ctx.font, "W/S or Arrows to navigate  -  Enter to select",
                         {ctx.S(24.0f), H - vm.y - ctx.S(18.0f)}, ctx.S(20.0f), ui::theme::kTextMuted,
                         ui::theme::kOutline, ctx.S(1.5f));
    if (modal) {
        ctx.sound = ui::Sound::None;  // the buttons under the dialog do nothing: no sound, no hover cursor
        ctx.wantsHandCursor = false;
        if (confirm_) return DrawConfirm(ctx, input);
        DrawCredits(ctx, input);
    }
    return result;
}

}  // namespace elymon
