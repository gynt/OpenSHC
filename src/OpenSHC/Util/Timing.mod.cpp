#include "OpenSHC/Util/Timing.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace Util {
namespace Timing {
namespace mod {

    shc::mod::StepPoint<unsigned int ()> now("Util.Timing.now");

}
}
}
}
