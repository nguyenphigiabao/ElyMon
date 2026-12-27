#include "ui/BestiaryScreen.h"

#include <algorithm>
#include <cmath>

#include "core/GameSession.h"
#include "core/InputManager.h"
#include "core/MathUtils.h"
#include "gfx/NpcArt.h"
#include "gfx/PetRig.h"
#include "gfx/Shapes.h"
#include "render/Minimap.h"
#include "render/PetPortrait.h"
#include "render/WorldRenderer.h"

namespace elymon {

using namespace elymon::math;
namespace theme = ui::theme;

namespace {
// Reference pixels.
constexpr float kPanelW = 1360.0f, kPanelH = 780.0f;
constexpr float kBodyTop = 104.0f, kBodyBottom = 736.0f;
constexpr float kGroupX = 28.0f, kGroupW = 236.0f, kGroupH = 92.0f, kGroupGap = 12.0f;
constexpr float kGridX = 284.0f, kGridTop = 164.0f, kGridW = 648.0f;
constexpr float kCardW = 118.0f, kCardH = 134.0f, kCardGap = 8.0f, kEdge = 4.0f;
constexpr float kDetailX = 952.0f;
constexpr int kCols = 5;
constexpr std::size_t kMaxQuery = 24;
constexpr int kPortraitPx = 512;
constexpr float kRigRadius = 66.0f;  // of a pet or animal in its test picture
constexpr const char* kGroupNames[BestiaryScreen::kGroups] = {"Base Pets", "Mythical Pets", "Wild Animals", "Bosses", "Celestials"};
constexpr float kFacing = kPi * 0.5f;  // everyone looks at the player
constexpr Color kHidden{58, 62, 72, 255};  // behind a silhouette: no hint of the element or the biome

Rectangle At(const ui::Context& ctx, float x, float y, float w, float h) {
    const Rectangle p = BestiaryScreen::PanelRect(ctx);
    return {p.x + ctx.S(x), p.y + ctx.S(y), ctx.S(w), ctx.S(h)};
}

Color ToneOf(const BestiaryEntry& e) {
    if (!e.Found()) return kHidden;
    return e.pet != nullptr ? CombatSystem::ElementColor(e.pet->element) : NpcBiomeColor(e.wild != nullptr ? e.wild->biomes.front() : e.boss->biome);
}

const std::string& ArtOf(const BestiaryEntry& e) { return e.wild != nullptr ? e.wild->art : e.Id(); }
}  // namespace

// Drawn over black and over white: the difference is the exact coverage, which a single pass over a transparent target
// gets wrong wherever soft shading lies on the body.
BestiaryScreen::Portrait BestiaryScreen::Paint(const BestiaryEntry& e, const GameSession& session, const AssetManager& assets, WorldRenderer& renderer) {
    Portrait out;
    const RenderTexture2D target = LoadRenderTexture(kPortraitPx, kPortraitPx);
    if (target.id == 0) return out;
    const PetRig* rig = e.boss == nullptr ? ApprovedPetRig(ArtOf(e)) : nullptr;
    Camera2D camera{};
    camera.offset = {kPortraitPx * 0.5f, kPortraitPx * 0.5f};
    camera.zoom = e.boss != nullptr ? kPortraitPx / (e.boss->artRadius * 5.0f) : 1.0f;
    auto paint = [&](Color back) {
        BeginTextureMode(target);
        ClearBackground(back);
        BeginMode2D(camera);
        if (e.boss != nullptr) renderer.PreviewBoss(*e.boss, session, 1.0f);
        else if (rig != nullptr) DrawPetRigStill(assets, *rig, {0.0f, 0.0f}, kRigRadius, kFacing, 0.0f);
        EndMode2D();
        EndTextureMode();
        Image image = LoadImageFromTexture(target.texture);
        ImageFlipVertical(&image);
        return image;
    };
    Image picture = paint(BLACK);
    const Image onWhite = paint(WHITE);
    UnloadRenderTexture(target);
    if (picture.data != nullptr && onWhite.data != nullptr) {
        Color* px = static_cast<Color*>(picture.data);
        const Color* white = static_cast<const Color*>(onWhite.data);
        int x0 = kPortraitPx, y0 = kPortraitPx, x1 = 0, y1 = 0;
        for (int i = 0; i < kPortraitPx * kPortraitPx; ++i) {
            const int clear = std::max({white[i].r - px[i].r, white[i].g - px[i].g, white[i].b - px[i].b, 0});
            px[i].a = static_cast<unsigned char>(255 - clear);
            if (px[i].a < 128) continue;
            x0 = std::min(x0, i % kPortraitPx), x1 = std::max(x1, i % kPortraitPx);
            y0 = std::min(y0, i / kPortraitPx), y1 = std::max(y1, i / kPortraitPx);
        }
        if (x1 > x0 && y1 > y0) {
            // Whole pixels only: ImageCrop writes past its buffer when a fractional crop touches one row more.
            const int side = std::min(kPortraitPx, std::max(x1 - x0, y1 - y0) + 16), room = kPortraitPx - side;
            const int x = std::clamp((x0 + x1 - side) / 2, 0, room), y = std::clamp((y0 + y1 - side) / 2, 0, room);
            out.size = static_cast<float>(side);
            out.center = {static_cast<float>(x + side / 2 - kPortraitPx / 2), static_cast<float>(y + side / 2 - kPortraitPx / 2)};
            if (e.boss != nullptr) {
                ImageCrop(&picture, {static_cast<float>(x), static_cast<float>(y), static_cast<float>(side), static_cast<float>(side)});
                out.texture = LoadTextureFromImage(picture);
                GenTextureMipmaps(&out.texture);
                SetTextureFilter(out.texture, TEXTURE_FILTER_TRILINEAR);
            }
        }
    }
    UnloadImage(picture);
    UnloadImage(onWhite);
    return out;
}

Rectangle BestiaryScreen::PanelRect(const ui::Context& ctx) {
    const float w = ctx.S(kPanelW), h = ctx.S(kPanelH);
    return {(static_cast<float>(ctx.screenWidth) - w) * 0.5f, (static_cast<float>(ctx.screenHeight) - h) * 0.5f, w, h};
}
Rectangle BestiaryScreen::GroupRect(const ui::Context& ctx, int group) {
    return At(ctx, kGroupX, kBodyTop + static_cast<float>(group) * (kGroupH + kGroupGap), kGroupW, kGroupH);
}
Rectangle BestiaryScreen::SearchRect(const ui::Context& ctx) { return At(ctx, kGridX, kBodyTop, kGridW, 48.0f); }
Rectangle BestiaryScreen::GridView(const ui::Context& ctx) { return At(ctx, kGridX, kGridTop, kGridW, kBodyBottom - kGridTop); }
Rectangle BestiaryScreen::CardRect(const ui::Context& ctx, int index, float scroll) {
    return At(ctx, kGridX + kEdge + static_cast<float>(index % kCols) * (kCardW + kCardGap),
              kGridTop + kEdge + static_cast<float>(index / kCols) * (kCardH + kCardGap) - scroll, kCardW, kCardH);
}
Rectangle BestiaryScreen::DetailRect(const ui::Context& ctx) { return At(ctx, kDetailX, kBodyTop, kPanelW - kDetailX - 28.0f, kBodyBottom - kBodyTop); }
Rectangle BestiaryScreen::CloseRect(const ui::Context& ctx) { return At(ctx, kPanelW - 28.0f - 120.0f, 30.0f, 120.0f, 46.0f); }

BestiaryScreen::~BestiaryScreen() {
    for (const auto& [art, portrait] : portraits_) {
        if (portrait.texture.id != 0) UnloadTexture(portrait.texture);
    }
}

void BestiaryScreen::StartRun(const GameSession& session) {
    viewed_.clear();
    selected_ = {};
    for (const BestiaryEntry& e : session.BestiaryEntries()) {
        if (e.Found()) viewed_.insert(KeyOf(e));
    }
}

void BestiaryScreen::Open(BestiaryGroup group) {
    group_ = group;
    events_ = false;
    query_.clear();
    typing_ = false;
    list_.clear();
    groupAnim_.fill(0.0f);
}

bool BestiaryScreen::IsNew(const BestiaryEntry& entry) const { return entry.Found() && viewed_.count(KeyOf(entry)) == 0; }

void BestiaryScreen::HandleTyping(const InputManager& input) {
    for (int c = GetCharPressed(); c > 0; c = GetCharPressed()) {
        if (c >= 32 && c < 127 && query_.size() < kMaxQuery && (c != ' ' || !query_.empty())) query_.push_back(static_cast<char>(c));
    }
    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !query_.empty()) query_.pop_back();
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) typing_ = false;
    if (input.IsPressed(Action::MenuBack)) {  // Esc: out of the search first, out of the Bestiary next
        typing_ = false;
        query_.clear();
    }
}

