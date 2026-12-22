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

    // 1000, because that is the literal the original has: `mov eax, 1000` in five places in
    // determineGameTicksToPerform. A tunable stands in for a constant, so its initial value is
    // that constant - zero here meant a tick lasted no time at all, the game ran the eleven
    // ticks per render it caps at, and the speed keys changed a number nothing divided by.
    shc::mod::Tunable<int> millisecondsPerSecond("Synchrony.millisecondsPerSecond", 1000);

}
}
}
