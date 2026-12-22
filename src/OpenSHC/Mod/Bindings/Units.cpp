/*
 * Bindings/Units.cpp - the Map.Units.* and Units.* engine functions.
 *
 * As with the buildings, almost every one of these is a field of `DAT_UnitsState.units[id]`,
 * which the original modules reached as an offset from a scanned address. A unit id out of range
 * answers as the absent unit it is: a module that noticed a unit last tick and asks about it this
 * tick is the normal case, and the unit may have died in between.
 */

#include <string.h>

#include "shc/mod/bind.hpp"

#include "OpenSHC/Globals/DAT_UnitsState.hpp"

namespace {

using OpenSHC::Map::Units::Unit;

const int kUnits = 2500;

const Unit* unitAt(int unitID)
{
    if (unitID <= 0 || unitID >= kUnits) {
        return 0;
    }
    return &OpenSHC::DAT_UnitsState.units[unitID];
}

int unitTypeOf(int unitID)
{
    const Unit* u = unitAt(unitID);
    return u != 0 ? (int)u->unitType : 0;
}

int unitOwnerOf(int unitID)
{
    const Unit* u = unitAt(unitID);
    return u != 0 ? (int)u->owner : -1;
}

int unitTileXOf(int unitID)
{
    const Unit* u = unitAt(unitID);
    return u != 0 ? (int)u->x : -1;
}

int unitTileYOf(int unitID)
{
    const Unit* u = unitAt(unitID);
    return u != 0 ? (int)u->y : -1;
}

/* Which building a unit works in, which is how a module tells a building's own worker from a
 * passer-by standing on its tile. */
int unitWorkplaceOf(int unitID)
{
    const Unit* u = unitAt(unitID);
    return u != 0 ? (int)u->workplaceBuildingID_1 : 0;
}

/* ------------------------------------------------------------ unit types */

/* A unit type by name, so a module says CATAPULT rather than 46. The engine's own enum is the
 * authority and `shc.enums` carries it; this is the lookup for the names a module has as text,
 * which is what a configuration file gives it. */
int unitsTypeByName(const char* name);

} // namespace

#include "OpenSHC/Map/Units/UnitType.hpp"

namespace {

struct NamedType {
    const char* name;
    int type;
};

/* The types the converted modules name. Not the whole enum: a name here is one a module asked
 * for, and adding the rest would be adding names nothing reads. */
const NamedType kNamedTypes[] = {
    { "CATAPULT", OpenSHC::Map::Units::UT_S_CATAPULT },
    { "TREBUCHET", OpenSHC::Map::Units::UT_S_TREBUCHET },
    { "MANGONEL", OpenSHC::Map::Units::UT_S_MANGONEL },
    { "SIEGETOWER", OpenSHC::Map::Units::UT_S_TOWER },
    { "BATTERINGRAM", OpenSHC::Map::Units::UT_S_BATTERINGRAM },
    { "BALLISTA", OpenSHC::Map::Units::UT_S_BALLISTA },
    { "FIREBALLISTA", OpenSHC::Map::Units::UT_S_FBALLISTA },
    { "SIEGETENT", OpenSHC::Map::Units::UT_S_SIEGETENT },
    { "TUNNELER", OpenSHC::Map::Units::UT_TUNNELER },
    { "ENGINEER", OpenSHC::Map::Units::UT_E_ENGINEER },
    { "LADDERMAN", OpenSHC::Map::Units::UT_E_LADDER },
    { "MINER", OpenSHC::Map::Units::UT_MINER },
    { "LORD", OpenSHC::Map::Units::UT_LORD },
    { 0, 0 }
};

int unitsTypeByName(const char* name)
{
    if (name == 0) {
        return -1;
    }
    for (int i = 0; kNamedTypes[i].name != 0; ++i) {
        if (strcmp(kNamedTypes[i].name, name) == 0) {
            return kNamedTypes[i].type;
        }
    }
    return -1;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bUnitsTypeOf = shc::mod::bind("Map.Units.typeOf", &unitTypeOf);
    static shc::mod::Binding bUnitsOwnerOf = shc::mod::bind("Map.Units.ownerOf", &unitOwnerOf);
    static shc::mod::Binding bUnitsTileXOf = shc::mod::bind("Map.Units.tileXOf", &unitTileXOf);
    static shc::mod::Binding bUnitsTileYOf = shc::mod::bind("Map.Units.tileYOf", &unitTileYOf);
    static shc::mod::Binding bUnitsWorkplaceOf
        = shc::mod::bind("Map.Units.workplaceOf", &unitWorkplaceOf);
    static shc::mod::Binding bUnitTypeOf = shc::mod::bind("Units.typeOf", &unitTypeOf);
    static shc::mod::Binding bUnitType = shc::mod::bind("Units.type", &unitsTypeByName);

} // namespace Mod
} // namespace OpenSHC
