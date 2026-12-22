/*
 * Bindings/BuildingLists.cpp - the engine functions that answer with a list.
 *
 * `smarter-buildings` walks every building a player owns once a second to decide what to repair;
 * `improved-siegeengines` walks the buildings inside a radius to pick a target. In UCP3 both did
 * it by scanning the buildings array themselves from Lua, over a pointer they had found by
 * signature. Here each asks once and gets the ids.
 *
 * Each list is answered out of a buffer that lives until the same function is called again. That
 * is safe because the runtime copies the list into a Lua table before returning to the module -
 * a module cannot hold the engine's array even by accident. It does mean a module must not expect
 * two lists from the same function at once, which no module wants.
 */

#include "shc/mod/bind.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Map/Buildings/BuildingType.hpp"
#include "OpenSHC/Map/Units/UnitType.hpp"

namespace {

namespace BTs = OpenSHC::Map::Buildings;
namespace UTs = OpenSHC::Map::Units;

const int kBuildings = 2000;
const int kUnits = 2500;

/* One buffer per answering function, so two different lists can be in flight even though two of
 * the same cannot. */
int bufAll[kBuildings];
int bufOwned[kBuildings];
int bufWithin[kBuildings];
int bufKnights[kUnits];

shc_list listOf(const int* items, int count)
{
    shc_list list;
    list.count = count;
    list.item_type = (unsigned char)SHC_TYPE_INT;
    list.items = items;
    return list;
}

/* Every building that exists. A building with no owner and no type is a free slot, not a
 * building, and is left out - a module iterating this expects things it can ask about. */
shc_list buildingsAll()
{
    int count = 0;
    for (int i = 1; i < kBuildings; ++i) {
        if ((int)OpenSHC::DAT_BuildingsState.buildings[i].buildingType != BTs::BT_NONE) {
            bufAll[count++] = i;
        }
    }
    return listOf(bufAll, count);
}

shc_list buildingsOwnedBy(int playerID)
{
    int count = 0;
    if (playerID >= 0 && playerID < 9) {
        for (int i = 1; i < kBuildings; ++i) {
            const OpenSHC::Map::Buildings::Building& b = OpenSHC::DAT_BuildingsState.buildings[i];
            if ((int)b.owner == playerID && (int)b.buildingType != BTs::BT_NONE) {
                bufOwned[count++] = i;
            }
        }
    }
    return listOf(bufOwned, count);
}

/* The buildings a player owns within a radius of x,y, which is what a siege engine's search
 * wants. The radius is compared as a square, the way the game's own range checks do it. */
shc_list buildingsOwnedWithin(int playerID, int x, int y, int range)
{
    int count = 0;
    if (playerID >= 0 && playerID < 9 && range >= 0) {
        for (int i = 1; i < kBuildings; ++i) {
            const OpenSHC::Map::Buildings::Building& b = OpenSHC::DAT_BuildingsState.buildings[i];
            if ((int)b.owner != playerID || (int)b.buildingType == BTs::BT_NONE) {
                continue;
            }
            const int dx = (int)b.x - x;
            const int dy = (int)b.y - y;
            if (dx >= -range && dx <= range && dy >= -range && dy <= range) {
                bufWithin[count++] = i;
            }
        }
    }
    return listOf(bufWithin, count);
}

/* The knights stabled in a stable. The game records a building's workers, and for a stable the
 * workers are the horses' riders - `smarter-buildings` counts them to know how many stalls are
 * really in use rather than trusting the building's own counter, which the original module had
 * to patch because it goes wrong when a knight dies away from home. */
shc_list buildingKnightsOf(int buildingID)
{
    int count = 0;
    if (buildingID > 0 && buildingID < kBuildings) {
        for (int i = 1; i < kUnits; ++i) {
            const OpenSHC::Map::Units::Unit& u = OpenSHC::DAT_UnitsState.units[i];
            if ((int)u.workplaceBuildingID_1 == buildingID && (int)u.unitType == UTs::UT_E_KNIGHT) {
                bufKnights[count++] = i;
            }
        }
    }
    return listOf(bufKnights, count);
}

/* How many horses a stable has. The stable's own resource count is the game's answer. */
int buildingHorsesOf(int buildingID)
{
    if (buildingID <= 0 || buildingID >= kBuildings) {
        return 0;
    }
    return (int)OpenSHC::DAT_BuildingsState.buildings[buildingID].currentNumberOfResource;
}

/* How many of a stable's stalls are occupied. A gate point in `smarter-buildings` replaces this
 * with its own count, which is the whole reason the module exists; the engine's answer is the
 * building's own counter. */
int buildingStallsInUse(int buildingID)
{
    if (buildingID <= 0 || buildingID >= kBuildings) {
        return 0;
    }
    return (int)OpenSHC::DAT_BuildingsState.buildings[buildingID].currentEmployeeCount;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bAll = shc::mod::bind("Map.Buildings.all", &buildingsAll);
    static shc::mod::Binding bOwnedBy = shc::mod::bind("Map.Buildings.ownedBy", &buildingsOwnedBy);
    static shc::mod::Binding bOwnedWithin
        = shc::mod::bind("Map.Buildings.ownedWithin", &buildingsOwnedWithin);
    static shc::mod::Binding bKnightsOf
        = shc::mod::bind("Map.Buildings.knightsOf", &buildingKnightsOf);
    static shc::mod::Binding bHorsesOf = shc::mod::bind("Map.Buildings.horsesOf", &buildingHorsesOf);
    static shc::mod::Binding bStallsInUse
        = shc::mod::bind("Map.Buildings.stallsInUse", &buildingStallsInUse);

} // namespace Mod
} // namespace OpenSHC
