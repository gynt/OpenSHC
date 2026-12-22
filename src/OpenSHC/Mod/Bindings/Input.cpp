/*
 * Bindings/Input.cpp - Input.*, Window.* and the viewport questions.
 *
 * The modifier keys are the clearest case in this whole set of what the framework is for.
 * `attack-move` found the game's Shift flag by signature and then reached Alt by *adding four to
 * its address*, because the two happen to be adjacent - the module's own note says
 * `SHIFT_TO_ALT = 4`. Two modules did their own version of the same trick. Here they are two
 * fields of a named struct, and a module asks.
 */

#include "shc/mod/bind.hpp"

#include "OpenSHC/Globals/DAT_ModifierKeyState.hpp"
#include "OpenSHC/Globals/DAT_MouseState.hpp"
#include "OpenSHC/Globals/DAT_WindowAndDirectDraw.hpp"

namespace {

bool inputShiftHeld()
{
    return OpenSHC::DAT_ModifierKeyState.shift != 0;
}

bool inputAltHeld()
{
    return OpenSHC::DAT_ModifierKeyState.alt != 0;
}

bool inputCtrlHeld()
{
    return OpenSHC::DAT_ModifierKeyState.ctrl != 0;
}

/* Where the pointer is, in screen pixels. A module converting that to a tile asks
 * Rendering.mapPositionAt, because the conversion depends on where the view is. */
int inputMouseX()
{
    return OpenSHC::DAT_MouseState.screenSpaceX;
}

int inputMouseY()
{
    return OpenSHC::DAT_MouseState.screenSpaceY;
}

/* Whether the game has the focus. `autoclicker` asks so that it does not click into a window the
 * player has alt-tabbed away from, which is the difference between a convenience and a
 * nuisance. */
bool windowIsActive()
{
    return OpenSHC::DAT_WindowAndDirectDraw.gameFocused != 0;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bShiftHeld = shc::mod::bind("Input.shiftHeld", &inputShiftHeld);
    static shc::mod::Binding bAltHeld = shc::mod::bind("Input.altHeld", &inputAltHeld);
    static shc::mod::Binding bCtrlHeld = shc::mod::bind("Input.ctrlHeld", &inputCtrlHeld);
    static shc::mod::Binding bMouseX = shc::mod::bind("Input.mouseX", &inputMouseX);
    static shc::mod::Binding bMouseY = shc::mod::bind("Input.mouseY", &inputMouseY);
    static shc::mod::Binding bWindowIsActive = shc::mod::bind("Window.isActive", &windowIsActive);

} // namespace Mod
} // namespace OpenSHC
