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

#include <string.h>

#include "shc/mod/bind.hpp"

#include "OpenSHC/Mod/ModCommand.hpp"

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

/* Send goods from one player to another, as the Send Goods dialog does, less a tax.
 *
 * `amount` leaves the sender and `arriving` reaches the ally; the difference is the module's
 * tax and is destroyed. That difference is why this is not the game's own send-goods command,
 * which moves one number both ways.
 *
 * Queued rather than carried out here: see this file's opening note. The answer is whether the
 * command was queued, not whether the goods arrived - the transfer happens when the command
 * runs, which is the tick on which every machine performs it.
 */
bool gameSendGoods(int fromPlayer, int toPlayer, int good, int amount, int arriving)
{
    if (fromPlayer < 0 || fromPlayer >= 9 || toPlayer < 0 || toPlayer >= 9 || fromPlayer == toPlayer
        || good < 0 || good > RT::RT_IRONARMOR || amount <= 0 || arriving < 0
        || arriving > amount) {
        return false;
    }
    /* Nothing to send is not a failure to report every month; it is the ordinary state of a
     * granary that has run dry, so the delivery is simply not made. */
    if (OpenSHC::DAT_GameState.playerDataArray[fromPlayer].currentResources[good] <= 0) {
        return false;
    }

    int payload[5];
    payload[0] = fromPlayer;
    payload[1] = toPlayer;
    payload[2] = good;
    payload[3] = amount;
    payload[4] = arriving;
    return OpenSHC::Mod::queueModCommand(
        OpenSHC::Mod::MCK_SEND_GOODS, (const unsigned char*)payload, (int)sizeof(payload));
}

/* Send bytes to the same module on every machine. The channel name goes in front, so that the
 * receiving side can hand the payload to the module that claimed that channel without the
 * framework knowing what any of them mean. */
bool networkSendModuleMessage(const char* channel, const char* payload)
{
    if (channel == 0 || channel[0] == 0 || payload == 0) {
        return false;
    }
    const int nameLength = (int)strlen(channel);
    const int payloadLength = (int)strlen(payload);
    if (nameLength + 1 + payloadLength > (int)OpenSHC::Mod::MOD_COMMAND_PAYLOAD) {
        /* Refused rather than truncated: half a message is worse than none, and the module can
         * split it into two of its own. */
        return false;
    }
    unsigned char bytes[OpenSHC::Mod::MOD_COMMAND_PAYLOAD];
    memset(bytes, 0, sizeof(bytes));
    memcpy(bytes, channel, (size_t)nameLength);
    memcpy(bytes + nameLength + 1, payload, (size_t)payloadLength);
    return OpenSHC::Mod::queueModCommand(
        OpenSHC::Mod::MCK_MODULE_MESSAGE, bytes, (int)OpenSHC::Mod::MOD_COMMAND_PAYLOAD);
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
    static shc::mod::Binding bSendModuleMessage
        = shc::mod::bind("Network.sendModuleMessage", &networkSendModuleMessage);

} // namespace Mod
} // namespace OpenSHC
