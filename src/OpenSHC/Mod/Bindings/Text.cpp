/*
 * Bindings/Text.cpp - replacing the game's strings.
 *
 * In UCP3 this was `core.allocate` plus `core.registerString` plus a signature for the string
 * table, per string, with the module owning memory the game would read for the rest of the
 * process's life. Here the engine owns it, which is the only place the ownership question has a
 * right answer - see `Mod/TextOverrides.cpp` for why a replacement cannot be written in place.
 */

#include "shc/mod/bind.hpp"

#include "OpenSHC/Mod/TextOverrides.hpp"

namespace {

bool textSetString(int slot, const char* text)
{
    return OpenSHC::Mod::setTextOverride(slot, text);
}

const char* textGetString(int slot)
{
    return OpenSHC::Mod::textAtSlot(slot);
}

int textReplacedCount()
{
    return OpenSHC::Mod::textOverrideCount();
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bSetString = shc::mod::bind("Text.setString", &textSetString);
    static shc::mod::Binding bGetString = shc::mod::bind("Text.getString", &textGetString);
    static shc::mod::Binding bReplacedCount
        = shc::mod::bind("Text.replacedCount", &textReplacedCount);

} // namespace Mod
} // namespace OpenSHC
