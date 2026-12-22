#include "OpenSHC/AI/Sieges.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace AI {
namespace Sieges {
namespace mod {

    shc::mod::Tunable<bool> actualResourcePayment("AI.Sieges.actualResourcePayment", false);

    shc::mod::StepPoint<bool (int /*playerID*/, int /*engines*/)> beginHarassment("AI.Sieges.beginHarassment");

    shc::mod::Tunable<bool> largerForces("AI.Sieges.largerForces", false);

    shc::mod::Tunable<bool> releaseUnusedTentSpots("AI.Sieges.releaseUnusedTentSpots", false);

    shc::mod::Tunable<bool> safePlacement("AI.Sieges.safePlacement", false);

}
}
}
}
