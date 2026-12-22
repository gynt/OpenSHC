#include "../Stopwatch.func.hpp"

#include "OpenSHC/Mod/Clock.hpp"

#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

namespace OpenSHC {
namespace Util {
    namespace Timing {

        using OpenSHC::WindowsHelper::Enums::BOOLEnum;

        // FUNCTION: STRONGHOLDCRUSADER 0x0046CEF0
        void Stopwatch::stop()
        {
            if (!this->running_0x4) {
                return;
            }
            this->stopTime_0xc = OpenSHC::Util::Timing::currentTimeMs();
            this->running_0x4 = FALSE;
            this->duration_0x0 = this->stopTime_0xc - this->startTime_0x8;
        }

    }
}
}
