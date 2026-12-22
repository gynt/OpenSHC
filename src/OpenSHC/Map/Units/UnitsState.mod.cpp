#include "OpenSHC/Map/Units/UnitsState.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace Map {
namespace Units {
namespace mod {

    shc::mod::GatePoint<int (int /*unitID*/)> acquireShootTarget("Map.Units.acquireShootTarget");

    shc::mod::Event<void (int /*unitID*/)> arrived("Map.Units.arrived");

    shc::mod::Tunable<bool> crewLifecycle("Map.Units.crewLifecycle", false);

    shc::mod::Event<void (int /*unitID*/, int /*x*/, int /*y*/, bool /*mayClimb*/)> destinationSet("Map.Units.destinationSet");

    shc::mod::StepPoint<int (int /*unitID*/)> fireTargetFor("Map.Units.fireTargetFor");

    shc::mod::Tunable<::OpenSHC::mod::Stance> freshRecruitStance("Map.Units.freshRecruitStance", ::OpenSHC::mod::STANCE_NORMAL);

    shc::mod::Tunable<bool> hunterTargeting("Map.Units.hunterTargeting", false);

    shc::mod::StepPoint<bool (int /*unitID*/, int /*state*/)> mayShootWhileMoving("Map.Units.mayShootWhileMoving");

    shc::mod::Event<void (int /*unitID*/)> orderGiven("Map.Units.orderGiven");

    shc::mod::Event<void (int /*unitType*/, int /*x*/, int /*y*/, int /*surface*/)> projectileHit("Map.Units.projectileHit");

    shc::mod::Tunable<bool> reachableDelivery("Map.Units.reachableDelivery", false);

    shc::mod::Tunable<bool> shootingStatePicksTarget("Map.Units.shootingStatePicksTarget", false);

    shc::mod::Tunable<bool> siegeTargetStop("Map.Units.siegeTargetStop", false);

    shc::mod::StepPoint<int (int /*unitID*/, int /*x*/, int /*y*/)> tunnelTargetLost("Map.Units.tunnelTargetLost");

    shc::mod::Tunable<bool> tunnelersObeyStances("Map.Units.tunnelersObeyStances", false);

    shc::mod::GatePoint<uint (int /*filterMode*/)> unitInHitBox("Map.Units.unitInHitBox");

    shc::mod::StepPoint<bool (int /*unitType*/, int /*unitID*/, int /*playerID*/)> unitShouldRun("Map.Units.unitShouldRun");

    shc::mod::StepPoint<bool (int /*unitID*/)> workerHasNoRoute("Map.Units.workerHasNoRoute");

}
}
}
}
