/*
 * Bindings/Characters.cpp - what makes an AI lord the lord he is.
 *
 * `aiSwapper` replaces a character wholesale: his name, the lines he says, the film of his face,
 * the troops he starts a skirmish with. Each of those lives in a different table, and in UCP3
 * each was a separate signature and a separate pile of offset arithmetic. They are gathered here
 * because they are one idea - a character's presentation - even though the game scatters them.
 *
 * Where the strings are is taken from the places the game reads them, not from a module's table
 * of numbers:
 *
 *   the lobby's player list draws a lord's name from TEXT_XPLAY_WAITING_ROOM at
 *   `aiType * 9 + 0xE6`, and the alternative names just after it, at
 *   `aiType * 9 + 0xE7 + variation`;
 *
 *   playBikVideoFromPlayer draws a message's line from TEXT_HOT_KEYS at
 *   `aiType * 34 + message - 33`, beside the same message's video and speech.
 *
 * So a module says which character and which message, and the engine knows which string that is.
 * That is the whole difference: an offset in a module is a number that was right for one build.
 */

#include <string.h>

#include "shc/mod/bind.hpp"

#include "OpenSHC/DE/SHCDE/eTextSections.hpp"
#include "OpenSHC/Mod/TextOverrides.hpp"

#include "OpenSHC/Globals/DAT_MissionAestheticsDefinedData.hpp"
#include "OpenSHC/Globals/DAT_RenderingDefinedData.hpp"

