#include "ui/InventoryScreen.h"

#include <algorithm>
#include <cstdio>
#include <string>

#include "core/Armor.h"
#include "core/GameSession.h"
#include "core/InputManager.h"
#include "core/MathUtils.h"
#include "gfx/ProceduralArt.h"
#include "gfx/Shapes.h"
#include "render/SpriteDraw.h"
#include "ui/HUD.h"
#include "ui/ItemIcon.h"

namespace elymon {

using namespace elymon::math;
namespace theme = ui::theme;

namespace {
constexpr float kSlot = 66.0f;
constexpr float kGap = 8.0f;
constexpr int kCols = 9;  // the columns stand over the hotbar's nine slots
constexpr int kRows = (Inventory::kSlots - Inventory::kHotbar + kCols - 1) / kCols;
constexpr int kRowsShown = 4;
constexpr float kGridTop = 126.0f;
constexpr float kGridH = kRows * (kSlot + kGap) - kGap;
constexpr float kPanelW = 760.0f;
constexpr float kHintH = 30.0f;  // the line of key hints at the bottom of the panel
constexpr float kPanelH = 540.0f + kHintH;
// Compact bag of the gear tabs.
constexpr float kBagSlot = 48.0f;
constexpr float kBagGap = 5.0f;
constexpr int kBagRowsShown = 5;
constexpr float kBagTop = 132.0f;
constexpr float kBagH = kRows * (kBagSlot + kBagGap) - kBagGap;
constexpr float kEdge = 2.0f;  // the view is this much larger than the rows, so the borders are not cut

void DrawHint(ui::Context& ctx, const char* text, Vector2 center) {
    ui::DrawTextCentered(*ctx.font, text, center, ctx.S(19.0f), theme::kText, theme::kOutline, ctx.S(1.5f));
}
}  // namespace

Rectangle InventoryScreen::PanelRect(const ui::Context& ctx) {
    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);
    const float w = ctx.S(kPanelW), h = ctx.S(kPanelH);
    // Above the HUD hotbar, centred.
    return {W * 0.5f - w * 0.5f, H * 0.5f - h * 0.5f - ctx.S(60.0f), w, h};
}

bool InventoryScreen::OutsidePanel(const ui::Context& ctx) {
    Rectangle r = PanelRect(ctx);
    r.y -= ctx.S(44.0f);  // the tabs on top count as the panel
    r.height += ctx.S(44.0f);
    return !CheckCollisionPointRec(ctx.mouse, r);
}

Rectangle InventoryScreen::SlotRect(const ui::Context& ctx, int slot, float scroll) {
    const Rectangle p = PanelRect(ctx);
    const float s = ctx.S(kSlot), g = ctx.S(kGap);
    if (Inventory::IsHotbar(slot)) {  // hotbar row at the bottom of the panel, 9 slots
        const float rowW = 9.0f * s + 8.0f * g;
        return {p.x + p.width * 0.5f - rowW * 0.5f + static_cast<float>(slot) * (s + g), p.y + p.height - ctx.S(26.0f + kHintH) - s, s, s};
    }
    const int i = slot - Inventory::kHotbar;
    const float gridW = kCols * s + (kCols - 1) * g;
    return {p.x + p.width * 0.5f - gridW * 0.5f + static_cast<float>(i % kCols) * (s + g),
            p.y + ctx.S(kGridTop - scroll) + static_cast<float>(i / kCols) * (s + g), s, s};
}

Rectangle InventoryScreen::SlotView(const ui::Context& ctx) {
    const Rectangle first = SlotRect(ctx, Inventory::kHotbar);
    const float e = ctx.S(kEdge);
    return {first.x - e, first.y - e, ctx.S(kCols * (kSlot + kGap) - kGap) + 2.0f * e, ctx.S(kRowsShown * (kSlot + kGap) - kGap) + 2.0f * e};
}

