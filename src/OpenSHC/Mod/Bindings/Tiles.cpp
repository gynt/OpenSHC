/*
 * Bindings/Tiles.cpp - what is standing on a tile.
 *
 * The engine keeps one array per kind of thing, indexed by tile: `BuildingLayer[tile]` is the
 * building there, `UnitLayer[tile]` the unit, `HeightLayer[tile]` the ground. `smarter-walls`,
 * `ai-ox-tethers` and `better-building-placement` each scanned for one of these arrays and did
 * their own bounds arithmetic over it; three modules, three copies, three chances to read the
 * wrong row. Asking is the whole point.
 */

#include "shc/mod/bind.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"
#include "OpenSHC/Map/Buildings/BuildingType.hpp"

namespace {

namespace BTs = OpenSHC::Map::Buildings;

/* The layers are this long whatever the map's size; a tile outside the map is still inside the
 * array, which is why a module must not do this arithmetic itself. */
const int kTiles = 80400;

bool validTile(int tile)
{
    return tile >= 0 && tile < kTiles;
}

/* The modules that work over an area think in x,y, and the ones that follow a unit think in
 * tiles. Both are answered, and this is the conversion between them - the same one Map.tileAt
 * makes, kept here so a tile-layer query can take either. */
int tileOfXY(int x, int y)
{
    if (x < 0 || y < 0 || y >= 401) {
        return -1;
    }
    return OpenSHC::DAT_ViewportRenderState.translationMatrix[y].addXgetTile + x;
}

/* The building standing on a tile, or 0 for none. */
int buildingsAt(int tile)
{
    return validTile(tile) ? (int)OpenSHC::DAT_TileMapState.BuildingLayer[tile] : 0;
}

/* The unit standing on a tile, or 0 for none. Only one is recorded, which is the game's own
 * limitation and not this binding's. */
int unitsAt(int tile)
{
    return validTile(tile) ? (int)OpenSHC::DAT_TileMapState.UnitLayer[tile] : 0;
}

int mapHeightAt(int x, int y)
{
    const int tile = tileOfXY(x, y);
    return validTile(tile) ? (int)OpenSHC::DAT_TileMapState.HeightLayer[tile] : 0;
}

/* Whose wall a tile is part of, or -1 where it is not a wall at all. The game keeps this apart
 * from the building layer because a wall is not one building. */
int wallOwnerAt(int tile)
{
    if (!validTile(tile)) {
        return -1;
    }
    const int owner = (int)OpenSHC::DAT_TileMapState.WallOwnerLayer[tile];
    return owner == 0 ? -1 : owner - 1;
}

bool mapHasWallAt(int x, int y)
{
    return wallOwnerAt(tileOfXY(x, y)) >= 0;
}

/* Whether the wall at x,y is damaged: a wall tile whose building has lost health. `smarter-walls`
 * refuses to route a new wall through a damaged one, because connecting to a wall that is about
 * to fall is how a castle ends up with a hole in it. */
bool mapWallDamaged(int x, int y)
{
    const int tile = tileOfXY(x, y);
    if (!validTile(tile)) {
        return false;
    }
    const int buildingID = (int)OpenSHC::DAT_TileMapState.BuildingLayer[tile];
    if (buildingID <= 0 || buildingID >= 2000) {
        return false;
    }
    const OpenSHC::Map::Buildings::Building& b = OpenSHC::DAT_BuildingsState.buildings[buildingID];
    return b.maxHealth > 0 && b.currentHealth < b.maxHealth;
}

/* Is this building a wall, as the game counts walls? `smarter-walls` needs the question for every
 * building it considers connecting to, and the set of types is the engine's to know. */
bool buildingIsWall(int buildingID)
{
    if (buildingID <= 0 || buildingID >= 2000) {
        return false;
    }
    const int type = (int)OpenSHC::DAT_BuildingsState.buildings[buildingID].buildingType;
    return type == BTs::BT_WALL;
}

/* What kind of fortification a building is: 0 none, 1 wall, 2 gatehouse, 3 tower. A module
 * branching on the kind wants one answer rather than a list of twenty type numbers, and the
 * destroyed tower types count as towers - a ruin is still where a tower was. */
int buildingFortificationKind(int buildingID)
{
    if (buildingID <= 0 || buildingID >= 2000) {
        return 0;
    }
    const int type = (int)OpenSHC::DAT_BuildingsState.buildings[buildingID].buildingType;
    if (type == BTs::BT_WALL) {
        return 1;
    }
    if (type == BTs::BT_GATEHOUSE || type == BTs::BT_GATEHOUSELARGE
        || type == BTs::BT_GATEHOUSESMALL) {
        return 2;
    }
    if ((type >= BTs::BT_TOWER1 && type <= BTs::BT_TOWER5_DESTROYED)
        || (type >= BTs::BT_TOWER1_DESTROYED && type <= BTs::BT_TOWER4_DESTROYED)
        || type == BTs::BT_TOWER) {
        return 3;
    }
    return 0;
}

/* The gatehouse on a tile, or 0. `smarter-walls` asks while tracing a wall, to know where it may
 * pass through. */
int gatehouseAt(int x, int y)
{
    const int buildingID = buildingsAt(tileOfXY(x, y));
    return buildingFortificationKind(buildingID) == 2 ? buildingID : 0;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bBuildingsAt = shc::mod::bind("Map.Buildings.at", &buildingsAt);
    static shc::mod::Binding bUnitsAt = shc::mod::bind("Map.Units.at", &unitsAt);
    static shc::mod::Binding bHeightAt = shc::mod::bind("Map.heightAt", &mapHeightAt);
    static shc::mod::Binding bWallDamageAt = shc::mod::bind("Map.Buildings.wallOwnerAt", &wallOwnerAt);
    static shc::mod::Binding bHasWall = shc::mod::bind("Map.Buildings.hasWall", &mapHasWallAt);
    static shc::mod::Binding bWallDamaged
        = shc::mod::bind("Map.Buildings.wallDamaged", &mapWallDamaged);
    static shc::mod::Binding bIsWall = shc::mod::bind("Map.Buildings.isWall", &buildingIsWall);
    static shc::mod::Binding bFortificationKind
        = shc::mod::bind("Map.Buildings.fortificationKind", &buildingFortificationKind);
    static shc::mod::Binding bGatehouseAt = shc::mod::bind("Map.Buildings.gatehouseAt", &gatehouseAt);

} // namespace Mod
} // namespace OpenSHC
