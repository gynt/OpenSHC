#include "OpenSHC/Mod/ModCommand.hpp"

#include <string.h>

#include "OpenSHC/Game/Resources/ResourceType.hpp"
#include "OpenSHC/Mod/Command.hpp"
#include "OpenSHC/Network.mod.hpp"
#include "OpenSHC/Synchrony/GameCommandType.hpp"
#include "OpenSHC/UI/MenuItems/Allies.func.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"

namespace OpenSHC {
namespace Mod {

    int modCommandKind = MCK_NONE;
    unsigned char modCommandPayload[MOD_COMMAND_PAYLOAD] = { 0 };

    bool queueModCommand(int kind, const unsigned char* payload, int size)
    {
        if (kind == MCK_NONE || payload == 0 || size <= 0 || size > (int)MOD_COMMAND_PAYLOAD) {
            return false;
        }
        modCommandKind = kind;
        memset(modCommandPayload, 0, MOD_COMMAND_PAYLOAD);
        memcpy(modCommandPayload, payload, (size_t)size);
        /* Command slot 8, which the game leaves empty: see Synchrony/Commands/ModCommand.cpp. */
        DAT_GameSynchronyState.queueCommand((OpenSHC::Synchrony::GameCommandType)8);
        return true;
    }

    namespace {

        /* ally-deliveries: goods from one player to another, with a tax taken out.
         *
         * The tax is why this is not the game's own send-goods command: the sender pays one
         * amount and the ally receives a smaller one, and the game's command moves a single
         * number both ways. The difference is destroyed, which is what a tax is. */
        struct SendGoods {
            int from;
            int to;
            int good;
            int amount;    /* what leaves the sender */
            int arriving;  /* what reaches the ally */
        };

        void runSendGoods(const unsigned char* payload)
        {
            SendGoods sent;
            memcpy(&sent, payload, sizeof(sent));
            if (sent.from < 0 || sent.from >= 9 || sent.to < 0 || sent.to >= 9 || sent.amount <= 0
                || sent.arriving < 0 || sent.arriving > sent.amount) {
                return;
            }

            const int good = sent.good;
            if (good == OpenSHC::Game::Resources::RT_GOLD) {
                int amount = sent.amount;
                int arriving = sent.arriving;
                int& have = DAT_GameState.playerDataArray[sent.from].currentResources[good];
                if (have < amount) {
                    /* Short: send what there is, and keep the tax in proportion rather than
                     * taking all of it from a sender who could not afford the gift. */
                    arriving = have * arriving / amount;
                    amount = have;
                }
                have -= amount;
                DAT_GameState.playerDataArray[sent.to].currentResources[good] += arriving;
                DAT_GameSynchronyState.finalResults.finalGoodsSent[sent.from] += amount;
                DAT_GameSynchronyState.finalResults.finalGoodsRecieved[sent.to] += arriving;
                return;
            }

            /* Everything else moves through the game's own stock routines, so that the granary
             * and the stockpile are updated the way the game updates them - a module writing the
             * resource total alone would leave the buildings showing the old sacks. */
            DAT_BuildingsState.processResourceLoss(
                sent.from, (OpenSHC::Game::Resources::ResourceType)good, sent.amount, 0);
            if (sent.arriving > 0) {
                DAT_BuildingsState.processResourceGain(
                    sent.to, (OpenSHC::Game::Resources::ResourceType)good, sent.arriving);
            }
        }

        /* protocol: bytes for the same module on every machine. The channel is a name at the
         * front of the payload, NUL-terminated, and the module's own bytes follow it. */
        void runModuleMessage(int playerID, const unsigned char* payload)
        {
            if (!Network::mod::moduleMessage.active()) {
                return;
            }
            const char* const channel = (const char*)payload;
            int nameLength = 0;
            while (nameLength < (int)MOD_COMMAND_PAYLOAD && payload[nameLength] != 0) {
                ++nameLength;
            }
            if (nameLength >= (int)MOD_COMMAND_PAYLOAD) {
                return; /* no terminator: not a message this framework wrote */
            }
            const unsigned char* const bytes = payload + nameLength + 1;
            const int size = (int)MOD_COMMAND_PAYLOAD - (nameLength + 1);
            Network::mod::moduleMessage.publish(
                channel, ::OpenSHC::mod::Payload(bytes, size), playerID);
        }

    } // namespace

    void runModCommand(int kind, int playerID, const unsigned char* payload)
    {
        if (payload == 0) {
            return;
        }
        switch (kind) {
        case MCK_SEND_GOODS:
            runSendGoods(payload);
            break;
        case MCK_MODULE_MESSAGE:
            runModuleMessage(playerID, payload);
            break;
        default:
            /* A kind this build does not know: a newer framework's command reaching an older
             * one. Ignored rather than guessed at - the alternative is acting on bytes whose
             * meaning is not known. */
            break;
        }
    }

}
}
