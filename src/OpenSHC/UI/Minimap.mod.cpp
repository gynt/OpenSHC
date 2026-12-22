#include "OpenSHC/UI/Minimap.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace UI {
namespace mod {

    shc::mod::Tunable<bool> showWholeMap("UI.Minimap.showWholeMap", false);

    shc::mod::Tunable<int> unitSize("UI.Minimap.unitSize", 0);

}
}
}
