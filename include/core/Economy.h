#pragma once

#include "core/Inventory.h"
#include <string>
#include <vector>

namespace elymon {

struct ShopOffer {
    ItemId item;
    int quantity;
    int buyGold;   // Price per lot. Zero disables this direction.
    int sellGold;
    ItemId costItem = ItemId::None;  // buying also takes this many of an item (Serpent Fang: 50 Fang)
    int costCount = 0;
    ItemId costItem2 = ItemId::None;  // a second item it costs (attuned shards: Elemental Shard + a material)
    int costCount2 = 0;
    ItemId costItem3 = ItemId::None;  // a third (Celestial Chestplate: Crystal Essence)
    int costCount3 = 0;
    int level = 0;                    // player level needed to buy (armour sets)
    // Player Equipments tab (2026-12-14): "armor", "weapon" or "petgear"; empty = the plain Buy list.
    std::string group;
    // Buyable with Gold, with items only (Leather: Feathers), or both.
    bool Buyable() const { return buyGold > 0 || costItem != ItemId::None; }
};

std::vector<ShopOffer> LoadShopOffers(const std::string& path);
enum class TradeSide { Buy, Sell };
enum class TradeResult { Success, Unavailable, InsufficientGold, InsufficientSpace, InsufficientItems, BalanceFull, LevelTooLow, AlreadyOwned };

// `playerLevel` gates the armour sets; gear (stack 1 Equipment / weapons of the Player Equipments tab) is
// sold once: while it is in the bag or worn it shows Owned.
TradeResult CheckTrade(const Inventory& inventory, const ShopOffer& offer, TradeSide side, int playerLevel = 1000);
TradeResult Trade(Inventory& inventory, const ShopOffer& offer, TradeSide side, int playerLevel = 1000);
bool OwnsGear(const Inventory& inventory, ItemId item);  // in the bag or worn

}  // namespace elymon
