/*
 * Bindings/AI.cpp - the AI characters' numbers and the ox tethers.
 *
 * An AIC file is a list of named values for one of the game's lords, and `aicloader` existed to
 * load such a file at runtime: in UCP3 it found the `aics` table by signature and wrote into it
 * at computed offsets, with the offsets kept in the module as a table of field names to numbers.
 *
 * The table is `DAT_AICState.aics[aiType]`, 0x2A4 bytes of nothing but ints, which is why these
 * two functions take a field index rather than a name. The names stay where they belong - in the
 * module, next to the file format they came from - and the engine answers for any index inside
 * the specification and refuses the rest.
 */

#include "shc/mod/bind.hpp"

#include "OpenSHC/Globals/DAT_AICState.hpp"
#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"

namespace {

const int kAITypes = 20;

/* 0x2A4 bytes of ints. A field beyond this is another lord's data, so it is refused rather than
 * clamped: a module with a wrong offset should learn that here and not by corrupting Saladin. */
const int kAICFields = 0x2A4 / 4;

bool validAIC(int aiType, int field)
{
    return aiType >= 0 && aiType < kAITypes && field >= 0 && field < kAICFields;
}

int* aicSlot(int aiType, int field)
{
    return reinterpret_cast<int*>(&OpenSHC::DAT_AICState.aics[aiType]) + field;
}

int aicField(int aiType, int field)
{
    return validAIC(aiType, field) ? *aicSlot(aiType, field) : 0;
}

/* Answers whether it took, so that a module loading a file can report the line it could not
 * apply rather than silently loading half a character. */
bool setAICValue(int aiType, int field, int value)
{
    if (!validAIC(aiType, field)) {
        return false;
    }
    *aicSlot(aiType, field) = value;
    return true;
}

/* How many fields a character has, so a module can check its own table against the engine's
 * shape at load rather than at the first bad write. */
int aicFieldCount()
{
    return kAICFields;
}

/* Which lord a player slot is playing. */
int aiTypeForPlayer(int playerID)
{
    if (playerID < 0 || playerID >= 9) {
        return 0;
    }
    return (int)OpenSHC::DAT_GameState.playerDataArray[playerID].aiType;
}

/* How many AI lords are attacking a player: those with an attack wave in progress who are not on
 * that player's side. `map-weather` asks about the local player, to make the sky darken when the
 * castle is under pressure. */
int attackingLordCount(int playerID)
{
    if (playerID < 0 || playerID >= 9) {
        return 0;
    }
    int count = 0;
    for (int i = 1; i < 9; ++i) {
        if (i == playerID || OpenSHC::DAT_GameState.playerDataArray[i].aiType == 0) {
            continue;
        }
        if (OpenSHC::DAT_GameState.playerDataArray[i].currentAttackWave != 0
            && OpenSHC::DAT_GameState.isSameTeam(i, playerID) == 0) {
            ++count;
        }
    }
    return count;
}

/* ------------------------------------------------------------ ox tethers */

/* Choose the quarry a player's next ox tether is for. `ai-ox-tethers` exists because the game
 * keeps one target quarry per player and never revisits it: a lord whose target quarry is full
 * stops building tethers while another quarry sits idle. The module picks, and tells the game
 * here; a quarry of 0 means "no target", which is how the module clears a stale one.
 *
 * Answers the quarry that was set before, so a module can restore it. */
int selectQuarryToAddOxTetherFor(int playerID, int quarryID)
{
    if (playerID < 0 || playerID >= 9) {
        return 0;
    }
    const int previous = OpenSHC::DAT_GameState.playerDataArray[playerID].oxTetherTargetQuarryID;
    OpenSHC::DAT_GameState.playerDataArray[playerID].oxTetherTargetQuarryID = quarryID;
    return previous;
}

/* How many ox tethers a player has standing: the stockpiles an ox is tethered to. */
int countOxTethers(int playerID)
{
    if (playerID < 0 || playerID >= 9) {
        return 0;
    }
    int count = 0;
    for (int i = 1; i < 2000; ++i) {
        const OpenSHC::Map::Buildings::Building& b = OpenSHC::DAT_BuildingsState.buildings[i];
        if ((int)b.owner == playerID && b.oxTetherRelatedUnitUID != 0) {
            ++count;
        }
    }
    return count;
}

/* How many of a player's tethers serve one particular quarry. This is the number the module
 * balances on: it asks for each quarry and tethers the next ox to the one with fewest. */
int countLinkedOxTethers(int playerID, int quarryID)
{
    if (playerID < 0 || playerID >= 9 || quarryID <= 0 || quarryID >= 2000) {
        return 0;
    }
    int count = 0;
    for (int i = 1; i < 2000; ++i) {
        const OpenSHC::Map::Buildings::Building& b = OpenSHC::DAT_BuildingsState.buildings[i];
        if ((int)b.owner == playerID && b.oxTetherRelatedUnitUID != 0
            && (int)b.quarryStockpileID == quarryID) {
            ++count;
        }
    }
    return count;
}

/* Forget the tethers whose quarry is gone. Answers how many it cleared, which is what the module
 * logs - a lord that never clears any is a lord whose tethers are all fine. */
int clearInvalidLinkedOxTethers(int playerID)
{
    if (playerID < 0 || playerID >= 9) {
        return 0;
    }
    int cleared = 0;
    for (int i = 1; i < 2000; ++i) {
        OpenSHC::Map::Buildings::Building& b = OpenSHC::DAT_BuildingsState.buildings[i];
        if ((int)b.owner != playerID || b.oxTetherRelatedUnitUID == 0) {
            continue;
        }
        const int quarry = (int)b.quarryStockpileID;
        const bool stands = quarry > 0 && quarry < 2000
            && (int)OpenSHC::DAT_BuildingsState.buildings[quarry].owner == playerID;
        if (!stands) {
            b.oxTetherRelatedUnitUID = 0;
            ++cleared;
        }
    }
    return cleared;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bAicField = shc::mod::bind("AI.aicField", &aicField);
    static shc::mod::Binding bSetAICValue = shc::mod::bind("AI.setAICValue", &setAICValue);
    static shc::mod::Binding bAicFieldCount = shc::mod::bind("AI.aicFieldCount", &aicFieldCount);
    static shc::mod::Binding bAiTypeForPlayer
        = shc::mod::bind("AI.aiTypeForPlayer", &aiTypeForPlayer);
    static shc::mod::Binding bAiCharacterOf = shc::mod::bind("AI.characterOf", &aiTypeForPlayer);
    static shc::mod::Binding bAttackingLordCount
        = shc::mod::bind("AI.attackingLordCount", &attackingLordCount);
    static shc::mod::Binding bSelectQuarry
        = shc::mod::bind("AI.selectQuarryToAddOxTetherFor", &selectQuarryToAddOxTetherFor);
    static shc::mod::Binding bCountOxTethers = shc::mod::bind("AI.countOxTethers", &countOxTethers);
    static shc::mod::Binding bCountLinkedOxTethers
        = shc::mod::bind("AI.countLinkedOxTethers", &countLinkedOxTethers);
    static shc::mod::Binding bClearInvalidLinkedOxTethers
        = shc::mod::bind("AI.clearInvalidLinkedOxTethers", &clearInvalidLinkedOxTethers);

} // namespace Mod
} // namespace OpenSHC
