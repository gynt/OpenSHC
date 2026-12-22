#include "../Commands.func.hpp"

#include "OpenSHC/Mod/ModCommand.hpp"
#include "OpenSHC/Synchrony/GameCommandParameterLocation.hpp"
#include "OpenSHC/Synchrony/GameCommandParameterReadWrite.hpp"
#include "OpenSHC/Synchrony/GameCommandScheduling.hpp"

#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"

namespace OpenSHC {
namespace Synchrony {

    /*
     * The framework's own command.
     *
     * Everything a module does that changes the game must happen on the same tick on every
     * machine, or the game desynchronises - and a module that moved a stockpile locally would
     * break a network game as surely as a cheat. The game's own commands cover what the game's
     * own buttons do; a module that invents an action - a standing delivery, a message to the
     * same module on another machine - has no command of its own, and that is what this is.
     *
     * It sits in command slot 8, which the game itself does not use: the original's table has a
     * do-nothing there. Taking a slot the game has left empty is what keeps this from needing a
     * larger command table, and so from moving every field after it.
     *
     * The payload is a kind and a fixed block of bytes. The kind says which module action it is;
     * the bytes are that action's own, and the framework is the only thing that reads them.
     */

    // FUNCTION: STRONGHOLDCRUSADER (none: the framework's own)
    void Commands::ModCommand()
    {
        DAT_GameSynchronyState.DAT_CommandSize
            = (int)(sizeof(int) + OpenSHC::Mod::MOD_COMMAND_PAYLOAD);

        if (DAT_GameSynchronyState.DAT_CommandActionPlan == OpenSHC::Synchrony::GCS_SCHEDULE_AND_SEND) {
            DAT_GameSynchronyState.serializeOrDeserializeCommandParameter(&OpenSHC::Mod::modCommandKind,
                sizeof(OpenSHC::Mod::modCommandKind), OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS,
                OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            DAT_GameSynchronyState.serializeOrDeserializeCommandParameter(OpenSHC::Mod::modCommandPayload,
                OpenSHC::Mod::MOD_COMMAND_PAYLOAD, OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS,
                OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            DAT_GameSynchronyState.DAT_CommandActionPlan = OpenSHC::Synchrony::GCS_EXECUTE;
            return;
        }
        if (DAT_GameSynchronyState.DAT_CommandActionPlan != OpenSHC::Synchrony::GCS_EXECUTE) {
            return;
        }

        int kind = 0;
        unsigned char payload[OpenSHC::Mod::MOD_COMMAND_PAYLOAD];
        DAT_GameSynchronyState.serializeOrDeserializeCommandParameter(&kind, sizeof(kind),
            OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        DAT_GameSynchronyState.serializeOrDeserializeCommandParameter(payload, OpenSHC::Mod::MOD_COMMAND_PAYLOAD,
            OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        OpenSHC::Mod::runModCommand(kind, DAT_GameSynchronyState.protocolInvokerPlayerID, payload);
    }

}
}
