#include "../EntityState.func.hpp"

#include "OpenSHC/Mod/Clock.hpp"

namespace OpenSHC {
namespace Map {
    namespace Entities {

        // FUNCTION: STRONGHOLDCRUSADER 0x00403980
        EntityState::EntityState()
        {
            this->classConstructionTime = OpenSHC::Util::Timing::currentTimeMs();
            this->clearEntityArrayAndSeagullArray();
            this->fireCount = 0;
        }

        // The original folds this empty body with every other empty function into Global::DoNothing (0x00469F10).
        // FUNCTION: STRONGHOLDCRUSADER 0x00469F10 FOLDED
        EntityState::~EntityState() {}

    }

}
}
