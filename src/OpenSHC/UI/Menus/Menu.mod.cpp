#include "OpenSHC/UI/Menus/Menu.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace UI {
namespace Menus {
namespace mod {

    shc::mod::HookPoint<void (const char* /*menu*/, ::OpenSHC::mod::ItemList&)> buildMenu("UI.Menus.buildMenu");

    shc::mod::StepPoint<int (const char* /*item*/, int /*heldMs*/, int /*lastRepeatMs*/)> buttonHeld("UI.Menus.buttonHeld");

    shc::mod::StepPoint<const char* (int /*mission*/, int /*line*/)> missionBriefing("UI.Menus.missionBriefing");

    shc::mod::StepPoint<const char* ()> missionLockedText("UI.Menus.missionLockedText");

    shc::mod::StepPoint<const char* (int /*mission*/)> missionName("UI.Menus.missionName");

    shc::mod::StepPoint<const char* ()> trailBackground("UI.Menus.trailBackground");

    shc::mod::StepPoint<::OpenSHC::mod::Payload ()> trailButton("UI.Menus.trailButton");

    shc::mod::StepPoint<::OpenSHC::mod::Payload (const char* /*name*/)> trailScreenButton("UI.Menus.trailScreenButton");

    shc::mod::StepPoint<const char* ()> trailSummary("UI.Menus.trailSummary");

    shc::mod::StepPoint<const char* ()> trailTitle("UI.Menus.trailTitle");

}
}
}
}
