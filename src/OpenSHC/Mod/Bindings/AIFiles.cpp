/*
 * Bindings/AIFiles.cpp - naming the files an AI character is built from.
 *
 * The game applies a castle layout by filename: `applyAIV` looks the name up in
 * `AIVFileNames[aiType - 2][castleID]` and unpacks that file when the lord starts building. So
 * `aivloader` does not need to hand the engine a parsed layout at all - it needs to say which
 * file a character's slot should use, which is this.
 *
 * That is also why the name is bounded at 50 characters here: it is the game's own field width,
 * and a longer path would run into the next slot. A module whose path does not fit is told so
 * rather than quietly truncated into some other character's layout.
 */

#include <string.h>

#include "shc/mod/bind.hpp"

#include "OpenSHC/Globals/DAT_AIVDefinedData.hpp"

namespace {

/* The table is indexed from AIT_RAT, which is 2: the first two AI types are no character. */
const int kFirstAIType = 2;
const int kAITypeSlots = 16;
const int kLayoutSlots = 8;
const int kNameLength = 50;

bool setCastleLayout(int aiType, int slot, const char* path)
{
    const int row = aiType - kFirstAIType;
    if (row < 0 || row >= kAITypeSlots || slot < 0 || slot >= kLayoutSlots || path == 0) {
        return false;
    }
    if (strlen(path) >= (size_t)kNameLength) {
        return false;
    }
    strcpy(OpenSHC::DAT_AIVDefinedData.AIVFileNames[row][slot], path);
    return true;
}

/* What a character's slot is set to now, so a module can put back what it found. */
const char* castleLayout(int aiType, int slot)
{
    const int row = aiType - kFirstAIType;
    if (row < 0 || row >= kAITypeSlots || slot < 0 || slot >= kLayoutSlots) {
        return "";
    }
    return OpenSHC::DAT_AIVDefinedData.AIVFileNames[row][slot];
}

int castleLayoutSlots()
{
    return kLayoutSlots;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bSetCastleLayout
        = shc::mod::bind("AI.setCastleLayout", &setCastleLayout);
    static shc::mod::Binding bCastleLayout = shc::mod::bind("AI.castleLayout", &castleLayout);
    static shc::mod::Binding bCastleLayoutSlots
        = shc::mod::bind("AI.castleLayoutSlots", &castleLayoutSlots);

} // namespace Mod
} // namespace OpenSHC
