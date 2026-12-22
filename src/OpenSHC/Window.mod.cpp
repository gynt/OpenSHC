#include "OpenSHC/Window.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace Window {
namespace mod {

    shc::mod::Event<void (unsigned /*message*/, unsigned /*wParam*/, long /*lParam*/)> message("Window.message");

}
}
}
