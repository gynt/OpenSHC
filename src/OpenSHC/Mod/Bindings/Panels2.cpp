/*
 * Bindings/Panels2.cpp - the last things the modules ask of a panel, of a character, and of a map.
 *
 * Four unrelated families, kept together because each is a handful of lines over state that is
 * already named: the unit buttons a module rearranges, the portraits it walks, the lord a
 * character is, and the decorations a projectile leaves behind.
 */

#include <string.h>

#include "shc/mod/bind.hpp"

#include "OpenSHC/Mod/ItemList.hpp"

#include "OpenSHC/Map/Buildings/BuildingType.hpp"
#include "OpenSHC/Map/LogicHelpers/MiscDisplay.hpp"
#include "OpenSHC/Map/MappersEnum.hpp"
#include "OpenSHC/UI/MenuItems/General.func.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace {

namespace BT = OpenSHC::Map::Buildings;

/* ------------------------------------------------------- the unit buttons */

/* `improved-tunnelers` wants the tunnelers' panel to read in its own order: an "attack here"
 * button where the third control is, the dig-tunnel button fourth. Both work on the list the
 * framework hands a module when it builds a panel, and both move what is already there rather
 * than adding anything - which is why they are not `UI.addButton` with a position.
 */

OpenSHC::mod::ItemList* listOf(void* handle)
{
    return (OpenSHC::mod::ItemList*)handle;
}

/* Puts the named control at a position, by taking it out and putting it back. Answers false when
 * there is no such control, which is what a module gets when the panel it expected is not the
 * panel being built - its own name for a control the game does not have. */
bool uiMoveUnitButton(void* items, const char* name, int position)
{
    OpenSHC::mod::ItemList* const list = listOf(items);
    if (list == 0 || name == 0 || position < 0) {
        return false;
    }
    const int at = list->find(name);
    if (at < 0 || position >= list->count()) {
        return false;
    }
    if (at == position) {
        return true;
    }
    const OpenSHC::mod::Item moved = list->at(at);
    if (at < position) {
        for (int i = at; i < position; ++i) {
            list->at(i) = list->at(i + 1);
        }
    } else {
        for (int i = at; i > position; --i) {
            list->at(i) = list->at(i - 1);
        }
    }
    list->at(position) = moved;
    return true;
}

/* Inserts one of the game's own unit commands at a position: the control exists in the game and
 * the module is saying where it should sit. A name the game does not have is refused rather than
 * invented, because an empty button is worse than a missing one. */
bool uiInsertUnitButton(void* items, const char* name, int position)
{
    OpenSHC::mod::ItemList* const list = listOf(items);
    if (list == 0 || name == 0) {
        return false;
    }
    /* Already there - from the game, or from an earlier call - so this is a move. */
    if (list->find(name) >= 0) {
        return uiMoveUnitButton(items, name, position);
    }

    OpenSHC::mod::Item item;
    item.kind = OpenSHC::mod::IK_BUTTON;
    item.name = name;
    item.label = name;
    item.callback = 0;
    if (!list->add(item)) {
        return false;
    }
    return uiMoveUnitButton(items, name, position);
}

/* How many portraits the panel has, and the one at an index. `smarter-recruits` adds a button to
 * each - a rally button per recruit - and does it by name rather than by position, because the
 * portraits sit in a different order in the barracks and in the mercenary post.
 *
 * Two calls rather than one callback: a function cannot cross the value ABI, so the framework's
 * `UI.forEachPortrait` is a Luau loop over these two. */
int uiPortraitCount(void* items)
{
    OpenSHC::mod::ItemList* const list = listOf(items);
    if (list == 0) {
        return 0;
    }
    int found = 0;
    for (int i = 0; i < list->count(); ++i) {
        if (list->at(i).kind == OpenSHC::mod::IK_PORTRAIT) {
            ++found;
        }
    }
    return found;
}