namespace {

/* The characters the game has, as its own tables count them: AITA_RAT through AITA_ABBOT. */
const int kFirstCharacter = 1;
const int kLastCharacter = 16;

/* The starting-troop table is indexed from the first character too. */
const int kTroopSets = 20;
const int kIntensities = 3;
const int kTroopSlots = 20;

/* The message tables are 33 messages by 17 characters. */
const int kMessages = 33;
const int kMessageCharacters = 17;

bool validCharacter(int aiType)
{
    return aiType >= kFirstCharacter && aiType <= kLastCharacter;
}

/* ------------------------------------------------------------- his troops */

/* How many troops a lord starts a skirmish with. The game keeps one count per intensity, and a
 * character described in a module's file has one number: the same count goes to all three,
 * because a swapped character is a character and not a difficulty curve. A module that wants the
 * curve sets each intensity through setCharacterStartingTroopAt. */
bool setCharacterStartingTroop(int aiType, int unitSlot, int count)
{
    const int set = aiType - kFirstCharacter;
    if (set < 0 || set >= kTroopSets || unitSlot < 0 || unitSlot >= kTroopSlots || count < 0) {
        return false;
    }
    for (int intensity = 0; intensity < kIntensities; ++intensity) {
        OpenSHC::DAT_RenderingDefinedData.StartingTroops[set][intensity][unitSlot] = count;
    }
    return true;
}

bool setCharacterStartingTroopAt(int aiType, int intensity, int unitSlot, int count)
{
    const int set = aiType - kFirstCharacter;
    if (set < 0 || set >= kTroopSets || intensity < 0 || intensity >= kIntensities || unitSlot < 0
        || unitSlot >= kTroopSlots || count < 0) {
        return false;
    }
    OpenSHC::DAT_RenderingDefinedData.StartingTroops[set][intensity][unitSlot] = count;
    return true;
}

int characterStartingTroop(int aiType, int intensity, int unitSlot)
{
    const int set = aiType - kFirstCharacter;
    if (set < 0 || set >= kTroopSets || intensity < 0 || intensity >= kIntensities || unitSlot < 0
        || unitSlot >= kTroopSlots) {
        return 0;
    }
    return OpenSHC::DAT_RenderingDefinedData.StartingTroops[set][intensity][unitSlot];
}

/* ------------------------------------------------------- his face and voice */

/* The tables keep the pointer and read it long after this call, so the engine keeps the copy:
 * the module's string belongs to a Lua value the collector may take at any time. */
bool setCharacterSound(int aiType, int message, const char* path)
{
    if (aiType < 0 || aiType >= kMessageCharacters || message < 1 || message > kMessages
        || path == 0) {
        return false;
    }
    char* const copy = OpenSHC::Mod::internString(path);
    if (copy == 0) {
        return false;
    }
    OpenSHC::DAT_MissionAestheticsDefinedData.aiMessageSpeechSounds[message - 1][aiType] = copy;
    return true;
}

bool setCharacterVideoFor(int aiType, int message, const char* path)
{
    if (aiType < 0 || aiType >= kMessageCharacters || message < 1 || message > kMessages
        || path == 0) {
        return false;
    }
    char* const copy = OpenSHC::Mod::internString(path);
    if (copy == 0) {
        return false;
    }
    OpenSHC::DAT_MissionAestheticsDefinedData.aiMessageVideos[message - 1][aiType] = copy;
    return true;
}

/* A character given one video uses it for every message. A swapped character usually has one
 * face to show, not thirty-three; a module with thirty-three sets them one at a time. */
bool setCharacterVideo(int aiType, const char* path)
{
    if (aiType < 0 || aiType >= kMessageCharacters || path == 0) {
        return false;
    }
    char* const copy = OpenSHC::Mod::internString(path);
    if (copy == 0) {
        return false;
    }
    for (int message = 0; message < kMessages; ++message) {
        OpenSHC::DAT_MissionAestheticsDefinedData.aiMessageVideos[message][aiType] = copy;
    }
    return true;
}

/* ------------------------------------------------------------- his words */

bool setCharacterName(int aiType, const char* name)
{
    if (!validCharacter(aiType)) {
        return false;
    }
    return OpenSHC::Mod::setTextOverrideInGroup(
        OpenSHC::DE::SHCDE::TEXT_XPLAY_WAITING_ROOM, aiType * 9 + 0xE6, name);
}

/* The alternative names a character can be given in the lobby, which sit just after his own. */
bool setCharacterNameVariation(int aiType, int variation, const char* name)
{
    if (!validCharacter(aiType) || variation < 0 || variation >= 8) {
        return false;
    }
    return OpenSHC::Mod::setTextOverrideInGroup(
        OpenSHC::DE::SHCDE::TEXT_XPLAY_WAITING_ROOM, aiType * 9 + 0xE7 + variation, name);
}

bool setCharacterText(int aiType, int message, const char* line)
{
    if (!validCharacter(aiType) || message < 1 || message > kMessages) {
        return false;
    }
    return OpenSHC::Mod::setTextOverrideInGroup(
        OpenSHC::DE::SHCDE::TEXT_HOT_KEYS, aiType * 34 + (message - 1) - 33, line);
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bSetStartingTroop
        = shc::mod::bind("AI.setCharacterStartingTroop", &setCharacterStartingTroop);
    static shc::mod::Binding bSetStartingTroopAt
        = shc::mod::bind("AI.setCharacterStartingTroopAt", &setCharacterStartingTroopAt);
    static shc::mod::Binding bStartingTroop
        = shc::mod::bind("AI.characterStartingTroop", &characterStartingTroop);
    static shc::mod::Binding bSetCharacterSound
        = shc::mod::bind("AI.setCharacterSound", &setCharacterSound);
    static shc::mod::Binding bSetCharacterVideo
        = shc::mod::bind("AI.setCharacterVideo", &setCharacterVideo);
    static shc::mod::Binding bSetCharacterVideoFor
        = shc::mod::bind("AI.setCharacterVideoFor", &setCharacterVideoFor);
    static shc::mod::Binding bSetCharacterName
        = shc::mod::bind("AI.setCharacterName", &setCharacterName);
    static shc::mod::Binding bSetCharacterNameVariation
        = shc::mod::bind("AI.setCharacterNameVariation", &setCharacterNameVariation);
    static shc::mod::Binding bSetCharacterText
        = shc::mod::bind("AI.setCharacterText", &setCharacterText);

} // namespace Mod
} // namespace OpenSHC
