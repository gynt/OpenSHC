#include "OpenSHC/UI/MenuItems/InGameMenu.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace UI {
namespace MenuItems {
namespace mod {

    shc::mod::StepPoint<int (int /*group*/, int /*x*/, int /*y*/)> shiftClickRoute("UI.MenuItems.InGameMenu.shiftClickRoute");

}
}
}
}
