/*
 * Bindings/UnitQueries.cpp - the last of the unit and path questions.
 *
 * `smarter-recruits` clears a rally flag, because a unit recruited while a rally point is set
 * walks off to it and the player who wanted a garrison gets a parade. `smarter-buildings` asks
 * whether a knight's horse is stabled, to count the stalls that are really in use.
 * `smarter-gatehouses` asks whether an enemy can walk to a gate at all, which decides whether
 * closing it is worth doing.
 */

#include "shc/mod/bind.hpp"

#include "OpenSHC/Map/Buildings/BuildingType.hpp"
#include "OpenSHC/Map/Units/UnitType.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace {

namespace UTs = OpenSHC::Map::Units;
namespace BTs = OpenSHC::Map::Buildings;

const int kUnits = 2500;
const int kBuildings = 2000;

bool validUnit(int unitID)
{
    return unitID > 0 && unitID < kUnits;
}

/* Stop a unit heading for its tribe's rally point. The flag is on the unit rather than the
 * tribe, so clearing it leaves the rest of the tribe rallying - which is what a module that
 * keeps one recruit at home wants. */
bool unitClearRallyFlag(int unitID)
{
    if (!validUnit(unitID)) {
        return false;
    }
    OpenSHC::DAT_UnitsState.units[unitID].goToRallyPoint = 0;
    return true;
}

/* Whether a knight's horse is in its stable rather than under him. A mounted knight's workplace
 * is still his stable, so the workplace alone does not answer it; the unit type does, because
 * the game gives a dismounted knight a different type from a mounted one. */
bool unitHorseIsStabled(int unitID)
{
    if (!validUnit(unitID)) {
        return false;
    }
    const OpenSHC::Map::Units::Unit& u = OpenSHC::DAT_UnitsState.units[unitID];
    if ((int)u.unitType != UTs::UT_E_KNIGHT) {
        return false;
    }
    const int workplace = (int)u.workplaceBuildingID_1;
    if (workplace <= 0 || workplace >= kBuildings) {
        return false;
    }
    if ((int)OpenSHC::DAT_BuildingsState.buildings[workplace].buildingType != BTs::BT_STABLES) {
        return false;
    }
    /* Standing on his own stable is standing beside his horse. */
    return (int)u.x == (int)OpenSHC::DAT_BuildingsState.buildings[workplace].x
        && (int)u.y == (int)OpenSHC::DAT_BuildingsState.buildings[workplace].y;
}

/* The siege engines that are still walking to where they will be set up. `improved-siegeengines`
 * checks these each time: an engine that has arrived is the game's business, and one still
 * walking is the one that may be given a better target. */
int walkingBuffer[kUnits];

shc_list unitsWalkingSiegeEngines()
{
    int count = 0;
    for (int i = 1; i < kUnits; ++i) {
        const OpenSHC::Map::Units::Unit& u = OpenSHC::DAT_UnitsState.units[i];
        const int type = (int)u.unitType;
        const bool siege = type == UTs::UT_S_CATAPULT || type == UTs::UT_S_TREBUCHET
            || type == UTs::UT_S_MANGONEL || type == UTs::UT_S_BALLISTA
            || type == UTs::UT_S_FBALLISTA || type == UTs::UT_S_TOWER
            || type == UTs::UT_S_BATTERINGRAM;
        if (!siege || OpenSHC::DAT_UnitsState.isUnitInDeathState(i) != 0) {
            continue;
        }
        /* Walking means it has somewhere else to be. */
        if (u.destinationTilePosition != 0 && u.destinationTilePosition != u.tile) {
            walkingBuffer[count++] = i;
        }
    }
    shc_list list;
    list.count = count;
    list.item_type = (unsigned char)SHC_TYPE_INT;
    list.items = walkingBuffer;
    return list;
}

/* Which player a siege engine is shooting at, or -1. The engine belongs to one player and shoots
 * at another, and `improved-siegeengines` needs the second to know whose buildings are targets. */
int siegeTargetPlayerOf(int unitID)
{
    if (!validUnit(unitID)) {
        return -1;
    }
    const OpenSHC::Map::Units::Unit& u = OpenSHC::DAT_UnitsState.units[unitID];
    const int owner = (int)u.owner;
    if (owner < 0 || owner >= 9) {
        return -1;
    }
    /* The player this one is attacking is the game's own answer; without one, anyone not on the
     * owner's side will do, which is how the game picks its first target too. */
    const int attacked = OpenSHC::DAT_GameState.playerDataArray[owner].attackedPlayerID;
    if (attacked >= 0 && attacked < 9 && attacked != owner) {
        return attacked;
    }
    for (int p = 1; p < 9; ++p) {
        if (p != owner && OpenSHC::DAT_GameState.isSameTeam(p, owner) == 0
            && OpenSHC::DAT_GameState.playerDataArray[p].currentPopulation > 0) {
            return p;
        }
    }
    return -1;
}

/* Whether a unit on foot could walk from a building to a place. The game's own linkage search,
 * which is what makes the answer agree with where units actually go; a module's own flood fill
 * would disagree at exactly the interesting places - bridges, stairs and gates. */
bool pathGroundConnects(int buildingID, int x, int y)
{
    if (buildingID <= 0 || buildingID >= kBuildings || x < 0 || y < 0) {
        return false;
    }
    const OpenSHC::Map::Buildings::Building& b = OpenSHC::DAT_BuildingsState.buildings[buildingID];
    return OpenSHC::DAT_PathFindingState.findLinkageBasedPathThroughFreeTiles(
               (int)b.x, (int)b.y, x, y, 10000, 0)
        != 0;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bClearRallyFlag
        = shc::mod::bind("Map.Units.clearRallyFlag", &unitClearRallyFlag);
    static shc::mod::Binding bHorseIsStabled
        = shc::mod::bind("Map.Units.horseIsStabled", &unitHorseIsStabled);
    static shc::mod::Binding bWalkingSiegeEngines
        = shc::mod::bind("Map.Units.walkingSiegeEngines", &unitsWalkingSiegeEngines);
    static shc::mod::Binding bTargetPlayerOf
        = shc::mod::bind("AI.Sieges.targetPlayerOf", &siegeTargetPlayerOf);
    static shc::mod::Binding bGroundConnects
        = shc::mod::bind("Map.PathFinding.groundConnects", &pathGroundConnects);

} // namespace Mod
} // namespace OpenSHC
