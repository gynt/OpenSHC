#include "OpenSHC/Map/Units/TribesState.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace Map {
namespace Units {
namespace mod {

    shc::mod::Event<void (int /*group*/, bool /*isRoute*/)> moveOrdered("Map.Units.TribesState.moveOrdered");

}
}
}
}
