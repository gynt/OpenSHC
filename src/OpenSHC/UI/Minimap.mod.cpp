#include "OpenSHC/UI/Minimap.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace UI {
namespace mod {

    shc::mod::Tunable<int> brightness("UI.Minimap.brightness", 0);

    shc::mod::Tunable<int> heightBrightness("UI.Minimap.heightBrightness", 0);

    shc::mod::Tunable<int> hillShading("UI.Minimap.hillShading", 0);

    shc::mod::Tunable<bool> showWholeMap("UI.Minimap.showWholeMap", false);

    shc::mod::Tunable<bool> slopeShading("UI.Minimap.slopeShading", false);

    shc::mod::Tunable<int> speckles("UI.Minimap.speckles", 0);

    shc::mod::Tunable<bool> trueGroundColours("UI.Minimap.trueGroundColours", false);

    shc::mod::Tunable<int> unitSize("UI.Minimap.unitSize", 0);

}
}
}
