/*
 * Bindings/TileQueries.cpp - the questions a module asks about a tile before it builds on it.
 *
 * `smarter-walls` plans a wall route, and for each tile on it asks the two questions the player's
 * own cursor asks: may a wall go here, and are there already stairs. Both are the game's own
 * answers - a module's own rules would disagree with the cursor at exactly the tiles that matter,
 * and a route the game then refuses to build is worse than no route.
 *
 * `improved-tunnelers` keeps the player from building over a tunnel entrance for a while, which
 * is a restriction on an area rather than a question about a tile.
 *
 * `smarter-buildings` sends firemen, and must not send two to the same fire.
 */

#include "shc/mod/bind.hpp"

#include "OpenSHC/Map/LogicHelpers/Logic1.hpp"
#include "OpenSHC/Map/MappersEnum.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace {

namespace L = OpenSHC::Map::LogicHelpers;

const int kTiles = 80400;
const int kBuildings = 2000;
const int kUnits = 2500;

int tileOf(int x, int y)
{
    if (x < 0 || y < 0 || y >= 400) {
        return -1;
    }
    const int tile = OpenSHC::DAT_ViewportRenderState.translationMatrix[y].addXgetTile + x;
    return (tile >= 0 && tile < kTiles) ? tile : -1;
}

/* Whether a tile has stairs on it. */
bool buildingsHasStairs(int x, int y)
{
    const int tile = tileOf(x, y);
    return tile >= 0 && (OpenSHC::DAT_TileMapState.LogicLayer[tile] & L::L_STAIRS) != 0;
}

/* Whether a wall may be placed on a tile, and if not, why not. Zero means it may; a non-zero
 * answer is the reason, so a module can tell "someone has built here" from "the ground will not
 * take a wall" and route around the second without reporting the first as an error.
 *
 * The judgement itself is the game's: `validateWallPlacementAtTile` is the routine the player's
 * cursor uses, and it is asked here with the plain wall command rather than a crenel one, which
 * is what keeps it a question - a crenel command is the one that clears a unit off the tile.
 *
 * `isEnd` says whether this is one of the two tiles the player picked. An existing wall is in the
 * way in the middle of a route and a legitimate junction at its ends, which is the one place the
 * game's answer and a route planner's need differ. */
int buildingsWallPlaceable(int x, int y, bool isEnd)
{
    const int tile = tileOf(x, y);
    if (tile < 0) {
        return 1; /* off the map */
    }
    const int player = OpenSHC::DAT_GameSynchronyState.currentPlayerSlotID;
    const unsigned int logic = (unsigned int)OpenSHC::DAT_TileMapState.LogicLayer[tile];

    if (isEnd && (logic & L::L_WALL_OR_GATEHOUSE) != 0) {
        /* A route may start or end on a wall: that is how a player joins one to another. */
        return 0;
    }

    OpenSHC::DAT_TileMapState.validateWallPlacementAtTile(
        player, (unsigned int)x, (unsigned int)y, OpenSHC::Map::M_MAPPER_WALL);
    if (OpenSHC::DAT_TileMapState.illegalBuild == 0) {
        return 0;
    }

    /* Refused - say which kind of refusal, from the tile itself, in the order the game tests. */
    if ((logic & L::L_WALL_OR_GATEHOUSE) != 0) {
        return 2; /* a wall already */
    }
    if ((logic & L::L_BUILDING) != 0 || OpenSHC::DAT_TileMapState.BuildingLayer[tile] != 0) {
        return 3; /* a building */
    }
    if ((logic & (L::L_PLAIN1_AND_FARM | L::L_BORDER)) != 0) {
        return 4; /* farmland or the map's edge */
    }
    if ((logic & (L::L_SEA | L::L_ROCKY | L::L_RIVER | L::L_FORD | L::L_MARSH)) != 0) {
        return 5; /* ground that will not take a wall */
    }
    return 6; /* an enemy too close, which is the only test left */
}

