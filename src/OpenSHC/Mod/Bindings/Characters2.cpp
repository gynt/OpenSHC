/*
 * Bindings/Characters2.cpp - the two remaining things a swapped character can be given.
 *
 * `aiSwapper` describes a character in a file: his name, his text, his videos, his sounds - all
 * already bound - and two more, his portrait and the unit his lord is. Both are per character and
 * neither has a table of its own in the game, which is why they are a substitution and an
 * override rather than a write.
 */

#include <string.h>

#include "shc/mod/bind.hpp"

#include "OpenSHC/Mod/Characters2.hpp"

#include "OpenSHC/AI/AITypeA.hpp"
#include "OpenSHC/Map/Units/UnitType.hpp"

namespace {

const int kFirstCharacter = 1;
const int kCharacters = 17; /* AITA_NULL through AITA_ABBOT, indexed by the character's own number */

bool validCharacter(int aiType)
{
    return aiType >= kFirstCharacter && aiType < kCharacters;
}

/* The picture a character's portrait is drawn from. The game has no portrait table - each
 * character's face is a picture in a sheet, found by his number - so a module that replaces one
 * replaces the picture, through the substitution list the renderer already consults. The path is
 * interned by the framework before it reaches here and outlives the call. */
const char* portraits[kCharacters];

bool setCharacterPortrait(int aiType, const char* path)
{
    if (!validCharacter(aiType) || path == 0 || path[0] == 0) {
        return false;
    }
    portraits[aiType] = path;
    return true;
}

/* Which unit a character's lord is. The game spawns every lord as UT_LORD, so a character who is
 * meant to be something else - a module's custom lord - is an override the spawn site reads.
 * Nought means "the lord, as usual", which is what every character is until a module says
 * otherwise. */
int lordUnits[kCharacters];

bool setCharacterLordUnit(int aiType, int unitType)
{
    if (!validCharacter(aiType) || unitType < 0
        || unitType > OpenSHC::Map::Units::UT_S_FBALLISTA) {
        return false;
    }
    lordUnits[aiType] = unitType;
    return true;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    const char* modCharacterPortrait(int aiType)
    {
        return validCharacter(aiType) ? portraits[aiType] : 0;
    }

    int modCharacterLordUnit(int aiType)
    {
        if (!validCharacter(aiType) || lordUnits[aiType] == 0) {
            return Map::Units::UT_LORD;
        }
        return lordUnits[aiType];
    }

    static shc::mod::Binding bSetPortrait
        = shc::mod::bind("AI.setCharacterPortrait", &setCharacterPortrait);
    static shc::mod::Binding bSetLordUnit
        = shc::mod::bind("AI.setCharacterLordUnit", &setCharacterLordUnit);

} // namespace Mod
} // namespace OpenSHC
