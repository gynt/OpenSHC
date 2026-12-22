#include "OpenSHC/Mod/Hotkeys.hpp"

#include <stdio.h>
#include <string.h>
#include <windows.h>

#include "shc/mod/registry.hpp"

namespace OpenSHC {
namespace Mod {

    namespace {

        /* The name of one key, as a manifest writes it. The named ones are the keys a hotkey is
         * actually bound to - the function keys, the editing block, the arrows - plus the letters
         * and digits, which are their own names. Anything else is spelled as a number, so that a
         * key with no name is still bindable rather than unreachable. */
        void spellKey(int code, char* out, int capacity)
        {
            static const struct {
                int code;
                const char* name;
            } NAMED[] = { { VK_ESCAPE, "Escape" }, { VK_TAB, "Tab" }, { VK_RETURN, "Enter" },
                { VK_SPACE, "Space" }, { VK_BACK, "Backspace" }, { VK_DELETE, "Delete" },
                { VK_INSERT, "Insert" }, { VK_HOME, "Home" }, { VK_END, "End" },
                { VK_PRIOR, "PageUp" }, { VK_NEXT, "PageDown" }, { VK_UP, "Up" },
                { VK_DOWN, "Down" }, { VK_LEFT, "Left" }, { VK_RIGHT, "Right" },
                { VK_OEM_PLUS, "+" }, { VK_OEM_MINUS, "-" }, { VK_OEM_COMMA, "," },
                { VK_OEM_PERIOD, "." }, { VK_PAUSE, "Pause" }, { 0, 0 } };

            for (int i = 0; NAMED[i].name != 0; ++i) {
                if (NAMED[i].code == code) {
                    strncpy(out, NAMED[i].name, (size_t)capacity - 1);
                    out[capacity - 1] = 0;
                    return;
                }
            }
            if (code >= VK_F1 && code <= VK_F24) {
                sprintf(out, "F%d", code - VK_F1 + 1);
                return;
            }
            if ((code >= '0' && code <= '9') || (code >= 'A' && code <= 'Z')) {
                out[0] = (char)code;
                out[1] = 0;
                return;
            }
            if (code >= VK_NUMPAD0 && code <= VK_NUMPAD9) {
                sprintf(out, "Numpad%d", code - VK_NUMPAD0);
                return;
            }
            sprintf(out, "Key%d", code);
        }

    } /* namespace */

    const char* spellChord(const ::OpenSHC::mod::EventArgs& args, char* buffer, int capacity)
    {
        if (buffer == 0 || capacity < 2) {
            return "";
        }
        buffer[0] = 0;

        /* Ctrl, then Shift, then Alt: one order, so that a manifest's "Ctrl+Shift+F5" and a
         * manifest's "Shift+Ctrl+F5" cannot be two different bindings. The runtime compares
         * without case, so the capitals are for the player reading them and not for the match. */
        if (args.control) {
            strncat(buffer, "Ctrl+", (size_t)capacity - strlen(buffer) - 1);
        }
        if (args.shift) {
            strncat(buffer, "Shift+", (size_t)capacity - strlen(buffer) - 1);
        }
        if (args.alt) {
            strncat(buffer, "Alt+", (size_t)capacity - strlen(buffer) - 1);
        }

        char key[32];
        if (args.source == ::OpenSHC::mod::IS_MOUSE_WHEEL) {
            /* A notch up or down, not how many: a module binds a direction, and the count is in
             * the event for a module that wants it. A notch of nought is not an event. */
            if (args.code == 0) {
                return "";
            }
            strcpy(key, args.code > 0 ? "Wheel+Up" : "Wheel+Down");
        } else if (args.source == ::OpenSHC::mod::IS_MOUSE_BUTTON) {
            sprintf(key, "Mouse%d", args.code);
        } else {
            spellKey(args.code, key, sizeof(key));
        }
        strncat(buffer, key, (size_t)capacity - strlen(buffer) - 1);
        return buffer;
    }

    const char* actionForEvent(const ::OpenSHC::mod::EventArgs& args)
    {
        char chord[64];
        const char* const spelled = spellChord(args, chord, (int)sizeof(chord));
        if (spelled[0] == 0) {
            return 0;
        }
        return shc::mod::actionFor(spelled);
    }

}
}
