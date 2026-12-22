/*
 * Bindings/Map.cpp - the Map.* engine functions: tiles, and what is on them.
 *
 * A tile in this game is one number, an index into the map, and x,y is how a module thinks. The
 * engine converts between them through the viewport's translation matrix - `translationMatrix[y]
 * .addXgetTile` is the tile of (0, y), so a tile is that plus x and x is the tile minus that.
 * Every engine function that works in tiles uses this, which is why the conversion is a binding
 * rather than arithmetic in each module: a module getting the stride wrong reads another row.
 */

#include "shc/mod/bind.hpp"

#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace {

/* The playable square, which depends on the map. Outside it is not "no tile" but another map's
 * memory, so every tile a module hands in is checked against it. */
int mapSize()
{
    return OpenSHC::DAT_TileMapState.mapSize;
}

bool mapIsOnMap(int x, int y)
{
    const int size = mapSize();
    return x >= 0 && y >= 0 && x < size && y < size;
}

/* The tile at x,y, or -1 off the map. */
int mapTileAt(int x, int y)
{
    if (!mapIsOnMap(x, y)) {
        return -1;
    }
    return OpenSHC::DAT_ViewportRenderState.translationMatrix[y].addXgetTile + x;
}

/* The row a tile is in. Found by walking the matrix rather than by dividing, because the rows are
 * not evenly spaced - the matrix is the engine's own answer and a division is a guess. */
int mapTileY(int tile)
{
    if (tile < 0) {
        return -1;
    }
    const int rows = 401;
    for (int y = 0; y < rows - 1; ++y) {
        const int rowStart = OpenSHC::DAT_ViewportRenderState.translationMatrix[y].addXgetTile;
        const int nextStart = OpenSHC::DAT_ViewportRenderState.translationMatrix[y + 1].addXgetTile;
        if (tile >= rowStart && tile < nextStart) {
            return y;
        }
    }
    return -1;
}

int mapTileX(int tile)
{
    const int y = mapTileY(tile);
    if (y < 0) {
        return -1;
    }
    return tile - OpenSHC::DAT_ViewportRenderState.translationMatrix[y].addXgetTile;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bMapSize = shc::mod::bind("Map.size", &mapSize);
    static shc::mod::Binding bMapIsOnMap = shc::mod::bind("Map.isOnMap", &mapIsOnMap);
    static shc::mod::Binding bMapTileAt = shc::mod::bind("Map.tileAt", &mapTileAt);
    static shc::mod::Binding bMapTileX = shc::mod::bind("Map.tileX", &mapTileX);
    static shc::mod::Binding bMapTileY = shc::mod::bind("Map.tileY", &mapTileY);

} // namespace Mod
} // namespace OpenSHC
