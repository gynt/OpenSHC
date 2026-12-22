#include "../BuildingsState.func.hpp"

#include "OpenSHC/Map/Buildings/BuildingsState.mod.hpp"
#include "OpenSHC/Mod/Types.hpp"

#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingLogicalState.hpp"
#include "OpenSHC/Map/Buildings/BuildingType.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"

namespace OpenSHC {
namespace Map {
    namespace Buildings {

        // FUNCTION: STRONGHOLDCRUSADER 0x0041A7A0
        void BuildingsState::destroyBuilding(int buildingID)
        {
            // scenario-events watches this to pay for a pillaged building, and recorder logs
            // it. The cause is RC_DESTROYED here: the original reaches this function from
            // damage and from a lost lord alike, and the other causes have their own callers,
            // so a module that pays only for a destruction can tell the difference.
            mod::buildingRemoved.publish(
                buildingID, (int) this->buildings[buildingID].owner, ::OpenSHC::mod::RC_DESTROYED);

            this->buildings[buildingID].logicalState = BLS_REMOVE;
            if (DAT_TileMapState.showNoRubbleWhenDestroyingBuilding == 0) {
                this->buildings[buildingID].noRubble = 1;
            }
            if (this->buildings[buildingID].buildingType == BT_SIGNPOST) {
                this->destroySignpostData(buildingID);
            }
            if (this->isFearFactorBuilding(buildingID)) {
                DAT_BuildingsState.recomputeAllFearFactors();
            }
            if (this->isReligiousBuilding(buildingID) != FALSE) {
                DAT_GameState.recomputeReligionBonuses();
            }
            int const linkedUID = this->buildings[buildingID].uidWhenPlaced;
            if (linkedUID != 0) {
                for (int otherID = 1; otherID < this->maxBuildingsCount; ++otherID) {
                    if (this->buildings[otherID].logicalState != 0
                        && this->buildings[otherID].uidWhenPlaced == linkedUID) {
                        this->buildings[otherID].logicalState = BLS_REMOVE;
                        if (DAT_TileMapState.showNoRubbleWhenDestroyingBuilding == 0) {
                            this->buildings[otherID].noRubble = 1;
                        }
                    }
                }
            }
            DAT_TileMapState.showNoRubbleWhenDestroyingBuilding = 0;
        }

    }
}
}
