#include "../GameSynchronyState.func.hpp"

#include "OpenSHC/Chat.mod.hpp"
#include "OpenSHC/Mod/Claims.hpp"
#include "OpenSHC/Mod/Clock.hpp"

#include "OpenSHC/IO/LowLevelMemory.func.hpp"
#include "OpenSHC/Text/TextManager.func.hpp"

#include "OpenSHC/Globals/DAT_LowLevelMemory.hpp"
#include "OpenSHC/Globals/DAT_TextManagerObject.hpp"

namespace OpenSHC {
namespace Synchrony {

    // FUNCTION: STRONGHOLDCRUSADER 0x0047F6A0
    void GameSynchronyState::addChatMessageToDisplayList(int subjectPlayerID, int objectPlayerID)
    {
        ++this->DAT_ChatMessageArrayIndex;
        if (20 <= this->DAT_ChatMessageArrayIndex) {
            this->DAT_ChatMessageArrayIndex = 0;
        }
        this->DAT_ChatEventArray[this->DAT_ChatMessageArrayIndex].subjectPlayer = subjectPlayerID;
        this->DAT_ChatEventArray[this->DAT_ChatMessageArrayIndex].time = OpenSHC::Util::Timing::currentTimeMs();
        this->DAT_ChatEventArray[this->DAT_ChatMessageArrayIndex].flag = 1;
        this->DAT_ChatEventArray[this->DAT_ChatMessageArrayIndex].objectPlayer = objectPlayerID;
        DAT_LowLevelMemory.copyData(sizeof(this->receivedChatMessage), this->receivedChatMessage,
            this->DAT_ChatMessageArray[this->DAT_ChatMessageArrayIndex]);
        if (!subjectPlayerID) {
            // "Host"
            DAT_LowLevelMemory.copyData(sizeof(this->receivedChatMessage),
                DAT_TextManagerObject.getTextStringInGroupAtOffset((DE::SHCDE::eTextSections)76, 7),
                this->DAT_ChatMessageSubjectPlayerNameArray[this->DAT_ChatMessageArrayIndex]);
        } else {
            DAT_LowLevelMemory.copyData(sizeof(this->receivedChatMessage), this->DAT_PlayerNames[subjectPlayerID],
                this->DAT_ChatMessageSubjectPlayerNameArray[this->DAT_ChatMessageArrayIndex]);
        }
        if (objectPlayerID) {
            DAT_LowLevelMemory.copyData(sizeof(this->receivedChatMessage), this->DAT_PlayerNames[objectPlayerID],
                this->DAT_ChatMessageObjectPlayerNameArray[this->DAT_ChatMessageArrayIndex]);
        }
        this->chatScrollOffset = 0;

        // chat and protocol both read this: it is where a received line becomes visible, and
        // the one place a module can see every line whatever carried it. The text is the
        // assembled message, so a module sees what the player sees.
        Mod::beginClaimable(Mod::CK_CHAT);
        Chat::mod::messageReceived.publish(
            (const char*) this->DAT_ChatMessageArray[this->DAT_ChatMessageArrayIndex], subjectPlayerID);
        // A handler that answered the line claims it, and the line is then not shown: that is how
        // a command typed into the chat - which is what chat's handlers are for - stops being a
        // line of chat and becomes a command. Taking it back off the list rather than not adding
        // it keeps the publish where it is, after the message is assembled, so a handler still
        // sees what the player would have seen.
        if (Mod::wasClaimed(Mod::CK_CHAT)) {
            this->DAT_ChatMessageArray[this->DAT_ChatMessageArrayIndex][0] = 0;
            this->DAT_ChatMessageArrayIndex
                = (this->DAT_ChatMessageArrayIndex + countof(this->DAT_ChatMessageArray) - 1)
                % countof(this->DAT_ChatMessageArray);
        }
    }

}
}