// One a frame, those of the open group first; nothing is left to do after the first seconds.
void BestiaryScreen::PaintNext(const std::vector<BestiaryEntry>& all, const GameSession& session, const AssetManager& assets, WorldRenderer& renderer) {
    const BestiaryEntry* next = nullptr;
    for (const BestiaryEntry& e : all) {
        if ((next == nullptr || (next->group != group_ && e.group == group_)) && portraits_.count(ArtOf(e)) == 0) next = &e;
    }
    if (next != nullptr) portraits_[ArtOf(*next)] = Paint(*next, session, assets, renderer);
}

void BestiaryScreen::DrawFigure(const AssetManager& assets, const BestiaryEntry& e, Vector2 center, float radius, float time) const {
    const auto it = portraits_.find(ArtOf(e));
    if (it == portraits_.end() || it->second.size <= 0.0f) return;
    const Portrait& p = it->second;
    const Color tint = e.Found() ? WHITE : BLACK;
    const float side = radius * 2.2f, k = side / p.size;
    if (e.boss != nullptr) {
        BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
        DrawTexturePro(p.texture, {0.0f, 0.0f, static_cast<float>(p.texture.width), static_cast<float>(p.texture.height)},
                       {center.x - side * 0.5f, center.y - side * 0.5f, side, side}, {0.0f, 0.0f}, 0.0f, tint);
        EndBlendMode();
    } else if (const PetRig* rig = ApprovedPetRig(ArtOf(e))) {
        DrawPetRigStill(assets, *rig, Sub(center, Scale(p.center, k)), kRigRadius * k, kFacing, time, 0.0f, false, tint);
    }
}

