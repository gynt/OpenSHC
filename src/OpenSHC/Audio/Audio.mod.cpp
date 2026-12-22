#include "OpenSHC/Audio/Audio.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace Audio {
namespace mod {

    shc::mod::Tunable<bool> positionalAudio("Audio.positionalAudio", false);

    shc::mod::Tunable<bool> startupSfxVolume("Audio.startupSfxVolume", false);

    shc::mod::Tunable<bool> videoFxVolume("Audio.videoFxVolume", false);

}
}
}
