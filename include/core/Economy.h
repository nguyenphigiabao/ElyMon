#pragma once

#include "core/Inventory.h"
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
};

std::vector<ShopOffer> LoadShopOffers(const std::string& path);
enum class TradeSide { Buy, Sell };
enum class TradeResult { Success, Unavailable, InsufficientGold, InsufficientSpace, InsufficientItems, BalanceFull };

TradeResult CheckTrade(const Inventory& inventory, const ShopOffer& offer, TradeSide side);
TradeResult Trade(Inventory& inventory, const ShopOffer& offer, TradeSide side);

}  // namespace elymon
