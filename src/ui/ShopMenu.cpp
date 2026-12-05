#include "ui/ShopMenu.h"
#include "ui/ItemIcon.h"

#include <algorithm>

namespace elymon {

void ShopMenu::Reset(TradeSide side) {
    side_ = side;
    receipt_.clear();
    buttons_.clear();
}

void ShopMenu::Confirm(const ShopOffer& offer) {
    const bool buying = side_ == TradeSide::Buy;
    receipt_ = std::string(buying ? "Bought " : "Sold ") + std::to_string(offer.quantity) + " " +
               GetItemInfo(offer.item).name + " for " + std::to_string(buying ? offer.buyGold : offer.sellGold) + " Gold" +
               (buying && offer.costItem != ItemId::None ? " + " + std::to_string(offer.costCount) + " " + GetItemInfo(offer.costItem).name : "");
}

int ShopMenu::Draw(ui::Context& ctx, const Inventory& inventory, const std::vector<ShopOffer>& offers, const AssetManager& assets) {
    ui::DimScreen(ctx, 0.5f);
    const float maxHeight = 238.f + 80.f * ((offers.size() + 1) / 2);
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
    const float footer = 166.f + 80.f * std::max(1, rows);
    ui::DrawPanel(rect(0,0,1050,footer+72), 20*scale, 2*scale, ui::theme::kPanelSolid);
    label("Shop", 32, 18, 45, ui::theme::kGold);
    label(std::to_string(inventory.gold) + " Gold", 565, 23, 31, ui::theme::kGoldLight);
    if (ui::Button(ctx, rect(848,22,168,47), "Back", back_, false)) return kBack;
    if (ui::Button(ctx, rect(32,82,145,47), "Buy", buyTab_, side_ == TradeSide::Buy)) side_ = TradeSide::Buy;
    if (ui::Button(ctx, rect(193,82,145,47), "Sell", sellTab_, side_ == TradeSide::Sell)) side_ = TradeSide::Sell;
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
            label("+ " + std::to_string(offer.costCount) + " " + GetItemInfo(offer.costItem).name + "  (have " + std::to_string(have) + ")",
                  x+75, y+38, 18, have >= offer.costCount ? ui::theme::kGood : ui::theme::kWarn);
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
}  // namespace elymon
