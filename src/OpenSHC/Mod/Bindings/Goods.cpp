/*
 * Bindings/Goods.cpp - goods by name, stock, and the small questions about a player.
 *
 * `Game.goodName` and its inverse are here rather than in a module because the numbers are the
 * engine's: `scenario-events` writes `wheat` in a scenario file and the rule has to become
 * RT_WHEAT, and a module carrying its own copy of that table is a copy that drifts.
 */

#include <string.h>

#include "shc/mod/bind.hpp"

#include "OpenSHC/Game/Resources/ResourceType.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Mod/Clock.hpp"

namespace {

namespace RT = OpenSHC::Game::Resources;

struct NamedGood {
    const char* name;
    int good;
};

/* The spelling is the one the scenario files and the module notes use. */
const NamedGood kGoods[] = {
    { "logs", RT::RT_LOGS }, { "wood", RT::RT_WOOD }, { "hops", RT::RT_HOPS },
    { "stone", RT::RT_STONE }, { "iron", RT::RT_IRON }, { "pitch", RT::RT_PITCH },
    { "wheat", RT::RT_WHEAT }, { "bread", RT::RT_BREAD }, { "cheese", RT::RT_CHEESE },
    { "meat", RT::RT_MEAT }, { "apples", RT::RT_APPLE }, { "ale", RT::RT_ALE },
    { "gold", RT::RT_GOLD }, { "flour", RT::RT_FLOUR }, { "bows", RT::RT_BOW },
    { "crossbows", RT::RT_CROSSBOW }, { "spears", RT::RT_SPEAR }, { "pikes", RT::RT_PIKE },
    { "maces", RT::RT_MACE }, { "swords", RT::RT_SWORD },
    { "leather_armor", RT::RT_LEATHERARMOR }, { "iron_armor", RT::RT_IRONARMOR },
    { 0, 0 }
};

/* The name of a good, for a message a module shows the player. An unknown number answers the
 * empty string rather than a made-up name. */
const char* goodName(int good)
{
    for (int i = 0; kGoods[i].name != 0; ++i) {
        if (kGoods[i].good == good) {
            return kGoods[i].name;
        }
    }
    return "";
}

int goodByName(const char* name)
{
    if (name == 0) {
        return -1;
    }
    for (int i = 0; kGoods[i].name != 0; ++i) {
        if (strcmp(kGoods[i].name, name) == 0) {
            return kGoods[i].good;
        }
    }
    return -1;
}

/* How much of a good a player has in store. The same array `Game.stockOf` reads - the two names
 * exist because the modules grew two vocabularies, and one answer serves both. */
int stockAmountOf(int playerID, int good)
{
    if (playerID < 0 || playerID >= 9 || good < 0 || good > RT::RT_IRONARMOR) {
        return 0;
    }
    return OpenSHC::DAT_GameState.playerDataArray[playerID].currentResources[good];
}

/* Whether a slot is a person rather than one of the game's lords. AIT_NULL is what the game puts
 * in a human's slot, which is also what an empty slot holds - a module asking this about a slot
 * that is not in the game gets `false`, the same as it would for an absent player. */
bool playerIsHuman(int playerID)
{
    if (playerID < 0 || playerID >= 9) {
        return false;
    }
    if (OpenSHC::DAT_GameState.playerDataArray[playerID].currentPopulation <= 0
        && OpenSHC::DAT_GameState.playerDataArray[playerID].aiType == 0) {
        return false;
    }
    return OpenSHC::DAT_GameState.playerDataArray[playerID].aiType == 0;
}

/* The clock the whole engine reads, which a module needs for anything it paces itself by. It is
 * the module-overridable one (timeprovider subscribes to it), so a module that asks and a piece
 * of engine code that asks get the same answer. */
int timingMilliseconds()
{
    return (int)OpenSHC::Util::Timing::currentTimeMs();
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bGoodName = shc::mod::bind("Game.goodName", &goodName);
    static shc::mod::Binding bGoodByName = shc::mod::bind("Game.goodByName", &goodByName);
    static shc::mod::Binding bStockAmountOf = shc::mod::bind("Stock.amountOf", &stockAmountOf);
    static shc::mod::Binding bIsHuman = shc::mod::bind("Game.isHuman", &playerIsHuman);
    static shc::mod::Binding bMilliseconds
        = shc::mod::bind("Util.Timing.milliseconds", &timingMilliseconds);

} // namespace Mod
} // namespace OpenSHC
