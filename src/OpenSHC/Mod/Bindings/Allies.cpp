/*
 * Bindings/Allies.cpp - the allied-lord panel, and sending goods to an ally.
 *
 * `ally-deliveries` turns one gift into a standing order: the player sends a load of wheat to an
 * ally, presses the module's button, and it is sent again every month. So the module needs to
 * read what the panel is showing - which ally, which good, how much - and then to send goods
 * itself, each month, without the panel being open at all.
 *
 * The sending goes through the game's own command queue, not through `ProcessPlayerSendGoodsToAlly`
 * directly. That matters: in a network game every player's copy must run the same transfer on the
 * same tick, and a module that moved the goods locally would desynchronise the game as surely as
 * a cheat. Queued, a module's delivery is just another player's action.
 */

#include "shc/mod/bind.hpp"

#include "OpenSHC/Game/Resources/ResourceType.hpp"
#include "OpenSHC/Synchrony/GameCommandType.hpp"

#include "OpenSHC/Globals/DAT_AlliesCount.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_LastTeamMemberIndex.hpp"
#include "OpenSHC/Globals/DAT_RequestedGoodsByWhoArray.hpp"
#include "OpenSHC/Globals/DAT_SentOrRequestedGoodsAmount.hpp"
#include "OpenSHC/Globals/DAT_SomeTeamMemberPlayerIDArray.hpp"

namespace {

namespace RT = OpenSHC::Game::Resources;

/* Which player the open panel is about, or -1. The game keeps this as an index into the team
 * list rather than a player id, because the panel's six buttons are team slots; a module wants
 * the player, so the hop through the list is made here and not in every module. */
int panelSubjectPlayer()
{
    const int index = OpenSHC::DAT_LastTeamMemberIndex;
    if (index < 0 || index >= OpenSHC::DAT_AlliesCount) {
        return -1;
    }
    return OpenSHC::DAT_SomeTeamMemberPlayerIDArray[index];
}

/* The good chosen in the Send Goods dialog, or -1 when none is. The game stores it one below the
 * resource type - the dialog's first entry is wood, not gold - and undoing that here is the
 * difference between a module sending wheat and sending hops. */
int panelSelectedGood()
{
    const int stored = OpenSHC::DAT_RequestedGoodsByWhoArray[0];
    if (stored < 0) {
        return -1;
    }
    return stored + 1;
}

/* How much of it. Zero when the player has not set an amount, which is a refusal rather than a
 * quantity - a module must not read it as "send none" and record a standing order for nothing. */
int panelSelectedAmount()
{
    return OpenSHC::DAT_SentOrRequestedGoodsAmount;
}

/* Send goods from one player to another, as the Send Goods dialog does.
 *
 * Queued as a game command rather than carried out here: see this file's opening note. The answer
 * is whether the command was queued, not whether the goods arrived - the transfer happens when
 * the command runs, which is the tick on which every player's copy performs it. */
bool gameSendGoods(int fromPlayer, int toPlayer, int good, int amount)
{
    if (fromPlayer < 0 || fromPlayer >= 9 || toPlayer < 0 || toPlayer >= 9 || fromPlayer == toPlayer
        || good < 0 || good > RT::RT_IRONARMOR || amount <= 0) {
        return false;
    }
    /* Nothing to send is not a failure to report to the player every month; it is the ordinary
     * state of a granary that has run dry, so the delivery is simply not made. */
    if (OpenSHC::DAT_GameState.playerDataArray[fromPlayer].currentResources[good] <= 0) {
        return false;
    }

    /* Parameter 0 selects which of the five player-to-player actions this is; 2 is sending
     * goods, as SendPlayerToPlayerRequestOrResponse dispatches it. */
    OpenSHC::DAT_GameSynchronyState.DAT_GameCommandParam0 = 2;
    OpenSHC::DAT_GameSynchronyState.DAT_GameCommandParam1 = toPlayer;
    OpenSHC::DAT_GameSynchronyState.DAT_GameCommandParam2 = good;
    OpenSHC::DAT_GameSynchronyState.DAT_GameCommandParam3 = amount;
    OpenSHC::DAT_GameSynchronyState.DAT_GameCommandParam4 = fromPlayer;
    OpenSHC::DAT_GameSynchronyState.queueCommand(
        OpenSHC::Synchrony::GCT_SEND_PLAYER_TO_PLAYER_REQUEST);
    return true;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bSubjectPlayer
        = shc::mod::bind("UI.Panels.subjectPlayer", &panelSubjectPlayer);
    static shc::mod::Binding bSelectedGood
        = shc::mod::bind("UI.Panels.selectedGood", &panelSelectedGood);
    static shc::mod::Binding bSelectedAmount
        = shc::mod::bind("UI.Panels.selectedAmount", &panelSelectedAmount);
    static shc::mod::Binding bSendGoods = shc::mod::bind("Game.sendGoods", &gameSendGoods);

} // namespace Mod
} // namespace OpenSHC