bool BestiaryScreen::GroupButton(ui::Context& ctx, int index, const char* name, int found, int total, bool current) {
    const Rectangle r = GroupRect(ctx, index);
    const bool hovered = CheckCollisionPointRec(ctx.mouse, r);
    float& a = groupAnim_[static_cast<std::size_t>(index)];
    a += ((hovered || current ? 1.0f : 0.0f) - a) * std::min(1.0f, ctx.dt * 12.0f);
    if (hovered) ctx.wantsHandCursor = true;
    ui::DrawPanel(r, ctx.S(14.0f), ctx.S(current ? 2.5f : 1.5f), gfx::Mix(theme::kPanel, theme::kPanelHover, a),
                  current ? theme::kGold : gfx::Mix(gfx::WithAlpha(theme::kBorder, 0.45f), theme::kBorder, a));
    ui::DrawTextOutlined(*ctx.font, name, {r.x + ctx.S(16.0f), r.y + ctx.S(14.0f)}, ctx.S(24.0f), current ? theme::kGold : theme::kText, theme::kOutline, ctx.S(1.8f));
    ui::DrawBar(ctx, {r.x + ctx.S(16.0f), r.y + ctx.S(54.0f), r.width - ctx.S(32.0f), ctx.S(22.0f)},
                total > 0 ? static_cast<float>(found) / static_cast<float>(total) : 0.0f, theme::kBorder, theme::kBarBack,
                std::to_string(found) + " / " + std::to_string(total), 16.0f);
    if (!hovered || !ctx.mousePressed) return false;
    query_.clear();
    typing_ = false;
    ctx.sound = ui::Sound::Click;
    return true;
}

