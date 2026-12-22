#include "OpenSHC/UI/UI.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace UI {
namespace mod {

    shc::mod::Tunable<bool> buildingPreviewDuringCameraMovement("UI.buildingPreviewDuringCameraMovement", false);

    shc::mod::Tunable<bool> clearUniqueBuildingPreview("UI.clearUniqueBuildingPreview", false);

    shc::mod::Tunable<bool> cliffTextureDirection("UI.cliffTextureDirection", false);

    shc::mod::Tunable<bool> distinctDeadTreeSprites("UI.distinctDeadTreeSprites", false);

    shc::mod::Tunable<bool> ghostObjects("UI.ghostObjects", false);

    shc::mod::Tunable<int> ghostObjectsInterval("UI.ghostObjectsInterval", 0);

    shc::mod::Tunable<bool> lobbyLoad("UI.lobbyLoad", false);

    shc::mod::Tunable<bool> lobbyMapDescriptions("UI.lobbyMapDescriptions", false);

    shc::mod::Tunable<bool> towerDoorHeight("UI.towerDoorHeight", false);

}
}
}
