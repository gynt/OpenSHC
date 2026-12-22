/*
 * Bindings/Balance.cpp - the game's numbers, by name.
 *
 * `rebalancer` is the largest module in the set - 165 signatures and 408 patch calls - and
 * almost all of it is this: write a number into one of the game's statistics tables. The
 * original found each table *by its own contents*, matching the literal bytes of the unit speeds
 * to find the speed table, which stops matching the moment anything writes to it. The module's
 * own notes say so.
 *
 * Here a table is named. The names are the module's, because they are the names its
 * configuration files use; the arrays are the engine's. A name the engine does not have is
 * refused rather than written somewhere plausible, and a module that mistypes one learns at the
 * first write instead of corrupting the table next door.
 */

#include <string.h>

#include "shc/mod/bind.hpp"

#include "OpenSHC/Globals/DAT_BuildingDefinedData.hpp"
#include "OpenSHC/Globals/DAT_TroopDefinedData.hpp"
#include "OpenSHC/Globals/DAT_UnitPropertiesDefinedData.hpp"

namespace {

const int kUnitTypes = 80;
const int kBuildingTypes = 110;

/* A named statistics table: where it starts, how many entries it has, and how far apart they
 * are. The stride is there because two of these are rows of a wider table - a unit's melee
 * damage is a row of an 80 by 80 matrix, and the European gold costs are seven entries of a
 * table the game indexes by barracks slot rather than by unit type. */
struct Table {
    const char* name;
    int* at;
    int count;
    int stride;
    /* Which unit or building type the first entry is. The gold-cost tables start at the first
     * recruitable unit, not at UT_NONE. */
    int firstType;
};

/* Null until first use: a global array of pointers into other globals cannot be initialised
 * before those globals exist, and the order is not ours to choose. */
Table unitTables[16];
int unitTableCount = 0;

void defineUnitTable(const char* name, int* at, int count, int stride, int firstType)
{
    Table& t = unitTables[unitTableCount++];
    t.name = name;
    t.at = at;
    t.count = count;
    t.stride = stride;
    t.firstType = firstType;
}

void defineUnitTables()
{
    if (unitTableCount != 0) {
        return;
    }
    OpenSHC::Map::Units::UnitPropertiesDefinedData& u = OpenSHC::DAT_UnitPropertiesDefinedData;

    defineUnitTable("unit_health", u.BASE_HP, kUnitTypes, 1, 0);
    defineUnitTable("unit_arrow_dmg", u.ARROW_DAMAGE, kUnitTypes, 1, 0);
    defineUnitTable("unit_xbow_dmg", u.BOLT_DAMAGE, kUnitTypes, 1, 0);
    defineUnitTable("unit_stone_dmg", u.STONE_DAMAGE, kUnitTypes, 1, 0);
    defineUnitTable("unit_speed", u.UNIT_MOVEMENT_SPEED_ARRAY, kUnitTypes, 1, 0);
    /* These five the original patched as *code*: the module's own notes give their addresses
     * inside functions - 0x53B281, 0x53D3F0, 0x534748, 0x534600, 0x53B90D - because in the
     * original they are immediate operands, read straight out of a table by an instruction the
     * module had to find. The reimplementation made them named arrays, so here they are writable
     * like any other statistic, and the module stops patching code to change them.
     *
     * Which array each one is was settled by comparing the original table's contents with the
     * reimplementation's initialisers, not by the names matching:
     *
     *   0xB55A80 -> UNIT_CAN_MELEE          0xB4E6E0 -> ABLE_TO_CLIMB_TOWERS
     *   0xB55940 -> NotBlessableUnits       0xB55800 -> SomeUnitStatMatrix5
     *   0xB556C0 -> field_0x7634            (one entry, the quarry ox, which cannot be attacked)
     */
    defineUnitTable("unit_melee_toggles", u.UNIT_CAN_MELEE, kUnitTypes, 1, 0);
    defineUnitTable("unit_blessable", u.NotBlessableUnits, kUnitTypes, 1, 0);
    defineUnitTable("unit_allowed_on_walls", u.ABLE_TO_CLIMB_TOWERS, kUnitTypes, 1, 0);
    defineUnitTable("unit_jester_unfriendly", u.SomeUnitStatMatrix5, kUnitTypes, 1, 0);
    defineUnitTable("unit_melee_immunity", u.field_0x7634, kUnitTypes, 1, 0);
    /* The power levels are a tunable rather than a table - one number, already declared in
     * Balance.mod.hpp - so a module sets it the way it sets any tunable and this list does not
     * carry it. */
    defineUnitTable(
        "eu_unit_gold_cost", (int*)OpenSHC::DAT_TroopDefinedData.BarracksUnitCost, 7, 1, 22);
    defineUnitTable("ar_unit_gold_cost", OpenSHC::DAT_TroopDefinedData.NonEuroUnitCost, 11, 1, 70);
}

const Table* findUnitTable(const char* name)
{
    defineUnitTables();
    for (int i = 0; i < unitTableCount; ++i) {
        if (strcmp(unitTables[i].name, name) == 0) {
            return &unitTables[i];
        }
    }
    return 0;
}

/* Write one entry of a named unit table. Answers whether it took: a name the engine does not
 * have, or a unit the table does not cover, is reported rather than written. */
bool setUnitStat(const char* tableName, int unitType, int value)
{
    if (tableName == 0) {
        return false;
    }
    const Table* const t = findUnitTable(tableName);
    if (t == 0) {
        return false;
    }
    const int index = unitType - t->firstType;
    if (index < 0 || index >= t->count) {
        return false;
    }
    t->at[index * t->stride] = value;
    return true;
}

int unitStat(const char* tableName, int unitType)
{
    if (tableName == 0) {
        return 0;
    }
    const Table* const t = findUnitTable(tableName);
    if (t == 0) {
        return 0;
    }
    const int index = unitType - t->firstType;
    if (index < 0 || index >= t->count) {
        return 0;
    }
    return t->at[index * t->stride];
}

/* ------------------------------------------------------- building tables */

Table buildingTables[16];
int buildingTableCount = 0;

void defineBuildingTable(const char* name, int* at, int count)
{
    Table& t = buildingTables[buildingTableCount++];
    t.name = name;
    t.at = at;
    t.count = count;
    t.stride = 1;
    t.firstType = 0;
}

void defineBuildingTables()
{
    if (buildingTableCount != 0) {
        return;
    }
    OpenSHC::Map::Buildings::BuildingDefinedData& b = OpenSHC::DAT_BuildingDefinedData;
    defineBuildingTable("building_height_limit", b.BuildingPlacement_HeightLimit, kBuildingTypes);
    defineBuildingTable(
        "building_max_height_difference", b.BuildingPlacement_MaxHeightDifference, kBuildingTypes);
    defineBuildingTable("building_on_rock", b.BuildingPlacement_AIAllowedOnRock, kBuildingTypes);
    defineBuildingTable("building_on_marsh", b.BuildingPlacement_AllowedOnMarsh, kBuildingTypes);
    defineBuildingTable("building_on_moat", b.BuildingPlacement_AllowedOnMoat, kBuildingTypes);
    defineBuildingTable("building_storage_limit", b.StorageLimitResourceTypeArray, 26);
    defineBuildingTable("building_is_gatehouse", b.BuildingIsGateHouseArray, kBuildingTypes);
}

bool setBuildingStat(const char* tableName, int buildingType, int value)
{
    if (tableName == 0) {
        return false;
    }
    defineBuildingTables();
    for (int i = 0; i < buildingTableCount; ++i) {
        if (strcmp(buildingTables[i].name, tableName) != 0) {
            continue;
        }
        if (buildingType < 0 || buildingType >= buildingTables[i].count) {
            return false;
        }
        buildingTables[i].at[buildingType] = value;
        return true;
    }
    return false;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bSetUnitStat = shc::mod::bind("Balance.setUnitStat", &setUnitStat);
    static shc::mod::Binding bUnitStat = shc::mod::bind("Balance.unitStat", &unitStat);
    static shc::mod::Binding bSetBuildingStat
        = shc::mod::bind("Balance.setBuildingStat", &setBuildingStat);

} // namespace Mod
} // namespace OpenSHC
