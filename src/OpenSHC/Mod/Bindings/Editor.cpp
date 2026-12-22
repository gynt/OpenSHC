/*
 * Bindings/Editor.cpp - the map editor, chat, and Steam.
 *
 * Three small families that have nowhere better to live.
 *
 * `map-editor-improvements` wants to plant trees with a brush, which the editor can already do
 * for one tree at a time; `Editor.isShrub` is the question that makes a brush sensible, because
 * a shrub may be planted where a tree may not. The tree types are the game's enum and the
 * shrubs are a contiguous run of it, which is why this is one comparison rather than a list in
 * the module.
 */

#include <string.h>

#include "shc/mod/bind.hpp"

#include "OpenSHC/Game/GameMode2.hpp"
#include "OpenSHC/Map/Trees/TreeType.hpp"

#include "OpenSHC/Game/GameMode.hpp"

#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_LandscapeState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace {

namespace TTs = OpenSHC::Map::Trees;

/* Which editor the player is in, as a name: "map" for the map editor, "scenario" for a scenario
 * being built on top of a map, and "" when the game is being played rather than edited.
 *
 * The distinction matters to a module because the two editors allow different things - a map
 * editor may move the ground, a scenario editor may not - and a module that only works in one
 * should say which. */
const char* editorMode()
{
    /* `gameMode_2` is the game's own answer to "what is being played or edited" - not
     * `currentGameMode`, which says solitary or multiplayer and is the same in the editor as
     * out of it. */
    switch (OpenSHC::DAT_GameCore.gameMode_2) {
    case OpenSHC::Game::GM_EDITOR:
        return "map";
    case OpenSHC::Game::GM_CUSTOM_MAP:
        return "scenario";
    default:
        return "";
    }
}

/* Whether a tree type is a shrub. The shrubs are TT_SHRUB_NEEDLE_PALM_A through
 * TT_SHRUB_PYGMY_E and then the four at the end of the enum; the trees proper are the olive,
 * date, coconut, cherry and apple. */
bool editorIsShrub(int treeType)
{
    if (treeType >= TTs::TT_SHRUB_NEEDLE_PALM_A && treeType <= TTs::TT_SHRUB_PYGMY_E) {
        return true;
    }
    return treeType >= TTs::TT_SHRUB_PIPE_CACTUS && treeType <= TTs::TT_SHRUB_PRICKLYPEAR;
}

/* Plant a tree. `size` is how grown it is, which the editor's own brush sets; the game decides
 * the rest from the type. Answers whether it took root - it does not on a tile that is already
 * occupied, which a brush painting over a castle must expect rather than ignore. */
bool editorPlaceTree(int treeType, int x, int y, int size)
{
    if (treeType < 0 || treeType > TTs::TT_SHRUB_PRICKLYPEAR || x < 0 || y < 0 || size < 0) {
        return false;
    }
    const int size_ = size > 6 ? 6 : size;
    return OpenSHC::DAT_LandscapeState.createTree(
               x, y, (TTs::TreeType)treeType, (short)size_, 0, 0, size_)
        != 0;
}

/* ------------------------------------------------------------- the chat */

/* Put a line in the chat log, as the game does: `receivedChatMessage` is the buffer every chat
 * line passes through and `addChatMessageToDisplayList` is what files it, so a module's line is
 * shown, wrapped and scrolled exactly like an ally's. Writing the display array directly would
 * skip the game's own index keeping and show the line in the wrong place.
 *
 * `from` is the player the line is attributed to, or -1 for no one - which is what a module
 * reporting to its own player wants. */
bool chatShowFrom(const char* text, int from)
{
    if (text == 0 || text[0] == 0) {
        return false;
    }
    strncpy(OpenSHC::DAT_GameSynchronyState.receivedChatMessage, text, 249);
    OpenSHC::DAT_GameSynchronyState.receivedChatMessage[249] = 0;
    OpenSHC::DAT_GameSynchronyState.addChatMessageToDisplayList(
        OpenSHC::DAT_GameSynchronyState.currentPlayerSlotID, from < 0 ? 0 : from);
    return true;
}

bool chatShow(const char* text)
{
    return chatShowFrom(text, -1);
}

/* Send a line to the other players. In a game with no one else in it there is no one to send to,
 * and the line is shown locally instead - the honest behaviour for a module that says something
 * in a single-player game, rather than a silent failure.
 *
 * `to` is a player slot, or -1 for everyone and -2 for the sender's own team. */
bool chatSend(const char* text, int to)
{
    if (text == 0 || text[0] == 0) {
        return false;
    }
    const int me = OpenSHC::DAT_GameSynchronyState.currentPlayerSlotID;
    if (OpenSHC::DAT_GameSynchronyState.currentGameMode == OpenSHC::Game::GM_SOLITARY
        || OpenSHC::DAT_GameSynchronyState.currentGameMode
            == OpenSHC::Game::GM_SKIRMISH_SINGLE_PLAYER) {
        return chatShowFrom(text, me);
    }

    strncpy(OpenSHC::DAT_GameSynchronyState.receivedChatMessage, text, 249);
    OpenSHC::DAT_GameSynchronyState.receivedChatMessage[249] = 0;
    if (to >= 0 && to < 9) {
        OpenSHC::DAT_GameSynchronyState.addChatMessageToDisplayList(to, me);
        return true;
    }
    for (int slot = 1; slot < 9; ++slot) {
        if (slot == me || OpenSHC::DAT_GameSynchronyState.currentPlayerFullIDArray[slot] == -1) {
            continue;
        }
        if (to == -2 && OpenSHC::DAT_GameState.isSameTeam(slot, me) == 0) {
            continue;
        }
        OpenSHC::DAT_GameSynchronyState.addChatMessageToDisplayList(slot, me);
    }
    return true;
}


/* ------------------------------------------------------------- Steam */

/* Whether the game is running under Steam. The reimplementation does not link the Steam library,
 * so this is false - and saying so is the point: `steam-multiplayer` checks before it offers
 * Steam matchmaking, and a module told "yes" by an engine that cannot deliver would fail later
 * and less clearly. */
bool steamIsAvailable()
{
    return false;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bEditorMode = shc::mod::bind("Editor.mode", &editorMode);
    static shc::mod::Binding bIsShrub = shc::mod::bind("Editor.isShrub", &editorIsShrub);
    static shc::mod::Binding bPlaceTree = shc::mod::bind("Editor.placeTree", &editorPlaceTree);
    static shc::mod::Binding bChatShow = shc::mod::bind("Chat.show", &chatShow);
    static shc::mod::Binding bChatShowFrom = shc::mod::bind("Chat.showFrom", &chatShowFrom);
    static shc::mod::Binding bChatSend = shc::mod::bind("Chat.send", &chatSend);
    static shc::mod::Binding bSteamIsAvailable
        = shc::mod::bind("Steam.isAvailable", &steamIsAvailable);

} // namespace Mod
} // namespace OpenSHC
