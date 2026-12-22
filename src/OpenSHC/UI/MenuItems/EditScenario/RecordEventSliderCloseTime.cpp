#include "../EditScenario.func.hpp"

#include "OpenSHC/Mod/Clock.hpp"

#include "OpenSHC/Globals/DAT_UnknownTime_01.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuItems {

        // FUNCTION: STRONGHOLDCRUSADER 0x004B9610
        void EditScenario::RecordEventSliderCloseTime() { DAT_UnknownTime_01 = OpenSHC::Util::Timing::currentTimeMs(); }

    }
}
}
