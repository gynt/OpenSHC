#include "OpenSHC/Synchrony/GameSynchronyState.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace Synchrony {
namespace mod {

    shc::mod::Event<void (int /*tick*/, const ::OpenSHC::mod::Command&)> commandQueued("Synchrony.commandQueued");

    shc::mod::StepPoint<::OpenSHC::mod::CommandList (int /*tick*/)> commandsForTick("Synchrony.commandsForTick");

    shc::mod::GatePoint<int (int /*playerID*/)> lordCultureForPlayer("Synchrony.lordCultureForPlayer");

    shc::mod::Tunable<int> millisecondsPerSecond("Synchrony.millisecondsPerSecond", 0);

}
}
}
