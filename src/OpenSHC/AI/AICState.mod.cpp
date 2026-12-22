#include "OpenSHC/AI/AICState.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace AI {
namespace mod {

    shc::mod::HookPoint<bool (int /*playerID*/)> aiRequiresExtraOxtethers("AI.AICState.aiRequiresExtraOxtethers");

}
}
}