void BestiaryScreen::DrawGroups(ui::Context& ctx, const std::vector<BestiaryEntry>& all, const GameSession& session) {
    for (int i = 0; i < kGroups; ++i) {
        int found = 0, total = 0;
        bool fresh = false;
        for (const BestiaryEntry& e : all) {
            if (static_cast<int>(e.group) != i) continue;
            ++total;
            found += e.Found() ? 1 : 0;
            fresh = fresh || IsNew(e);
        }
        if (GroupButton(ctx, i, kGroupNames[i], found, total, !events_ && query_.empty() && static_cast<int>(group_) == i)) {
            group_ = static_cast<BestiaryGroup>(i);
            events_ = false;
        }
        const Rectangle r = GroupRect(ctx, i);
        if (fresh) DrawCircleV({r.x + r.width - ctx.S(18.0f), r.y + ctx.S(20.0f)}, ctx.S(6.0f), theme::kGold);
    }
    const WorldEventSystem& events = session.Events();
    if (!events.Enabled()) return;
    int seen = 0;
    for (int i = 0; i < kWorldEventCount; ++i) seen += events.Seen(static_cast<WorldEventKind>(i)) ? 1 : 0;
    if (GroupButton(ctx, kGroups, "World Events", seen, kWorldEventCount, events_)) events_ = true;
}

// Four broad cards instead of the grid. They do not count towards the creatures.
void BestiaryScreen::DrawEvents(ui::Context& ctx, const GameSession& session) const {
    const WorldEventSystem& events = session.Events();
    constexpr float kGap = 12.0f, kH = (kBodyBottom - kBodyTop - kGap * (kWorldEventCount - 1)) / kWorldEventCount;
    for (int i = 0; i < kWorldEventCount; ++i) {
        const WorldEventKind kind = static_cast<WorldEventKind>(i);
        const WorldEventDef& d = events.Def(kind);
        const bool seen = events.Seen(kind), on = events.Now().On() && events.Now().kind == kind;
        const Rectangle r = At(ctx, kGridX, kBodyTop + static_cast<float>(i) * (kH + kGap), kPanelW - kGridX - 28.0f, kH);
        ui::DrawPanel(r, ctx.S(16.0f), ctx.S(on ? 2.5f : 1.5f), seen ? Color{36, 40, 48, 255} : Color{24, 26, 31, 255},
                      on ? theme::kGold : seen ? Color{104, 92, 66, 255} : Color{52, 54, 60, 255});
        const Vector2 c{r.x + ctx.S(78.0f), r.y + r.height * 0.5f};
        DrawCircleV(c, ctx.S(50.0f), gfx::WithAlpha(seen ? d.color : kHidden, seen ? 0.26f : 0.7f));
        DrawEventIcon(c, ctx.S(25.0f), seen ? d.color : BLACK, seen ? ctx.time : 0.0f);
        const float x = r.x + ctx.S(156.0f);
        ui::DrawTextOutlined(*ctx.titleFont, seen ? d.name : "???", {x, r.y + ctx.S(18.0f)}, ctx.S(30.0f), seen ? theme::kGold : theme::kTextMuted, theme::kOutline, ctx.S(2.0f));
        if (!seen) {
            ui::DrawTextOutlined(*ctx.font, "Something you have not lived through yet.", {x, r.y + ctx.S(62.0f)}, ctx.S(19.0f), theme::kTextDisabled, theme::kOutline, ctx.S(1.2f));
            continue;
        }
        const std::string state = on ? "Happening now" : "Completed  " + std::to_string(events.Done(kind));
        const float w = ui::MeasureText(*ctx.font, state, ctx.S(20.0f)).x;
        ui::DrawTextOutlined(*ctx.font, state, {r.x + r.width - ctx.S(24.0f) - w, r.y + ctx.S(26.0f)}, ctx.S(20.0f), on ? Color{190, 255, 150, 255} : theme::kGoldLight, theme::kOutline, ctx.S(1.4f));
        float y = r.y + ctx.S(62.0f);
        for (const std::string& line : ui::WrapText(*ctx.font, d.description, ctx.S(19.0f), r.x + r.width - ctx.S(28.0f) - x)) {
            ui::DrawTextOutlined(*ctx.font, line, {x, y}, ctx.S(19.0f), theme::kText, theme::kOutline, ctx.S(1.2f));
            y += ctx.S(25.0f);
        }
    }
}

