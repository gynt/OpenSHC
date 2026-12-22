/*
 * Bindings.cpp - the engine functions the modules call.
 *
 * `shc.api["Game.isScenario"]()` from a module arrives here: a small function over the engine's
 * own state, declared with shc::mod::bind so that its signature and the types the script side
 * marshals with are the same thing. This is the replacement for UCP3's core.exposeCode, where a
 * module named an address and a calling convention and hoped.
 *
 * What belongs here is what needs the engine: a value out of the game state, a table the game
 * reads, a question only the running game can answer. What does not is content and storage -
 * which files the active modules ship, what a module saved - because none of that needs a
 * running engine and all of it needs the host's file services; the runtime answers those itself
 * (framework/runtime/shc_content.cpp) and the engine never sees the call.
 *
 * framework/docs/wiring.md keeps the ledger of which of these exist and which the modules still
 * ask for.
 */

#include <string.h>

#include "shc/mod/bind.hpp"

#include "OpenSHC/Game/GameMode2.hpp"
#include "OpenSHC/Globals/DAT_BuildingDefinedData.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/SEC_SkirmishLobbySetupStructure.hpp"

namespace {

/* ------------------------------------------------------------------- Game */

/* A scenario is a mission the game shipped or a player made in the editor: a campaign mission, a
 * siege, an economics mission. Not a skirmish, not a multiplayer game, not the editor itself -
 * the distinction the modules care about is "does this map come with objectives and events", and
 * that is what gameMode_2 records. */
bool gameIsScenario()
{
    switch (OpenSHC::DAT_GameCore.gameMode_2) {
    case OpenSHC::Game::GM_CAMPAIGN_MISSION:
    case OpenSHC::Game::GM_CRUSADER_TUTORIAL:
    case OpenSHC::Game::GM_ECONOMIC_CAMPAIGN_SH1:
    case OpenSHC::Game::GM_SIEGE_THAT:
        return true;
    default:
        return false;
    }
}

bool gameIsSkirmish()
{
    return OpenSHC::DAT_GameCore.gameMode_2 == OpenSHC::Game::GM_SKIRMISH_AND_MULTIPLAYER;
}

/* -------------------------------------------------------------- Rendering */

/* Which rendering backends this build has. A module that offers the player a choice of backend
 * has to be able to ask, because offering one the machine cannot do is worse than not offering
 * it: the game starts into a black screen and the player has no way back.
 *
 * OpenSHC draws through DirectDraw and nothing else, so that is the one name that can be true,
 * and only when DirectDraw was actually detected at startup. */
bool renderingBackendAvailable(const char* name)
{
    if (name == 0) {
        return false;
    }
    /* The names come from the player's configuration, where "DirectX" is what the original
     * module's options called it, so the comparison is case-insensitive and takes the three
     * spellings of the one backend there is. */
    return (_stricmp(name, "directdraw") == 0 || _stricmp(name, "ddraw") == 0
               || _stricmp(name, "directx") == 0)
        && OpenSHC::DAT_GameCore.directDrawStatus != 0;
}

/* What it is drawing through now, which is what a module falls back to when the backend the
 * player asked for is not there. */
const char* renderingCurrentBackend()
{
    return OpenSHC::DAT_GameCore.directDrawStatus != 0 ? "directdraw" : "none";
}

/* ---------------------------------------------------------- the current map */

/* The map the current game was started from. A module uses it as a key - rules for this map,
 * a replay named after it - rather than to read the file.
 *
 * The synchrony state's copy, which is the one every kind of game writes: the lobby commits a
 * skirmish's map into it, CommandChangeMapSelection a multiplayer host's, and SetupSkirmishMode a
 * trail mission's, out of the mission's own mapNameAddress. Reading the lobby structure instead
 * answered a trail mission with the last map the lobby had seen, which is why this reads the one
 * place all three agree on. */
const char* gameMapName()
{
    return OpenSHC::DAT_GameSynchronyState.mapName;
}

/* -------------------------------------------------------------- Buildings */

/* How many workers a building type needs, which the game keeps in a table and reads when a
 * building is placed. The original module wrote into that table through an address; this names
 * it. A type outside the table is refused rather than written past the end. */
void buildingsSetWorkerCount(int buildingType, int count)
{
    const int kTypes
        = (int)(sizeof(OpenSHC::DAT_BuildingDefinedData.EmployeeCountPerBuildingType)
            / sizeof(OpenSHC::DAT_BuildingDefinedData.EmployeeCountPerBuildingType[0]));
    if (buildingType < 0 || buildingType >= kTypes || count < 0) {
        return;
    }
    // The table's entries are the game's four-byte union; the count is its int.
    OpenSHC::DAT_BuildingDefinedData.EmployeeCountPerBuildingType[buildingType].intValue = count;
}

int buildingsWorkerCount(int buildingType)
{
    const int kTypes
        = (int)(sizeof(OpenSHC::DAT_BuildingDefinedData.EmployeeCountPerBuildingType)
            / sizeof(OpenSHC::DAT_BuildingDefinedData.EmployeeCountPerBuildingType[0]));
    if (buildingType < 0 || buildingType >= kTypes) {
        return 0;
    }
    return OpenSHC::DAT_BuildingDefinedData.EmployeeCountPerBuildingType[buildingType].intValue;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    /* Declared as statics so that each registers itself before startup() walks the list, the
     * same way every point does. */
    static shc::mod::Binding bGameIsScenario = shc::mod::bind("Game.isScenario", &gameIsScenario);
    static shc::mod::Binding bGameIsSkirmish = shc::mod::bind("Game.isSkirmish", &gameIsSkirmish);
    static shc::mod::Binding bRenderingBackendAvailable
        = shc::mod::bind("Rendering.backendAvailable", &renderingBackendAvailable);
    static shc::mod::Binding bRenderingCurrentBackend
        = shc::mod::bind("Rendering.currentBackend", &renderingCurrentBackend);
    static shc::mod::Binding bGameMapName = shc::mod::bind("Game.mapName", &gameMapName);
    static shc::mod::Binding bBuildingsSetWorkerCount
        = shc::mod::bind("Buildings.setWorkerCount", &buildingsSetWorkerCount);
    static shc::mod::Binding bBuildingsWorkerCount
        = shc::mod::bind("Buildings.workerCount", &buildingsWorkerCount);

} // namespace Mod
} // namespace OpenSHC
