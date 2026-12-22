#include "OpenSHC/Script.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace Script {
namespace mod {

    shc::mod::Tunable<bool> logGC("Script.logGC", false);

    shc::mod::Tunable<bool> reportNativeExceptions("Script.reportNativeExceptions", false);

    shc::mod::Tunable<bool> trace("Script.trace", false);

}
}
}