void BestiaryScreen::DrawCard(ui::Context& ctx, const AssetManager& assets, const BestiaryEntry& e, Rectangle r, bool hovered) const {
    const bool current = KeyOf(e) == selected_, found = e.Found();
    const Color fill = found ? (hovered ? Color{52, 57, 66, 255} : Color{36, 40, 48, 255}) : (hovered ? Color{34, 36, 42, 255} : Color{24, 26, 31, 255});
    const Color border = current ? theme::kGold : hovered ? theme::kBorderHover : found ? Color{104, 92, 66, 255} : Color{52, 54, 60, 255};
    ui::DrawPanel(r, ctx.S(12.0f), ctx.S(current ? 3.0f : 1.5f), fill, border);
    const Vector2 c{r.x + r.width * 0.5f, r.y + ctx.S(50.0f)};
    DrawCircleV(c, ctx.S(42.0f), gfx::WithAlpha(ToneOf(e), found ? 0.34f : 0.7f));
    DrawFigure(assets, e, c, ctx.S(42.0f), ctx.time + r.x);
    float size = 16.0f;
    std::vector<std::string> lines = ui::WrapText(*ctx.font, e.Name(), ctx.S(size), r.width - ctx.S(10.0f));
    if (lines.size() > 2) {
        size = 13.5f;
        lines = ui::WrapText(*ctx.font, e.Name(), ctx.S(size), r.width - ctx.S(6.0f));
    }
    float y = r.y + ctx.S(114.0f - 8.5f * static_cast<float>(lines.size() - 1));
    for (const std::string& line : lines) {
        ui::DrawTextCentered(*ctx.font, line, {c.x, y}, ctx.S(size), found ? theme::kText : theme::kTextDisabled, theme::kOutline, ctx.S(1.4f));
        y += ctx.S(size + 1.0f);
    }
    if (IsNew(e)) {
        DrawCircleV({r.x + r.width - ctx.S(14.0f), r.y + ctx.S(14.0f)}, ctx.S(7.5f), theme::kOutline);
        DrawCircleV({r.x + r.width - ctx.S(14.0f), r.y + ctx.S(14.0f)}, ctx.S(5.5f), theme::kGold);
    }
}

void BestiaryScreen::DrawDetail(ui::Context& ctx, const AssetManager& assets, const GameSession& session, const BestiaryEntry* e) const {
    const Rectangle r = DetailRect(ctx);
    ui::DrawPanel(r, ctx.S(16.0f), ctx.S(1.5f), Color{16, 19, 25, 255}, gfx::WithAlpha(theme::kBorder, 0.6f));
    const float cx = r.x + r.width * 0.5f;
    if (e == nullptr) {
        ui::DrawTextCentered(*ctx.font, "No creature you know has that name.", {cx, r.y + r.height * 0.5f}, ctx.S(20.0f), theme::kTextMuted, theme::kOutline, ctx.S(1.4f));
        return;
    }
    const Vector2 c{cx, r.y + ctx.S(122.0f)};
    DrawCircleV(c, ctx.S(108.0f), gfx::WithAlpha(ToneOf(*e), e->Found() ? 0.26f : 0.6f));
    DrawFigure(assets, *e, c, ctx.S(108.0f), ctx.time);
    const float left = r.x + ctx.S(22.0f), width = r.width - ctx.S(44.0f);
    const std::string name = e->Name();
    const float nameSize = std::min(ctx.S(34.0f), ctx.S(34.0f) * width / std::max(1.0f, ui::MeasureText(*ctx.titleFont, name, ctx.S(34.0f)).x));
    ui::DrawTextCentered(*ctx.titleFont, name, {cx, r.y + ctx.S(258.0f)}, nameSize, e->Found() ? theme::kGold : theme::kTextMuted, theme::kOutline, ctx.S(2.2f));
    float y = r.y + ctx.S(288.0f);
    if (e->Found()) {
        for (const std::string& line : ui::WrapText(*ctx.font, e->Description(), ctx.S(18.0f), width)) {
            ui::DrawTextOutlined(*ctx.font, line, {left, y}, ctx.S(18.0f), theme::kText, theme::kOutline, ctx.S(1.2f));
            y += ctx.S(23.0f);
        }
        y += ctx.S(12.0f);
    }
    DrawRectangleRec({left, y, width, ctx.S(1.5f)}, gfx::WithAlpha(theme::kBorder, 0.5f));
    y += ctx.S(14.0f);
    const float column = ctx.S(118.0f);
    for (const auto& [label, text] : session.BestiaryFacts(*e)) {
        ui::DrawTextOutlined(*ctx.font, label, {left, y}, ctx.S(17.0f), theme::kTextMuted, theme::kOutline, ctx.S(1.2f));
        for (const std::string& line : ui::WrapText(*ctx.font, text, ctx.S(17.0f), width - column)) {
            ui::DrawTextOutlined(*ctx.font, line, {left + column, y}, ctx.S(17.0f), theme::kGoldLight, theme::kOutline, ctx.S(1.2f));
            y += ctx.S(21.0f);
        }
        y += ctx.S(5.0f);
    }
}

