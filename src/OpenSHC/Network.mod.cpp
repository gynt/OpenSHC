#include "OpenSHC/Network.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace Network {
namespace mod {

    shc::mod::Event<void ()> lobbyOpened("Network.lobbyOpened");

    shc::mod::Event<void (const char* /*channel*/, const ::OpenSHC::mod::Payload&, int /*from*/)> moduleMessage("Network.moduleMessage");

    shc::mod::StepPoint<const char* (void)> transport("Network.transport");

}
}
}
