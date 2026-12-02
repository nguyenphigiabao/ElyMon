#pragma once

#include "core/Economy.h"
#include "ui/UI.h"

namespace elymon {
class AssetManager;
class ShopMenu {
public:
    void Reset(TradeSide side = TradeSide::Buy);
    static constexpr int kBack = -2;
    // Returns an offer index, kBack, or -1 for no transaction.
    int Draw(ui::Context& ctx, const Inventory& inventory, const std::vector<ShopOffer>& offers, const AssetManager& assets);
    TradeSide Side() const { return side_; }
    void Confirm(const ShopOffer& offer);

private:
    TradeSide side_ = TradeSide::Buy;
    std::vector<ui::ButtonAnim> buttons_;
    ui::ButtonAnim buyTab_, sellTab_, back_;
    std::string receipt_;
};
}  // namespace elymon
