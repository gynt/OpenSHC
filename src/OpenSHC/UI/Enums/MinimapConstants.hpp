/**
  THIS FILE IS AUTO GENERATED
  Communicate changes to the dev team (e.g. via a Pull Request).
  Changes get lost otherwise.

  path: 'OpenSHC/UI/Enums/MinimapConstants.hpp'
*/

#pragma once

namespace OpenSHC {
namespace UI {
    namespace Enums {
        typedef enum MinimapConstants {

            // a row of the minimap picture: a pixel of 2 bytes for each of the grid's OPENSHC_MAP_HALF screen columns
            MMC_BUFFER_ROW_BYTES = OPENSHC_MAP_SIZE // 400

        } MinimapConstants;

        static_assert_cpp98_obj(sizeof(MinimapConstants) == 4, MinimapConstants);
    } // namespace Enums
} // namespace UI
} // namespace OpenSHC