// Gear tabs: a doll of slots on the left, the whole bag (smaller slots) on the right.
Rectangle InventoryScreen::BagRect(const ui::Context& ctx, int slot, float scroll) {
    const Rectangle p = PanelRect(ctx);
    const float s = ctx.S(kBagSlot), g = ctx.S(kBagGap);
    const float gridW = kCols * s + (kCols - 1) * g;
    const float x0 = p.x + p.width - ctx.S(28.0f) - gridW;
    // Hotbar first (row 0), a little gap, then the backpack rows.
    const int row = Inventory::IsHotbar(slot) ? 0 : 1 + (slot - Inventory::kHotbar) / kCols;
    const int col = Inventory::IsHotbar(slot) ? slot : (slot - Inventory::kHotbar) % kCols;
    const float y = p.y + ctx.S(kBagTop) + static_cast<float>(row) * (s + g) + (row > 0 ? ctx.S(14.0f - scroll) : 0.0f);
    return {x0 + static_cast<float>(col) * (s + g), y, s, s};
}

Rectangle InventoryScreen::BagView(const ui::Context& ctx) {
    const Rectangle first = BagRect(ctx, Inventory::kHotbar);
    const float e = ctx.S(kEdge);
    return {first.x - e, first.y - e, ctx.S(kCols * (kBagSlot + kBagGap) - kBagGap) + 2.0f * e,
            ctx.S(kBagRowsShown * (kBagSlot + kBagGap) - kBagGap) + 2.0f * e};
}

Rectangle InventoryScreen::GearRect(const ui::Context& ctx, int gearSlot, bool pet) {
    const Rectangle p = PanelRect(ctx);
    const float s = ctx.S(64.0f);
    const float left = p.x + ctx.S(34.0f), top = p.y + ctx.S(112.0f);
    // Player: helmet, chestplate, pants, boots down the left, accessory beside the chestplate (GearSlot order:
    // Helmet, Chestplate, Boots, Accessory, Pants). Pet: armour, collar above it, accessory beside.
    // Two columns, kept left of the bag (which starts about 260 px into the panel).
    static constexpr float kPlayer[kGearSlots][2] = {{0.0f, 0.0f}, {0.0f, 1.0f}, {0.0f, 3.0f}, {1.0f, 1.0f}, {0.0f, 2.0f}};
    static constexpr float kPet[kPetGearSlots][2] = {{0.0f, 1.0f}, {0.0f, 0.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}};
    const float* o = pet ? kPet[std::clamp(gearSlot, 0, kPetGearSlots - 1)] : kPlayer[std::clamp(gearSlot, 0, kGearSlots - 1)];
    return {left + o[0] * (s + ctx.S(36.0f)), top + o[1] * (s + ctx.S(24.0f)), s, s};
}

