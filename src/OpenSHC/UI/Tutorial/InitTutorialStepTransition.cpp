#include "../Tutorial.func.hpp"

#include "OpenSHC/Mod/Clock.hpp"

#include "OpenSHC/Globals/DAT_00df5540.hpp"
#include "OpenSHC/Globals/DAT_00df5544.hpp"
#include "OpenSHC/Globals/DWORD_00df5548.hpp"

namespace OpenSHC {
namespace UI {

    // FUNCTION: STRONGHOLDCRUSADER 0x004BC5F0
    void Tutorial::InitTutorialStepTransition(int transition)
    {
        DWORD_00df5548 = OpenSHC::Util::Timing::currentTimeMs();
        DAT_00df5540 = transition;
        DAT_00df5544 = 1;
        if (transition == 1) {
            DAT_00df5544 = 31;
        }
    }

}
}
