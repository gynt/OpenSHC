/**
  The arguments an input action carries.

  custom-hotkeys registers named actions and other modules bind keys to them; when one fires, the
  handler needs to know what fired it - which key, which mouse button, which wheel direction, and
  what the modifiers were. Three modules in the set reach for that state today by other means:
  attack-move finds the Shift modifier flag by signature and then reaches Alt by adding four to
  its address, smooth-zoom relies on custom-hotkeys suppressing a wheel notch, and autoclicker
  infers that the window lost focus from a gap between mouse updates.

  framework/modules/custom-hotkeys/engine/points.md collects those three.
*/

#pragma once

namespace OpenSHC {
namespace mod {

    enum InputSource {
        IS_KEY = 0,
        IS_MOUSE_BUTTON = 1,
        IS_MOUSE_WHEEL = 2
    };

    struct EventArgs {
        InputSource source;
        int code;           // virtual key, button index, or wheel notches (signed)
        int x;              // where the mouse was, in screen pixels
        int y;
        bool shift;
        bool control;
        bool alt;
        bool repeated;      // a held key or button repeating, not a fresh press

        EventArgs()
            : source(IS_KEY), code(0), x(0), y(0),
              shift(false), control(false), alt(false), repeated(false) {}
    };

}
}
