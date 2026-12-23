#include "ui/ShopMenu.h"
#include "ui/ItemIcon.h"

#include <algorithm>
#include <cmath>

#include <cstdio>

#include "core/Armor.h"

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/PetRig.h"
#include "gfx/Shapes.h"
#include "render/PetPortrait.h"
#include "systems/CombatSystem.h"

namespace elymon {

void ShopMenu::Reset(TradeSide side) {
    side_ = side;
    scroll_ = scrollTarget_ = 0.0f;
    petsTab_ = false;
    equipTab_ = false;
    receipt_.clear();
    receiptBad_ = false;
    buttons_.clear();
}

void ShopMenu::OpenEquipment(int group, int set) {
    equipTab_ = true;
    petsTab_ = false;
    side_ = TradeSide::Buy;
    equipGroup_ = std::clamp(group, 0, 2);
    scroll_ = scrollTarget_ = 0.0f;
    armorSet_ = std::clamp(set, 0, kArmorSetCount - 1);
    receipt_.clear();
}

void ShopMenu::Refuse(TradeResult result) {
    receiptBad_ = true;
    switch (result) {
        case TradeResult::LevelTooLow: receipt_ = "Your level is too low for that piece."; break;
        case TradeResult::AlreadyOwned: receipt_ = "You already own that piece."; break;
        case TradeResult::InsufficientGold: receipt_ = "Not enough Gold."; break;
        case TradeResult::InsufficientItems: receipt_ = "Not enough materials."; break;
        case TradeResult::InsufficientSpace: receipt_ = "No room in the bag."; break;
        default: receipt_ = "That trade did not go through."; break;
    }
}

void ShopMenu::Confirm(const ShopOffer& offer) {
    const bool buying = side_ == TradeSide::Buy;
    receiptBad_ = false;
    receipt_ = std::string(buying ? "Bought " : "Sold ") + std::to_string(offer.quantity) + " " +
               GetItemInfo(offer.item).name + " for " + std::to_string(buying ? offer.buyGold : offer.sellGold) + " Gold" +
               (buying && offer.costItem != ItemId::None ? " + " + std::to_string(offer.costCount) + " " + GetItemInfo(offer.costItem).name : "") +
               (buying && offer.costItem2 != ItemId::None ? " + " + std::to_string(offer.costCount2) + " " + GetItemInfo(offer.costItem2).name : "") +
               (buying && offer.costItem3 != ItemId::None ? " + " + std::to_string(offer.costCount3) + " " + GetItemInfo(offer.costItem3).name : "");
    if (buying && !offer.group.empty()) {
        receipt_ = "Bought " + GetItemInfo(offer.item).name + ". It is in your bag: equip it from the Inventory (Tab).";
    }
}

int ShopMenu::Draw(ui::Context& ctx, const Inventory& inventory, const std::vector<ShopOffer>& offers, const AssetManager& assets,
                   const GameSession* session) {
    if (session == nullptr) petsTab_ = false;
    // One fixed panel, nearly the whole screen (owner 2026-12-14); the Buy / Sell list scrolls inside it.
    constexpr float kPanelH = 700.f;
    const float scale = std::min(ctx.screenWidth * 0.94f / 1050.f, ctx.screenHeight * 0.94f / kPanelH);
    const float left = (ctx.screenWidth - 1050 * scale) / 2;
    const float top = (ctx.screenHeight - kPanelH * scale) / 2;
    // Buttons size their text with ctx.S(): draw them at the panel's scale, restore on the way out.
    struct ScaleGuard {
        ui::Context& c;
        float saved;
        ~ScaleGuard() { c.scale = saved; }
    } guard{ctx, ctx.scale};
    ctx.scale = scale;
    auto rect = [&](float x, float y, float w, float h) {
        return Rectangle{left + x * scale, top + y * scale, w * scale, h * scale};
    };
    auto label = [&](const std::string& text, float x, float y, float size, Color color) {
        ui::DrawTextOutlined(*ctx.font, text, {left + x * scale, top + y * scale}, size * scale,
                             color, ui::theme::kOutline, 1.5f * scale);
    };
    if (session == nullptr) equipTab_ = false;
    const float footer = 640.f;
    ui::DrawPanel(rect(0,0,1050,footer+60), 20*scale, 2*scale, ui::theme::kPanelSolid);
    label(petsTab_ ? "Advanced Pet Shop" : equipTab_ ? "Player Equipments" : "Shop", 32, 18, 45, ui::theme::kGold);
    label(std::to_string(inventory.gold) + " Gold", petsTab_ || equipTab_ ? 600.f : 565.f, 23, 31, ui::theme::kGoldLight);
    if (ui::Button(ctx, rect(848,22,168,47), "Close", back_, false, true, "Close the Shop (Esc)")) return kBack;
    const bool plain = !petsTab_ && !equipTab_;
    if (ui::Button(ctx, rect(32,82,145,47), "Buy", buyTab_, plain && side_ == TradeSide::Buy)) { side_ = TradeSide::Buy; petsTab_ = equipTab_ = false; }
    if (ui::Button(ctx, rect(193,82,145,47), "Sell", sellTab_, plain && side_ == TradeSide::Sell)) { side_ = TradeSide::Sell; petsTab_ = equipTab_ = false; }
    if (session != nullptr && ui::Button(ctx, rect(354,82,145,47), "Pets", petsTabButton_, petsTab_)) {
        if (!petsTab_) receipt_.clear();
        petsTab_ = true;
        equipTab_ = false;
    }
    if (session != nullptr && ui::Button(ctx, rect(515,82,290,47), "Player Equipments", equipTabButton_, equipTab_, true,
                                         "Armour sets, weapons and pet gear", 26)) {
        if (!equipTab_) OpenEquipment(equipGroup_, armorSet_);
    }
    if (equipTab_) {
        side_ = TradeSide::Buy;
        const int pick = DrawEquipment(ctx, *session, offers, assets, left, top, scale);
        label(receipt_, 32, footer+8, 22, receiptBad_ ? ui::theme::kBad : ui::theme::kGood);
        return pick;
    }
    if (petsTab_) {
        const int pick = DrawPets(ctx, *session, assets, left, top, scale);
        label(receipt_, 32, footer+8, 24, receiptBad_ ? ui::theme::kBad : ui::theme::kGood);
        return pick;
    }
    const int choice = DrawList(ctx, inventory, offers, assets, left, top, scale);
    label(receipt_, 32, footer+8, 24, receiptBad_ ? ui::theme::kBad : ui::theme::kGood);
    return choice;
}

int ShopMenu::DrawList(ui::Context& ctx, const Inventory& inventory, const std::vector<ShopOffer>& offers, const AssetManager& assets,
                       float left, float top, float scale) {
    auto rect = [&](float x, float y, float w, float h) { return Rectangle{left + x * scale, top + y * scale, w * scale, h * scale}; };
    auto label = [&](const std::string& text, float x, float y, float size, Color color) {
        ui::DrawTextOutlined(*ctx.font, text, {left + x * scale, top + y * scale}, size * scale, color, ui::theme::kOutline, 1.5f * scale);
    };
    // The Buy list leaves out what the Player Equipments tab sells (no item is listed twice).
    auto listed = [&](const ShopOffer& o) { return side_ == TradeSide::Sell ? o.sellGold > 0 : o.Buyable() && o.group.empty(); };
    const bool buying = side_ == TradeSide::Buy;
    buttons_.resize(offers.size());
    int choice = -1;
    if (offers.empty()) label("Shop stock unavailable", 32, 160, 25, ui::theme::kWarn);

    // Scrolling list between the tabs and the receipt line.
    constexpr float kViewTop = 146.f, kViewBottom = 636.f, kRow = 80.f;
    const int rows = static_cast<int>(std::count_if(offers.begin(), offers.end(), listed) + 1) / 2;
    const float maxScroll = std::max(0.f, rows * kRow + 10.f - (kViewBottom - kViewTop));
    const Rectangle view = rect(20, kViewTop, 1010, kViewBottom - kViewTop);
    const bool overView = CheckCollisionPointRec(ctx.mouse, view);
    if (overView) scrollTarget_ -= GetMouseWheelMove() * kRow * 1.5f;
    scrollTarget_ = std::clamp(scrollTarget_, 0.f, maxScroll);
    scroll_ += (scrollTarget_ - scroll_) * std::min(1.f, ctx.dt * 14.f);
    if (std::fabs(scroll_ - scrollTarget_) < 0.5f) scroll_ = scrollTarget_;
    const Vector2 realMouse = ctx.mouse;
    if (!overView) ctx.mouse = {-10000.f, -10000.f};  // rows scrolled out of view cannot be clicked
    BeginScissorMode(static_cast<int>(view.x), static_cast<int>(view.y), static_cast<int>(view.width), static_cast<int>(view.height));
    int visible = 0;
    for (std::size_t i = 0; i < offers.size(); ++i) {
        const auto& offer = offers[i];
        if (!listed(offer)) continue;
        const float x = 32.f + (visible % 2) * 501.f;
        const float y = kViewTop + 5.f + (visible / 2) * kRow - scroll_;
        ++visible;
        if (y + 69.f < kViewTop || y > kViewBottom) continue;
        ui::DrawPanel(rect(x,y,483,69), 10*scale, scale);
        DrawItemIcon(assets, offer.item, 0, {left+(x+36)*scale, top+(y+34)*scale}, 66*scale, WHITE);
        const auto& info = GetItemInfo(offer.item);
        label(info.name + " x" + std::to_string(offer.quantity), x+75,y+7,23,ui::theme::kText);
        if (buying && offer.costItem != ItemId::None) {
            const int have = inventory.Count(offer.costItem);
            const bool two = offer.costItem2 != ItemId::None;
            const bool enough = have >= offer.costCount && (!two || inventory.Count(offer.costItem2) >= offer.costCount2);
            std::string cost = "+ " + std::to_string(offer.costCount) + " " + GetItemInfo(offer.costItem).name;
            if (two) cost += " + " + std::to_string(offer.costCount2) + " " + GetItemInfo(offer.costItem2).name;
            else cost += "  (have " + std::to_string(have) + ")";
            label(cost, x+75, y+38, 18, enough ? ui::theme::kGood : ui::theme::kWarn);
        } else {
            label("In bag: " + std::to_string(inventory.Count(offer.item)), x+75,y+38,18,ui::theme::kTextMuted);
        }
        const auto result = CheckTrade(inventory, offer, side_);
        const char* tip = info.description.c_str();
        if (result == TradeResult::InsufficientGold) tip = "Not enough Gold";
        if (result == TradeResult::InsufficientSpace) tip = "Not enough space for the full lot";
        if (result == TradeResult::InsufficientItems) tip = buying ? "Not enough of the items it costs" : "Not enough items for the full lot";
        if (result == TradeResult::BalanceFull) tip = "Gold balance full";
        const std::string price = std::to_string(buying ? offer.buyGold : offer.sellGold) + " Gold";
        if (ui::Button(ctx, rect(x+331,y+10,138,48), price, buttons_[i], false,
                       result == TradeResult::Success, tip, 23)) choice = static_cast<int>(i);
    }
    EndScissorMode();
    ctx.mouse = realMouse;
    if (maxScroll > 0.f) {  // scrollbar on the right edge
        const Rectangle track = rect(1036, kViewTop + 4, 6, kViewBottom - kViewTop - 8);
        const float viewH = kViewBottom - kViewTop;
        const float thumbH = track.height * viewH / (viewH + maxScroll);
        const float thumbY = track.y + (track.height - thumbH) * (scroll_ / maxScroll);
        DrawRectangleRounded(track, 1.f, 6, Color{255, 255, 255, 30});
        DrawRectangleRounded({track.x, thumbY, track.width, thumbH}, 1.f, 6, ui::theme::kGoldLight);
    }
    return choice;
}

namespace {
constexpr float kGlaiveCardH = 240.f;
std::string GearStatLine(ItemId item) {
    const ArmorPiece a = ArmorPieceOf(item);
    if (a.set != ArmorSet::None) return "Armor +" + std::to_string(a.armor) + "    Max HP +" + std::to_string(a.hp);
    if (IsNewWeapon(item)) {
        // Weapon Expansion: damage and pace at a glance, then the charged attack.
        const WeaponDef& w = WeaponOf(item);
        const int dmg = static_cast<int>(w.ranged && w.aoeDamage > w.damage ? w.aoeDamage : w.damage);
        char text[96];
        std::snprintf(text, sizeof(text), "%s%d dmg  |  %.1f/s  |  Hold: %s", w.hits > 1 ? "2x " : "", dmg, 1.0f / w.interval, w.charged);
        return text;
    }
    switch (item) {
        case ItemId::SerpentFang:
            return "Damage " + std::to_string(static_cast<int>(GameSession::kSerpentFangDamage)) + "  |  Decay: target heals " +
                   std::to_string(static_cast<int>(GameSession::kSerpentFangDecay * 100.0f)) + "% less";
        case ItemId::ExecutionCleaver:
            return "Damage " + std::to_string(static_cast<int>(GameSession::kCleaverDamage)) + "  |  Armor Crush up to 60%";
        case ItemId::DuckFeedBoots: return "Walk on water at full speed  |  Boots slot";
        case ItemId::PetFloat: return "Your pet swims on water  |  Pet accessory";
        case ItemId::Saddle: return "Ride a Mythical pet: Left Ctrl  |  Shift gallops  |  Pet saddle";
        default: return GetItemInfo(item).description;
    }
}
}  // namespace

int ShopMenu::DrawGlaiveCard(ui::Context& ctx, const GameSession& session, const ShopOffer& offer, int index, const AssetManager& assets,
                             float left, float top, float scale, float x, float y) {
    auto P = [&](float px, float py) { return Vector2{left + px * scale, top + py * scale}; };
    auto rect = [&](float rx, float ry, float w, float h) { return Rectangle{left + rx * scale, top + ry * scale, w * scale, h * scale}; };
    auto label = [&](const std::string& text, float lx, float ly, float size, Color color) {
        ui::DrawTextOutlined(*ctx.font, text, P(lx, ly), size * scale, color, ui::theme::kOutline, 1.5f * scale);
    };
    auto width = [&](const std::string& text, float size) { return ui::MeasureText(*ctx.font, text, size * scale).x / scale; };
    const Inventory& inv = session.GetPlayer().Items();
    const WeaponDef& w = WeaponOf(offer.item);
    const TradeResult result = session.CheckShopBuy(offer);
    const bool owned = inv.Has(offer.item);  // also below Lv 40 (a death resets the level; a chest may still hold it)
    const bool equipped = owned && session.HeldWeapon() == w.kind;  // weapons are equipped by holding them
    const bool locked = !owned && result == TradeResult::LevelTooLow;
    const Color cyan{130, 224, 255, 255}, soft{206, 216, 236, 255};

    ui::DrawPanel(rect(x, y, 984, kGlaiveCardH), 16 * scale, 3 * scale, Color{18, 24, 44, 245}, equipped ? ui::theme::kGoldLight : ui::theme::kGold);
    const Vector2 ic = P(x + 100, y + 94);
    DrawCircleGradient(ic, 92 * scale, Color{70, 170, 255, 70}, Color{70, 170, 255, 0});
    DrawItemIcon(assets, offer.item, 0, ic, 172 * scale, locked ? Color{150, 152, 168, 255} : WHITE);

    const float tx = x + 208;
    label(w.name, tx, y + 10, 30, ui::theme::kGoldLight);
    label("Legendary  |  Celestial", tx + width(w.name, 30) + 18, y + 19, 18, cyan);
    label(w.description, tx, y + 44, 17, soft);
    char stats[140];
    std::snprintf(stats, sizeof(stats), "Damage %.0f    Speed %.2f/s (Medium)    Range %.0f (Wide)    Crit %.0f%%    3-hit combo", w.damage,
                  1.0f / w.interval, w.reach, w.critChance * 100.0f);
    label(stats, tx, y + 69, 19, cyan);
    char line[190];
    label("Passive", tx, y + 98, 17, ui::theme::kGold);
    std::snprintf(line, sizeof(line), "Astral Resonance: %d swings that hit fill the core; the next swing also", kGlaiveEnergyMax);
    label(line, tx + 78, y + 98, 17, soft);
    std::snprintf(line, sizeof(line), "releases an Astral Wave (%.0f damage, passes through every enemy).", kAstralWaveDamage);
    label(line, tx + 78, y + 118, 17, soft);
    label("Special", tx, y + 142, 17, ui::theme::kGold);
    std::snprintf(line, sizeof(line), "%s (hold LMB, release when charged): %.0f damage to everything", w.charged, w.chargedDamage);
    label(line, tx + 78, y + 142, 17, soft);
    std::snprintf(line, sizeof(line), "around you. Cooldown %.0f s.", kNovaCooldown);
    label(line, tx + 78, y + 162, 17, soft);

    // What it takes: level, Gold, then the Celestial materials (icon, have / need).
    const float cy = y + 198;
    const std::string lv = "Lv " + std::to_string(offer.level);
    label(lv, x + 20, cy, 20, locked ? ui::theme::kBad : ui::theme::kGood);
    float cx = x + 20 + width(lv, 20) + 20;
    const std::string gold = std::to_string(offer.buyGold) + " Gold";
    label(gold, cx, cy, 20, owned ? ui::theme::kTextMuted : inv.gold >= offer.buyGold ? ui::theme::kGoldLight : ui::theme::kBad);
    cx += width(gold, 20) + 18;
    const std::pair<ItemId, int> costs[3] = {{offer.costItem, offer.costCount}, {offer.costItem2, offer.costCount2}, {offer.costItem3, offer.costCount3}};
    for (const auto& [item, need] : costs) {
        if (item == ItemId::None || need <= 0) continue;
        const int have = inv.Count(item);
        DrawItemIcon(assets, item, 0, P(cx + 14, cy + 12), 32 * scale, WHITE);
        const std::string t = GetItemInfo(item).name + " " + std::to_string(std::min(have, 999)) + "/" + std::to_string(need);
        label(t, cx + 33, cy + 2, 17, owned ? ui::theme::kTextMuted : have >= need ? ui::theme::kGood : ui::theme::kBad);
        cx += 33 + width(t, 17) + 16;
    }

    std::string status = "Available";
    Color statusColor = ui::theme::kGood;
    if (equipped) { status = "Equipped"; statusColor = ui::theme::kGoldLight; }
    else if (owned) { status = "Owned"; statusColor = Color{150, 220, 140, 255}; }
    else if (locked) { status = "Locked"; statusColor = ui::theme::kBad; }
    else if (result == TradeResult::InsufficientGold) { status = "Need Gold"; statusColor = ui::theme::kWarn; }
    else if (result == TradeResult::InsufficientItems) { status = "Need materials"; statusColor = ui::theme::kWarn; }
    else if (result == TradeResult::InsufficientSpace) { status = "Bag full"; statusColor = ui::theme::kWarn; }
    label(status, x + 966 - width(status, 19), y + 16, 19, statusColor);

    std::string& tip = gearTips_[static_cast<std::size_t>(index) % gearTips_.size()];
    tip = equipped ? "It is in your hand." : owned ? "It is in your bag: put it on the hotbar (Tab) and select its slot."
          : locked ? "Reach Lv " + std::to_string(offer.level) + " to forge it."
                   : "Forged from Celestial materials: wake Celestial crystals in the biomes and defeat what comes out.";
    const bool can = result == TradeResult::Success;
    const char* text = equipped ? "Equipped" : owned ? "Owned" : locked ? "Locked" : "Forge";
    if (ui::Button(ctx, rect(x + 838, y + 184, 130, 46), text, buttons_[static_cast<std::size_t>(index)], false, can, tip.c_str(), 24) && can) {
        return index;
    }
    return -1;
}

int ShopMenu::DrawGearCard(ui::Context& ctx, const GameSession& session, const ShopOffer& offer, int index, const AssetManager& assets,
                           float left, float top, float scale, float x, float y) {
    auto P = [&](float px, float py) { return Vector2{left + px * scale, top + py * scale}; };
    auto rect = [&](float rx, float ry, float w, float h) { return Rectangle{left + rx * scale, top + ry * scale, w * scale, h * scale}; };
    auto label = [&](const std::string& text, float lx, float ly, float size, Color color) {
        ui::DrawTextOutlined(*ctx.font, text, P(lx, ly), size * scale, color, ui::theme::kOutline, 1.5f * scale);
    };
    const Inventory& inv = session.GetPlayer().Items();
    const ItemInfo& info = GetItemInfo(offer.item);
    const bool worn = !info.petGear && info.gearSlot >= 0 && inv.gear[static_cast<std::size_t>(info.gearSlot)] == offer.item;
    const bool petWorn = info.petGear && info.gearSlot >= 0 && session.PetGear()[static_cast<std::size_t>(info.gearSlot)] == offer.item;
    const TradeResult result = session.CheckShopBuy(offer);
    const bool equipped = worn || petWorn;
    const bool owned = result == TradeResult::AlreadyOwned || equipped;
    const bool locked = result == TradeResult::LevelTooLow;

    const Color fill = locked ? Color{18, 20, 24, 235} : equipped ? Color{40, 36, 20, 240} : Color{24, 28, 34, 240};
    const Color border = equipped ? ui::theme::kGoldLight : owned ? Color{150, 200, 140, 255} : Color{90, 94, 104, 255};
    ui::DrawPanel(rect(x, y, 483, 150), 14 * scale, 2 * scale, fill, border);
    DrawCircleV(P(x + 56, y + 62), 44 * scale, Color{255, 255, 255, 18});
    DrawItemIcon(assets, offer.item, 0, P(x + 56, y + 62), 92 * scale, locked ? Color{120, 120, 130, 255} : WHITE);
    label(info.name, x + 112, y + 10, 24, locked ? ui::theme::kTextMuted : ui::theme::kText);
    label(GearStatLine(offer.item), x + 112, y + 42, 18, locked ? ui::theme::kTextMuted : Color{150, 220, 255, 255});
    if (offer.level > 0) {
        label("Requires Lv " + std::to_string(offer.level), x + 112, y + 68, 17, locked ? ui::theme::kBad : ui::theme::kTextMuted);
    }
    if (offer.item == ItemId::ArcaneStaff || offer.item == ItemId::ElemenStaff) {  // the staff's evolution (2026-12-21)
        const int st = session.StaffStacks();
        label("Evolution " + std::to_string(st) + "/" + std::to_string(kStaffEvolution), x + 112, y + 68, 17,
              st >= kStaffEvolution ? ui::theme::kGood : offer.item == ItemId::ElemenStaff ? ui::theme::kBad : Color{200, 150, 255, 255});
    }

    // Cost: Gold, then each material as icon + have/need.
    float cx = x + 14;
    const float cy = y + 116;
    if (offer.buyGold > 0) {
        const std::string g = std::to_string(offer.buyGold) + " Gold";
        const Color gc = owned ? ui::theme::kTextMuted : inv.gold >= offer.buyGold ? ui::theme::kGoldLight : ui::theme::kBad;
        label(g, cx, cy - 2, 20, gc);
        cx += ui::MeasureText(*ctx.font, g, 20 * scale).x / scale + 14;
    }
    const std::pair<ItemId, int> costs[3] = {{offer.costItem, offer.costCount}, {offer.costItem2, offer.costCount2}, {offer.costItem3, offer.costCount3}};
    for (const auto& [item, need] : costs) {
        if (item == ItemId::None || need <= 0) continue;
        const int have = inv.Count(item);
        DrawItemIcon(assets, item, 0, P(cx + 13, cy + 11), 28 * scale, WHITE);
        const std::string t = std::to_string(std::min(have, 999)) + "/" + std::to_string(need);
        label(t, cx + 30, cy - 1, 18, owned ? ui::theme::kTextMuted : have >= need ? ui::theme::kGood : ui::theme::kBad);
        cx += 30 + ui::MeasureText(*ctx.font, t, 18 * scale).x / scale + 12;
    }

    std::string status = "Available";
    Color statusColor = ui::theme::kGood;
    if (equipped) { status = "Equipped"; statusColor = ui::theme::kGoldLight; }
    else if (owned) { status = "Owned"; statusColor = Color{150, 220, 140, 255}; }
    else if (locked) { status = "Locked"; statusColor = ui::theme::kBad; }
    else if (result == TradeResult::InsufficientGold) { status = "Need Gold"; statusColor = ui::theme::kWarn; }
    else if (result == TradeResult::InsufficientItems) { status = "Need materials"; statusColor = ui::theme::kWarn; }
    else if (result == TradeResult::InsufficientSpace) { status = "Bag full"; statusColor = ui::theme::kWarn; }

    std::string& tip = gearTips_[static_cast<std::size_t>(index) % gearTips_.size()];
    tip = info.description;
    if (locked) tip = "Reach Lv " + std::to_string(offer.level) + " to buy it.";
    if (locked && offer.item == ItemId::ElemenStaff) {
        tip = "Evolve the Arcane Staff first: " + std::to_string(session.StaffStacks()) + "/" + std::to_string(kStaffEvolution) +
              " stacks. Kills made with it: animal +1, Elite +3, Celestial +3/+5/+15, Sub-Boss +10, Boss +20.";
    }
    if (!locked && offer.item == ItemId::ArcaneStaff && session.StaffStacks() < kStaffEvolution) {
        tip = info.description + " Evolution: kills made with it add stacks (animal +1, Elite +3, Celestial +3/+5/+15, Sub-Boss +10, "
              "Boss +20); at 200 the ElemenStaff can be bought.";
    }
    if (owned) tip = equipped ? "You are wearing it." : "It is in your bag: equip it from the Inventory (Tab).";
    const bool evolved = owned && offer.item == ItemId::ArcaneStaff && !inv.Has(ItemId::ArcaneStaff);  // the ElemenStaff took its place
    if (evolved) {
        status = "Evolved";
        tip = "Your Arcane Staff became the ElemenStaff: the two are never carried together.";
    }
    const float sw = ui::MeasureText(*ctx.font, status, 18 * scale).x / scale;
    label(status, x + 469 - sw, y + 68, 18, statusColor);
    const bool can = result == TradeResult::Success;
    const char* text = equipped ? "Equipped" : evolved ? "Evolved" : owned ? "Owned" : locked ? "Locked" : "Buy";
    if (ui::Button(ctx, rect(x + 333, y + 92, 136, 48), text, buttons_[static_cast<std::size_t>(index)], false, can, tip.c_str(), 24) && can) {
        return index;
    }
    return -1;
}

int ShopMenu::DrawEquipment(ui::Context& ctx, const GameSession& session, const std::vector<ShopOffer>& offers, const AssetManager& assets,
                            float left, float top, float scale) {
    auto rect = [&](float rx, float ry, float w, float h) { return Rectangle{left + rx * scale, top + ry * scale, w * scale, h * scale}; };
    auto label = [&](const std::string& text, float lx, float ly, float size, Color color) {
        ui::DrawTextOutlined(*ctx.font, text, {left + lx * scale, top + ly * scale}, size * scale, color, ui::theme::kOutline, 1.5f * scale);
    };
    buttons_.resize(offers.size());
    static const char* kGroups[3] = {"Armor", "Weapons", "Pet Equipment"};
    static const char* kGroupKeys[3] = {"armor", "weapon", "petgear"};
    for (int g = 0; g < 3; ++g) {
        if (ui::Button(ctx, rect(32.f + g * 216.f, 144, 204, 46), kGroups[g], groupTabs_[static_cast<std::size_t>(g)], equipGroup_ == g, true, nullptr, 24)) {
            if (equipGroup_ != g) {
                receipt_.clear();
                scroll_ = scrollTarget_ = 0.0f;
            }
            equipGroup_ = g;
        }
    }
    int choice = -1;
    if (equipGroup_ == 0) {
        const int level = session.GetPlayer().Level();
        for (int s = 0; s < kArmorSetCount; ++s) {
            const ArmorSet set = static_cast<ArmorSet>(s + 1);
            const bool open = level >= ArmorSetLevel(set);
            const std::string tip = std::string(ArmorSetName(set)) + ": from Lv " + std::to_string(ArmorSetLevel(set)) +
                                    (*ArmorSetBonusText(set) ? std::string(". ") + ArmorSetBonusText(set) : std::string("."));
            setTips_[static_cast<std::size_t>(s)] = tip;
            if (ui::Button(ctx, rect(32.f + s * 199.f, 204, 188, 44), ArmorSetShort(set), setTabs_[static_cast<std::size_t>(s)], armorSet_ == s, true,
                           setTips_[static_cast<std::size_t>(s)].c_str(), 22)) {
                if (armorSet_ != s) receipt_.clear();
                armorSet_ = s;
            }
            if (!open) DrawCircleV({left + (32.f + s * 199.f + 172.f) * scale, top + 214.f * scale}, 5 * scale, ui::theme::kBad);
        }
        const ArmorSet set = static_cast<ArmorSet>(armorSet_ + 1);
        std::string line = std::string(ArmorSetName(set)) + "  |  Lv " + std::to_string(ArmorSetLevel(set));
        if (*ArmorSetBonusText(set)) line += "  |  " + std::string(ArmorSetBonusText(set));
        const bool full = session.Gear().fullSet == set;
        label(line, 32, 258, 20, full ? ui::theme::kGoldLight : Color{200, 210, 230, 255});
        if (full) label("(active)", 900, 258, 20, ui::theme::kGoldLight);
        int n = 0;
        for (GearSlot slot : kArmorSlots) {
            const ItemId item = ArmorItem(set, slot);
            for (std::size_t i = 0; i < offers.size(); ++i) {
                if (offers[i].item != item || offers[i].group != "armor") continue;
                const int pick = DrawGearCard(ctx, session, offers[i], static_cast<int>(i), assets, left, top, scale, 32.f + (n % 2) * 501.f,
                                              292.f + (n / 2) * 166.f);
                if (pick >= 0) choice = pick;
                ++n;
                break;
            }
        }
        return choice;
    }
    label(equipGroup_ == 1 ? "Weapons: LMB attacks, keep LMB held to charge the special attack and release it. Scroll for more."
                           : "DuckFeed Boots and the Pet Float cross water; the Saddle lets you ride a Mythical pet (Left Ctrl).",
          32, 210, 19, Color{200, 210, 230, 255});
    // Cards scroll with the mouse wheel (9 weapons do not fit in one page).
    constexpr float kTop = 244.f, kBottom = 636.f, kRow = 166.f;
    int total = 0;
    float featured = 0.f;  // the Starfall Glaive's wide card on top of the grid
    for (const ShopOffer& o : offers) {
        if (o.group != kGroupKeys[equipGroup_]) continue;
        if (o.item == ItemId::StarfallGlaive) featured = kGlaiveCardH + 16.f;
        else ++total;
    }
    const float maxScroll = std::max(0.f, featured + ((total + 1) / 2) * kRow - (kBottom - kTop));
    const Rectangle view = rect(20, kTop, 1010, kBottom - kTop);
    const bool overView = CheckCollisionPointRec(ctx.mouse, view);
    if (overView) scrollTarget_ -= GetMouseWheelMove() * kRow * 0.75f;
    scrollTarget_ = std::clamp(scrollTarget_, 0.f, maxScroll);
    scroll_ += (scrollTarget_ - scroll_) * std::min(1.f, ctx.dt * 14.f);
    if (std::fabs(scroll_ - scrollTarget_) < 0.5f) scroll_ = scrollTarget_;
    const Vector2 realMouse = ctx.mouse;
    if (!overView) ctx.mouse = {-10000.f, -10000.f};
    BeginScissorMode(static_cast<int>(view.x), static_cast<int>(view.y), static_cast<int>(view.width), static_cast<int>(view.height));
    int n = 0;
    for (std::size_t i = 0; i < offers.size(); ++i) {
        if (offers[i].group != kGroupKeys[equipGroup_]) continue;
        if (offers[i].item == ItemId::StarfallGlaive) {
            const float gy = kTop + 6.f - scroll_;
            if (gy + kGlaiveCardH < kTop) continue;
            const int pick = DrawGlaiveCard(ctx, session, offers[i], static_cast<int>(i), assets, left, top, scale, 32.f, gy);
            if (pick >= 0) choice = pick;
            continue;
        }
        const float y = kTop + 6.f + featured + (n / 2) * kRow - scroll_;
        const float x = 32.f + (n % 2) * 501.f;
        ++n;
        if (y + 150.f < kTop || y > kBottom) continue;
        const int pick = DrawGearCard(ctx, session, offers[i], static_cast<int>(i), assets, left, top, scale, x, y);
        if (pick >= 0) choice = pick;
    }
    EndScissorMode();
    ctx.mouse = realMouse;
    if (maxScroll > 0.f) {
        const Rectangle track = rect(1036, kTop + 4, 6, kBottom - kTop - 8);
        const float viewH = kBottom - kTop;
        const float thumbH = track.height * viewH / (viewH + maxScroll);
        DrawRectangleRounded(track, 1.f, 6, Color{255, 255, 255, 30});
        DrawRectangleRounded({track.x, track.y + (track.height - thumbH) * (scroll_ / maxScroll), track.width, thumbH}, 1.f, 6,
                             ui::theme::kGoldLight);
    }
    return choice;
}

int ShopMenu::DrawPets(ui::Context& ctx, const GameSession& session, const AssetManager& assets, float left, float top, float scale) {
    using namespace elymon::math;
    auto rect = [&](float x, float y, float w, float h) {
        return Rectangle{left + x * scale, top + y * scale, w * scale, h * scale};
    };
    auto P = [&](float x, float y) { return Vector2{left + x * scale, top + y * scale}; };
    auto label = [&](const std::string& text, float x, float y, float size, Color color) {
        ui::DrawTextOutlined(*ctx.font, text, P(x, y), size * scale, color, ui::theme::kOutline, 1.5f * scale);
    };
    const PetDatabase* db = session.PetDb();
    if (db == nullptr) return -1;
    element_ = std::clamp(element_, 0, 5);

    // Element pages.
    for (int e = 0; e < 6; ++e) {
        const Element el = static_cast<Element>(e);
        const bool open = session.PetShopUnlocked(el);
        const Rectangle r = rect(32.f + e * 164.f, 144, 156, 46);
        if (ui::Button(ctx, r, ElementName(el), elementTabs_[static_cast<std::size_t>(e)], element_ == e, true,
                       open ? "Page open" : "Locked: raise a pet of this element to Lv 25", 22)) {
            if (element_ != e) receipt_.clear();
            element_ = e;
        }
        const Color ec = CombatSystem::ElementColor(el);
        DrawRectangleRounded({r.x + 10 * scale, r.y + r.height + 3 * scale, r.width - 20 * scale, 5 * scale}, 1.0f, 6,
                             open ? ec : gfx::WithAlpha(ec, 0.28f));
    }

    const Element el = static_cast<Element>(element_);
    const Color ec = CombatSystem::ElementColor(el);
    const bool open = session.PetShopUnlocked(el);
    if (open) {
        label(std::string(ElementName(el)) + " page open. Each pet costs Gold and one attuned " + ElementName(el) + " Shard, and joins at Lv " +
                  std::to_string(GameSession::kShopPetLevel) + ".", 32, 204, 20,
              ui::theme::kGood);
    } else {
        int best = 0;
        std::string bestName;
        for (const auto& r : session.PetCollection()) {
            const PetData* d = db->Pet(r.id);
            if (d != nullptr && d->element == el && r.level > best) { best = r.level; bestName = d->name; }
        }
        std::string hint = "Locked. Raise any " + std::string(ElementName(el)) + " pet to Lv " +
                           std::to_string(GameSession::kPetShopUnlockLevel) + " to open this page";
        hint += best > 0 ? " (best: " + bestName + " Lv " + std::to_string(best) + ")." : " (you own none yet).";
        label(hint, 32, 204, 20, ui::theme::kWarn);
    }

    std::vector<const PetData*> pets;
    for (const PetData& p : db->Pets()) {
        if (p.element == el && p.shopPrice > 0) pets.push_back(&p);
    }
    int choice = -1;
    const Inventory& inv = session.GetPlayer().Items();
    for (std::size_t i = 0; i < pets.size() && i < petButtons_.size(); ++i) {
        const PetData& d = *pets[i];
        const float x = 32.f + (i % 2) * 501.f;
        const float y = 240.f + (i / 2) * 194.f;
        const PetBuyResult result = session.CheckBuyPet(d.id);
        const bool owned = result == PetBuyResult::Owned;
        const bool locked = result == PetBuyResult::Locked;
        ui::DrawPanel(rect(x, y, 483, 180), 14 * scale, 2 * scale,
                      locked ? Color{18, 20, 24, 235} : gfx::Mix(Color{20, 24, 30, 240}, gfx::Shade(ec, 0.35f), 0.3f),
                      owned ? ui::theme::kGoldLight : Color{90, 94, 104, 255});
        const Vector2 pc = P(x + 84, y + 90);
        DrawCircleV(pc, 68 * scale, locked ? Color{50, 54, 62, 150} : gfx::WithAlpha(ec, 0.24f));
        DrawCircleV(pc, 50 * scale, locked ? Color{40, 44, 52, 150} : gfx::WithAlpha(ec, 0.2f));
        if (const PetRig* rig = ApprovedPetRig(d.id)) {
            const float rad = 40.f * scale;
            DrawPetRigStill(assets, *rig, {pc.x + rad * 0.25f, pc.y}, rad * 0.92f, 0.0f, locked ? 0.0f : ctx.time + i * 0.6f, 0.0f, false,
                            locked ? Color{8, 9, 12, 255} : WHITE);
        }
        label(d.name, x + 166, y + 12, 27, locked ? ui::theme::kTextMuted : ui::theme::kText);
        label(std::string(ElementName(d.element)) + "  |  " + d.role, x + 166, y + 48, 18, gfx::Mix(ec, WHITE, 0.45f));
        const ItemId shard = ItemFromKey(d.shopItem);
        const bool goldOk = inv.gold >= d.shopPrice;
        const bool shardOk = shard == ItemId::None || inv.Has(shard, 1);
        label(std::to_string(d.shopPrice) + " Gold", x + 166, y + 76, 21, owned ? ui::theme::kTextMuted : goldOk ? ui::theme::kGoldLight : ui::theme::kBad);
        if (shard != ItemId::None) {
            DrawItemIcon(assets, shard, 0, P(x + 296, y + 89), 34 * scale, WHITE);
            label("+ 1 " + GetItemInfo(shard).name, x + 314, y + 78, 18, owned ? ui::theme::kTextMuted : shardOk ? ui::theme::kGood : ui::theme::kBad);
        }
        const char* text = owned ? "Owned" : locked ? "Locked" : "Buy";
        std::string status;
        Color statusColor = ui::theme::kWarn;
        switch (result) {
            case PetBuyResult::Success: status = "Ready"; statusColor = ui::theme::kGood; break;
            case PetBuyResult::Owned: status = "In your collection"; statusColor = ui::theme::kGoldLight; break;
            case PetBuyResult::Locked: status = "Lv 25 " + std::string(ElementName(el)) + " pet needed"; break;
            case PetBuyResult::NoGold: status = "Not enough Gold"; statusColor = ui::theme::kBad; break;
            case PetBuyResult::NoItem: status = "Needs a " + (shard != ItemId::None ? GetItemInfo(shard).name : std::string("shard")); statusColor = ui::theme::kBad; break;
            case PetBuyResult::NotForSale: status = "Not sold"; break;
        }
        petTips_[i] = session.PetBuyMessage(result, d.id);
        const bool can = result == PetBuyResult::Success;
        if (ui::Button(ctx, rect(x + 166, y + 116, 136, 48), text, petButtons_[i], false, can, petTips_[i].c_str(), 24) && can) {
            pendingPet_ = d.id;
            choice = kBuyPet;
        }
        label(status, x + 314, y + 128, 17, statusColor);
    }
    return choice;
}
}  // namespace elymon