/* Keep buildings off an area for a while. The game has no such restriction of its own, so this
 * is the framework's: a small list of circles with an expiry, checked when a building is placed.
 * `improved-tunnelers` uses it to stop a player paving over a tunnel entrance the moment the
 * tunnellers have dug it.
 *
 * Fixed capacity on purpose. A restriction that could not be recorded is reported as such, which
 * a module can act on; a growing list would make building placement allocate. */
struct Denial {
    int x;
    int y;
    int radius;
    int until;
};

Denial denials[32];

bool mapDenyBuildingArea(int x, int y, int radius, int ticks)
{
    if (x < 0 || y < 0 || radius <= 0 || ticks <= 0) {
        return false;
    }
    const int now = (int)OpenSHC::DAT_GameCore.mapTimeInTicks;
    for (int i = 0; i < 32; ++i) {
        if (denials[i].until <= now) {
            denials[i].x = x;
            denials[i].y = y;
            denials[i].radius = radius;
            denials[i].until = now + ticks;
            return true;
        }
    }
    return false;
}

/* A fire no one is already walking to. `smarter-buildings` sends firemen, and the problem it
 * solves is two firemen for one fire while another burns: the answer excludes every fire that is
 * another unit's destination, so each call hands out a different one.
 *
 * `within` is how far the asking unit will walk; a fire further than that is someone else's. */
int mapFindFireNotHeadedFor(int unitID, int within)
{
    if (unitID <= 0 || unitID >= kUnits || within <= 0) {
        return 0;
    }
    const OpenSHC::Map::Units::Unit& me = OpenSHC::DAT_UnitsState.units[unitID];
    const int myX = (int)me.x;
    const int myY = (int)me.y;

    int best = 0;
    int bestDistance = within + 1;
    for (int b = 1; b < kBuildings; ++b) {
        const OpenSHC::Map::Buildings::Building& building = OpenSHC::DAT_BuildingsState.buildings[b];
        if (building.fireDuration <= 0) {
            continue;
        }
        const int dx = (int)building.x - myX;
        const int dy = (int)building.y - myY;
        const int distance = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
        if (distance >= bestDistance) {
            continue;
        }
        /* Is anyone already on their way? A unit's destination tile is the honest test: it covers
         * the fireman who was sent last tick and has not arrived. */
        const int tile = tileOf((int)building.x, (int)building.y);
        bool taken = false;
        for (int u = 1; u < kUnits && !taken; ++u) {
            if (u == unitID) {
                continue;
            }
            const OpenSHC::Map::Units::Unit& other = OpenSHC::DAT_UnitsState.units[u];
            if ((int)other.owner == (int)me.owner && (int)other.destinationTilePosition == tile
                && OpenSHC::DAT_UnitsState.isUnitInDeathState(u) == 0) {
                taken = true;
            }
        }
        if (!taken) {
            best = b;
            bestDistance = distance;
        }
    }
    return best;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    /* Whether a building may be placed at a tile, for the engine's own placement check to ask of
     * the framework. Public rather than static: this is the other half of `denyBuildingArea`, and
     * without a caller the restriction would be a list nothing reads. */
    bool modBuildingAreaDenied(int x, int y)
    {
        const int now = (int)DAT_GameCore.mapTimeInTicks;
        for (int i = 0; i < 32; ++i) {
            if (denials[i].until <= now) {
                continue;
            }
            const int dx = denials[i].x - x;
            const int dy = denials[i].y - y;
            if ((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy) <= denials[i].radius) {
                return true;
            }
        }
        return false;
    }

    static shc::mod::Binding bHasStairs
        = shc::mod::bind("Map.Buildings.hasStairs", &buildingsHasStairs);
    static shc::mod::Binding bWallPlaceable
        = shc::mod::bind("Map.Buildings.wallPlaceable", &buildingsWallPlaceable);
    static shc::mod::Binding bDenyBuildingArea
        = shc::mod::bind("Map.denyBuildingArea", &mapDenyBuildingArea);
    static shc::mod::Binding bFindFireNotHeadedFor
        = shc::mod::bind("Map.findFireNotHeadedFor", &mapFindFireNotHeadedFor);

} // namespace Mod
} // namespace OpenSHC
