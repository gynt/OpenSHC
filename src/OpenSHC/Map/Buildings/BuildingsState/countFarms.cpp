#include "../BuildingsState.func.hpp"

#include "OpenSHC/Map/Buildings/BuildingLogicalState.hpp"
#include "OpenSHC/Map/Buildings/BuildingType.hpp"

#include "OpenSHC/Map/Buildings/BuildingsState.mod.hpp"

namespace OpenSHC {
namespace Map {
    namespace Buildings {

        // FUNCTION: STRONGHOLDCRUSADER 0x0040AA10
        int BuildingsState::countFarms(int playerID, BOOLEnum excludeAIVPlaced)
        {
            int count = 0;
            for (int buildingID = 1; buildingID < this->maxBuildingsCount; ++buildingID) {
                if (this->buildings[buildingID].logicalState == BLS_NORMAL
                    && this->buildings[buildingID].owner == playerID
                    && (this->buildings[buildingID].buildingType == BT_WHEATFARM
                        || this->buildings[buildingID].buildingType == BT_APPLEFARM
                        || this->buildings[buildingID].buildingType == BT_DAIRYFARM
                        // The original counts three of the four farms, so an AI that has built
                        // hop farms may exceed its own farm limit. Off by default: this changes
                        // the simulation, and both sides of a multiplayer game must agree.
                        || (mod::countHopFarmsTowardsFarmLimit.get()
                            && this->buildings[buildingID].buildingType == BT_HOPFARM))
                    && (!excludeAIVPlaced || this->buildings[buildingID].isAIVPlaced == 0)) {
                    ++count;
                }
            }
            return count;
        }

    }
}
}
