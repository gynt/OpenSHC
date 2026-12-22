/*
 * Bindings/Setup.cpp - starting a game, and saving one.
 *
 * `custom-skirmish-trails` defines its own trail of missions: which map each one is played on,
 * where each lord starts, which character he is, how much gold he begins with. All of that is
 * read by the game once, when a mission begins, out of the lobby structure - so these are writes
 * into that structure, made from the module's `Game.missionStarting` handler, and the game then
 * starts the mission from them exactly as it would from the lobby screen.
 *
 * `recorder` starts a skirmish itself, to replay a recording into the same game: the same map,
 * the same seed. `autosave` saves without the player asking, which is the game's own autosave -
 * and it must be the game's own, because a save is a point every machine in a network game has
 * to reach together.
 */

#include <stdio.h>
#include <string.h>

#include "shc/mod/bind.hpp"

#include "OpenSHC/Game/Resources/ResourceType.hpp"
#include "OpenSHC/Synchrony/GameCommandType.hpp"
#include "OpenSHC/UI/Actions.func.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_RenderingDefinedData.hpp"
#include "OpenSHC/Globals/DAT_UserTextHandlerState.hpp"
#include "OpenSHC/Globals/SEC_RNG.hpp"
#include "OpenSHC/Globals/SEC_SkirmishLobbySetupStructure.hpp"

