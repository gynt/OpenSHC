/**
  The controls a module adds to one of the game's own panels.

  Six of the converted UCP3 modules want a control inside a panel the game already draws: a Repair
  button on a building, a toggle in the Market, a second page on an outpost, rows on an allied
  lord. In UCP3 each of them gets there by copying the game's static item table into allocated
  memory and repointing the constructor's push operand, and then two of them interfere - see
  Mod/ItemList.hpp for that story.

  Here the framework draws them. The game's menus are constructed from fixed arrays before any
  module is loaded, so there is nothing to grow; instead, each time a panel is drawn the framework
  asks the modules what they want on it and draws that over the panel, and each time the panel is
  clicked it offers the click to those controls first. One pass, in one place, with names.

  `panelName` is the identity a module matches on. It is the game's own tab type - the thing that
  decides which panel is drawn at all - so "Market" means the panel the game calls the
  marketplace, not a position in a list.
*/

#pragma once

namespace OpenSHC {
namespace Mod {

    // The panel being drawn, as a module names it, or null when none is - no selection, or a
    // panel the framework has no name for, which a module must be able to tell from "Market".
    const char* panelName();

    // Ask the modules for their controls, draw them over the panel just drawn, and offer a click
    // to them. Called from Menu::handleMenuItems, which is the one funnel every menu's render and
    // input passes through.
    //
    // `handleClick` answers whether a control took the click: when it did, the game must not also
    // act on it, which is how a module's button on top of the game's panel stops being two
    // buttons at once.
    void drawPanelControls();
    bool handlePanelClick(int x, int y);

}
}
