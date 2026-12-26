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
    // The window on screen: 1000 x 660 reference pixels times the Interface Scale, like every other screen.
    static Rectangle PanelRect(const ui::Context& ctx);
    static constexpr int kBuyPet = -3;  // Pets tab: PendingPet() asked to be bought
    // Returns an offer index, kBack, kBuyPet or -1 for no transaction. `session` feeds the Pets tab.
    int Draw(ui::Context& ctx, const Inventory& inventory, const std::vector<ShopOffer>& offers, const AssetManager& assets,
             const GameSession* session = nullptr);
    TradeSide Side() const { return side_; }
    void Confirm(const ShopOffer& offer);
    // Base Pet Expansion: Advanced Pet Shop tab.
    void OpenPets(int element = 0) { petsTab_ = true; equipTab_ = false; element_ = element; receipt_.clear(); }
    // Player Equipments tab (2026-12-14): 0 Armor, 1 Weapons, 2 Pet Equipment; `set` 0-4 = Leather..Celestial.
    void OpenEquipment(int group, int set = 0);
    void Refuse(TradeResult result);  // a buy the session turned down: says why under the cards
    bool PetsTab() const { return petsTab_; }
    const std::string& PendingPet() const { return pendingPet_; }
    void ConfirmPet(const std::string& text, bool success) { receipt_ = text; receiptBad_ = !success; }

private:
    int DrawEquipment(ui::Context& ctx, const GameSession& session, const std::vector<ShopOffer>& offers, const AssetManager& assets,
                      float left, float top, float scale);
    int DrawGearCard(ui::Context& ctx, const GameSession& session, const ShopOffer& offer, int index, const AssetManager& assets,
                     float left, float top, float scale, float x, float y);
    int DrawGlaiveCard(ui::Context& ctx, const GameSession& session, const ShopOffer& offer, int index, const AssetManager& assets,
                       float left, float top, float scale, float x, float y);  // the endgame weapon: a wide card, every fact on it
    int DrawPets(ui::Context& ctx, const GameSession& session, const AssetManager& assets, float left, float top, float scale);

    TradeSide side_ = TradeSide::Buy;
    int DrawList(ui::Context& ctx, const Inventory& inventory, const std::vector<ShopOffer>& offers, const AssetManager& assets,
                 float left, float top, float scale);
    ui::Scroll scroll_;  // Buy / Sell list and the weapon / pet gear cards
    bool petsTab_ = false;
    bool equipTab_ = false;
    int equipGroup_ = 0;
    int armorSet_ = 0;
    ui::ButtonAnim equipTabButton_;
    std::array<ui::ButtonAnim, 3> groupTabs_{};
    std::array<ui::ButtonAnim, 5> setTabs_{};
    std::array<std::string, 64> gearTips_;
    std::array<std::string, 5> setTips_;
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