namespace {

namespace RT = OpenSHC::Game::Resources;

const int kPlayers = 9;

bool validSlot(int slot)
{
    return slot >= 1 && slot < kPlayers;
}

/* Which map the next mission is played on. The game reads the name when the mission starts, so a
 * module sets it during `Game.missionStarting` and not before: set earlier it would be overwritten
 * by the lobby, and later the mission is already loading. */
bool gameSetMissionMap(const char* path)
{
    if (path == 0 || path[0] == 0) {
        return false;
    }
    if ((int)strlen(path) >= 80) {
        /* The lobby's own field is 80 bytes. A longer name is refused rather than cut, because a
         * cut name is a map that will not be found and an error the player cannot read. */
        return false;
    }
    strcpy(OpenSHC::SEC_SkirmishLobbySetupStructure.mapName, path);
    return true;
}

/* Where a lord starts, as one of the map's eight start positions. */
bool gameSetPlayerStartPosition(int slot, int position)
{
    if (!validSlot(slot) || position < 0 || position > 8) {
        return false;
    }
    (&OpenSHC::SEC_SkirmishLobbySetupStructure.slot1Position)[slot - 1] = (unsigned char)position;
    return true;
}

/* Which character a lord is. The game keeps this as two numbers - which AI, and which variation
 * of him - because a character such as the Sultan has several castles and several sets of
 * starting troops. A module names the character; the variation it leaves alone, which is what
 * `aivloader` then sets when it loads a castle for him. */
bool gameSetPlayerCharacter(int slot, int character)
{
    if (!validSlot(slot) || character < 0) {
        return false;
    }
    OpenSHC::SEC_SkirmishLobbySetupStructure.currentAIArray[slot] = character;
    return true;
}

/* How much gold a lord begins with. The game's own three amounts are a table indexed by the
 * difficulty the player chose; a module setting a number means that number, whatever the
 * difficulty, which is what a trail defining its own missions wants. */
int startingGold[kPlayers];
bool startingGoldSet[kPlayers];

bool gameSetStartingGold(int slot, int amount)
{
    if (!validSlot(slot) || amount < 0) {
        return false;
    }
    startingGold[slot] = amount;
    startingGoldSet[slot] = true;
    return true;
}

/* A good a lord begins with, over and above the map's own. `startResources` is the module this
 * is for: it gives every player a starting stock the map did not. */
int startingGoods[kPlayers][RT::RT_IRONARMOR + 1];

bool gameSetStartingGood(int slot, int good, int amount)
{
    if (!validSlot(slot) || good < 0 || good > RT::RT_IRONARMOR || amount < 0) {
        return false;
    }
    startingGoods[slot][good] = amount;
    return true;
}

/* A troop a lord begins with. Kept per slot and per unit type, and given when the mission starts.
 */
const int kUnitTypes = 80;
int startingTroops[kPlayers][kUnitTypes];

bool gameSetStartingTroop(int slot, int unitType, int count)
{
    if (!validSlot(slot) || unitType < 0 || unitType >= kUnitTypes || count < 0) {
        return false;
    }
    startingTroops[slot][unitType] = count;
    return true;
}

/* Start a skirmish on a named map with a named seed - which is how a recording is replayed into
 * the game it was recorded from. The seed first: the game draws from it as soon as the mission
 * loads, so setting it afterwards would be setting it too late. */
bool gameStartSkirmish(const char* mapName, int seed)
{
    if (!gameSetMissionMap(mapName)) {
        return false;
    }
    OpenSHC::SEC_RNG.seed = seed;
    OpenSHC::DAT_GameCore.isSkirmishTrail = 0;
    OpenSHC::UI::Actions::LaunchSkirmishGame(0);
    return true;
}

/* Save the game, as the game's own autosave does. Queued rather than written: a save is a point
 * every machine in a network game reaches together, and a module that wrote a file here would
 * write one that disagrees with everybody else's.
 *
 * The three parameters are the ones the game's own save carries: where the clock had got to, the
 * hash it checks a load against, and whether this is a save or a load. */
bool gameSaveGame(const char* name)
{
    if (name == 0 || name[0] == 0) {
        return false;
    }
    if (strchr(name, '/') != 0 || strchr(name, '\\') != 0 || strstr(name, "..") != 0) {
        return false; /* as deleteSave: a save goes in the save directory and nowhere else */
    }
    if (OpenSHC::DAT_GameSynchronyState.isSaveInProgress != 0) {
        return false; /* one already going: saying so is better than a second dialog */
    }
    OpenSHC::DAT_GameSynchronyState.DAT_GameCommandParam0
        = (int)OpenSHC::DAT_GameCore.mapTimeInTicks;
    OpenSHC::DAT_GameSynchronyState.DAT_GameCommandParam1
        = OpenSHC::DAT_GameSynchronyState.savedUnitsCRC32Hash;
    OpenSHC::DAT_GameSynchronyState.DAT_GameCommandParam2 = 1; /* saving, not loading */
    /* The name the save is written under. The game takes it from the text the player typed, so
     * that is where a module's name goes - the save then happens through the same path and is
     * indistinguishable from a manual one, which is what autosave wants. */
    /* Text slot 2 is the save name: the slot activateLoadOrSaveMapUI resets before the player
     * types into it. */
    strncpy(OpenSHC::DAT_UserTextHandlerState.textArray[2], name, 249);
    OpenSHC::DAT_UserTextHandlerState.textArray[2][249] = 0;
    OpenSHC::DAT_UserTextHandlerState.textContentLengthArray[2]
        = (int) strlen(OpenSHC::DAT_UserTextHandlerState.textArray[2]);
    OpenSHC::DAT_GameSynchronyState.queueCommand(OpenSHC::Synchrony::GCT_SAVE);
    return true;
}

/* Remove a save file. `autosave` keeps a fixed number of them and removes the oldest, which is
 * the whole reason it needs this; the engine does the removing because a module has no business
 * reaching into the save directory. */
bool gameDeleteSave(const char* name)
{
    if (name == 0 || name[0] == 0) {
        return false;
    }
    /* Only within the save directory, and only a save: a module asking to remove anything else
     * is a module with a bug, and following it would be the framework's. */
    if (strchr(name, '/') != 0 || strchr(name, '\\') != 0 || strstr(name, "..") != 0) {
        return false;
    }
    char path[260];
    strcpy(path, "Saves\\");
    if ((int)strlen(name) + 7 >= (int)sizeof(path)) {
        return false;
    }
    strcat(path, name);
    return remove(path) == 0;
}

/* End a mission for a player: won or lost. `scenario-events` ends a scenario when its own rule
 * says so rather than when the game's victory condition does. */
bool gameEndFor(int playerID, bool won)
{
    if (playerID < 0 || playerID >= kPlayers) {
        return false;
    }
    /* Losing the keep is how the game ends a mission, so that is what this does: everything that
     * follows a defeat - the music, the final screen, the score - is the game's own and happens
     * because of it, where a module setting a "lost" flag would get the end screen and none of
     * the rest. */
    if (!won) {
        /* `lordKilledByPlayerID` is the field the game itself tests everywhere it asks whether a
         * player is still in the game, so that is the one to set. Zero means alive, so the
         * module's defeat is attributed to the player himself - there is no other player to
         * name when a scenario rule is what ended it. */
        OpenSHC::DAT_GameState.playerDataArray[playerID].lordKilledByPlayerID = playerID;
        return true;
    }
    /* A win is every other player losing, which is also how the game reads it. */
    for (int p = 1; p < kPlayers; ++p) {
        if (p != playerID && OpenSHC::DAT_GameState.isSameTeam(p, playerID) == 0) {
            OpenSHC::DAT_GameState.playerDataArray[p].lordKilledByPlayerID = playerID;
        }
    }
    return true;
}

/* The Travelling Fair's popularity, for a number of months. `scenario-events` grants it when a
 * scenario rule says the fair has come to a player's town.
 *
 * The game's own fair bonus is not a number it stores but an answer it recomputes each month, from
 * whether the carnival's units are in the town: `updatePopularity` adds EVPE_FAIR while they are.
 * So this is a count of months during which the engine answers as though they were - which is why
 * it is a countdown read by that function rather than a write to the popularity itself. Writing
 * the popularity would be undone by the next month's recalculation, and the panel would never show
 * the player why he was popular.
 */
int fairMonths[kPlayers];

bool gameGrantFairPopularity(int playerID, int months)
{
    if (playerID < 0 || playerID >= kPlayers || months < 0) {
        return false;
    }
    fairMonths[playerID] = months;
    return true;
}

/* Hand a player's castle to another: every building he owns changes hands. `scenario-events`
 * does this when a lord surrenders rather than dies. */
bool gameTransferCastle(int fromPlayer, int toPlayer)
{
    if (fromPlayer < 0 || fromPlayer >= kPlayers || toPlayer < 0 || toPlayer >= kPlayers
        || fromPlayer == toPlayer) {
        return false;
    }
    /* Every building he owns, by its owner field - which is where the game keeps the answer and
     * what every count, panel and AI reads. */
    int moved = 0;
    for (int b = 1; b < 2000; ++b) {
        if ((int)OpenSHC::DAT_BuildingsState.buildings[b].owner == fromPlayer) {
            OpenSHC::DAT_BuildingsState.buildings[b].owner = (short)toPlayer;
            ++moved;
        }
    }
    return moved > 0;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    /* What the engine reads when a mission begins: the gold, goods and troops a module set. Each
     * answers "nothing set" unless a module set one, which is what leaves the map's own numbers
     * alone - a trail that defines one lord's gold must not reset the other seven to zero. */
    bool modStartingGoldFor(int slot, int* amount)
    {
        if (slot < 0 || slot >= kPlayers || !startingGoldSet[slot]) {
            return false;
        }
        *amount = startingGold[slot];
        return true;
    }

    int modStartingGoodFor(int slot, int good)
    {
        if (slot < 0 || slot >= kPlayers || good < 0 || good > RT::RT_IRONARMOR) {
            return 0;
        }
        return startingGoods[slot][good];
    }

    int modStartingTroopFor(int slot, int unitType)
    {
        if (slot < 0 || slot >= kPlayers || unitType < 0 || unitType >= kUnitTypes) {
            return 0;
        }
        return startingTroops[slot][unitType];
    }

    static shc::mod::Binding bSetMissionMap
        = shc::mod::bind("Game.setMissionMap", &gameSetMissionMap);
    static shc::mod::Binding bSetPlayerStartPosition
        = shc::mod::bind("Game.setPlayerStartPosition", &gameSetPlayerStartPosition);
    static shc::mod::Binding bSetPlayerCharacter
        = shc::mod::bind("Game.setPlayerCharacter", &gameSetPlayerCharacter);
    static shc::mod::Binding bSetStartingGold
        = shc::mod::bind("Game.setStartingGold", &gameSetStartingGold);
    static shc::mod::Binding bSetStartingGood
        = shc::mod::bind("Game.setStartingGood", &gameSetStartingGood);
    static shc::mod::Binding bSetStartingTroop
        = shc::mod::bind("Game.setStartingTroop", &gameSetStartingTroop);
    static shc::mod::Binding bStartSkirmish
        = shc::mod::bind("Game.startSkirmish", &gameStartSkirmish);
    /* Whether the fair's popularity is being granted to this player this month, and the month
     * passing. Read where the game works out the fair bonus, so a module's fair looks to the
     * player exactly like the game's own - the same number, in the same place on the panel, for
     * the same stated reason. */
    bool modFairPopularityActive(int playerID)
    {
        return playerID >= 0 && playerID < kPlayers && fairMonths[playerID] > 0;
    }

    void modFairMonthPassed()
    {
        for (int p = 0; p < kPlayers; ++p) {
            if (fairMonths[p] > 0) {
                --fairMonths[p];
            }
        }
    }

    static shc::mod::Binding bSaveGame = shc::mod::bind("Game.saveGame", &gameSaveGame);
    static shc::mod::Binding bDeleteSave = shc::mod::bind("Game.deleteSave", &gameDeleteSave);
    static shc::mod::Binding bEndFor = shc::mod::bind("Game.endFor", &gameEndFor);
    static shc::mod::Binding bGrantFairPopularity
        = shc::mod::bind("Game.grantFairPopularity", &gameGrantFairPopularity);
    static shc::mod::Binding bTransferCastle
        = shc::mod::bind("Game.transferCastle", &gameTransferCastle);

} // namespace Mod
} // namespace OpenSHC
