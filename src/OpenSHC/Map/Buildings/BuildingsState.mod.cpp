#include "OpenSHC/Map/Buildings/BuildingsState.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace Map {
namespace Buildings {
namespace mod {

    shc::mod::Tunable<bool> blacksmithStartsOnMaces("Map.Buildings.blacksmithStartsOnMaces", false);

    shc::mod::Event<void (int /*buildingID*/, int /*byPlayerID*/, ::OpenSHC::mod::RemovalCause)> buildingRemoved("Map.Buildings.buildingRemoved");

    shc::mod::Tunable<bool> countHopFarmsTowardsFarmLimit("Map.Buildings.countHopFarmsTowardsFarmLimit", false);

    shc::mod::Tunable<bool> dairyFarmScrub("Map.Buildings.dairyFarmScrub", false);

    shc::mod::Tunable<bool> farmGroundOverlay("Map.Buildings.farmGroundOverlay", false);

    shc::mod::Tunable<bool> farmsKeepCows("Map.Buildings.farmsKeepCows", false);

    shc::mod::Tunable<bool> gatehouseRangeFromCentre("Map.Buildings.gatehouseRangeFromCentre", false);

    shc::mod::StepPoint<bool (int /*gate*/, int /*x*/, int /*y*/)> gatehouseShouldClose("Map.Buildings.gatehouseShouldClose");

    shc::mod::StepPoint<bool (int /*playerID*/, int /*good*/)> goodProducible("Map.Buildings.goodProducible");

    shc::mod::StepPoint<bool (int /*good*/)> goodTradeable("Map.Buildings.goodTradeable");

    shc::mod::Tunable<int> horseBreedSlowdown("Map.Buildings.horseBreedSlowdown", 1);

    shc::mod::Tunable<int> horseBreedSlowestTicks("Map.Buildings.horseBreedSlowestTicks", 0);

    shc::mod::Tunable<int> horseBreedTicks("Map.Buildings.horseBreedTicks", 550);

    shc::mod::Tunable<int> hunterCarry("Map.Buildings.hunterCarry", 0);

    shc::mod::Tunable<int> hunterChance("Map.Buildings.hunterChance", 0);

    shc::mod::Tunable<int> hunterStored("Map.Buildings.hunterStored", 0);

    shc::mod::Tunable<bool> huntersUseTannery("Map.Buildings.huntersUseTannery", false);

    shc::mod::Tunable<bool> livingGatehouseOccupants("Map.Buildings.livingGatehouseOccupants", false);

    shc::mod::Event<void (int /*playerID*/)> marketTick("Map.Buildings.marketTick");

    shc::mod::StepPoint<::OpenSHC::mod::Tile (::OpenSHC::mod::Tile /*from*/, ::OpenSHC::mod::Tile /*to*/, ::OpenSHC::mod::Tile /*current*/)> nextWallTile("Map.Buildings.nextWallTile");

    shc::mod::Tunable<int> stableHorses("Map.Buildings.stableHorses", 4);

    shc::mod::Event<void (::OpenSHC::mod::Tile, int /*heightBefore*/)> stairsDamaged("Map.Buildings.stairsDamaged");

    shc::mod::StepPoint<int (::OpenSHC::mod::Tile)> stairsRebuildHeight("Map.Buildings.stairsRebuildHeight");

    shc::mod::StepPoint<int (int /*buildingID*/)> stallsInUse("Map.Buildings.stallsInUse");

    shc::mod::StepPoint<bool (int /*x*/, int /*y*/, const char* /*kind*/)> tileBlockedByUnit("Map.Buildings.tileBlockedByUnit");

    shc::mod::Event<void (int /*x*/, int /*y*/, int /*radius*/)> wallCollapsedByTunnel("Map.Buildings.wallCollapsedByTunnel");

    shc::mod::Event<void (::OpenSHC::mod::Tile /*from*/, ::OpenSHC::mod::Tile /*to*/)> wallPlacementBegan("Map.Buildings.wallPlacementBegan");

}
}
}
}
