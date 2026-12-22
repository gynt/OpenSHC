/**
  Areas a module has put out of bounds for a while.

  `Map.denyBuildingArea` records one; the game's own placement check asks this before it lets a
  building down. Declared here rather than in the binding file so that the engine's placement
  path does not have to know a binding exists.
*/

#pragma once

namespace OpenSHC {
namespace Mod {

    // Whether a module has denied building at a tile. False unless a module has denied an area
    // that has not yet expired, which is the usual case and costs a tick comparison.
    bool modBuildingAreaDenied(int x, int y);

}
}
