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

  Every one of those call sites is converted: `timeGetTime()` appears nowhere else in this tree,
  so the clock is replaceable wherever the game reads it and timeprovider's note needs no list of
  exceptions. Each converted function carries one more call than the original did, which is the
  price of the clock being one place instead of 281.
*/

#pragma once

namespace OpenSHC {
namespace Util {
    namespace Timing {

        unsigned int currentTimeMs();

    }
}
}
