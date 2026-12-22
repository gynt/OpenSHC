/**
  The small value types the extension points pass across the script boundary.

  A point's signature is part of the engine's public surface, so these are plain, copyable C++03
  structs with no behaviour: what a module receives is the data, not a handle on engine state.
  Anything larger - a unit, a building, a player - is passed by its id and read back through a
  binding, so that a module cannot hold a pointer into the simulation.

  framework/docs/bindings.md has the reasoning; framework/include/shc/mod/shc_mod_abi.h has how
  each of these crosses to Luau.
*/

#pragma once

namespace OpenSHC {
namespace mod {

    // A map position in tiles.
    struct Tile {
        int x;
        int y;

        Tile() : x(0), y(0) {}
        Tile(int tileX, int tileY) : x(tileX), y(tileY) {}

        bool operator==(const Tile& other) const { return x == other.x && y == other.y; }
        bool operator!=(const Tile& other) const { return !(*this == other); }
    };

    // A map position in the finer units the game uses for unit movement (8 per tile).
    struct MapPos {
        int x;
        int y;

        MapPos() : x(0), y(0) {}
        MapPos(int posX, int posY) : x(posX), y(posY) {}
    };

    struct Rect {
        int x;
        int y;
        int width;
        int height;

        Rect() : x(0), y(0), width(0), height(0) {}
        Rect(int rectX, int rectY, int rectWidth, int rectHeight)
            : x(rectX), y(rectY), width(rectWidth), height(rectHeight) {}
    };

    // Why a building stopped existing. scenario-events' pillage rule pays only for the first:
    // a demolition, a cede and the buildings of a lost lord pay nothing, and that distinction
    // cannot be made at all unless the event carries it.
    enum RemovalCause {
        RC_DESTROYED = 0,
        RC_DEMOLISHED = 1,
        RC_CEDED = 2,
        RC_LORD_LOST = 3
    };

    enum Stance {
        STANCE_NORMAL = 0,
        STANCE_DEFENSIVE = 1,
        STANCE_AGGRESSIVE = 2
    };

    // The per-resolution viewport values the game fills in setupViewport: how much of the map is
    // drawn and where its middle is. smooth-zoom returns a shrunken one.
    struct Viewport {
        int tilesPerRow;
        int rows;
        int middleX;
        int middleY;
        int centreTileOffsetX;
        int centreTileOffsetY;
        int scrollSpeedX;
        int scrollSpeedY;

        Viewport()
            : tilesPerRow(0), rows(0), middleX(0), middleY(0),
              centreTileOffsetX(0), centreTileOffsetY(0), scrollSpeedX(0), scrollSpeedY(0) {}
    };

    enum ResampleFilter {
        RF_NONE = 0,
        RF_NEAREST = 1,
        RF_BILINEAR = 2
    };

    // How the map picture reaches the screen. The renderer runs the screen layers on the result,
    // so no module has to know whether a zoom module is present.
    struct Resample {
        Rect source;
        Rect destination;
        ResampleFilter filter;

        Resample() : filter(RF_NONE) {}
    };

    // A drawing surface handed to a layer subscriber: where the pixels are, how they are laid
    // out, and the scale a zoom module set. Deliberately not a class with drawing methods - a
    // module draws through bindings, which keeps the drawing code in one place.
    struct Surface {
        void* pixels;
        int width;
        int height;
        int pitch;
        int bytesPerPixel;
        int scaleNumerator;
        int scaleDenominator;

        Surface()
            : pixels(0), width(0), height(0), pitch(0), bytesPerPixel(0),
              scaleNumerator(1), scaleDenominator(1) {}
    };

}
}
