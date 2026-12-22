#include "OpenSHC/Chat.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace Chat {
namespace mod {

    shc::mod::Event<void (const char* /*text*/, int /*from*/)> messageReceived("Chat.messageReceived");

}
}
}
