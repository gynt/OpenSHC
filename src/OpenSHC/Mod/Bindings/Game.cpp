/*
 * Bindings/Game.cpp - the Game.* engine functions the modules call.
 *
 * Each is a small function over the game's own state, declared with shc::mod::bind so that its
 * signature and the types the script side marshals with are the same thing. See
 * src/OpenSHC/Mod/Bindings.cpp for what belongs in a binding and what belongs to the framework.
 */

#include <string.h>

#include "shc/mod/bind.hpp"

#include "OpenSHC/Game/GameMode.hpp"
#include "OpenSHC/Game/GameMode2.hpp"
#include "OpenSHC/Game/Resources/ResourceType.hpp"
#include "OpenSHC/Game/TrailType.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"

namespace {

/* Nine player slots, and a module may name any of them. Anything outside answers as the absent
 * player it is rather than reading past the array - a module computing a player id is the normal
 * case (a loop over opponents, a side of an invasion), and one off the end is a bug in the module
 * that should not be a crash in the game. */
const int kPlayers = 9;

bool validPlayer(int playerID)
{
    return playerID >= 0 && playerID < kPlayers;
}

/* ------------------------------------------------------------------- time */

/* The map's own clock, in ticks. This is the clock a module measures the *game* with: it stops
 * when the game is paused and runs at the game's speed, where the wall clock does neither, and
 * in a network game every player's copy agrees on it. */
int gameTick()
{
    return (int)OpenSHC::DAT_GameCore.mapTimeInTicks;
}

int gameYear()
{
    return OpenSHC::DAT_GameState.mapAndTime.year;
}

int gameMonth()
{
    return OpenSHC::DAT_GameState.mapAndTime.month;
}

/* The tick the next month begins on. A month is 200 ticks in this game and `monthTicks` counts
 * into it, so the remainder is what a module waiting for the month's turn needs. */
int gameTickOfNextMonth()
{
    const int kTicksPerMonth = 200;
    const int into = OpenSHC::DAT_GameState.mapAndTime.monthTicks;
    return gameTick() + (kTicksPerMonth - (into % kTicksPerMonth));
}

int gameSpeed()
{
    return OpenSHC::DAT_GameCore.gameSpeedLevel;
}

/* ---------------------------------------------------------------- players */

/* Whose game this is. In a multiplayer game each copy answers with its own slot, which is what
 * makes "my gold", "my buildings" mean the right thing on each machine. */
int gameLocalPlayer()
{
    return OpenSHC::DAT_GameSynchronyState.currentPlayerSlotID;
}

int gameGoldOf(int playerID)
{
    if (!validPlayer(playerID)) {
        return 0;
    }
    return OpenSHC::DAT_GameState.playerDataArray[playerID]
        .currentResources[OpenSHC::Game::Resources::RT_GOLD];
}

/* How much of one good a player has. The resource type is the game's own index, which is what
 * `shc.enums` hands a module. */
int gameStockOf(int playerID, int resourceType)
{
    if (!validPlayer(playerID) || resourceType < 0
        || resourceType > OpenSHC::Game::Resources::RT_IRONARMOR) {
        return 0;
    }
    return OpenSHC::DAT_GameState.playerDataArray[playerID].currentResources[resourceType];
}

bool gameSameTeam(int playerID1, int playerID2)
{
    if (!validPlayer(playerID1) || !validPlayer(playerID2)) {
        return false;
    }
    return OpenSHC::DAT_GameState.isSameTeam(playerID1, playerID2) != 0;
}

/* Which AI character a player is, or 0 for a human. The modules use it to look up the
 * character's own numbers - an AIC field, a castle layout, a portrait. */
int gameCharacterOf(int playerID)
{
    if (!validPlayer(playerID)) {
        return 0;
    }
    return OpenSHC::DAT_GameState.playerDataArray[playerID].aiType;
}

/* A player is in the game while their lord is. `lordID` is the unit, and the game clears it when
 * the lord dies, which is the same thing the original module tested. */
bool gameLordAlive(int playerID)
{
    if (!validPlayer(playerID)) {
        return false;
    }
    return OpenSHC::DAT_GameState.playerDataArray[playerID].lordID != 0;
}

/* Who killed this player's lord, as a player id, or -1 while the lord lives. The notes type this
 * `bool` for one module that only asks whether it was itself; the id is the more useful answer
 * and a module comparing it to its own player gets the same result. */
int gameLordKilledBy(int playerID)
{
    if (!validPlayer(playerID) || OpenSHC::DAT_GameState.playerDataArray[playerID].lordID != 0) {
        return -1;
    }
    return OpenSHC::DAT_GameState.playerDataArray[playerID].lordKilledByPlayerID;
}

/* ------------------------------------------------------------- which game */

bool gameIsSinglePlayer()
{
    return OpenSHC::DAT_GameSynchronyState.currentGameMode == OpenSHC::Game::GM_SOLITARY
        || OpenSHC::DAT_GameSynchronyState.currentGameMode == OpenSHC::Game::GM_SKIRMISH_SINGLE_PLAYER
        || OpenSHC::DAT_GameSynchronyState.currentGameMode == OpenSHC::Game::GM_SKIRMISH_END_OF_GAME_SINGLE_PLAYER;
}

/* An Extreme trail rather than a Crusader one, which changes what a trail module may offer. */
bool gameIsExtreme()
{
    return OpenSHC::DAT_GameCore.currentTrailType == OpenSHC::Game::TT_EXTREME;
}

/* Whether a game is running at all, as against sitting in a menu. A module that reacts to game
 * state has to be able to ask, because the menus run the same frame loop. */
bool gameInProgress()
{
    return OpenSHC::DAT_GameCore.mapTimeInTicks != 0;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bGameTick = shc::mod::bind("Game.tick", &gameTick);
    static shc::mod::Binding bGameYear = shc::mod::bind("Game.year", &gameYear);
    static shc::mod::Binding bGameMonth = shc::mod::bind("Game.month", &gameMonth);
    static shc::mod::Binding bGameTickOfNextMonth
        = shc::mod::bind("Game.tickOfNextMonth", &gameTickOfNextMonth);
    static shc::mod::Binding bGameSpeed = shc::mod::bind("Game.speed", &gameSpeed);
    static shc::mod::Binding bGameLocalPlayer
        = shc::mod::bind("Game.localPlayer", &gameLocalPlayer);
    static shc::mod::Binding bGameGoldOf = shc::mod::bind("Game.goldOf", &gameGoldOf);
    static shc::mod::Binding bGameStockOf = shc::mod::bind("Game.stockOf", &gameStockOf);
    static shc::mod::Binding bGameSameTeam = shc::mod::bind("Game.sameTeam", &gameSameTeam);
    static shc::mod::Binding bGameCharacterOf
        = shc::mod::bind("Game.characterOf", &gameCharacterOf);
    static shc::mod::Binding bGameLordAlive = shc::mod::bind("Game.lordAlive", &gameLordAlive);
    static shc::mod::Binding bGameLordKilledBy
        = shc::mod::bind("Game.lordKilledBy", &gameLordKilledBy);
    static shc::mod::Binding bGameIsSinglePlayer
        = shc::mod::bind("Game.isSinglePlayer", &gameIsSinglePlayer);
    static shc::mod::Binding bGameIsExtreme = shc::mod::bind("Game.isExtreme", &gameIsExtreme);
    static shc::mod::Binding bGameInProgress = shc::mod::bind("Game.inProgress", &gameInProgress);

} // namespace Mod
} // namespace OpenSHC
