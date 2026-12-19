#include "../Global.func.hpp"

#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace OpenSHC {

// FUNCTION: STRONGHOLDCRUSADER 0x004B2A60
int Global::ViewportBasedTileNumber()
{
    // The four orientations' tables are OPENSHC_SCREEN_POINT_TABLE_SIZE entries apart; the original adds 8 here and
    // takes it off again in the index below, so both stay.
    int orientationOffset = 8;
    if (DAT_TileMapState.mapOrientation != 0) {
        if (DAT_TileMapState.mapOrientation == 6) {
            orientationOffset = OPENSHC_SCREEN_POINT_TABLE_START + OPENSHC_SCREEN_POINT_TABLE_SIZE;
        } else if (DAT_TileMapState.mapOrientation == 4) {
            orientationOffset = OPENSHC_SCREEN_POINT_TABLE_START + 2 * OPENSHC_SCREEN_POINT_TABLE_SIZE;
        } else if (DAT_TileMapState.mapOrientation == 2) {
            orientationOffset = OPENSHC_SCREEN_POINT_TABLE_START + 3 * OPENSHC_SCREEN_POINT_TABLE_SIZE;
        }
    }
    return DAT_ViewportRenderState.screenPointToTileNumber[DAT_ViewportRenderState.viewportState.viewportX / 32
        + (DAT_ViewportRenderState.viewportState.viewportY / 16 + DAT_ViewportRenderState.viewportState.screenCenterRowOffset / 2)
            * OPENSHC_SCREEN_POINT_ROW_PAIR
        + DAT_ViewportRenderState.viewportState.screenCenterColumnOffset + orientationOffset];
}

}
