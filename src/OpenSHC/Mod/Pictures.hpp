/**
  A picture a module put in place of one of the game's.

  `map-png` puts a map's own picture on the lobby screen; `aiSwapper` puts a character's portrait
  on his panel. Both are substitutions rather than overwrites: the game's own picture stays where
  it is, so everything that has not been told otherwise still draws it, and a module that stops
  substituting puts the original back by forgetting rather than by restoring.

  Consulted in `TextureRenderCore::renderGM`, the one place every interface picture is drawn from.
  The usual answer is false, which costs a compare against zero.
*/

#pragma once

namespace OpenSHC {
namespace Mod {

    bool pictureSubstitution(int sheet, int picture, int* withSheet, int* withPicture);

}
}
