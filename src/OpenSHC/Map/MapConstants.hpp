/**
  path: 'OpenSHC/Map/MapConstants.hpp'

  The grid's dimensions derive from OPENSHC_MAP_SIZE in src/precomp/CompileMacros.h, see docs/wiki/map-size.md. Add
  constants there, as macros, rather than here: see the note above them.
*/

#pragma once

namespace OpenSHC {
namespace Map {
    typedef enum MapConstants {

        MC_MAP_NORTH = 0, // 0x00000000
        MC_MAP_EAST = 2, // 0x00000002
        MC_MAP_SOUTH = 4, // 0x00000004
        MC_MAP_WEST = 6, // 0x00000006
        MC_MAP_SECTOR_SIZE = OPENSHC_MAP_SECTOR_SIZE, // 10
        // MC_MAP_SIZE_*: the map sizes a game can be started with, not the size of the grid
        MC_MAP_SIZE_100 = 100, // 0x00000064
        MC_MAP_SIZE_160 = 160, // 0x000000A0
        MC_MAP_SIZE_200 = 200, // 0x000000C8
        MC_MAP_SIZE_300 = 300, // 0x0000012C
        // the grid: x and y run from 0 to MC_MAP_XY_LIMIT - 1
        MC_MAP_XY_LIMIT_INCLUSIVE = OPENSHC_MAP_SIZE - 1, // 399
        MC_MAP_XY_LIMIT_MIN_1 = OPENSHC_MAP_SIZE - 1, // 399
        MC_MAP_SIZE_400 = 400, // 0x00000190
        MC_MAP_XY_LIMIT = OPENSHC_MAP_SIZE, // 400
        MC_MAP_TILES_COUNT_MIN_1 = OPENSHC_MAP_TILES_COUNT - 1, // 80399
        MC_MAP_TILES_COUNT = OPENSHC_MAP_TILES_COUNT // 80400

    } MapConstants;

    static_assert_cpp98_obj(sizeof(MapConstants) == 4, MapConstants);
} // namespace Map
} // namespace OpenSHC
