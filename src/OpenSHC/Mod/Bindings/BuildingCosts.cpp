/*
 * Bindings/BuildingCosts.cpp - what a building costs, and repairing it.
 *
 * The game keeps a building's price as five numbers - wood, stone, iron, pitch, gold - in
 * `BuildingCost[type]`, and a module asking "what does this cost" asks per good rather than
 * getting a table, because a table cannot cross the value ABI and because the five goods are
 * the same five every time: a module loops over `Map.Buildings.costGoods` once and asks.
 */

#include "shc/mod/bind.hpp"

#include "OpenSHC/Game/Resources/ResourceType.hpp"
#include "OpenSHC/Globals/DAT_BuildingDefinedData.hpp"
#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Map/Buildings/BuildingCostResource.hpp"
#include "OpenSHC/Map/Buildings/BuildingType.hpp"

namespace {

namespace RT = OpenSHC::Game::Resources;
namespace BTs = OpenSHC::Map::Buildings;

const int kBuildings = 2000;
const int kTypes = 110;

/* The five goods a building can cost, as resource types, so a module speaks one vocabulary. The
 * order is the game's own cost order. */
const int kCostGoods[5] = { RT::RT_WOOD, RT::RT_STONE, RT::RT_IRON, RT::RT_PITCH, RT::RT_GOLD };

shc_list costGoods()
{
    shc_list list;
    list.count = 5;
    list.item_type = (unsigned char)SHC_TYPE_INT;
    list.items = kCostGoods;
    return list;
}

/* Which of the five cost slots a good is, or -1 for a good no building is ever built from. */
int costSlotOf(int good)
{
    for (int i = 0; i < 5; ++i) {
        if (kCostGoods[i] == good) {
            return i;
        }
    }
    return -1;
}

/* What a building type costs in one good. */
int costOfType(int buildingType, int good)
{
    const int slot = costSlotOf(good);
    if (slot < 0 || buildingType < 0 || buildingType >= kTypes) {
        return 0;
    }
    return OpenSHC::DAT_BuildingDefinedData.BuildingCost[buildingType][slot];
}

/* What a standing building cost, which is its type's price. */
int priceOf(int buildingID, int good)
{
    if (buildingID <= 0 || buildingID >= kBuildings) {
        return 0;
    }
    return costOfType((int)OpenSHC::DAT_BuildingsState.buildings[buildingID].buildingType, good);
}

/* Whether a building type has its own repair button in the game's interface. Gatehouses and
 * towers do; a wall does not, which is exactly the gap `smarter-buildings` fills. */
bool hasOwnRepairButton(int buildingID)
{
    if (buildingID <= 0 || buildingID >= kBuildings) {
        return false;
    }
    const int type = (int)OpenSHC::DAT_BuildingsState.buildings[buildingID].buildingType;
    if (type < 0 || type >= kTypes) {
        return false;
    }
    return OpenSHC::DAT_BuildingDefinedData.BuildingIsGateHouseArray[type] != 0;
}

/* Repair a building: take the goods from the player's store and restore its health. The engine
 * does the whole thing, because a module doing it by halves - paying and then failing to heal,
 * or healing without paying - is the kind of bug the original module shipped with.
 *
 * Answers whether it happened. It does not happen when the player cannot pay, which is the
 * common case a module must handle rather than assume away.
 */
bool repair(int buildingID, int playerID)
{
    if (buildingID <= 0 || buildingID >= kBuildings || playerID < 0 || playerID >= 9) {
        return false;
    }
    OpenSHC::Map::Buildings::Building& b = OpenSHC::DAT_BuildingsState.buildings[buildingID];
    if (b.maxHealth <= 0 || b.currentHealth >= b.maxHealth) {
        return false;
    }
    const int missing = (int)b.maxHealth - (int)b.currentHealth;
    const int type = (int)b.buildingType;
    if (type < 0 || type >= kTypes) {
        return false;
    }

    /* The share of the price that the damage is, rounded up so that any damage costs something. */
    int want[5];
    int i;
    for (i = 0; i < 5; ++i) {
        const int full = OpenSHC::DAT_BuildingDefinedData.BuildingCost[type][i];
        want[i] = full <= 0 ? 0 : (full * missing + (int)b.maxHealth - 1) / (int)b.maxHealth;
    }

    /* Checked in full before anything is taken: a half-paid repair would leave the player short
     * and the building still broken. */
    for (i = 0; i < 5; ++i) {
        if (want[i] > 0
            && OpenSHC::DAT_GameState.playerDataArray[playerID].currentResources[kCostGoods[i]]
                < want[i]) {
            return false;
        }
    }
    for (i = 0; i < 5; ++i) {
        if (want[i] > 0) {
            OpenSHC::DAT_GameState.playerDataArray[playerID].currentResources[kCostGoods[i]]
                -= want[i];
        }
    }
    b.currentHealth = b.maxHealth;
    return true;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bCostGoods = shc::mod::bind("Map.Buildings.costGoods", &costGoods);
    static shc::mod::Binding bCostOfType = shc::mod::bind("Map.Buildings.costOfType", &costOfType);
    static shc::mod::Binding bPriceOf = shc::mod::bind("Map.Buildings.priceOf", &priceOf);
    static shc::mod::Binding bHasOwnRepairButton
        = shc::mod::bind("Map.Buildings.hasOwnRepairButton", &hasOwnRepairButton);
    static shc::mod::Binding bRepair = shc::mod::bind("Map.Buildings.repair", &repair);

} // namespace Mod
} // namespace OpenSHC