bool BestiaryScreen::Draw(ui::Context& ctx, const InputManager& input, const GameSession& session, const AssetManager& assets, WorldRenderer& renderer) {
    if (ctx.font == nullptr) return false;
    const std::vector<BestiaryEntry> all = session.BestiaryEntries();
    PaintNext(all, session, assets, renderer);  // before the panel: it draws into a picture of its own

    bool close = false;
    int move = 0;
    if (typing_) {
        HandleTyping(input);
    } else if (input.IsPressed(Action::MenuBack)) {
        if (query_.empty()) close = true;
        else query_.clear();
    } else {
        if (IsKeyPressed(KEY_TAB)) {
            const int next = events_ ? 0 : static_cast<int>(group_) + 1;
            events_ = next == kGroups && session.Events().Enabled();
            group_ = static_cast<BestiaryGroup>(next % kGroups);
            query_.clear();
            ctx.sound = ui::Sound::Click;
        }
        move = (input.IsPressed(Action::MenuRight) ? 1 : 0) - (input.IsPressed(Action::MenuLeft) ? 1 : 0) +
               kCols * ((input.IsPressed(Action::MenuDown) ? 1 : 0) - (input.IsPressed(Action::MenuUp) ? 1 : 0));
    }

    ui::DimScreen(ctx, 0.5f);
    const Rectangle panel = PanelRect(ctx);
    ui::DrawPanel(panel, ctx.S(20.0f), ctx.S(3.0f), gfx::WithAlpha(theme::kPanelSolid, 1.0f), theme::kBorder);  // the HUD lies right under it at 130 %
    ui::DrawTextOutlined(*ctx.titleFont, "BESTIARY", {panel.x + ctx.S(32.0f), panel.y + ctx.S(26.0f)}, ctx.S(48.0f), theme::kGold, theme::kOutline, ctx.S(2.6f));
    const int found = static_cast<int>(std::count_if(all.begin(), all.end(), [](const BestiaryEntry& e) { return e.Found(); }));
    ui::DrawBar(ctx, At(ctx, kGridX, 38.0f, kGridW, 30.0f), all.empty() ? 0.0f : static_cast<float>(found) / static_cast<float>(all.size()), theme::kBorder,
                theme::kBarBack, "Overall  " + std::to_string(found) + " / " + std::to_string(all.size()), 19.0f);
    if (ui::Button(ctx, CloseRect(ctx), "Close", close_, false, true, nullptr, 22.0f)) close = true;
    DrawGroups(ctx, all, session);
    const auto& keys = input.Bindings(Action::Bestiary);
    const std::string key = keys.empty() ? "" : InputManager::BindingName(keys.front()) + " / ";
    ui::DrawTextCentered(*ctx.font, "Tab: next group     Arrows: choose     Wheel: scroll     " + key + "Esc: close",
                         {panel.x + panel.width * 0.5f, panel.y + panel.height - ctx.S(22.0f)}, ctx.S(17.0f), theme::kTextMuted, theme::kOutline, ctx.S(1.3f));
    if (events_) {
        DrawEvents(ctx, session);
        return close;
    }

    // Search box.
    const Rectangle box = SearchRect(ctx);
    const bool overBox = CheckCollisionPointRec(ctx.mouse, box);
    if (overBox) ctx.wantsHandCursor = true;
    if (ctx.mousePressed) {
        if (overBox && !typing_) ctx.sound = ui::Sound::Click;
        typing_ = overBox;
    }
    ui::DrawPanel(box, ctx.S(12.0f), ctx.S(typing_ ? 2.5f : 1.5f), Color{12, 14, 19, 255},
                  typing_ ? theme::kGold : overBox ? theme::kBorderHover : gfx::WithAlpha(theme::kBorder, 0.6f));
    const Vector2 text{box.x + ctx.S(18.0f), box.y + ctx.S(13.0f)};
    ui::DrawTextOutlined(*ctx.font, query_.empty() && !typing_ ? "Search the creatures you know..." : query_, text, ctx.S(22.0f),
                         query_.empty() ? theme::kTextMuted : theme::kText, theme::kOutline, ctx.S(1.5f));
    if (typing_ && std::fmod(ctx.time, 1.0f) < 0.55f) {
        const float w = query_.empty() ? 0.0f : ui::MeasureText(*ctx.font, query_, ctx.S(22.0f)).x;
        DrawRectangleRec({text.x + w + ctx.S(3.0f), box.y + ctx.S(11.0f), ctx.S(2.5f), ctx.S(26.0f)}, theme::kGoldLight);
    }

    // The group, or everything known that has the text in its name.
    std::vector<const BestiaryEntry*> shown;
    for (const BestiaryEntry& e : all) {
        if (query_.empty() ? e.group == group_ : e.Matches(query_)) shown.push_back(&e);
    }
    const int count = static_cast<int>(shown.size());
    int selected = -1;
    for (int i = 0; i < count; ++i) {
        if (KeyOf(*shown[static_cast<std::size_t>(i)]) == selected_) selected = i;
    }
    const float content = static_cast<float>((count + kCols - 1) / kCols) * (kCardH + kCardGap) - kCardGap + 2.0f * kEdge;
    const Rectangle view = GridView(ctx);
    const std::string list = query_.empty() ? std::to_string(static_cast<int>(group_)) : " " + query_;
    const bool newList = list != list_;
    bool reveal = newList;  // the chosen card must be in sight
    list_ = list;
    if (newList) scroll_ = {};
    if (selected < 0 && count > 0) {  // another group or search: its first known creature
        const auto first = std::find_if(shown.begin(), shown.end(), [](const BestiaryEntry* e) { return e->Found(); });
        selected = first != shown.end() ? static_cast<int>(first - shown.begin()) : 0;
    } else if (move != 0 && selected + move >= 0 && selected + move < count) {
        selected += move;
        reveal = true;
        ctx.sound = ui::Sound::Click;
    }
    if (reveal && selected >= 0) {
        const float top = static_cast<float>(selected / kCols) * (kCardH + kCardGap);
        scroll_.target = Clamp(scroll_.target, top + kCardH + 2.0f * kEdge - view.height / ctx.scale, top);
        if (newList) scroll_.pos = scroll_.target;
    }
    const bool overView = ui::UpdateScroll(ctx, view, scroll_, content, kCardH + kCardGap);
    int hovered = -1;
    for (int i = 0; overView && i < count; ++i) {
        if (CheckCollisionPointRec(ctx.mouse, CardRect(ctx, i, scroll_.pos))) hovered = i;
    }
    if (hovered >= 0) {
        ctx.wantsHandCursor = true;
        if (ctx.mousePressed) {
            selected = hovered;
            ctx.sound = ui::Sound::Click;
        }
    }
    const BestiaryEntry* page = selected >= 0 ? shown[static_cast<std::size_t>(selected)] : nullptr;
    if (page != nullptr) {
        selected_ = KeyOf(*page);
        if (page->Found()) viewed_.insert(selected_);
    }

    BeginScissorMode(static_cast<int>(view.x), static_cast<int>(view.y), static_cast<int>(view.width), static_cast<int>(view.height));
    for (int i = 0; i < count; ++i) {
        const Rectangle r = CardRect(ctx, i, scroll_.pos);
        if (CheckCollisionRecs(r, view)) DrawCard(ctx, assets, *shown[static_cast<std::size_t>(i)], r, i == hovered);
    }
    EndScissorMode();
    ui::DrawScrollbar({view.x + view.width - ctx.S(8.0f), view.y, ctx.S(8.0f), view.height}, scroll_, content, view.height / ctx.scale);
    DrawDetail(ctx, assets, session, page);
    return close;
}

}  // namespace elymon
