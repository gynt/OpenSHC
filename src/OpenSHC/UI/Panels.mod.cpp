#include "OpenSHC/UI/Panels.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace UI {
namespace mod {

    shc::mod::HookPoint<void (const char* /*panel*/, ::OpenSHC::mod::ItemList&)> buildPanel("UI.Panels.buildPanel");

    shc::mod::HookPoint<void (int /*unitType*/, ::OpenSHC::mod::ItemList&)> buildUnitPanel("UI.Panels.buildUnitPanel");

    shc::mod::StepPoint<::OpenSHC::mod::Payload (int /*buildingID*/)> repairCost("UI.Panels.repairCost");

    shc::mod::StepPoint<::OpenSHC::mod::Payload (int /*buildingID*/)> stableCounts("UI.Panels.stableCounts");

}
}
}
