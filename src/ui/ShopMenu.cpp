#include "ui/ShopMenu.h"
#include "ui/ItemIcon.h"

#include <algorithm>
#include <cmath>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/PetRig.h"
#include "gfx/Shapes.h"
#include "render/PetPortrait.h"
#include "systems/CombatSystem.h"

namespace elymon {

void ShopMenu::Reset(TradeSide side) {
    side_ = side;
    petsTab_ = false;
    receipt_.clear();
    receiptBad_ = false;
    buttons_.clear();
}

void ShopMenu::Confirm(const ShopOffer& offer) {
    const bool buying = side_ == TradeSide::Buy;
    receiptBad_ = false;
    receipt_ = std::string(buying ? "Bought " : "Sold ") + std::to_string(offer.quantity) + " " +
               GetItemInfo(offer.item).name + " for " + std::to_string(buying ? offer.buyGold : offer.sellGold) + " Gold" +
               (buying && offer.costItem != ItemId::None ? " + " + std::to_string(offer.costCount) + " " + GetItemInfo(offer.costItem).name : "") +
               (buying && offer.costItem2 != ItemId::None ? " + " + std::to_string(offer.costCount2) + " " + GetItemInfo(offer.costItem2).name : "");
}

int ShopMenu::Draw(ui::Context& ctx, const Inventory& inventory, const std::vector<ShopOffer>& offers, const AssetManager& assets,
                   const GameSession* session) {
    ui::DimScreen(ctx, 0.5f);
    if (session == nullptr) petsTab_ = false;
    const float itemsHeight = 238.f + 80.f * ((offers.size() + 1) / 2);
    const float maxHeight = petsTab_ ? 700.f : itemsHeight;
    const float scale = std::min({ctx.scale, ctx.screenWidth / 1100.f, ctx.screenHeight / (maxHeight + 48.f)});
    const float left = (ctx.screenWidth - 1050 * scale) / 2;
    const float top = (ctx.screenHeight - maxHeight * scale) / 2;
    auto rect = [&](float x, float y, float w, float h) {
        return Rectangle{left + x * scale, top + y * scale, w * scale, h * scale};
    };
    auto label = [&](const std::string& text, float x, float y, float size, Color color) {
        ui::DrawTextOutlined(*ctx.font, text, {left + x * scale, top + y * scale}, size * scale,
                             color, ui::theme::kOutline, 1.5f * scale);
    };
    const int rows = side_ == TradeSide::Buy ?
        static_cast<int>(std::count_if(offers.begin(), offers.end(), [](const ShopOffer& o) { return o.buyGold > 0; }) + 1) / 2 :
        static_cast<int>(offers.size() + 1) / 2;
    const float footer = petsTab_ ? 640.f : 166.f + 80.f * std::max(1, rows);
    ui::DrawPanel(rect(0,0,1050,footer+60), 20*scale, 2*scale, ui::theme::kPanelSolid);
    label(petsTab_ ? "Advanced Pet Shop" : "Shop", 32, 18, 45, ui::theme::kGold);
    label(std::to_string(inventory.gold) + " Gold", petsTab_ ? 600.f : 565.f, 23, 31, ui::theme::kGoldLight);
    if (ui::Button(ctx, rect(848,22,168,47), "Back", back_, false)) return kBack;
    if (ui::Button(ctx, rect(32,82,145,47), "Buy", buyTab_, !petsTab_ && side_ == TradeSide::Buy)) { side_ = TradeSide::Buy; petsTab_ = false; }
    if (ui::Button(ctx, rect(193,82,145,47), "Sell", sellTab_, !petsTab_ && side_ == TradeSide::Sell)) { side_ = TradeSide::Sell; petsTab_ = false; }
    if (session != nullptr && ui::Button(ctx, rect(354,82,145,47), "Pets", petsTabButton_, petsTab_)) {
        if (!petsTab_) receipt_.clear();
        petsTab_ = true;
    }
    if (petsTab_) {
        const int pick = DrawPets(ctx, *session, assets, left, top, scale);
        label(receipt_, 32, footer+8, 24, receiptBad_ ? ui::theme::kBad : ui::theme::kGood);
        return pick;
    }
    const bool buying = side_ == TradeSide::Buy;
    buttons_.resize(offers.size());
    int visible = 0;
    int choice = -1;
    if (offers.empty()) label("Shop stock unavailable", 32, 160, 25, ui::theme::kWarn);
    for (std::size_t i = 0; i < offers.size(); ++i) {
        const auto& offer = offers[i];
        if (buying && offer.buyGold == 0) continue;
        const float x = 32.f + (visible % 2) * 501.f;
        const float y = 151.f + (visible / 2) * 80.f;
        ++visible;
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
    label(receipt_, 32, footer+8, 24, ui::theme::kGood);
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
        label(std::string(ElementName(el)) + " page open. Each pet costs Gold and one attuned " + ElementName(el) + " Shard.", 32, 204, 20,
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
