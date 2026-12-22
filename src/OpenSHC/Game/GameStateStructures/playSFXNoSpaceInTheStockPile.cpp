#include "../GameStateStructures.func.hpp"

#include "OpenSHC/Mod/Clock.hpp"

#include "OpenSHC/Audio/SFX/SFXState.func.hpp"
#include "OpenSHC/string-literals.hpp"

#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_SFXState.hpp"

namespace OpenSHC {
namespace Game {

    // FUNCTION: STRONGHOLDCRUSADER 0x00459B50
    void GameStateStructures::playSFXNoSpaceInTheStockPile(int playerID)
    {
        if (playerID != DAT_GameSynchronyState.currentPlayerSlotID) {
            return;
        }
        DWORD const currentTime = OpenSHC::Util::Timing::currentTimeMs();
        if (this->playerDataArray[playerID].lastTimeSFXNoPlaceInStockpile == 0
            || currentTime - OpenSHC::Util::Timing::currentTimeMs() >= 10000) {
            // "No space in the stockpile"
            DAT_SFXState.playWAVSFX(s_space_warning5_wav_005a50b0);
            this->playerDataArray[playerID].lastTimeSFXNoPlaceInStockpile = currentTime;
        }
    }

}
}
