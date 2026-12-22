#include "OpenSHC/Rendering/ViewportRenderState.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace Rendering {
namespace mod {

    shc::mod::Tunable<const char*> api("Rendering.api", "");

    shc::mod::Tunable<const char*> debug("Rendering.debug", "");

    shc::mod::Tunable<bool> filterLinear("Rendering.filterLinear", false);

    shc::mod::Event<void (::OpenSHC::mod::Surface&)> mapLayer("Rendering.mapLayer");

    shc::mod::Tunable<const char*> pixelFormat("Rendering.pixelFormat", "");

    shc::mod::StepPoint<::OpenSHC::mod::Resample (::OpenSHC::mod::Rect /*source*/, ::OpenSHC::mod::Rect /*destination*/)> presentMap("Rendering.presentMap");

    shc::mod::Event<void (::OpenSHC::mod::Surface&)> screenLayer("Rendering.screenLayer");

    shc::mod::StepPoint<::OpenSHC::mod::Viewport (int x, int y, int width, int height)> setupViewport("Rendering.setupViewport");

    shc::mod::Tunable<bool> vsync("Rendering.vsync", false);

    shc::mod::Tunable<bool> waitWithGLFinish("Rendering.waitWithGLFinish", false);

}
}
}
