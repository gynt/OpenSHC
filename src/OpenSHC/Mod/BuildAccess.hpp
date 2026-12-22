/**
  What a module has opened up for a player to build.

  `scenario-events` grants a player the siege engines his scenario offered him. The game's
  availability array is the map's rather than a player's - one row per building, for everybody - so
  a per-player grant cannot be written into it and is kept here instead.

  Additive: this only ever turns a no into a yes. A module that wants to take something away says
  so through `UI.Build.buildingAvailable`, which is asked straight afterwards and where the game's
  own answer is in front of it.
*/

#pragma once

namespace OpenSHC {
namespace Mod {

    // A bounds check and a load, on the path that draws a build menu.
    bool modBuildAllowed(int playerID, int buildingType);

}
}
