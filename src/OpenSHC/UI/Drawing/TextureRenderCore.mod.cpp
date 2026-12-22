#include "OpenSHC/UI/Drawing/TextureRenderCore.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace UI {
namespace Drawing {
namespace mod {

    shc::mod::Event<void ()> gmSheetsLoaded("UI.Drawing.gmSheetsLoaded");

}
}
}
}