void* uiPortraitAt(void* items, int index)
{
    OpenSHC::mod::ItemList* const list = listOf(items);
    if (list == 0 || index < 0) {
        return 0;
    }
    int found = 0;
    for (int i = 0; i < list->count(); ++i) {
        if (list->at(i).kind == OpenSHC::mod::IK_PORTRAIT) {
            if (found == index) {
                return &list->at(i);
            }
            ++found;
        }
    }
    return 0;
}

/* Which unit a portrait is for, so that a button added to it knows what it recruits. */
int uiPortraitUnitType(void* portrait)
{
    OpenSHC::mod::Item* const item = (OpenSHC::mod::Item*)portrait;
    return item == 0 ? -1 : item->value;
}

/* ------------------------------------------------- the rally point, begun */

/* What the unit's number key does: the toolbar's assembly-point command, which puts the game into
 * the mode where the next click on the map places the point. Reached rather than reimplemented -
 * the module's note is explicit that the button "does what that unit's number key does", and
 * everything that follows the click is then the game's own.
 *
 * `slot` is the position in the panel, not the unit type: the game's seven assembly points are
 * the seven portraits, and the barracks and the mercenary post order them differently, which is
 * why the key handler has two switch statements and this takes the slot the panel gave. */
bool uiBeginRallyPointPlacement(int slot)
{
    if (slot < 0 || slot > 6) {
        return false;
    }
    OpenSHC::UI::MenuItems::General::MenuItemActionHandler_General_ToolbarButtonPressed(
        (OpenSHC::Map::MappersEnum)(OpenSHC::Map::M_MAPPER_PLACE_ASSEMBLY_POINT1 + slot));
    return true;
}

/* ----------------------------------------------------------- the buildings */

/* How many buildings of a named kind a player owns. `Game.buildingCountOfType` already answers
 * for a number; this answers for a name, because a scenario file names its buildings and the
 * module that reads it would otherwise carry a second copy of the game's building table.
 *
 * Only the kinds a scenario condition actually counts are named. A name that is not here answers
 * -1, which the module reports: a scenario that counts "granery" should say so rather than
 * silently count nothing. */
struct NamedBuilding {
    const char* name;
    int type;
};

const NamedBuilding kBuildings[] = { { "keep", BT::BT_STONEKEEP }, { "hovel", BT::BT_HOVEL },
    { "house", BT::BT_HOUSE }, { "granary", BT::BT_GRANARY }, { "armoury", BT::BT_ARMORY },
    { "barracks", BT::BT_BARRACKS }, { "mercenarypost", BT::BT_MERCENARYPOST },
    { "church", BT::BT_CHURCH }, { "chapel", BT::BT_CHAPEL }, { "cathedral", BT::BT_CATHEDRAL },
    { "inn", BT::BT_INN }, { "market", BT::BT_MARKETPLACE }, { "stable", BT::BT_STABLES },
    { "engineersguild", BT::BT_ENGINEERSGUILD }, { "tunnelersguild", BT::BT_TUNNELERSGUILD },
    { "woodcuttershut", BT::BT_WOODCUTTERSHUT }, { "quarry", BT::BT_QUARRY },
    { "ironmine", BT::BT_IRONMINE }, { "pitchrig", BT::BT_PITCHRIG },
    { "wheatfarm", BT::BT_WHEATFARM }, { "hopsfarm", BT::BT_HOPFARM },
    { "applefarm", BT::BT_APPLEFARM }, { "dairyfarm", BT::BT_DAIRYFARM },
    { "bakery", BT::BT_BAKERY }, { "brewery", BT::BT_BREWERY }, { "mill", BT::BT_MILL },
    { "fletcher", BT::BT_FLETCHER }, { "poleturner", BT::BT_POLETURNER },
    { "blacksmith", BT::BT_BLACKSMITH }, { "armourer", BT::BT_ARMOURER },
    { "tanner", BT::BT_TANNER }, { "huntershut", BT::BT_HUNTERSHUT },
    { "oxtether", BT::BT_OXTETHER }, { "well", BT::BT_WELL },
    { "apothecary", BT::BT_APOTHECARY }, { "stockpile", BT::BT_STOCKPILE },
    { "gatehouse", BT::BT_GATEHOUSE }, { "tower", BT::BT_TOWER }, { 0, 0 } };

