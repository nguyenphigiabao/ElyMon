#include "core/Economy.h"

#include <limits>
#include <fstream>
#include <nlohmann/json.hpp>

namespace elymon {

std::vector<ShopOffer> LoadShopOffers(const std::string& path) {
    std::ifstream file(path);
    if (!file) return {};
    std::vector<ShopOffer> offers;
    std::array<bool, kItemCount> seen{};
    try {
        const auto root = nlohmann::json::parse(file);
        for (const auto& row : root.at("offers")) {
            const ShopOffer offer{ItemFromKey(row.at("item").get<std::string>()), row.at("quantity").get<int>(),
                                  row.at("buy").get<int>(), row.at("sell").get<int>()};
            const auto index = static_cast<std::size_t>(offer.item);
            if (offer.item == ItemId::None || seen[index] || offer.quantity <= 0 || offer.buyGold < 0 ||
                offer.sellGold <= 0 || (offer.buyGold > 0 && offer.sellGold > offer.buyGold)) return {};
            seen[index] = true;
            offers.push_back(offer);
        }
    } catch (const nlohmann::json::exception&) {
        return {};
    }
    return offers;
}

TradeResult CheckTrade(const Inventory& inventory, const ShopOffer& offer, TradeSide side) {
    if (offer.item == ItemId::None || offer.item >= ItemId::Count || offer.quantity <= 0)
        return TradeResult::Unavailable;
    if (side == TradeSide::Buy) {
        if (offer.buyGold <= 0) return TradeResult::Unavailable;
        if (inventory.gold < offer.buyGold) return TradeResult::InsufficientGold;
        if (inventory.SpaceFor(offer.item) < offer.quantity) return TradeResult::InsufficientSpace;
    } else {
        if (offer.sellGold <= 0) return TradeResult::Unavailable;
        if (!inventory.Has(offer.item, offer.quantity)) return TradeResult::InsufficientItems;
        if (inventory.gold > std::numeric_limits<int>::max() - offer.sellGold) return TradeResult::BalanceFull;
    }
    return TradeResult::Success;
}

TradeResult Trade(Inventory& inventory, const ShopOffer& offer, TradeSide side) {
    const TradeResult result = CheckTrade(inventory, offer, side);
    if (result != TradeResult::Success) return result;
    if (side == TradeSide::Buy) {
        inventory.Add(offer.item, offer.quantity);
        inventory.gold -= offer.buyGold;
    } else {
        inventory.Remove(offer.item, offer.quantity);
        inventory.gold += offer.sellGold;
    }
    return TradeResult::Success;
}

}  // namespace elymon
