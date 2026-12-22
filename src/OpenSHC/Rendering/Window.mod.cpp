#include "OpenSHC/Rendering/Window.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace Rendering {
namespace Window {
namespace mod {

    shc::mod::Tunable<const char*> continueOutOfFocus("Rendering.Window.continueOutOfFocus", "");

    shc::mod::Tunable<int> height("Rendering.Window.height", 0);

    shc::mod::Tunable<bool> minimizeOnLostFocus("Rendering.Window.minimizeOnLostFocus", false);

    shc::mod::Tunable<int> padding("Rendering.Window.padding", 0);

    shc::mod::Tunable<const char*> position("Rendering.Window.position", "");

    shc::mod::Tunable<const char*> type("Rendering.Window.type", "");

    shc::mod::Tunable<int> width("Rendering.Window.width", 0);

}
}
}
}