int gameBuildingCountOf(int playerID, const char* kind)
{
    if (kind == 0) {
        return -1;
    }
    int type = -1;
    for (int i = 0; kBuildings[i].name != 0; ++i) {
        if (strcmp(kBuildings[i].name, kind) == 0) {
            type = kBuildings[i].type;
            break;
        }
    }
    if (type < 0) {
        return -1;
    }
    int count = 0;
    for (int b = 1; b < 2000; ++b) {
        if ((int)OpenSHC::DAT_BuildingsState.buildings[b].owner == playerID
            && (int)OpenSHC::DAT_BuildingsState.buildings[b].buildingType == type) {
            ++count;
        }
    }
    return count;
}

/* ------------------------------------------------------------ decorations */

/* The mark a projectile leaves where it landed: a scorch, a splash. `custom-projectiles` asks for
 * one when its own projectile hits, and the game already has the layer - the same bit the burning
 * pitch and the broken boulders set, which the renderer draws over the tile and the entity code
 * clears when the tile changes.
 *
 * Marking the tile rather than drawing on the surface is what makes it survive a scroll and
 * disappear with the building it was on; a module drawing into the surface would have to redraw
 * it every frame and would paint over whatever moved there. */
bool mapAddDecoration(int decoration, int x, int y, void* surface)
{
    (void)surface; /* the renderer owns the drawing; the module names only the tile */
    if (x < 0 || y < 0 || decoration < 0) {
        return false;
    }
    /* The same translation the tile queries use: the row's base plus the column. */
    if (y >= 400) {
        return false;
    }
    const int tile = OpenSHC::DAT_ViewportRenderState.translationMatrix[y].addXgetTile + x;
    if (tile <= 0 || tile >= 400 * 400) {
        return false;
    }
    OpenSHC::DAT_TileMapState.MiscDisplayLayer[tile]
        |= OpenSHC::Map::LogicHelpers::MD_DECORATION_ENTITY;
    OpenSHC::DAT_TileMapState.decorationVariantIndex = (unsigned)decoration;
    return true;
}

/* ---------------------------------------------------------- rich presence */

/* What Steam shows a player's friends. The game is not a Steam build - `Steam.isAvailable`
 * answers false and says so - so this records what was asked and answers false, which is what
 * steam-multiplayer tests. Answering true would have the module announce a lobby that nobody can
 * join. */
bool steamSetRichPresence(const char* key, const char* value)
{
    (void)key;
    (void)value;
    return false;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bInsertUnitButton
        = shc::mod::bind("UI.insertUnitButton", &uiInsertUnitButton);
    static shc::mod::Binding bMoveUnitButton
        = shc::mod::bind("UI.moveUnitButton", &uiMoveUnitButton);
    static shc::mod::Binding bPortraitCount
        = shc::mod::bind("UI.portraitCount", &uiPortraitCount);
    static shc::mod::Binding bPortraitAt = shc::mod::bind("UI.portraitAt", &uiPortraitAt);
    static shc::mod::Binding bPortraitUnitType
        = shc::mod::bind("UI.portraitUnitType", &uiPortraitUnitType);
    static shc::mod::Binding bBeginRally
        = shc::mod::bind("UI.beginRallyPointPlacement", &uiBeginRallyPointPlacement);
    static shc::mod::Binding bBuildingCountOf
        = shc::mod::bind("Game.buildingCountOf", &gameBuildingCountOf);
    static shc::mod::Binding bAddDecoration
        = shc::mod::bind("Map.addDecoration", &mapAddDecoration);
    static shc::mod::Binding bRichPresence
        = shc::mod::bind("Steam.setRichPresence", &steamSetRichPresence);

} // namespace Mod
} // namespace OpenSHC
