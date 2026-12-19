#include "../TroopValueState.func.hpp"

#include "OpenSHC/Map.func.hpp"
#include "OpenSHC/Map/MapConstants.hpp"

#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_TroopValueState.hpp"

namespace OpenSHC {
namespace Map {
    namespace Units {

        // FUNCTION: STRONGHOLDCRUSADER 0x0051D5D0
        void TroopValueState::decayTileMap1104Slice()
        {
            // five tiles a step, the inner five left to the compiler (a plain loop loses the match: 22%)
            for (int offset = 0; offset < 200; offset += 5) {
#if OPENSHC_MAP_TILES_COUNT % 200 != 0
                // the blocks of 200 tiles do not divide the layer; the last one stops at its end (the tile count is a
                // multiple of 5, as OPENSHC_MAP_SIZE is one of 10)
                if (DAT_TroopValueState.attackInfo.tilemapOffset + offset >= MC_MAP_TILES_COUNT) {
                    break;
                }
#endif
                for (int i = 0; i < 5; ++i) {
                    uchar const value
                        = DAT_TileMapState.SEC_TileMap1104[DAT_TroopValueState.attackInfo.tilemapOffset + offset + i];
                    if (0 < value) {
                        DAT_TileMapState.SEC_TileMap1104[DAT_TroopValueState.attackInfo.tilemapOffset + offset + i]
                            = value - 1;
                    }
                }
            }
            if (DAT_TroopValueState.attackInfo.tilemapOffset < MC_MAP_TILES_COUNT - 200) {
                DAT_TroopValueState.attackInfo.tilemapOffset += 200;
            } else {
                DAT_TroopValueState.attackInfo.tilemapOffset = 0;
            }
        }

    }
}
}
