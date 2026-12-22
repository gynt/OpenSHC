#include "OpenSHC/Map/PathFinding/PathFindingState.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace Map {
namespace PathFinding {
namespace mod {

    shc::mod::StepPoint<bool (int /*climbLength*/, int /*groundLength*/)> preferClimbingRoute("Map.PathFinding.preferClimbingRoute");

    shc::mod::StepPoint<bool (int /*unitID*/)> routeMayClimbAtGate("Map.PathFinding.routeMayClimbAtGate");

    shc::mod::StepPoint<bool (int /*unitID*/, int /*x*/, int /*y*/)> searchMayClimb("Map.PathFinding.searchMayClimb");

    shc::mod::StepPoint<bool (int /*x*/, int /*y*/, int /*unitID*/)> tileIsPassable("Map.PathFinding.tileIsPassable");

}
}
}
}
