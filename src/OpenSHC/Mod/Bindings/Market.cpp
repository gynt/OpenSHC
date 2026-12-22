/*
 * Bindings/Market.cpp - buying and selling at the market.
 *
 * `automarket` trades for the player: it watches a good's stock and buys or sells to hold a
 * level. The original did it by calling the game's own market routines at their scanned
 * addresses with a hand-built stack frame - the technique UCP3 calls `exposeCode`, and the one
 * that breaks hardest when a call convention is read wrong. These are the same routines, called
 * by name.
 *
 * The AI's trading routines are the ones that take a player: the player's own market panel calls
 * them for the local player too, so a module trading on anyone's behalf uses these.
 */

#include "shc/mod/bind.hpp"

#include "OpenSHC/Game/Resources/ResourceType.hpp"
#include "OpenSHC/Globals/DAT_AICState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"

namespace {

using OpenSHC::Game::Resources::ResourceType;

bool tradeableGood(int good)
{
    if (good < 0 || good > OpenSHC::Game::Resources::RT_IRONARMOR) {
        return false;
    }
    return OpenSHC::DAT_GameState.isResourceTypeTradeable((ResourceType)good) != 0;
}

/* What one unit of a good costs to buy, or fetches when sold. A module showing a price to the
 * player wants the same number the market panel shows. */
int marketPriceOf(int playerID, int good, const char* side)
{
    if (playerID < 0 || playerID >= 9 || !tradeableGood(good)) {
        return 0;
    }
    if (side != 0 && side[0] == 's') {
        return OpenSHC::DAT_GameState.getSellPrice(playerID, good, 1);
    }
    return OpenSHC::DAT_GameState.getBuyPrice(playerID, good, 1);
}

/* Buy an amount of a good. Answers whether the trade happened; it does not when the player has
 * no gold for it, which `automarket` must notice rather than assume. */
bool marketBuy(int playerID, int good, int amount)
{
    if (playerID < 0 || playerID >= 9 || amount <= 0 || !tradeableGood(good)) {
        return false;
    }
    return OpenSHC::DAT_AICState.buyGoods(playerID, (ResourceType)good, amount) != 0;
}

/* Sell an amount of a good. The engine's routine answers nothing, so this answers whether the
 * player's store actually fell - a module asking to sell more than it has should learn so. */
bool marketSell(int playerID, int good, int amount)
{
    if (playerID < 0 || playerID >= 9 || amount <= 0 || !tradeableGood(good)) {
        return false;
    }
    const int before = OpenSHC::DAT_GameState.playerDataArray[playerID].currentResources[good];
    OpenSHC::DAT_AICState.sellGoods(playerID, (ResourceType)good, amount);
    return OpenSHC::DAT_GameState.playerDataArray[playerID].currentResources[good] < before;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bMarketPriceOf = shc::mod::bind("Market.priceOf", &marketPriceOf);
    static shc::mod::Binding bMarketBuy = shc::mod::bind("Market.buy", &marketBuy);
    static shc::mod::Binding bMarketSell = shc::mod::bind("Market.sell", &marketSell);
    static shc::mod::Binding bMarketTradeable
        = shc::mod::bind("Market.isTradeable", &tradeableGood);

} // namespace Mod
} // namespace OpenSHC
