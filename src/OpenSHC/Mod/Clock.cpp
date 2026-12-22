#include <windows.h>
#include <mmsystem.h>

#include "OpenSHC/Mod/Clock.hpp"

#include "OpenSHC/Util/Timing.mod.hpp"

// No STRONGHOLDCRUSADER marker: this is framework code, not a reimplemented function, so
// cmake/generate-openshc-sources.py puts it last in link order.

namespace OpenSHC {
namespace Util {
    namespace Timing {

        unsigned int currentTimeMs()
        {
            // timeGetTime() is the clock the original reads. A module may answer instead:
            // timeprovider does, so that a recorder can replay a game as fast as it likes and
            // a speed module can stretch time. Unsubscribed, this is a compare and a branch.
            return mod::now.decide(timeGetTime());
        }

    }
}
}
