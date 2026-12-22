#include "../GameSynchronyState.func.hpp"

#include "OpenSHC/Mod/Clock.hpp"

#include "OpenSHC/Game/GameMode.hpp"

#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"

namespace OpenSHC {
namespace Synchrony {

    using OpenSHC::Game::GameMode;

    // FUNCTION: STRONGHOLDCRUSADER 0x00490340
    void GameSynchronyState::throttledMultiplayerSyncUpdate()
    {
        if (DAT_GameSynchronyState.currentGameMode == OpenSHC::Game::GM_SOLITARY
            || DAT_GameSynchronyState.currentGameMode == OpenSHC::Game::GM_SKIRMISH_SINGLE_PLAYER) {
            return;
        }
        DWORD const now = OpenSHC::Util::Timing::currentTimeMs();
        if (now - this->lastCommandReceiveTime > 10) {
            this->lastCommandReceiveTime = now;
            this->sendPeriodicSyncMessages();
        }
    }

}
}
