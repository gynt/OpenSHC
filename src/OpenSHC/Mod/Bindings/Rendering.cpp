/*
 * Bindings/Rendering.cpp - where the view is and how big it is.
 *
 * `smooth-zoom` is what wanted most of these. In UCP3 it found five separate screen-to-map
 * conversions by signature and detoured each one, because each was a copy of the same arithmetic
 * compiled into a different caller. The engine has one of them - `translateXYToTile` - and a
 * module that can ask it needs none of the five.
 */

#include "shc/mod/bind.hpp"

#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace {

int renderingScreenWidth()
{
    return OpenSHC::DAT_ViewportRenderState.screenPixelWidth;
}

int renderingScreenHeight()
{
    return OpenSHC::DAT_ViewportRenderState.screenPixelHeight;
}

/* Where the view's top-left corner is, in the window. A module drawing over the map needs it to
 * put anything in the right place. */
int renderingViewX()
{
    return OpenSHC::DAT_ViewportRenderState.windowX;
}

int renderingViewY()
{
    return OpenSHC::DAT_ViewportRenderState.windowY;
}

/* The tile under a screen position, through the engine's own conversion rather than a module's
 * copy of it. -1 where the position is not over the map at all. */
int renderingMapPositionAt(int screenX, int screenY)
{
    return OpenSHC::DAT_ViewportRenderState.translateXYToTile(screenX, screenY);
}

} // namespace

namespace OpenSHC {
namespace Mod {

    static shc::mod::Binding bScreenWidth
        = shc::mod::bind("Rendering.screenWidth", &renderingScreenWidth);
    static shc::mod::Binding bScreenHeight
        = shc::mod::bind("Rendering.screenHeight", &renderingScreenHeight);
    static shc::mod::Binding bViewCentreX
        = shc::mod::bind("Rendering.viewCentreX", &renderingViewX);
    static shc::mod::Binding bViewCentreY
        = shc::mod::bind("Rendering.viewCentreY", &renderingViewY);
    static shc::mod::Binding bMapPositionAt
        = shc::mod::bind("Rendering.mapPositionAt", &renderingMapPositionAt);

} // namespace Mod
} // namespace OpenSHC
