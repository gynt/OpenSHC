/*
 * Bindings/UnitCommands.cpp - telling a unit what to do.
 *
 * `improved-siegeengines` is the module these are for. The game's own target search looks in one
 * direction at a time and gives up, so a catapult sits beside a wall it could be breaking; the
 * module searches properly and hands the engine its answer. `build-over-workers` is the other:
 * a worker standing where the player wants to build is moved aside instead of blocking.
 *
 * Both are commands, and both go through the engine's own routines rather than writing the
 * unit's fields. Setting `destinationXPosition` by hand does not move a unit - the pathing state
 * has to be rebuilt, which is what `setDestinationForUnit` does and what the original module got
 * wrong until it started calling the routine by address.
 */

#include "shc/mod/bind.hpp"

#include "OpenSHC/Map/Entities/EntityType.hpp"
#include "OpenSHC/Map/Units/UnitInstructionType.hpp"
#include "OpenSHC/Map/Units/UnitType.hpp"

#include "OpenSHC/Globals/DAT_EntityDefinedData.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace {

namespace UTs = OpenSHC::Map::Units;
namespace ETs = OpenSHC::Map::Entities;

const int kUnits = 2500;
const int kTiles = 80400;

bool validUnit(int unitID)
{
    return unitID > 0 && unitID < kUnits;
}

/* Send a unit to a tile. Answers whether the game accepted the destination - it refuses when
 * there is no path, which a module must see rather than assume the unit is on its way. */
bool unitMoveTo(int unitID, int x, int y)
{
    if (!validUnit(unitID) || x < 0 || y < 0) {
        return false;
    }
    return OpenSHC::DAT_UnitsState.setDestinationForUnit(unitID, (unsigned int)x, (unsigned int)y, 0)
        != 0;
}

/* Stop a unit where it stands and leave it pointed at a target. The game clears a unit's path
 * progress rather than its destination, because a unit mid-step has to finish the step; the
 * game's own idle code then shoots whatever the unit is targeting, which is how
 * `improved-siegeengines` gets its search answered with one shot rather than a detour around the
 * firing code. A target of 0 just stops the unit. */
void unitStopAndGoIdle(int unitID, int targetID)
{
    if (!validUnit(unitID)) {
        return;
    }
    OpenSHC::DAT_UnitsState.makeUnitStopWalkingByClearingPathProgressState(unitID);
    if (validUnit(targetID)) {
        OpenSHC::DAT_UnitsState.units[unitID].shootTargetedUnit = (short)targetID;
        OpenSHC::DAT_UnitsState.units[unitID].targetingType = UTs::UIT_UNIT_ATTACK_UNIT;
    }
}

/* Point a siege engine at a unit. The module searched; this is where its answer goes. */
bool unitSetShootTarget(int unitID, int targetID)
{
    if (!validUnit(unitID) || !validUnit(targetID)) {
        return false;
    }
    OpenSHC::DAT_UnitsState.units[unitID].shootTargetedUnit = (short)targetID;
    OpenSHC::DAT_UnitsState.units[unitID].targetingType = UTs::UIT_UNIT_ATTACK_UNIT;
    return true;
}

/* How far a unit can shoot, in tiles. The range belongs to the projectile rather than the unit,
 * which is why this is a two-step lookup and why a module must ask rather than keep a table:
 * `rebalancer` and `custom-projectiles` both write `EntityTypeArrayForProjectileRange`, so a
 * module's own copy of the numbers would be the one thing in the game that was never rebalanced.
 *
 * The mapping is the one `acquireShootTarget` makes, so a module gets the range of the shot the
 * game would actually take. 0 for a unit that does not shoot.
 */
int unitShootRangeOf(int unitID)
{
    if (!validUnit(unitID)) {
        return 0;
    }
    int entityType;
    switch (OpenSHC::DAT_UnitsState.units[unitID].unitType) {
    case UTs::UT_E_XBOW:
        entityType = ETs::ET_CROSSBOWARROW;
        break;
    case UTs::UT_A_SLINGER:
        entityType = ETs::ET_SLINGER;
        break;
    case UTs::UT_A_FIRETHROWER:
        entityType = ETs::ET_FIRETHROWER;
        break;
    case UTs::UT_S_CATAPULT:
        entityType = ETs::ET_CATAPULT;
        break;
    case UTs::UT_S_TREBUCHET:
        entityType = ETs::ET_TREBUCHET;
        break;
    case UTs::UT_S_MANGONEL:
        entityType = ETs::ET_MANGONEL;
        break;
    case UTs::UT_S_BALLISTA:
        entityType = ETs::ET_BALLISTA;
        break;
    case UTs::UT_S_FBALLISTA:
        entityType = ETs::ET_FIREBALLISTA;
        break;
    case UTs::UT_E_ARCHER:
    case UTs::UT_A_ARCHER:
    case UTs::UT_A_HARCHER:
        entityType = ETs::ET_ARROW_AND_DEFAULT;
        break;
    default:
        return 0;
    }
    return (int)OpenSHC::DAT_EntityDefinedData.EntityTypeArrayForProjectileRange[entityType];
}

/* A worker of the player's own standing on a tile, or 0. `build-over-workers` asks before it
 * builds: an enemy on the tile is not something to move aside, and neither is a soldier. */
int unitsFriendlyWorkerAt(int x, int y)
{
    if (x < 0 || y < 0 || y >= 401) {
        return 0;
    }
    const int tile = OpenSHC::DAT_ViewportRenderState.translationMatrix[y].addXgetTile + x;
    if (tile < 0 || tile >= kTiles) {
        return 0;
    }
    const int unitID = (int)OpenSHC::DAT_TileMapState.UnitLayer[tile];
    if (!validUnit(unitID)) {
        return 0;
    }
    const OpenSHC::Map::Units::Unit& u = OpenSHC::DAT_UnitsState.units[unitID];
    if (OpenSHC::DAT_GameState.isSameTeam(
            (int)u.owner, OpenSHC::DAT_GameSynchronyState.currentPlayerSlotID)
        == 0) {
        return 0;
    }
    /* A worker is a unit with a workplace; a soldier has none, and moving a soldier aside is not
     * this module's business. */
    return u.workplaceBuildingID_1 != 0 ? unitID : 0;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bMoveTo = shc::mod::bind("Map.Units.moveTo", &unitMoveTo);
    static shc::mod::Binding bStopAndGoIdle
        = shc::mod::bind("Map.Units.stopAndGoIdle", &unitStopAndGoIdle);
    static shc::mod::Binding bSetShootTarget
        = shc::mod::bind("Map.Units.setShootTarget", &unitSetShootTarget);
    static shc::mod::Binding bShootRangeOf
        = shc::mod::bind("Map.Units.shootRangeOf", &unitShootRangeOf);
    static shc::mod::Binding bFriendlyWorkerAt
        = shc::mod::bind("Map.Units.friendlyWorkerAt", &unitsFriendlyWorkerAt);

} // namespace Mod
} // namespace OpenSHC
