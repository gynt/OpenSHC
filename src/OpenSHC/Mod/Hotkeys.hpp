/**
  Which action a key belongs to.

  `custom-hotkeys` registers actions and binds keys to them, both as framework services, so the
  registry of what is bound to what lives in the runtime. The engine has to ask it, by the chord
  the player pressed, before it can publish `Input.actionTriggered`.

  The chord is spelled here, in the one place, as a module spells it in a manifest:
  "Ctrl+Shift+F5", "Alt+F4", "Wheel+Up", "A". Keeping the spelling on this side means the window
  procedure does not have to know that VK_OEM_PLUS is a module's "+", and a module does not have
  to know what a virtual key is.
*/

#pragma once

#include "OpenSHC/Mod/EventArgs.hpp"

namespace OpenSHC {
namespace Mod {

    // The chord as a module writes it, into `buffer`. Answers the buffer.
    const char* spellChord(const ::OpenSHC::mod::EventArgs& args, char* buffer, int capacity);

    // The action this event is bound to, or 0 - which is the usual answer, and costs one spelling
    // and a walk of however many actions are registered.
    const char* actionForEvent(const ::OpenSHC::mod::EventArgs& args);

}
}
