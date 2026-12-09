#pragma once

#include <array>
#include <string>

#include "core/Economy.h"
#include "ui/UI.h"

namespace elymon {
class AssetManager;
class GameSession;
class ShopMenu {
public:
    void Reset(TradeSide side = TradeSide::Buy);
    static constexpr int kBack = -2;
    static constexpr int kBuyPet = -3;  // Pets tab: PendingPet() asked to be bought
    // Returns an offer index, kBack, kBuyPet or -1 for no transaction. `session` feeds the Pets tab.
    int Draw(ui::Context& ctx, const Inventory& inventory, const std::vector<ShopOffer>& offers, const AssetManager& assets,
             const GameSession* session = nullptr);
    TradeSide Side() const { return side_; }
    void Confirm(const ShopOffer& offer);
    // Base Pet Expansion: Advanced Pet Shop tab.
    void OpenPets(int element = 0) { petsTab_ = true; element_ = element; receipt_.clear(); }
    bool PetsTab() const { return petsTab_; }
    const std::string& PendingPet() const { return pendingPet_; }
    void ConfirmPet(const std::string& text, bool success) { receipt_ = text; receiptBad_ = !success; }

private:
    int DrawPets(ui::Context& ctx, const GameSession& session, const AssetManager& assets, float left, float top, float scale);

    TradeSide side_ = TradeSide::Buy;
    bool petsTab_ = false;
    int element_ = 0;
    std::vector<ui::ButtonAnim> buttons_;
    ui::ButtonAnim buyTab_, sellTab_, petsTabButton_, back_;
    std::array<ui::ButtonAnim, 6> elementTabs_{};
    std::array<ui::ButtonAnim, 5> petButtons_{};
    std::array<std::string, 5> petTips_;
    std::string pendingPet_;
    std::string receipt_;
    bool receiptBad_ = false;
};
}  // namespace elymon
