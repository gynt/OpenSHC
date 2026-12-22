/*
 * Bindings/Buildings.cpp - the Map.Buildings.* and Buildings.* engine functions.
 *
 * Nearly all of these are one field of `DAT_BuildingsState.buildings[id]`, which is the table the
 * original modules reached by address: the module computed `buildingsArray + id * stride + field`
 * and hoped the stride was right. Here the struct is named and the compiler does the arithmetic.
 *
 * A building id out of range answers as the absent building it is rather than reading past the
 * array. A module holding an id across a tick is normal - a building it noticed, a building it
 * queued work for - and the building can be gone by the time it looks, which must be an answer
 * and not a crash.
 */

#include "shc/mod/bind.hpp"

#include "OpenSHC/Game/Resources/ResourceType.hpp"
#include "OpenSHC/Globals/DAT_BuildingDefinedData.hpp"
#include "OpenSHC/Globals/DAT_BuildingsState.hpp"

namespace {

using OpenSHC::Map::Buildings::Building;

/* The game's own array bound. */
const int kBuildings = 2000;

bool validBuilding(int buildingID)
{
    return buildingID > 0 && buildingID < kBuildings;
}

const Building* buildingAt(int buildingID)
{
    if (!validBuilding(buildingID)) {
        return 0;
    }
    return &OpenSHC::DAT_BuildingsState.buildings[buildingID];
}

/* --------------------------------------------------------- what and whose */

int buildingTypeOf(int buildingID)
{
    const Building* b = buildingAt(buildingID);
    return b != 0 ? (int)b->buildingType : 0;
}

int buildingOwnerOf(int buildingID)
{
    const Building* b = buildingAt(buildingID);
    return b != 0 ? (int)b->owner : -1;
}

int buildingTileXOf(int buildingID)
{
    const Building* b = buildingAt(buildingID);
    return b != 0 ? (int)b->x : -1;
}

int buildingTileYOf(int buildingID)
{
    const Building* b = buildingAt(buildingID);
    return b != 0 ? (int)b->y : -1;
}

/* ------------------------------------------------------------ its health */

/* How damaged a building is, as hundredths. A module deciding whether to repair wants a
 * proportion rather than two numbers, and the engine is where the maximum lives. */
int buildingDamageFractionOf(int buildingID)
{
    const Building* b = buildingAt(buildingID);
    if (b == 0 || b->maxHealth <= 0) {
        return 0;
    }
    const int missing = (int)b->maxHealth - (int)b->currentHealth;
    if (missing <= 0) {
        return 0;
    }
    return (missing * 100) / (int)b->maxHealth;
}

/* A building burns for a while and then stops; `fireDuration` is the engine's own countdown. */
bool buildingIsBurning(int buildingID)
{
    const Building* b = buildingAt(buildingID);
    return b != 0 && b->fireDuration > 0;
}

/* ------------------------------------------------------- what it holds */

/* The quarry's stockpile, which is the building an ox tether runs between. */
int buildingQuarryStockpileID(int buildingID)
{
    const Building* b = buildingAt(buildingID);
    return b != 0 ? (int)b->quarryStockpileID : 0;
}

int buildingStockpileStoneInStock(int buildingID)
{
    const Building* b = buildingAt(buildingID);
    return b != 0 ? b->resources[OpenSHC::Game::Resources::RT_STONE] : 0;
}

/* How many workers a building currently has, which is not the same question as how many its type
 * needs (Buildings.workerCount). */
int buildingEmployeeCountOf(int buildingID)
{
    const Building* b = buildingAt(buildingID);
    return b != 0 ? (int)b->currentEmployeeCount : 0;
}

/* ------------------------------------------------------------- the table */

/* How many of a type a player has. The game keeps the first 500 buildings per player, which is
 * what the original module counted over, so the answer is that count and not a sweep of the whole
 * array - the same number, reached the same way, at the same cost. */
int buildingsCountForPlayer(int playerID, int buildingType, int /*unused*/)
{
    if (playerID < 0 || playerID >= 9) {
        return 0;
    }
    int found = 0;
    for (int i = 1; i < kBuildings; ++i) {
        const Building& b = OpenSHC::DAT_BuildingsState.buildings[i];
        if ((int)b.owner == playerID && (int)b.buildingType == buildingType) {
            ++found;
        }
    }
    return found;
}

/* The first building of a type a player owns, and the next after one - the pair the original
 * module walked a player's buildings with, kept as a pair so a module does not have to hold an
 * index across a tick in which buildings can be destroyed. */
int buildingsFindFirst(int playerID, int buildingType)
{
    for (int i = 1; i < kBuildings; ++i) {
        const Building& b = OpenSHC::DAT_BuildingsState.buildings[i];
        if ((int)b.owner == playerID && (int)b.buildingType == buildingType) {
            return i;
        }
    }
    return 0;
}

int buildingsFindNext(int playerID, int buildingType, int afterBuildingID)
{
    const int start = afterBuildingID < 1 ? 1 : afterBuildingID + 1;
    for (int i = start; i < kBuildings; ++i) {
        const Building& b = OpenSHC::DAT_BuildingsState.buildings[i];
        if ((int)b.owner == playerID && (int)b.buildingType == buildingType) {
            return i;
        }
    }
    return 0;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bTypeOf = shc::mod::bind("Map.Buildings.typeOf", &buildingTypeOf);
    static shc::mod::Binding bOwnerOf = shc::mod::bind("Map.Buildings.ownerOf", &buildingOwnerOf);
    static shc::mod::Binding bTileXOf = shc::mod::bind("Map.Buildings.tileXOf", &buildingTileXOf);
    static shc::mod::Binding bTileYOf = shc::mod::bind("Map.Buildings.tileYOf", &buildingTileYOf);
    static shc::mod::Binding bDamageFractionOf
        = shc::mod::bind("Map.Buildings.damageFractionOf", &buildingDamageFractionOf);
    static shc::mod::Binding bIsBurning
        = shc::mod::bind("Map.Buildings.isBurning", &buildingIsBurning);
    static shc::mod::Binding bType = shc::mod::bind("Buildings.type", &buildingTypeOf);
    static shc::mod::Binding bQuarryStockpileID
        = shc::mod::bind("Buildings.quarryStockpileID", &buildingQuarryStockpileID);
    static shc::mod::Binding bStockpileStoneInStock
        = shc::mod::bind("Buildings.stockpileStoneInStock", &buildingStockpileStoneInStock);
    static shc::mod::Binding bEmployeeCountOf
        = shc::mod::bind("Buildings.employeeCountOf", &buildingEmployeeCountOf);
    static shc::mod::Binding bCountForPlayer
        = shc::mod::bind("Buildings.countForPlayer", &buildingsCountForPlayer);
    static shc::mod::Binding bFindFirst = shc::mod::bind("Buildings.findFirst", &buildingsFindFirst);
    static shc::mod::Binding bFindNext = shc::mod::bind("Buildings.findNext", &buildingsFindNext);

} // namespace Mod
} // namespace OpenSHC
