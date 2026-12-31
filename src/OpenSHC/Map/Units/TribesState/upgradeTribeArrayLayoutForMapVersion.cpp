#include "../TribesState.func.hpp"

#include "OpenSHC/OS.func.hpp"

namespace OpenSHC {
namespace Map {
    namespace Units {

        // Map versions below 169 store each tribe in 620 bytes: a 100-word unit bitmask, and the rest of the
        // record (364 bytes) at offset 256.
        // FUNCTION: STRONGHOLDCRUSADER 0x00523EF0
        void TribesState::upgradeTribeArrayLayoutForMapVersion(
            PackagedFileMagicNum receivedMapVersion, PackagedFileMagicNum packagerMapVersion)
        {
            if (receivedMapVersion != packagerMapVersion && receivedMapVersion < 169) {
                // such a map holds the original's tribes; the tribes a larger unit limit adds stay empty
                for (int tribeIndex = OPENSHC_MAX_TRIBES_ORIGINAL - 1; tribeIndex >= 0; --tribeIndex) {
                    char* const oldRecord = (char*)this->tribes + tribeIndex * 620;
                    Tribe* const tribe = &this->tribes[tribeIndex];
                    if ((void*)tribe != oldRecord) {
                        OpenSHC::OS::_memmove(tribe, oldRecord, 620);
                    }
#if OPENSHC_CONVERTS_FILES
                    // supportTribeUID can have two bytes in front of it (Tribe.hpp)
                    char oldTail[364];
                    memcpy(oldTail, oldRecord + 256, sizeof(oldTail));
                    memcpy(&tribe->field_0x1c8, oldTail, 44);
                    memcpy(&tribe->supportTribeUID, oldTail + 44, sizeof(oldTail) - 44);
#else
                    OpenSHC::OS::_memmove(&tribe->field_0x1c8, oldRecord + 256, 364);
#endif
                    for (int wordIndex = 100; wordIndex < countof(tribe->unitSelectionBitMasked); ++wordIndex) {
                        tribe->unitSelectionBitMasked[wordIndex] = 0;
                    }
                }
#if OPENSHC_CONVERTS_FILES
                memset(&this->tribes[OPENSHC_MAX_TRIBES_ORIGINAL], 0,
                    sizeof(this->tribes) - OPENSHC_MAX_TRIBES_ORIGINAL * sizeof(this->tribes[0]));
#endif
            }
        }

    }
}
}