InventoryScreen::Request InventoryScreen::DrawGear(ui::Context& ctx, const GameSession& session, bool pet) {
    Request request;
    const Inventory& inv = session.GetPlayer().Items();
    const int tier = session.CurrentTier();
    const Rectangle panel = PanelRect(ctx);
    ui::DrawPanel(panel, ctx.S(22.0f), ctx.S(2.5f), Color{20, 24, 30, 238});
    const bool hasPet = session.ActivePet().Valid();
    const std::string title = pet ? (hasPet ? session.ActivePet().Data()->name + "'s Equipment" : std::string("Pet Equipment")) : "Player Equipment";
    ui::DrawTextOutlined(*ctx.titleFont, title, {panel.x + ctx.S(30.0f), panel.y + ctx.S(18.0f)}, ctx.S(36.0f), theme::kGold,
                         theme::kOutline, ctx.S(2.5f));
    ui::DrawTextOutlined(*ctx.font, pet ? "Kept when you fall. Moves to whichever pet is out." : "Lost with your bag when you fall.",
                         {panel.x + ctx.S(30.0f), panel.y + ctx.S(68.0f)}, ctx.S(17.0f), theme::kTextMuted, theme::kOutline, ctx.S(1.2f));

    // Silhouette behind the slots: a soft round body (player) or paw print (pet).
    {
        const Rectangle mid = GearRect(ctx, pet ? static_cast<int>(PetGearSlot::Armor) : static_cast<int>(GearSlot::Chestplate), pet);
        const Rectangle side = GearRect(ctx, pet ? static_cast<int>(PetGearSlot::Accessory) : static_cast<int>(GearSlot::Accessory), pet);
        const Vector2 c{(mid.x + side.x + side.width) * 0.5f, mid.y + mid.height * 0.5f};
        const float rad = ctx.S(pet ? 92.0f : 104.0f);
        DrawCircleV(c, rad, Color{255, 255, 255, 10});
        DrawRing(c, rad - ctx.S(2.0f), rad, 0.0f, 360.0f, 64, Color{255, 255, 255, 24});
    }
    const int count = pet ? kPetGearSlots : kGearSlots;
    int hoveredGear = -1;
    for (int g = 0; g < count; ++g) {
        const Rectangle r = GearRect(ctx, g, pet);
        const ItemId worn = pet ? session.PetWorn(static_cast<PetGearSlot>(g)) : inv.gear[static_cast<std::size_t>(g)];
        const bool over = CheckCollisionPointRec(ctx.mouse, r);
        if (over) hoveredGear = g;
        // A dragged item that fits here lights the slot up.
        bool fits = false;
        if (drag_ >= 0 && !inv.Slot(drag_).Empty()) {
            const ItemInfo& di = GetItemInfo(inv.Slot(drag_).id);
            fits = di.category == ItemCategory::Equipment && di.petGear == pet && di.gearSlot == g;
        }
        DrawRectangleRounded(r, ui::Roundness(r, ctx.S(14.0f)), 10, over ? Color{52, 56, 66, 245} : Color{32, 35, 44, 240});
        ui::DrawRoundedBorder(r, ctx.S(14.0f), ctx.S(fits ? 3.0f : 2.0f),
                              fits ? theme::kGood : worn != ItemId::None ? theme::kBorder : Color{74, 78, 90, 255});
        const char* name = pet ? PetGearSlotName(static_cast<PetGearSlot>(g)) : GearSlotName(static_cast<GearSlot>(g));
        ui::DrawTextCentered(*ctx.font, name, {r.x + r.width * 0.5f, r.y + r.height + ctx.S(13.0f)}, ctx.S(16.0f),
                             worn != ItemId::None ? theme::kText : theme::kTextMuted, theme::kOutline, ctx.S(1.2f));
        if (worn != ItemId::None && assets_ != nullptr) {
            DrawItemIcon(*assets_, worn, tier, {r.x + r.width * 0.5f, r.y + r.height * 0.5f}, r.width * 0.95f, WHITE);
        } else {
            ui::DrawTextCentered(*ctx.font, "empty", {r.x + r.width * 0.5f, r.y + r.height * 0.5f}, ctx.S(14.0f),
                                 Color{110, 114, 126, 255}, theme::kOutline, ctx.S(1.0f));
        }
    }
    // What the worn items do (player: armour totals and set bonus first).
    {
        std::string effect;
        if (!pet && inv.Worn(GearSlot::Boots) == ItemId::DuckFeedBoots) effect = "Walks on water at full speed.";
        if (pet && session.PetWorn(PetGearSlot::Accessory) == ItemId::PetFloat) effect = "Swims on water.";
        if (pet && session.PetWorn(PetGearSlot::Saddle) == ItemId::Saddle)
            effect += effect.empty() ? "Left Ctrl: ride (Mythical pets)." : " Left Ctrl: ride.";
        if (pet && !hasPet) effect = "No pet yet.";
        const Rectangle last = GearRect(ctx, static_cast<int>(GearSlot::Boots), false);
        float y = last.y + last.height + ctx.S(30.0f);
        const float x = panel.x + ctx.S(30.0f);
        if (!pet) {
            const GearStats& g = session.Gear();
            const std::string totals = g.armor > 0 ? "Armor +" + std::to_string(g.armor) + "   Max HP +" + std::to_string(g.hp) +
                                                         "   (Defense " + std::to_string(static_cast<int>(session.GetPlayer().Defense())) + ")"
                                                   : std::string("No armour worn: buy sets in the Shop (Player Equipments).");
            ui::DrawTextOutlined(*ctx.font, totals, {x, y}, ctx.S(18.0f), g.armor > 0 ? theme::kGoldLight : theme::kTextMuted, theme::kOutline,
                                 ctx.S(1.2f));
            y += ctx.S(22.0f);
            if (g.fullSet != ArmorSet::None) {
                const std::string bonus = ArmorSetBonusText(g.fullSet);
                ui::DrawTextOutlined(*ctx.font, std::string(ArmorSetName(g.fullSet)) + (bonus.empty() ? " (full set)" : "  " + bonus), {x, y},
                                     ctx.S(15.0f), theme::kGood, theme::kOutline, ctx.S(1.2f));
                y += ctx.S(20.0f);
            }
        }
        if (!effect.empty() || pet) {
            ui::DrawTextOutlined(*ctx.font, effect.empty() ? "Nothing worn yet." : effect, {x, y}, ctx.S(pet ? 18.0f : 15.0f),
                                 effect.empty() ? theme::kTextMuted : theme::kGood, theme::kOutline, ctx.S(1.2f));
        }
    }

    // The bag: every slot, equipment for this tab bright, the rest dimmed.
    ui::DrawTextOutlined(*ctx.font, "Bag (drag gear onto its slot, or right click it)", {BagRect(ctx, 0).x, BagRect(ctx, 0).y - ctx.S(26.0f)},
                         ctx.S(16.0f), theme::kTextMuted, theme::kOutline, ctx.S(1.2f));
    int hovered = -1;
    const Rectangle view = BagView(ctx);
    const bool overView = ui::UpdateScroll(ctx, view, bagScroll_, kBagH + 2.0f * kEdge, kBagSlot + kBagGap);
    // Hotbar row first, then the backpack, clipped to its view.
    for (int i = 0; i < Inventory::kSlots; ++i) {
        if (i == Inventory::kHotbar) BeginScissorMode(static_cast<int>(view.x), static_cast<int>(view.y), static_cast<int>(view.width), static_cast<int>(view.height));
        const Rectangle r = BagRect(ctx, i, bagScroll_.pos);
        if (!Inventory::IsHotbar(i) && !CheckCollisionRecs(r, view)) continue;
        const ItemStack& st = inv.Slot(i);
        const bool over = CheckCollisionPointRec(ctx.mouse, r) && (overView || Inventory::IsHotbar(i));
        if (over) hovered = i;
        const ItemInfo& info = GetItemInfo(st.id);
        const bool wearable = !st.Empty() && info.category == ItemCategory::Equipment && info.petGear == pet;
        DrawRectangleRounded(r, ui::Roundness(r, ctx.S(10.0f)), 8, over ? Color{48, 52, 62, 245} : Color{30, 33, 40, 235});
        ui::DrawRoundedBorder(r, ctx.S(10.0f), ctx.S(wearable ? 2.4f : 1.4f), wearable ? theme::kGood : Color{74, 78, 90, 255});
        if (st.Empty() || i == drag_ || assets_ == nullptr) continue;
        DrawItemIcon(*assets_, st.id, tier, {r.x + r.width * 0.5f, r.y + r.height * 0.5f}, r.width, wearable ? WHITE : Color{90, 90, 90, 150});
        if (st.count > 1) {
            const std::string n = std::to_string(st.count);
            const Vector2 m = ui::MeasureText(*ctx.font, n, ctx.S(14.0f));
            ui::DrawTextOutlined(*ctx.font, n, {r.x + r.width - m.x - ctx.S(4.0f), r.y + r.height - m.y - ctx.S(2.0f)}, ctx.S(14.0f),
                                 theme::kTextDisabled, theme::kOutline, ctx.S(1.4f));
        }
    }
    EndScissorMode();
    ui::DrawScrollbar({view.x + view.width + ctx.S(7.0f), view.y, ctx.S(6.0f), view.height}, bagScroll_, kBagH + 2.0f * kEdge, view.height / ctx.scale);
    // Mouse.
    if (hoveredGear >= 0) {
        const ItemId worn = pet ? session.PetWorn(static_cast<PetGearSlot>(hoveredGear)) : inv.gear[static_cast<std::size_t>(hoveredGear)];
        if (worn != ItemId::None && drag_ < 0) {
            ctx.wantsHandCursor = true;
            ctx.tooltip = GetItemInfo(worn).name + " - " + GetItemInfo(worn).description + "  (click: take off)";
            if (ctx.mousePressed) request = {Request::Kind::Unequip, hoveredGear, pet ? 1 : 0};
        } else if (worn == ItemId::None && drag_ < 0) {
            ctx.tooltip = !pet && hoveredGear != static_cast<int>(GearSlot::Accessory) ? "Empty slot. Armour is sold in the Shop (Player Equipments)."
                                                                                       : "Empty slot. More gear will come later.";
        }
    }
    if (hovered >= 0 && !inv.Slot(hovered).Empty()) {
        const ItemInfo& info = GetItemInfo(inv.Slot(hovered).id);
        const bool wearable = info.category == ItemCategory::Equipment && info.petGear == pet;
        if (wearable) {
            ctx.wantsHandCursor = true;
            if (ctx.mousePressed) drag_ = hovered;
            else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) request = {Request::Kind::Equip, hovered, pet ? 1 : 0};
        }
        if (drag_ < 0) ctx.tooltip = info.name + " (" + ItemCategoryName(info.category) + ") - " + info.description;
    }
    if (drag_ >= 0) {
        const ItemStack& st = inv.Slot(drag_);
        if (st.Empty()) {
            drag_ = -1;
        } else {
            if (assets_ != nullptr) DrawItemIcon(*assets_, st.id, tier, ctx.mouse, ctx.S(60.0f), WHITE);
            if (!ctx.mouseDown) {
                const ItemInfo& info = GetItemInfo(st.id);
                if (hoveredGear >= 0 && hoveredGear == info.gearSlot) request = {Request::Kind::Equip, drag_, pet ? 1 : 0};
                else if (OutsidePanel(ctx)) request = {Request::Kind::Drop, drag_, -1};
                drag_ = -1;
            }
        }
    }
    DrawHint(ctx, "Drag or right click gear: wear     Click a worn item: take off     Esc: close",
             {panel.x + panel.width * 0.5f, panel.y + panel.height - ctx.S(25.0f)});
    return request;
}

