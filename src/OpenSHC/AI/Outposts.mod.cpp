#include "OpenSHC/AI/Outposts.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace AI {
namespace Outposts {
namespace mod {

    shc::mod::StepPoint<int (int /*outpostID*/)> defenderInterval("AI.Outposts.defenderInterval");

    shc::mod::StepPoint<int (int /*outpostID*/, int /*slot*/)> nextDefender("AI.Outposts.nextDefender");

    shc::mod::Event<void (int /*outpostID*/, int /*tribeID*/)> waveDeparted("AI.Outposts.waveDeparted");

    shc::mod::StepPoint<int (int /*outpostID*/, int /*waveNumber*/)> waveInterval("AI.Outposts.waveInterval");

    shc::mod::StepPoint<int (int /*outpostID*/, int /*waveNumber*/)> waveSize("AI.Outposts.waveSize");

}
}
}
}
