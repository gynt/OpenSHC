/*
 * Bindings/Players.cpp - the per-player numbers a scenario asks about.
 *
 * `scenario-events` is what these are for: a scenario rule is a condition over a player's state
 * ("when the Sultan's popularity falls below 40", "when anyone has lost 200 troops") and in UCP3
 * each of those was a scanned address plus an offset into the player array. Here they are fields
 * of `DAT_GameState.playerDataArray[playerID]`, which is the same array with its shape known.
 *
 * Every one of them answers 0 for a player id outside the nine slots, rather than reading past
 * the array: a rule naming a player who is not in this game is a rule that should not fire, not
 * one that should crash the game.
 */

#include "shc/mod/bind.hpp"

#include "OpenSHC/Globals/DAT_GameState.hpp"

namespace {

const int kPlayers = 9;

bool validPlayer(int playerID)
{
    return playerID >= 0 && playerID < kPlayers;
}

int playerPopulation(int playerID)
{
    return validPlayer(playerID) ? OpenSHC::DAT_GameState.playerDataArray[playerID].currentPopulation
                                 : 0;
}

int playerPopularity(int playerID)
{
    return validPlayer(playerID) ? OpenSHC::DAT_GameState.playerDataArray[playerID].popularity : 0;
}

int playerFearFactor(int playerID)
{
    return validPlayer(playerID) ? OpenSHC::DAT_GameState.playerDataArray[playerID].fearFactorLevel
                                 : 0;
}

/* The popularity the cathedrals and churches are worth, which is how the game measures religion
 * and what a rule about it means. */
int playerReligion(int playerID)
{
    return validPlayer(playerID)
        ? OpenSHC::DAT_GameState.playerDataArray[playerID].popularityReligionBasedDiv25
        : 0;
}

/* How much ale is reaching the people, as the game's own rate. */
int playerAleCoverage(int playerID)
{
    return validPlayer(playerID) ? OpenSHC::DAT_GameState.playerDataArray[playerID].aleRate : 0;
}

int playerTaxRate(int playerID)
{
    return validPlayer(playerID) ? OpenSHC::DAT_GameState.playerDataArray[playerID].taxesSetting : 0;
}

int playerRations(int playerID)
{
    return validPlayer(playerID) ? OpenSHC::DAT_GameState.playerDataArray[playerID].rationsSetting
                                 : 0;
}

int playerTroopsKilled(int playerID)
{
    return validPlayer(playerID) ? OpenSHC::DAT_GameState.playerDataArray[playerID].troopsKilled : 0;
}

int playerTroopsLost(int playerID)
{
    return validPlayer(playerID) ? OpenSHC::DAT_GameState.playerDataArray[playerID].troopsLost : 0;
}

/* This month's tax so far. The game accumulates it and settles at the month's turn, so a rule
 * reading it mid-month gets the part collected, which is what the original did too. */
int playerTaxIncome(int playerID)
{
    return validPlayer(playerID)
        ? OpenSHC::DAT_GameState.playerDataArray[playerID].taxIncomeMonthlyAccumulator
        : 0;
}

int playerMarketGold(int playerID)
{
    return validPlayer(playerID) ? OpenSHC::DAT_GameState.playerDataArray[playerID].marketGold : 0;
}

/* Which side a player is on. The game keeps the teams with the map rather than with the player,
 * which is why this is not a PlayerData field. */
int playerTeam(int playerID)
{
    return validPlayer(playerID) ? OpenSHC::DAT_GameState.mapAndTime.playerTeams[playerID] : -1;
}

void playerSetTeam(int playerID, int team)
{
    if (validPlayer(playerID)) {
        OpenSHC::DAT_GameState.mapAndTime.playerTeams[playerID] = team;
    }
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bPopulationOf
        = shc::mod::bind("Game.populationOf", &playerPopulation);
    static shc::mod::Binding bPopularityOf
        = shc::mod::bind("Game.popularityOf", &playerPopularity);
    static shc::mod::Binding bFearFactorOf
        = shc::mod::bind("Game.fearFactorOf", &playerFearFactor);
    static shc::mod::Binding bReligionOf = shc::mod::bind("Game.religionOf", &playerReligion);
    static shc::mod::Binding bAleCoverageOf
        = shc::mod::bind("Game.aleCoverageOf", &playerAleCoverage);
    static shc::mod::Binding bTaxRateOf = shc::mod::bind("Game.taxRateOf", &playerTaxRate);
    static shc::mod::Binding bRationsOf = shc::mod::bind("Game.rationsOf", &playerRations);
    static shc::mod::Binding bTroopsKilledBy
        = shc::mod::bind("Game.troopsKilledBy", &playerTroopsKilled);
    static shc::mod::Binding bTroopsLostBy = shc::mod::bind("Game.troopsLostBy", &playerTroopsLost);
    static shc::mod::Binding bTaxIncomeOf = shc::mod::bind("Game.taxIncomeOf", &playerTaxIncome);
    static shc::mod::Binding bMarketIncomeOf
        = shc::mod::bind("Game.marketIncomeOf", &playerMarketGold);
    static shc::mod::Binding bTeamOf = shc::mod::bind("Game.teamOf", &playerTeam);
    static shc::mod::Binding bSetTeam = shc::mod::bind("Game.setTeam", &playerSetTeam);

} // namespace Mod
} // namespace OpenSHC
