/*
 * Bindings/MapQueries.cpp - the questions a module asks before it acts.
 *
 * Each of these is a routine the game already has and the modules reached by address:
 * `buildingIsAccessible` for whether a building can be reached at all, `findFreeTileNearby` for
 * somewhere to put a worker who is in the way, `resolveBuildingEntryAccessibility` for which
 * side of a building a unit may walk in from.
 *
 * Reusing the game's own answer is the point: `smarter-buildings` repairs a building only if the
 * game thinks it is reachable, and a module with its own reachability test would disagree with
 * the game about which buildings exist.
 */

#include "shc/mod/bind.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"
#include "OpenSHC/Map/Buildings/BuildingType.hpp"

namespace {

namespace BTs = OpenSHC::Map::Buildings;

const int kBuildings = 2000;
const int kUnits = 2500;
const int kTiles = 80400;

int tileOfXY(int x, int y)
{
    if (x < 0 || y < 0 || y >= 401) {
        return -1;
    }
    const int tile = OpenSHC::DAT_ViewportRenderState.translationMatrix[y].addXgetTile + x;
    return tile >= 0 && tile < kTiles ? tile : -1;
}

/* Somewhere near x,y that a unit can stand. The game's own search, which knows what a free tile
 * is; -1 when there is nowhere. The tile is answered rather than x,y because the caller moves a
 * unit with it, and a module asking twice for the two halves could get two different tiles. */
int mapFindFreeTileNear(int x, int y)
{
    const int tile = tileOfXY(x, y);
    if (tile < 0) {
        return -1;
    }
    const int unitID = (int)OpenSHC::DAT_TileMapState.UnitLayer[tile];
    if (unitID <= 0 || unitID >= kUnits) {
        return -1;
    }
    const unsigned int found
        = OpenSHC::DAT_UnitsState.findFreeTileNearby((unsigned int)unitID, (unsigned int)tile);
    return found == 0 ? -1 : (int)found;
}

/* Whether the game can reach a building. `amountUnk` is the game's own second argument, which
 * every caller passes as 1: one unit wanting in. */
bool buildingCheckAccessible(int buildingID)
{
    if (buildingID <= 0 || buildingID >= kBuildings) {
        return false;
    }
    return OpenSHC::DAT_BuildingsState.buildingIsAccessible(buildingID, 1) != 0;
}

/* Which tile a unit may walk into a building from, or -1. The game answers with its own entrance
 * search, from where the unit is now. */
int buildingWalkDoorAround(int buildingID, int unitID)
{
    if (buildingID <= 0 || buildingID >= kBuildings || unitID <= 0 || unitID >= kUnits) {
        return -1;
    }
    const OpenSHC::Map::Units::Unit& u = OpenSHC::DAT_UnitsState.units[unitID];
    const OpenSHC::Map::Buildings::BuildingEntranceSearchResult found
        = OpenSHC::DAT_BuildingsState.resolveBuildingEntryAccessibility(
            buildingID, 1, (int)u.x, (int)u.y);
    return (int)found;
}

/* Whether an enemy of the building's owner is standing within sight of it. `smarter-buildings`
 * will not send a mason to repair a wall an enemy is standing on, which is the difference between
 * repairing a castle and feeding the attackers masons. */
bool buildingEnemiesNear(int buildingID)
{
    if (buildingID <= 0 || buildingID >= kBuildings) {
        return false;
    }
    const OpenSHC::Map::Buildings::Building& b = OpenSHC::DAT_BuildingsState.buildings[buildingID];
    const int owner = (int)b.owner;
    const int range = 8;
    for (int i = 1; i < kUnits; ++i) {
        const OpenSHC::Map::Units::Unit& u = OpenSHC::DAT_UnitsState.units[i];
        if ((int)u.unitType == 0 || OpenSHC::DAT_GameState.isSameTeam((int)u.owner, owner) != 0) {
            continue;
        }
        const int dx = (int)u.x - (int)b.x;
        const int dy = (int)u.y - (int)b.y;
        if (dx >= -range && dx <= range && dy >= -range && dy <= range) {
            return true;
        }
    }
    return false;
}

/* The nearest wall to x,y within a range, or 0. `improved-tunnelers` asks when the wall its
 * tunnellers were digging towards has already fallen: the original kept digging at a hole. */
int buildingFindWallNear(int x, int y, int range)
{
    if (range < 0) {
        return 0;
    }
    int best = 0;
    int bestDistance = (range + 1) * (range + 1);
    for (int i = 1; i < kBuildings; ++i) {
        const OpenSHC::Map::Buildings::Building& b = OpenSHC::DAT_BuildingsState.buildings[i];
        if ((int)b.buildingType != BTs::BT_WALL) {
            continue;
        }
        const int dx = (int)b.x - x;
        const int dy = (int)b.y - y;
        const int distance = dx * dx + dy * dy;
        if (distance < bestDistance) {
            bestDistance = distance;
            best = i;
        }
    }
    return best;
}

/* How damaged the wall at a tile is, as hundredths; 0 where there is no wall or it is whole. */
int buildingWallDamageAt(int tile)
{
    if (tile < 0 || tile >= kTiles) {
        return 0;
    }
    const int buildingID = (int)OpenSHC::DAT_TileMapState.BuildingLayer[tile];
    if (buildingID <= 0 || buildingID >= kBuildings) {
        return 0;
    }
    const OpenSHC::Map::Buildings::Building& b = OpenSHC::DAT_BuildingsState.buildings[buildingID];
    if (b.maxHealth <= 0 || b.currentHealth >= b.maxHealth) {
        return 0;
    }
    return (((int)b.maxHealth - (int)b.currentHealth) * 100) / (int)b.maxHealth;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bFindFreeTileNear
        = shc::mod::bind("Map.findFreeTileNear", &mapFindFreeTileNear);
    static shc::mod::Binding bCheckAccessible
        = shc::mod::bind("Map.Buildings.checkAccessible", &buildingCheckAccessible);
    static shc::mod::Binding bWalkDoorAround
        = shc::mod::bind("Map.Buildings.walkDoorAround", &buildingWalkDoorAround);
    static shc::mod::Binding bEnemiesNear
        = shc::mod::bind("Map.Buildings.enemiesNear", &buildingEnemiesNear);
    static shc::mod::Binding bFindWallNear
        = shc::mod::bind("Map.Buildings.findWallNear", &buildingFindWallNear);
    static shc::mod::Binding bWallDamageAt
        = shc::mod::bind("Map.Buildings.wallDamageAt", &buildingWallDamageAt);

} // namespace Mod
} // namespace OpenSHC
