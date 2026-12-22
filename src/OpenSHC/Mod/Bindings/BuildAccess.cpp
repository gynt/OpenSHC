/*
 * Bindings/BuildAccess.cpp - what a module opens up for a player to build.
 *
 * `scenario-events` gives a player the siege engines his scenario offered him: a lord's engines
 * become available in the map's building availability rather than in the recruit list, which is
 * what the game does when it is told which lord was taken.
 *
 * The availability array is the map's, not a player's - one row per building for everybody - so a
 * module that wants one player to have a thing and another not cannot write into it. What it gets
 * instead is this list, which `UI.Build.buildingAvailable` consults when the game asks whether a
 * player can build something. The game's own answer is left alone except where a module has added
 * to it: opening a thing up is additive, which is what a scenario that grants an engine means.
 */

#include <string.h>

#include "shc/mod/bind.hpp"

#include "OpenSHC/Map/Buildings/BuildingType.hpp"

namespace {

namespace BT = OpenSHC::Map::Buildings;

const int kPlayers = 9;

/* The engines a scenario can grant, named as the module names them. */
struct NamedEngine {
    const char* name;
    int buildingType;
};

const NamedEngine kEngines[] = { { "catapult", BT::BT_CATAPULT },
    { "trebuchet", BT::BT_TREBUCHET }, { "siegetower", BT::BT_SIEGE_TOWER },
    { "battering_ram", BT::BT_BATTERING_RAM }, { "shield", BT::BT_SHIELD },
    { "fire_ballista", BT::BT_FIREBALLISTA }, { "tent", BT::BT_SIEGETENT },
    { "engineers_guild", BT::BT_ENGINEERSGUILD }, { "tunnelers_guild", BT::BT_TUNNELERSGUILD },
    { 0, 0 } };

/* One bit per building per player. 256 buildings is what the game's own availability row order
 * covers; a flat array rather than a list because the reader runs whenever a build menu is drawn
 * and a list would be a search. */
const int kBuildings = 256;
bool granted[kPlayers][kBuildings];

bool uiBuildAllowEngine(int playerID, const char* name)
{
    if (playerID < 0 || playerID >= kPlayers || name == 0) {
        return false;
    }
    for (int i = 0; kEngines[i].name != 0; ++i) {
        if (strcmp(kEngines[i].name, name) == 0) {
            const int type = kEngines[i].buildingType;
            if (type < 0 || type >= kBuildings) {
                return false;
            }
            granted[playerID][type] = true;
            return true;
        }
    }
    /* A name the game does not have an engine for. Refused rather than ignored: a scenario that
     * offers a "mangonell" should be told, not silently grant nothing. */
    return false;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    /* What the game's availability test consults, beside the point itself. A grant is additive,
     * so this only ever turns a no into a yes: a module that wants to take something away says so
     * through `UI.Build.buildingAvailable`, where the game's own answer is in front of it and the
     * module can see what it is refusing. */
    bool modBuildAllowed(int playerID, int buildingType)
    {
        if (playerID < 0 || playerID >= kPlayers || buildingType < 0 || buildingType >= kBuildings) {
            return false;
        }
        return granted[playerID][buildingType];
    }

    static shc::mod::Binding bAllowEngine
        = shc::mod::bind("UI.Build.allowEngine", &uiBuildAllowEngine);

} // namespace Mod
} // namespace OpenSHC
