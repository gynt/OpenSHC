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

}
}
}
}
