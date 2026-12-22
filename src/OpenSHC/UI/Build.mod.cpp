#include "OpenSHC/UI/Build.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace UI {
namespace mod {

    shc::mod::StepPoint<bool (int /*playerID*/, int /*buildingType*/)> buildingAvailable("UI.Build.buildingAvailable");

    shc::mod::StepPoint<bool (int /*playerID*/, int /*unitType*/)> unitRecruitable("UI.Build.unitRecruitable");

}
}
}
