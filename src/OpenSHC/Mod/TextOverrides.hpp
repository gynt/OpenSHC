/*
  Strings a module has replaced.

  The game's strings are one packed blob of NUL-separated text, so a replacement cannot be
  written in place: a longer string would run into the next one. `textResourceModifier` needs
  replacements anyway - it is the module that translates the game - so the engine keeps them
  beside the blob and answers with them where the blob would have answered.

  The lookup is by the address the blob would have given, because that is what every caller of
  getTextStringInGroupAtOffset already has: no caller needs to know whether a string has been
  replaced, and the cost on the drawing path is a count check against zero.
*/
#pragma once

namespace OpenSHC {
namespace Mod {

    /* The replacement for a string, or the string itself. Inlined deliberately: with nothing
     * replaced this is one load and one branch, which is what a text-drawing loop can afford. */
    const char* textOverrideFor(const char* text);

    /* Replace the string at a slot - an ordinal into the blob, which is how the module's own
     * file format names a string. Answers false when the slot is past the blob or when there is
     * no room left for another replacement. */
    bool setTextOverride(int slot, const char* text);

    /* What a slot says now, replacement included. */
    const char* textAtSlot(int slot);

    /* Replace a string named the way the game names it: a text group and an index within it.
       This is the exact form - the index is resolved through the game's own lookup, so a module
       replacing "the Wazir's name" names the entry the game reads rather than counting strings
       from the start of the blob. */
    bool setTextOverrideInGroup(int group, int indexInGroup, const char* text);

    /* How many strings have been replaced; 0 is the ordinary case. */
    int textOverrideCount();

    /* A copy of a string that lives for the rest of the process. Several of the game's tables
       hold a `char*` they will read long after the call that set it - a character's speech
       files, a castle layout's name - and a module's string does not live that long: it belongs
       to a Lua value the collector may take at any time. Copying here is the only place the
       lifetime can be got right. Null when there is no memory, which the caller must pass on
       rather than store. */
    char* internString(const char* text);

} // namespace Mod
} // namespace OpenSHC
