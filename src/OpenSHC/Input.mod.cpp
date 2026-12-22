#include "OpenSHC/Input.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace Input {
namespace mod {

    shc::mod::Event<void (const char* /*action*/, const ::OpenSHC::mod::EventArgs&)> actionTriggered("Input.actionTriggered");

    shc::mod::Tunable<bool> clipCursor("Input.clipCursor", false);

    shc::mod::Tunable<bool> edgeScroll("Input.edgeScroll", false);

    shc::mod::Tunable<int> edgeScrollMargin("Input.edgeScrollMargin", 0);

    shc::mod::StepPoint<::OpenSHC::mod::MapPos (int /*screenX*/, int /*screenY*/)> mouseToMap("Input.mouseToMap");

}
}
}
