#include "../GameSynchronyState.func.hpp"

#include "OpenSHC/Chat.mod.hpp"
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
        Chat::mod::messageReceived.publish(
            (const char*) this->DAT_ChatMessageArray[this->DAT_ChatMessageArrayIndex], subjectPlayerID);
    }

}
}
