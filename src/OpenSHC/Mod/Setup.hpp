/**
  What a module set for the start of a game.

  `custom-skirmish-trails` defines its own missions - a lord's gold, where he starts, which
  character he is - and `startResources` gives every player a stock the map did not. The game
  reads all of it once, when the mission begins, so these are the readers for that moment.

  Each answers "nothing set" unless a module set one, which is what leaves the map's own numbers
  alone: a trail that defines one lord's gold must not reset the other seven to zero.
*/

#pragma once

namespace OpenSHC {
namespace Mod {

    // The gold a module set for this player, through `amount`. False - the usual answer - leaves
    // the map's own gold in place and costs a bounds check and a load.
    bool modStartingGoldFor(int slot, int* amount);

    // How much of a good to add to this player's start, or 0.
    int modStartingGoodFor(int slot, int good);

    // How many of a unit type to start this player with, or 0 to leave the game's own set.
    int modStartingTroopFor(int slot, int unitType);

    // Whether a module has granted this player the Travelling Fair's popularity this month, and
    // the month passing. Read where the game works out the fair bonus, so that a granted fair
    // looks to the player exactly like the game's own.
    bool modFairPopularityActive(int playerID);
    void modFairMonthPassed();

}
}
