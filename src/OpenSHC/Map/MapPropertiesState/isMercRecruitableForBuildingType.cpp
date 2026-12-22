#include "../MapPropertiesState.func.hpp"

#include "OpenSHC/Game/GameMode2.hpp"

#include "OpenSHC/Mod/BuildAccess.hpp"
#include "OpenSHC/UI/Build.mod.hpp"

#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"

namespace OpenSHC {
namespace Map {

    using OpenSHC::Game::GameMode2;

    // FUNCTION: STRONGHOLDCRUSADER 0x004BB0B0
    int MapPropertiesState::isMercRecruitableForBuildingType(int buildingType)
    {
        if (DAT_GameCore.gameMode_2 == OpenSHC::Game::GM_EDITOR) {
            return 1;
        }
        int const playerID = DAT_GameSynchronyState.currentPlayerSlotID;
        // A thing a module granted this player: scenario-events gives a player the siege engines
        // his scenario offered him, and the array is the map's rather than a player's, so a grant
        // cannot be written into it. Additive - it only ever turns a no into a yes.
        int const available = this->buildingAvailabilityArray2[buildingType] != 0
                || ::OpenSHC::Mod::modBuildAllowed(playerID, buildingType)
            ? 1
            : 0;

        // The one place the game asks whether a thing can be built or recruited, so the one place
        // a module can answer differently: scenario-events opens a siege engine to a player whose
        // scenario gave him one, and smarter-walls asks the other way about. A step point, so a
        // module sees the game's own answer and changes it rather than replacing it.
        //
        // The player is the one whose menu is being drawn: the array is the map's, not a
        // player's, which is why a module that wants per-player availability has to be asked per
        // player rather than left to write into it.
        return ::OpenSHC::UI::mod::buildingAvailable.decide(available != 0, playerID, buildingType)
            ? 1
            : 0;
    }

}
}
