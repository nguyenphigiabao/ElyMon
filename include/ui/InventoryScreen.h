#pragma once

#include <array>

#include "core/AssetManager.h"
#include "core/GameTypes.h"
#include "ui/UI.h"

namespace elymon {

class GameSession;
class InputManager;

// Phase 4C-1 inventory (Tab). The world keeps running (survival game) but mouse clicks on the panel never
// reach gameplay. Backpack 8 x 9 (four rows in view, the wheel scrolls, also in mid-drag) + the hotbar row,
// which never scrolls (the same slots as the HUD hotbar).
//  - drag a stack onto another slot: move / merge / swap      - Shift + click: hotbar <-> backpack
//  - right click a stack: split it in half                     - Sort: tidy the backpack
//  - filter tabs dim what does not match                       - Statistics tab: player and pet tables
//  - Player Equipments / Pet Equipments tabs: gear slots beside the bag; drag an item onto its slot (or right
//    click it) to wear it, click a worn item to take it off
class InventoryScreen {
public:
    enum class Tab { Items, PlayerGear, PetGear, Statistics };
    enum class Filter { All, Gear, Food, Materials };
    struct Request {
        enum class Kind { None, Move, QuickMove, Split, Sort, Close, Equip, Unequip, Drop } kind = Kind::None;  // Drop: dragged out of the panel
        int from = -1;   // Equip: inventory slot. Unequip: gear slot
        int to = -1;     // Unequip: 0 player, 1 pet
    };

    void Init(const AssetManager& assets) { assets_ = &assets; }
    void Reset() {
        drag_ = -1;
        tab_ = Tab::Items;
        scroll_ = bagScroll_ = {};
    }
    Request Draw(ui::Context& ctx, const InputManager& input, const GameSession& session);
    Tab CurrentTab() const { return tab_; }
    void SetTab(Tab tab) { tab_ = tab; }  // screenshots / tests
    bool Dragging() const { return drag_ >= 0; }
    // Whole panel (gameplay ignores mouse clicks inside it).
    static Rectangle PanelRect(const ui::Context& ctx);
    static bool OutsidePanel(const ui::Context& ctx);  // the mouse is off the panel and its tabs (a drag let go there drops the item)
    // Backpack slots move up by `scroll` (reference pixels) and only show, and take the mouse, inside their view.
    static Rectangle SlotRect(const ui::Context& ctx, int slot, float scroll = 0.0f);
    static Rectangle SlotView(const ui::Context& ctx);
    static Rectangle BagRect(const ui::Context& ctx, int slot, float scroll = 0.0f);  // compact bag on the gear tabs
    static Rectangle BagView(const ui::Context& ctx);

private:
    static Rectangle GearRect(const ui::Context& ctx, int gearSlot, bool pet);
    Request DrawGear(ui::Context& ctx, const GameSession& session, bool pet);
    bool Matches(ItemId id) const;

    const AssetManager* assets_ = nullptr;
    Tab tab_ = Tab::Items;
    Filter filter_ = Filter::All;
    int drag_ = -1;
    ui::Scroll scroll_, bagScroll_;
    std::array<ui::ButtonAnim, 8> anims_{};
};

}  // namespace elymon
