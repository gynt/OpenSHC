/**
  The game's millisecond clock, as one function.

  The original reads the time by calling timeGetTime() wherever it needs it - 288 call sites
  across 178 files in this reimplementation. timeprovider exists to replace that clock so that
  another module can stretch, pause or replay time, and in UCP3 it has to find and rewrite each
  call it cares about: twelve byte signatures, each re-deriving a call target with
  `funcAddress - callAddress - 5`.

  A clock that can be replaced has to be reached through one place, so this is that place:

      OpenSHC::Util::Timing::currentTimeMs()

  It is `Util::Timing::mod::now` (a step point) over timeGetTime(). With no module subscribed it
  is a load, a not-taken branch and the call the original makes.

  Converting a call site is replacing `timeGetTime()` with `currentTimeMs()`. The sites that
  belong to the simulation are the ones that matter, and framework/modules/timeprovider has the
  list the mapping resolved; the many that only pace an animation can follow later or not at all.
  What must not happen is a module being told the clock is replaceable when only some of it is,
  so the module's note states which sites are converted.
*/

#pragma once

namespace OpenSHC {
namespace Util {
    namespace Timing {

        unsigned int currentTimeMs();

    }
}
}
