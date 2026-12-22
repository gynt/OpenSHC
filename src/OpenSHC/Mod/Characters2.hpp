/**
  The portrait and the lord unit a module gave a character.

  `aiSwapper` describes a character in a file. Most of what it sets has a table in the game and is
  written straight into it; these two do not, so the engine asks for them where it draws a portrait
  and where it spawns a lord.
*/

#pragma once

namespace OpenSHC {
namespace Mod {

    // The picture a module put in place of this character's portrait, or 0 for the game's own.
    const char* modCharacterPortrait(int aiType);

    // The unit this character's lord is - UT_LORD unless a module said otherwise.
    int modCharacterLordUnit(int aiType);

}
}
