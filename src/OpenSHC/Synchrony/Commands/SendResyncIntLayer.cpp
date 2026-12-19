#include "../Commands.func.hpp"

#include "OpenSHC/Synchrony.func.hpp"
#include "OpenSHC/Synchrony/GameSynchronyState.func.hpp"
#include "OpenSHC/Synchrony/GameCommandParameterLocation.hpp"
#include "OpenSHC/Synchrony/GameCommandParameterReadWrite.hpp"
#include "OpenSHC/Synchrony/GameCommandScheduling.hpp"

#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"

namespace OpenSHC {
namespace Synchrony {

    // FUNCTION: STRONGHOLDCRUSADER 0x0048A7C0
    void Commands::SendResyncIntLayer()
    {
        DAT_GameSynchronyState.DAT_GameCommandArray[DAT_GameSynchronyState.DAT_CurrentGameCommandID].time = 0;
        // two parameters, the second being the chunk's number, and one chunk of the logic layer:
        // OPENSHC_MAP_HASH_CHUNK_BYTES / 4 tiles
        DAT_GameSynchronyState.DAT_CommandSize = OPENSHC_MAP_HASH_CHUNK_BYTES + 8;
        if (DAT_GameSynchronyState.DAT_CommandActionPlan == OpenSHC::Synchrony::GCS_SCHEDULE_AND_SEND) {
            DAT_GameSynchronyState.DAT_CommandActionPlan = OpenSHC::Synchrony::GCS_EXECUTE;
            DAT_GameSynchronyState.serializeOrDeserializeCommandParameter(&DAT_GameSynchronyState.DAT_GameCommandParam0,
                4, OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS,
                OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            DAT_GameSynchronyState.serializeOrDeserializeCommandParameter(&DAT_GameSynchronyState.DAT_GameCommandParam1,
                4, OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS,
                OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            DAT_GameSynchronyState.serializeOrDeserializeCommandParameter(
                &DAT_TileMapState
                    .LogicLayer[DAT_GameSynchronyState.DAT_GameCommandParam1 * (OPENSHC_MAP_HASH_CHUNK_BYTES / 4)],
                OPENSHC_MAP_HASH_CHUNK_BYTES, OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS,
                OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            return;
        }
        // only the clients take the host's copy of the layer
        if (DAT_GameSynchronyState.DAT_CommandActionPlan != OpenSHC::Synchrony::GCS_EXECUTE
            || DAT_GameSynchronyState.isHost) {
            return;
        }
        DAT_GameSynchronyState.serializeOrDeserializeCommandParameter(&DAT_GameSynchronyState.DAT_GameCommandParam0, 4,
            OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        DAT_GameSynchronyState.serializeOrDeserializeCommandParameter(&DAT_GameSynchronyState.DAT_GameCommandParam1, 4,
            OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        int const chunkStart = DAT_GameSynchronyState.DAT_GameCommandParam1 * (OPENSHC_MAP_HASH_CHUNK_BYTES / 4);
        OpenSHC::Synchrony::Commands::MemCopyFromParameter(
            (char*)&DAT_TileMapState.LogicLayer[chunkStart], OPENSHC_MAP_HASH_CHUNK_BYTES, chunkStart);
    }

}
}