bool InventoryScreen::Matches(ItemId id) const {
    if (filter_ == Filter::All || id == ItemId::None) return true;
    const ItemCategory c = GetItemInfo(id).category;
    switch (filter_) {
        case Filter::Gear: return c == ItemCategory::Tool || c == ItemCategory::Weapon || c == ItemCategory::Equipment;
        case Filter::Food: return c == ItemCategory::Consumable;
        case Filter::Materials: return c == ItemCategory::Resource || c == ItemCategory::Material || c == ItemCategory::Special;
        case Filter::All: return true;
    }
    return true;
}

InventoryScreen::Request InventoryScreen::Draw(ui::Context& ctx, const InputManager& input, const GameSession& session) {
    (void)input;
    Request request;
    const Inventory& inv = session.GetPlayer().Items();
    const int tier = session.CurrentTier();
    const Rectangle panel = PanelRect(ctx);
    const bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);

    // Tabs on top of the panel (Items / Player Equipments / Pet Equipments / Statistics).
    const float tabH = ctx.S(44.0f);
    const char* tabNames[4] = {"Items", "Player Equipments", "Pet Equipments", "Statistics"};
    const float tabWs[4] = {120.0f, 214.0f, 196.0f, 150.0f};
    float tx = panel.x + ctx.S(20.0f);
    for (int t = 0; t < 4; ++t) {
        const Rectangle r{tx, panel.y - tabH + ctx.S(6.0f), ctx.S(tabWs[t]), tabH};
        tx += r.width + ctx.S(6.0f);
        const bool active = static_cast<int>(tab_) == t;
        ui::DrawPanel(r, ctx.S(12.0f), ctx.S(2.0f), active ? theme::kPanelSolid : theme::kPanel, active ? theme::kBorder : Color{90, 84, 70, 255});
        ui::DrawTextCentered(*ctx.font, tabNames[t], {r.x + r.width * 0.5f, r.y + r.height * 0.45f}, ctx.S(20.0f),
                             active ? theme::kGold : theme::kTextMuted, theme::kOutline, ctx.S(1.5f));
        if (CheckCollisionPointRec(ctx.mouse, r)) {
            ctx.wantsHandCursor = true;
            if (ctx.mousePressed && static_cast<int>(tab_) != t) {
                tab_ = static_cast<Tab>(t);
                drag_ = -1;
            }
        }
    }
    if (tab_ == Tab::PlayerGear || tab_ == Tab::PetGear) return DrawGear(ctx, session, tab_ == Tab::PetGear);
    if (tab_ == Tab::Statistics) {
        drag_ = -1;
        const Rectangle tables = HUD::StatsRect(ctx, session.HasPet());  // drawn by the HUD
        const Rectangle r{panel.x + panel.width * 0.5f - ctx.S(110.0f), tables.y + tables.height + ctx.S(8.0f), ctx.S(220.0f), ctx.S(38.0f)};
        ui::DrawPanel(r, ctx.S(12.0f), ctx.S(1.5f), theme::kPanelSolid);
        DrawHint(ctx, "Tab / Esc: close", {r.x + r.width * 0.5f, r.y + r.height * 0.5f});
        return request;
    }

    ui::DrawPanel(panel, ctx.S(22.0f), ctx.S(2.5f), Color{20, 24, 30, 238});
    ui::DrawTextOutlined(*ctx.titleFont, "Inventory", {panel.x + ctx.S(30.0f), panel.y + ctx.S(18.0f)}, ctx.S(40.0f), theme::kGold,
                         theme::kOutline, ctx.S(2.5f));
    // Gold balance (top right).
    {
        const std::string gold = std::to_string(inv.gold) + " Gold";
        const Vector2 m = ui::MeasureText(*ctx.font, gold, ctx.S(24.0f));
        const Vector2 at{panel.x + panel.width - ctx.S(30.0f) - m.x, panel.y + ctx.S(30.0f)};
        gfx::FillCircleOutlined({at.x - ctx.S(18.0f), at.y + m.y * 0.5f}, ctx.S(10.0f), ctx.S(2.0f), Color{240, 182, 40, 255},
                                Color{110, 70, 14, 255});
        ui::DrawTextOutlined(*ctx.font, gold, at, ctx.S(24.0f), theme::kGold, theme::kOutline, ctx.S(1.5f));
    }
    // Filter tabs + Sort.
    const char* filterNames[4] = {"All", "Gear", "Food", "Materials"};
    float fx = panel.x + ctx.S(30.0f);
    const float fy = panel.y + ctx.S(80.0f);
    for (int f = 0; f < 4; ++f) {
        const Vector2 m = ui::MeasureText(*ctx.font, filterNames[f], ctx.S(18.0f));
        const Rectangle r{fx, fy, m.x + ctx.S(28.0f), ctx.S(34.0f)};
        const bool active = static_cast<int>(filter_) == f;
        ui::DrawPanel(r, ctx.S(10.0f), ctx.S(1.5f), active ? Color{58, 52, 36, 245} : Color{30, 33, 40, 235},
                      active ? theme::kBorder : Color{74, 78, 90, 255});
        ui::DrawTextCentered(*ctx.font, filterNames[f], {r.x + r.width * 0.5f, r.y + r.height * 0.5f}, ctx.S(18.0f),
                             active ? theme::kGold : theme::kText, theme::kOutline, ctx.S(1.2f));
        if (CheckCollisionPointRec(ctx.mouse, r)) {
            ctx.wantsHandCursor = true;
            if (ctx.mousePressed) filter_ = static_cast<Filter>(f);
        }
        fx += r.width + ctx.S(8.0f);
    }
    const Rectangle sortBtn{panel.x + panel.width - ctx.S(30.0f) - ctx.S(120.0f), fy, ctx.S(120.0f), ctx.S(34.0f)};
    if (ui::Button(ctx, sortBtn, "Sort", anims_[0], false, true, "Tidy the backpack: merge stacks and group by kind.", 18.0f)) {
        request.kind = Request::Kind::Sort;
    }
    ui::DrawTextOutlined(*ctx.font, "Hotbar (keys 1-9)", {SlotRect(ctx, 0).x, SlotRect(ctx, 0).y - ctx.S(26.0f)}, ctx.S(17.0f),
                         theme::kTextMuted, theme::kOutline, ctx.S(1.2f));

    // Slots.
    int hovered = -1;
    const Rectangle view = SlotView(ctx);
    const bool overView = ui::UpdateScroll(ctx, view, scroll_, kGridH + 2.0f * kEdge, kSlot + kGap);
    // Hotbar row first, then the backpack, clipped to its view.
    for (int i = 0; i < Inventory::kSlots; ++i) {
        if (i == Inventory::kHotbar) BeginScissorMode(static_cast<int>(view.x), static_cast<int>(view.y), static_cast<int>(view.width), static_cast<int>(view.height));
        const Rectangle r = SlotRect(ctx, i, scroll_.pos);
        if (!Inventory::IsHotbar(i) && !CheckCollisionRecs(r, view)) continue;
        const ItemStack& st = inv.Slot(i);
        const bool over = CheckCollisionPointRec(ctx.mouse, r) && (overView || Inventory::IsHotbar(i));
        if (over) hovered = i;
        const bool selected = Inventory::IsHotbar(i) && session.SelectedSlot() == i;
        const bool match = st.Empty() || Matches(st.id);
        DrawRectangleRounded(r, ui::Roundness(r, ctx.S(12.0f)), 10,
                             over ? Color{48, 52, 62, 245} : (Inventory::IsHotbar(i) ? Color{36, 34, 30, 240} : Color{30, 33, 40, 235}));
        ui::DrawRoundedBorder(r, ctx.S(12.0f), ctx.S(selected ? 3.0f : 1.6f),
                              selected ? theme::kGold : (over ? Color{150, 150, 160, 255} : Color{74, 78, 90, 255}));
        if (st.Empty() || i == drag_ || assets_ == nullptr) continue;
        DrawItemIcon(*assets_, st.id, tier, {r.x + r.width * 0.5f, r.y + r.height * 0.5f + ctx.S(2.0f)}, r.width,
                     match ? WHITE : Color{80, 80, 80, 160});
        if (st.count > 1) {
            const std::string n = std::to_string(st.count);
            const Vector2 m = ui::MeasureText(*ctx.font, n, ctx.S(17.0f));
            ui::DrawTextOutlined(*ctx.font, n, {r.x + r.width - m.x - ctx.S(6.0f), r.y + r.height - m.y - ctx.S(3.0f)}, ctx.S(17.0f),
                                 match ? theme::kText : theme::kTextDisabled, theme::kOutline, ctx.S(1.8f));
        }
    }
    EndScissorMode();
    ui::DrawScrollbar({view.x + view.width + ctx.S(14.0f), view.y, ctx.S(6.0f), view.height}, scroll_, kGridH + 2.0f * kEdge, view.height / ctx.scale);
    for (int i = 0; i < Inventory::kHotbar; ++i) {
        const Rectangle r = SlotRect(ctx, i);
        ui::DrawTextOutlined(*ctx.font, std::to_string(i + 1), {r.x + ctx.S(6.0f), r.y + ctx.S(3.0f)}, ctx.S(15.0f), theme::kTextMuted,
                             theme::kOutline, ctx.S(1.2f));
    }

    // Mouse: drag & drop, Shift-click, right-click split.
    if (hovered >= 0 && !inv.Slot(hovered).Empty()) {
        ctx.wantsHandCursor = true;
        if (ctx.mousePressed && shift) {
            request = {Request::Kind::QuickMove, hovered, -1};
        } else if (ctx.mousePressed) {
            drag_ = hovered;
        } else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && inv.Slot(hovered).count > 1) {
            request = {Request::Kind::Split, hovered, -1};
        }
        if (drag_ < 0) {
            const ItemStack& st = inv.Slot(hovered);
            const ItemInfo& info = GetItemInfo(st.id);
            char text[320];
            std::snprintf(text, sizeof(text), "%s x%d  (%s) - %s", info.name.c_str(), st.count, ItemCategoryName(info.category),
                          info.description.c_str());
            ctx.tooltip = text;
        }
    }
    if (drag_ >= 0) {
        const ItemStack& st = inv.Slot(drag_);
        if (st.Empty()) {
            drag_ = -1;
        } else {
            if (assets_ != nullptr) DrawItemIcon(*assets_, st.id, tier, ctx.mouse, ctx.S(kSlot) * 1.1f, WHITE);
            if (!ctx.mouseDown) {
                if (hovered >= 0 && hovered != drag_) request = {Request::Kind::Move, drag_, hovered};
                else if (OutsidePanel(ctx)) request = {Request::Kind::Drop, drag_, -1};
                drag_ = -1;
            }
        }
    }
    DrawHint(ctx, "Drag: move, or drop outside     Shift+click: hotbar <-> backpack     Right click: split     Esc: close",
             {panel.x + panel.width * 0.5f, panel.y + panel.height - ctx.S(25.0f)});
    return request;
}

}  // namespace elymon
