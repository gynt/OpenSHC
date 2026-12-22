/*
 * Bindings/Outposts.cpp - the tribes an outpost sends out.
 *
 * `outpost-control` takes over how an outpost defends itself and when it attacks: it decides the
 * wave sizes and intervals through gate points, and then it has to act - split a wave into two
 * tribes, point one of them at something, make it aggressive. These are those actions.
 *
 * A tribe is the game's own unit of command: units belong to a tribe and a tribe is given an
 * instruction, which is why none of these take a list of units. Moving a unit between tribes is
 * two engine calls that must both happen, so it is one binding.
 */

#include <string.h>

#include "shc/mod/bind.hpp"

#include "OpenSHC/Map/Units/Behavior/UnitStanceEnum.hpp"
#include "OpenSHC/Map/Units/Instructions/UnitMatchSpeedEnum.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"

namespace {

namespace Stance = OpenSHC::Map::Units::Behavior;

const int kTribes = 1250;
const int kUnits = 2500;
const int kBuildings = 2000;

bool validTribe(int tribeID)
{
    return tribeID > 0 && tribeID < kTribes;
}

/* The row a tile is in, by the translation matrix the whole engine converts tiles with. */
int tileRowOf(int tile)
{
    if (tile < 0) {
        return -1;
    }
    for (int y = 0; y < 400; ++y) {
        if (tile >= OpenSHC::DAT_ViewportRenderState.translationMatrix[y].addXgetTile
            && tile < OpenSHC::DAT_ViewportRenderState.translationMatrix[y + 1].addXgetTile) {
            return y;
        }
    }
    return -1;
}

/* Whose outpost this is. An outpost is a building, so this is its owner - said as its own
 * function because a module reading `ownerOf` on an outpost should not have to know that. */
int outpostOwnerOf(int outpostID)
{
    if (outpostID <= 0 || outpostID >= kBuildings) {
        return -1;
    }
    return (int)OpenSHC::DAT_BuildingsState.buildings[outpostID].owner;
}

/* Which wave an outpost is on. The game counts a player's attack waves rather than an outpost's,
 * and an outpost belongs to a player, so this is that player's count: two outposts of the same
 * lord are on the same wave, which is how the game plays them. */
int outpostWaveNumberOf(int outpostID)
{
    const int owner = outpostOwnerOf(outpostID);
    if (owner < 0 || owner >= 9) {
        return 0;
    }
    return OpenSHC::DAT_GameState.playerDataArray[owner].currentAttackWave;
}

/* A new, empty tribe for a player, or 0 when the game has no room for one. */
int outpostCreateTribe(int playerID)
{
    if (playerID < 0 || playerID >= 9) {
        return 0;
    }
    return OpenSHC::DAT_TribesState.createTribeForPlayer(playerID);
}

/* Move a unit from one tribe to another. Both halves or neither: a unit removed from a tribe and
 * not added to one is a unit with no orders, which the game will not pick up again. */
bool outpostMoveToTribe(int unitID, int fromTribeID, int toTribeID)
{
    if (unitID <= 0 || unitID >= kUnits || !validTribe(fromTribeID) || !validTribe(toTribeID)) {
        return false;
    }
    if ((int)OpenSHC::DAT_UnitsState.units[unitID].tribeID != fromTribeID) {
        return false;
    }
    OpenSHC::DAT_TribesState.removeUnitFromTribe(unitID, fromTribeID);
    OpenSHC::DAT_TribesState.addUnitToTribe(unitID, toTribeID);
    return true;
}

/* How a tribe behaves when it meets something: stand ground, defend, or attack. The game's three
 * stances, named rather than numbered - a module saying "aggressive" cannot mean 3. */
bool outpostSetStance(int tribeID, const char* stance)
{
    if (!validTribe(tribeID) || stance == 0) {
        return false;
    }
    if (strcmp(stance, "aggressive") == 0) {
        OpenSHC::DAT_TribesState.tribes[tribeID].unitStance = Stance::USE_AGGRESSIVE;
    } else if (strcmp(stance, "defensive") == 0) {
        OpenSHC::DAT_TribesState.tribes[tribeID].unitStance = Stance::USE_DEFENSIVE;
    } else if (strcmp(stance, "stand") == 0 || strcmp(stance, "hold") == 0) {
        OpenSHC::DAT_TribesState.tribes[tribeID].unitStance = Stance::USE_STAND_GROUND;
    } else {
        return false;
    }
    return true;
}

/* Where a tribe should go in, as a tile, or -1 when the game can find nowhere. This is the
 * approach the AI's own attack uses - `aiCommandTribe12AggressiveApproach` asks the same
 * question of the path finder - so a module's wave arrives where a lord's wave would.
 *
 * `distance` is how far out from the castle to stop, in the game's own steps: the AI tries 200,
 * then 150, then 100, then 50, taking the first that is reachable. A tribe that will work siege
 * engines wants to stop further out than one that will take the walls, and that is the whole
 * difference between the jobs a module gives its tribes - so the module says how far, in those
 * steps, and does not have to know how the search works.
 */
int outpostApproachFor(int tribeID, int distance)
{
    if (!validTribe(tribeID)) {
        return -1;
    }
    const int owner = OpenSHC::DAT_TribesState.tribes[tribeID].owner;
    if (owner < 0 || owner >= 9) {
        return -1;
    }
    const int attacked = OpenSHC::DAT_GameState.playerDataArray[owner].attackedPlayerID;
    if (attacked < 0 || attacked >= 9) {
        return -1;
    }
    if (OpenSHC::DAT_PathFindingState.findSearchedTileInCastleDistance40To45(attacked, distance)
        == 0) {
        return -1;
    }
    return OpenSHC::DAT_PathFindingState.ALG_ResultTile;
}

/* Send a tribe to a tile. This is the game's own tribe instruction, which is what keeps the units
 * together: told one at a time they arrive in a line and are killed in a line. A tribe sent to
 * patrol walks the route instead of stopping at the end of it. */
bool outpostSendTribe(int tribeID, int tile, bool patrol)
{
    if (!validTribe(tribeID) || tile < 0) {
        return false;
    }
    const int y = tileRowOf(tile);
    if (y < 0) {
        return false;
    }
    const int x = tile - OpenSHC::DAT_ViewportRenderState.translationMatrix[y].addXgetTile;
    OpenSHC::DAT_TribesState.giveTribeMoveInstruction(tribeID, (unsigned int)x, (unsigned int)y,
        patrol ? 1 : 0, patrol ? 1 : 0, OpenSHC::Map::Units::Instructions::UMSE_0);
    return true;
}

/* The units in a tribe. Answered from the units' own tribe membership rather than a list on the
 * tribe, because that is where the game keeps the truth: a dead unit is gone from here the tick
 * it dies, and a tribe's own count can lag by a tick. */
int tribeUnitsBuffer[kUnits];

shc_list outpostTribeUnits(int tribeID)
{
    int count = 0;
    if (validTribe(tribeID)) {
        for (int i = 1; i < kUnits; ++i) {
            if ((int)OpenSHC::DAT_UnitsState.units[i].tribeID == tribeID
                && OpenSHC::DAT_UnitsState.isUnitInDeathState(i) == 0) {
                tribeUnitsBuffer[count++] = i;
            }
        }
    }
    shc_list list;
    list.count = count;
    list.item_type = (unsigned char)SHC_TYPE_INT;
    list.items = tribeUnitsBuffer;
    return list;
}

/* Whether a tribe is on its way somewhere - the question `Tribes.routeActive` asks. A tribe with
 * no units is not routed, whatever its instruction says. */
bool tribeRouteActive(int tribeID)
{
    if (!validTribe(tribeID)) {
        return false;
    }
    return OpenSHC::DAT_TribesState.tribes[tribeID].tribeState != 0
        && outpostTribeUnits(tribeID).count > 0;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bOwnerOf = shc::mod::bind("AI.Outposts.ownerOf", &outpostOwnerOf);
    static shc::mod::Binding bWaveNumberOf
        = shc::mod::bind("AI.Outposts.waveNumberOf", &outpostWaveNumberOf);
    static shc::mod::Binding bCreateTribe
        = shc::mod::bind("AI.Outposts.createTribe", &outpostCreateTribe);
    static shc::mod::Binding bMoveToTribe
        = shc::mod::bind("AI.Outposts.moveToTribe", &outpostMoveToTribe);
    static shc::mod::Binding bSetStance = shc::mod::bind("AI.Outposts.setStance", &outpostSetStance);
    static shc::mod::Binding bApproachFor
        = shc::mod::bind("AI.Outposts.approachFor", &outpostApproachFor);
    static shc::mod::Binding bSendTribe = shc::mod::bind("AI.Outposts.sendTribe", &outpostSendTribe);
    static shc::mod::Binding bTribeUnits
        = shc::mod::bind("AI.Outposts.tribeUnits", &outpostTribeUnits);
    static shc::mod::Binding bRouteActive = shc::mod::bind("Tribes.routeActive", &tribeRouteActive);

} // namespace Mod
} // namespace OpenSHC
