/*
 * Bindings/GameQueries.cpp - counting things, and the small facts about a game.
 *
 * `scenario-events` needs most of these: a scenario rule counts a player's troops of a kind or
 * his granaries, and a pillage event hands him goods. `recorder` needs the seed, so that a replay
 * starts the same game. `custom-skirmish-trails` needs the language, to pick which of its texts
 * to show.
 */

#include "shc/mod/bind.hpp"

#include "OpenSHC/Game/Resources/ResourceType.hpp"
#include "OpenSHC/Text/GameLanguage.hpp"

#include "OpenSHC/Globals/DAT_BuildingDefinedData.hpp"
#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_TextManagerObject.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/SEC_RNG.hpp"
#include "OpenSHC/Map/Buildings/BuildingType.hpp"

namespace {

namespace RT = OpenSHC::Game::Resources;
namespace BTs = OpenSHC::Map::Buildings;

const int kPlayers = 9;
const int kBuildings = 2000;
const int kUnits = 2500;
const int kTypes = 110;

bool validPlayer(int playerID)
{
    return playerID >= 0 && playerID < kPlayers;
}

/* How many units of a type a player has alive. Counted over the units array rather than through
 * the game's own `countLivingNondyingUnitsForPlayer`, which counts for the current player only -
 * a scenario rule is about a named player, often not the one at the keyboard. */
int troopCountOf(int playerID, int unitType)
{
    if (!validPlayer(playerID)) {
        return 0;
    }
    int count = 0;
    for (int i = 1; i < kUnits; ++i) {
        const OpenSHC::Map::Units::Unit& u = OpenSHC::DAT_UnitsState.units[i];
        if ((int)u.owner == playerID && (int)u.unitType == unitType
            && OpenSHC::DAT_UnitsState.isUnitInDeathState(i) == 0) {
            ++count;
        }
    }
    return count;
}

int buildingCountOfType(int playerID, int buildingType)
{
    if (!validPlayer(playerID)) {
        return 0;
    }
    int count = 0;
    for (int i = 1; i < kBuildings; ++i) {
        const OpenSHC::Map::Buildings::Building& b = OpenSHC::DAT_BuildingsState.buildings[i];
        if ((int)b.owner == playerID && (int)b.buildingType == buildingType) {
            ++count;
        }
    }
    return count;
}

/* Whether a player still has his keep. Losing it is losing the game, so a scenario rule asks.
 * A keep is one of five buildings depending on how far it has been upgraded, which is why this
 * is a question for the engine rather than a type number in a module. */
bool hasKeep(int playerID)
{
    if (!validPlayer(playerID)) {
        return false;
    }
    for (int i = 1; i < kBuildings; ++i) {
        const OpenSHC::Map::Buildings::Building& b = OpenSHC::DAT_BuildingsState.buildings[i];
        if ((int)b.owner != playerID) {
            continue;
        }
        const int type = (int)b.buildingType;
        if (type == BTs::BT_MANORHOUSE || type == BTs::BT_STONEKEEP || type == BTs::BT_STRONGHOLD
            || type == BTs::BT_KEEPFOUR || type == BTs::BT_KEEPFIVE) {
            return true;
        }
    }
    return false;
}

/* How much of a good a player can store, which is his storage buildings' capacity. The per-good
 * limit is the game's own table; a good nothing stores answers 0, which is the honest answer to
 * "how much iron can I keep" for a player with no stockpile. */
int stockCapacityOf(int playerID, int good)
{
    if (!validPlayer(playerID) || good < 0 || good > RT::RT_IRONARMOR) {
        return 0;
    }
    const int perBuilding = OpenSHC::DAT_BuildingDefinedData.StorageLimitResourceTypeArray[good];
    if (perBuilding <= 0) {
        return 0;
    }
    /* Which building stores a good is decided by the good: food goes to the granary, weapons to
     * the armoury, everything else to the stockpile. */
    int storeType;
    if (good == RT::RT_BREAD || good == RT::RT_CHEESE || good == RT::RT_MEAT
        || good == RT::RT_APPLE) {
        storeType = BTs::BT_GRANARY;
    } else if (good >= RT::RT_BOW && good <= RT::RT_IRONARMOR) {
        storeType = BTs::BT_ARMORY;
    } else {
        storeType = BTs::BT_STOCKPILE;
    }
    return buildingCountOfType(playerID, storeType) * perBuilding;
}

/* Give a player goods, as a pillage event does. Clamped to what he can store, because the game
 * does the same: goods over the limit are not kept, and a module that wrote past it would show
 * the player a number his granary cannot hold. */
int gainResource(int playerID, int good, int amount)
{
    if (!validPlayer(playerID) || good < 0 || good > RT::RT_IRONARMOR || amount <= 0) {
        return 0;
    }
    int& have = OpenSHC::DAT_GameState.playerDataArray[playerID].currentResources[good];
    const int capacity = stockCapacityOf(playerID, good);
    int given = amount;
    if (capacity > 0 && have + given > capacity) {
        given = capacity - have;
    }
    if (given <= 0) {
        return 0;
    }
    have += given;
    return given;
}

/* The seed this game was started from, so a recording can be replayed into the same game. */
int gameSeed()
{
    return OpenSHC::SEC_RNG.seed;
}

/* Which language the game is running in. Named rather than numbered, because that is what a
 * module does with it: `custom-skirmish-trails` keeps its texts in files named by language, and
 * a number would mean every such module carrying the same table of seven. */
const char* gameLanguage()
{
    switch (OpenSHC::DAT_TextManagerObject.gameLanguage) {
    case OpenSHC::Text::GL_ENGLISH:
        return "english";
    case OpenSHC::Text::GL_AMERICAN:
        return "american";
    case OpenSHC::Text::GL_GERMAN:
        return "german";
    case OpenSHC::Text::GL_FRENCH:
        return "french";
    case OpenSHC::Text::GL_ITALIAN:
        return "italian";
    case OpenSHC::Text::GL_SPANISH:
        return "spanish";
    case OpenSHC::Text::GL_POLISH:
        return "polish";
    default:
        /* A language the game has but this list does not: the module falls back to its default
         * texts, which is better than a name it would look for and never find. */
        return "";
    }
}

/* The building the open panel is about, or 0. This is the game's own selection, which is what a
 * panel-extending module must agree with: `outpost-control` adds buttons to an outpost's panel
 * and has to know which outpost. */
int panelSubjectBuilding()
{
    return OpenSHC::DAT_BuildingsState.selectedBuildingID;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bTroopCountOf = shc::mod::bind("Game.troopCountOf", &troopCountOf);
    static shc::mod::Binding bBuildingCountOfType
        = shc::mod::bind("Game.buildingCountOfType", &buildingCountOfType);
    static shc::mod::Binding bHasKeep = shc::mod::bind("Game.hasKeep", &hasKeep);
    static shc::mod::Binding bStockCapacityOf
        = shc::mod::bind("Game.stockCapacityOf", &stockCapacityOf);
    static shc::mod::Binding bGainResource = shc::mod::bind("Game.gainResource", &gainResource);
    static shc::mod::Binding bSeed = shc::mod::bind("Game.seed", &gameSeed);
    static shc::mod::Binding bLanguage = shc::mod::bind("Game.language", &gameLanguage);
    static shc::mod::Binding bSubjectBuilding
        = shc::mod::bind("UI.Panels.subjectBuilding", &panelSubjectBuilding);

} // namespace Mod
} // namespace OpenSHC
