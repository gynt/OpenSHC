/*
 * Bindings/Rendering2.cpp - drawing, the camera, and the game's picture sheets.
 *
 * `map-render` offers modules a layer over the map picture, `map-png` draws pictures on it, and
 * `map-weather` draws a few hundred particles a frame. `smooth-zoom` moves the camera to keep the
 * point under the mouse in place while the view scales. `themed-buildings` and
 * `gmResourceModifier` replace the game's pictures with their own.
 *
 * The weather is the one that decides the shape of this. The original assembles its particle
 * loop, because the loop runs per particle per frame and no scripting language in UCP3 could be
 * inside it. Here the loop is the engine's: `drawParticles` takes the whole array at once, so the
 * module decides what the weather is and the engine draws it. That division is why map-weather is
 * a few hundred lines instead of a few thousand.
 *
 * A surface is an opaque pointer: a module receives one from the engine and hands it back
 * unexamined. There is nothing in it for a script to read - the pixels are the engine's - and
 * drawing goes through these functions, which keeps the drawing code in one place.
 */

#include <string.h>

#include "shc/mod/bind.hpp"

#include "OpenSHC/Mod/Types.hpp"

#include "OpenSHC/IO/Graphics/GmID.hpp"

#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace {

const int kGmSlots = 240;

/* The surface the map is drawn on, as a module's layer sees it. One object, refreshed each time
 * it is asked for: a layer runs inside the frame it was handed the surface for, so there is never
 * a second one in flight, and handing out a pointer to this is what keeps a layer from having to
 * ask the engine for the geometry out of band. */
OpenSHC::mod::Surface mapSurfaceObject;

void* renderingMapSurface()
{
    mapSurfaceObject.pixels = OpenSHC::DAT_TextureRenderCoreObject.currentRenderSurface;
    mapSurfaceObject.width = OpenSHC::DAT_ViewportRenderState.screenPixelWidth;
    mapSurfaceObject.height = OpenSHC::DAT_ViewportRenderState.screenPixelHeight;
    /* The game draws 16-bit colour, two bytes a pixel, one row after another. */
    mapSurfaceObject.bytesPerPixel = 2;
    mapSurfaceObject.pitch = mapSurfaceObject.width * 2;
    mapSurfaceObject.scaleNumerator = 1;
    mapSurfaceObject.scaleDenominator = 1;
    return &mapSurfaceObject;
}

/* How far from the middle of the view its edge is, in tiles. `map-weather` spawns its particles
 * across this, so that they stay with the map when the view scrolls rather than with the screen. */
int renderingViewTileSpan()
{
    /* In tiles: the view's width in pixels over the width of a tile, halved. A tile is 32 pixels
     * across at the game's own scale, which is the scale this answers in - a zoom module asks
     * the viewport for its own. */
    const int acrossInTiles = OpenSHC::DAT_ViewportRenderState.screenPixelWidth / 32;
    return acrossInTiles / 2;
}

/* Move the view by a number of tiles. `smooth-zoom` corrects the camera every frame while the
 * zoom glides, so that the tile under the mouse stays under it; without that the view slides
 * away from the pointer and the zoom feels like it is fighting the player. */
bool renderingMoveCamera(int dx, int dy)
{
    if (dx == 0 && dy == 0) {
        return false;
    }
    OpenSHC::DAT_ViewportRenderState.windowX += dx;
    OpenSHC::DAT_ViewportRenderState.windowY += dy;
    /* The game clamps the view itself on the next frame it draws, so a correction that would
     * take it off the map is simply not followed through - which is what the player sees as the
     * view stopping at the edge rather than the zoom refusing to glide. */
    return true;
}

/* A viewport a module asked the engine to build: the same table the game would have built for
 * that rectangle, which is what `smooth-zoom` answers `Rendering.setupViewport` with. One object,
 * because the point is answered once per frame and the engine reads it inside that call.
 *
 * Opaque to the module on purpose. A viewport is eight numbers that have to agree with one
 * another - how many tiles fit across, where the middle is, how fast a scroll moves - and a
 * module that built one field at a time would build an inconsistent one. It asks for the
 * viewport of a rectangle instead. */
OpenSHC::mod::Viewport viewportObject;

void* renderingViewportFor(int x, int y, int width, int height)
{
    if (width <= 0 || height <= 0) {
        return 0;
    }
    /* The game's own arithmetic, from setupViewport: a tile is 32 across and 16 down at the
     * game's scale, and the middle of the view is half its size. */
    viewportObject.tilesPerRow = width / 32;
    viewportObject.rows = height / 16;
    viewportObject.middleX = x + width / 2;
    viewportObject.middleY = y + height / 2;
    viewportObject.centreTileOffsetX = (width / 2) % 32;
    viewportObject.centreTileOffsetY = (height / 2) % 16;
    viewportObject.scrollSpeedX = 32;
    viewportObject.scrollSpeedY = 16;
    return &viewportObject;
}

/* Where on the map a point on the screen is, as a tile. Every "what is under the cursor" goes
 * through this - the marker pixel, the tile lookup, the wall cost bubble, the drag-select box -
 * which is why a zoom module can divide by its zoom once here instead of in five places. */
int inputMouseToMap(int screenX, int screenY)
{
    return OpenSHC::DAT_ViewportRenderState.translateXYToTile(screenX, screenY);
}

/* ------------------------------------------------------------- particles */

/* One particle, as the module's array holds it. The runtime flattens the module's table into
 * these; see shc_ui.cpp for why a table cannot cross the ABI itself. */
struct Particle {
    int x;
    int y;
    int sheet;    /* which picture sheet, as Textures.loadGmSheet answered */
    int sprite;   /* which picture in it */
    int alpha;    /* 0 or 255 for solid, between for blended */
};

int renderingDrawParticles(void* surface, void* particles, int count)
{
    if (surface == 0 || particles == 0 || count <= 0) {
        return 0;
    }
    const Particle* const items = (const Particle*)particles;
    int drawn = 0;
    for (int i = 0; i < count; ++i) {
        const Particle& p = items[i];
        if (p.sprite <= 0) {
            continue;
        }
        /* In map coordinates, so the engine converts: a particle belongs to the map and must
         * scroll with it, which is the whole reason the module works in tiles. */
        const int screenX = p.x - OpenSHC::DAT_ViewportRenderState.windowX;
        const int screenY = p.y - OpenSHC::DAT_ViewportRenderState.windowY;
        if (screenX < 0 || screenY < 0
            || screenX >= OpenSHC::DAT_ViewportRenderState.screenPixelWidth
            || screenY >= OpenSHC::DAT_ViewportRenderState.screenPixelHeight) {
            continue; /* off the screen: not drawn, and not an error */
        }
        /* The sheet is the module's own: the game has no weather and so no snow sheet, and a
         * module that draws snow has loaded one through Textures.loadGmSheet. */
        if (p.sheet < 0 || p.sheet >= kGmSlots) {
            continue;
        }
        if (p.alpha > 0 && p.alpha < 255) {
            OpenSHC::DAT_TextureRenderCoreObject.renderGMWithBlending(
                (OpenSHC::IO::Graphics::GmID) p.sheet, p.sprite, screenX, screenY, p.alpha);
        } else {
            OpenSHC::DAT_TextureRenderCoreObject.renderGM(
                (OpenSHC::DE::SHCDE::eGM) p.sheet, p.sprite, screenX, screenY);
        }
        ++drawn;
    }
    return drawn;
}

/* ------------------------------------------------------------- pictures */

/* ------------------------------------------------------- picture sheets */

/* The .tgx files a module has had drawn, so that drawing one every frame loads it once. Small
 * and fixed: a module draws a handful of markers, and one that wanted hundreds would be loading
 * a sheet rather than single pictures. */
struct LoadedGfx {
    char path[64];
    int index;
};

const int kGfxCache = 32;
LoadedGfx loadedGfx[kGfxCache];
int loadedGfxCount = 0;

int gfxIndexFor(const char* path)
{
    for (int i = 0; i < loadedGfxCount; ++i) {
        if (strcmp(loadedGfx[i].path, path) == 0) {
            return loadedGfx[i].index;
        }
    }
    return -1;
}

void rememberGfx(const char* path, int index)
{
    if (loadedGfxCount >= kGfxCache) {
        return; /* drawn, but looked up again next frame: slower, never wrong */
    }
    strncpy(loadedGfx[loadedGfxCount].path, path, 63);
    loadedGfx[loadedGfxCount].path[63] = 0;
    loadedGfx[loadedGfxCount].index = index;
    ++loadedGfxCount;
}

/* Which sheet a module's own file was loaded into, or -1. `gmResourceModifier` asks before it
 * loads, so that a sheet shared by two modules is loaded once. */
char loadedSheetNames[kGmSlots][64];

int texturesSlotForSheetName(const char* path)
{
    if (path == 0) {
        return -1;
    }
    for (int slot = 0; slot < kGmSlots; ++slot) {
        if (loadedSheetNames[slot][0] != 0 && strcmp(loadedSheetNames[slot], path) == 0) {
            return slot;
        }
    }
    return -1;
}

/* A sheet slot nothing is using. The game fills the low slots with its own sheets, so a module's
 * sheet goes above them; -1 when there is no room, which a module must report rather than
 * overwrite one of the game's own pictures. */
int texturesFindFreeGmSlot()
{
    for (int slot = kGmSlots - 1; slot >= 0; --slot) {
        if (loadedSheetNames[slot][0] == 0
            && OpenSHC::DAT_TextureRenderCoreObject.gmFileID != slot) {
            return slot;
        }
    }
    return -1;
}

bool texturesLoadGmSheet(const char* path, int slot)
{
    if (path == 0 || slot < 0 || slot >= kGmSlots) {
        return false;
    }
    OpenSHC::DAT_TextureRenderCoreObject.loadGMFile((OpenSHC::IO::Graphics::GmID)slot, (char*)path);
    strncpy(loadedSheetNames[slot], path, 63);
    loadedSheetNames[slot][63] = 0;
    return true;
}

int texturesGmSlotCount()
{
    return kGmSlots;
}

/* Draw a picture from a file a plugin supplies. `anchor` says what the given point means:
 * "centre" puts the picture's middle there, which is what a module marking a place on the map
 * wants, and "topLeft" its corner, which is what a module drawing on the screen wants.
 *
 * The file is loaded the first time it is drawn and kept: a module that draws the same marker
 * every frame must not load it every frame. Which loader is used follows the extension, because
 * the two are different formats and the game has a loader for each.
 *
 * Note for a reader coming from UCP3: the original map-png carries a PNG decoder written in Lua,
 * because the game loads its own sheets and nothing else. That is still true here - the
 * reimplementation has no PNG loader - so a module's pictures are .gm1 or .tgx files, and a .png
 * is refused rather than drawn as noise. framework/modules/map-png/engine/points.md says so.
 */
int renderingDrawPicture(void* surface, const char* path, int x, int y, const char* anchor)
{
    if (surface == 0 || path == 0 || path[0] == 0) {
        return 0;
    }

    const int length = (int) strlen(path);
    const bool isGm = length > 4 && strcmp(path + length - 4, ".gm1") == 0;
    const bool isTgx = length > 4 && strcmp(path + length - 4, ".tgx") == 0;
    if (!isGm && !isTgx) {
        return 0;
    }

    int drawX = x;
    int drawY = y;
    const bool centred
        = anchor == 0 || strcmp(anchor, "centre") == 0 || strcmp(anchor, "center") == 0;

    if (isTgx) {
        /* A .tgx is one picture, which the gfx loader keeps by index. */
        int gfx = gfxIndexFor(path);
        if (gfx < 0) {
            gfx = OpenSHC::DAT_TextureRenderCoreObject.loadGfxFile(path);
            if (gfx < 0) {
                return 0;
            }
            rememberGfx(path, gfx);
        }
        if (centred) {
            /* The loader knows the picture's size; the renderer reads it from the same place. */
            drawX -= OpenSHC::DAT_TextureRenderCoreObject.gmSizeOfProcessedPictures_0x44 / 2;
        }
        OpenSHC::DAT_TextureRenderCoreObject.renderLoadedGfx(gfx, drawX, drawY);
        return 1;
    }

    int slot = texturesSlotForSheetName(path);
    if (slot < 0) {
        slot = texturesFindFreeGmSlot();
        if (slot < 0 || !texturesLoadGmSheet(path, slot)) {
            return 0;
        }
    }
    if (centred) {
        const int size = OpenSHC::DAT_TextureRenderCoreObject.gmSizeOfProcessedPictures_0x44;
        if (size > 0) {
            drawX -= size / 2;
            drawY -= size / 2;
        }
    }
    OpenSHC::DAT_TextureRenderCoreObject.renderGM((OpenSHC::DE::SHCDE::eGM) slot, 0, drawX, drawY);
    return 1;
}

/* ------------------------------------------------- picture substitution */

/* One picture standing in for another, which is what `themed-buildings` does: an Arabian chapel
 * where the game would draw a European one. Kept as a list the renderer consults rather than by
 * overwriting the game's sheet, so that clearing it puts the game back exactly as it was - a
 * module that is turned off mid-game must not leave the wrong church standing. */
struct Substitution {
    int sheet;
    int picture;
    int withSheet;
    int withPicture;
};

const int kSubstitutions = 256;
Substitution substitutions[kSubstitutions];
int substitutionCount = 0;

bool renderingSubstitutePicture(int sheet, int picture, int withSheet, int withPicture)
{
    if (substitutionCount >= kSubstitutions) {
        return false;
    }
    Substitution& s = substitutions[substitutionCount++];
    s.sheet = sheet;
    s.picture = picture;
    s.withSheet = withSheet;
    s.withPicture = withPicture;
    return true;
}

bool renderingClearSubstitutions()
{
    substitutionCount = 0;
    return true;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    /* What the renderer asks before it draws a picture: is this one standing in for another?
     * Answers through its arguments so that the caller needs no second lookup. False - the usual
     * answer - costs a compare against zero. */
    bool pictureSubstitution(int sheet, int picture, int* withSheet, int* withPicture)
    {
        if (substitutionCount == 0) {
            return false;
        }
        for (int i = 0; i < substitutionCount; ++i) {
            if (substitutions[i].sheet == sheet && substitutions[i].picture == picture) {
                *withSheet = substitutions[i].withSheet;
                *withPicture = substitutions[i].withPicture;
                return true;
            }
        }
        return false;
    }

    static shc::mod::Binding bMapSurface
        = shc::mod::bind("Rendering.mapSurface", &renderingMapSurface);
    static shc::mod::Binding bViewTileSpan
        = shc::mod::bind("Rendering.viewTileSpan", &renderingViewTileSpan);
    static shc::mod::Binding bMoveCamera
        = shc::mod::bind("Rendering.moveCamera", &renderingMoveCamera);
    static shc::mod::Binding bDrawParticles
        = shc::mod::bind("Rendering.drawParticleBuffer", &renderingDrawParticles);
    static shc::mod::Binding bViewportFor
        = shc::mod::bind("Rendering.viewportFor", &renderingViewportFor);
    static shc::mod::Binding bMouseToMap = shc::mod::bind("Input.mouseToMap", &inputMouseToMap);
    static shc::mod::Binding bDrawPicture
        = shc::mod::bind("Rendering.drawPicture", &renderingDrawPicture);
    static shc::mod::Binding bSubstitutePicture
        = shc::mod::bind("Rendering.substitutePicture", &renderingSubstitutePicture);
    static shc::mod::Binding bClearSubstitutions
        = shc::mod::bind("Rendering.clearSubstitutions", &renderingClearSubstitutions);
    static shc::mod::Binding bSlotForSheetName
        = shc::mod::bind("Textures.slotForSheetName", &texturesSlotForSheetName);
    static shc::mod::Binding bFindFreeGmSlot
        = shc::mod::bind("Textures.findFreeGmSlot", &texturesFindFreeGmSlot);
    static shc::mod::Binding bLoadGmSheet
        = shc::mod::bind("Textures.loadGmSheet", &texturesLoadGmSheet);
    static shc::mod::Binding bGmSlotCount
        = shc::mod::bind("Textures.gmSlotCount", &texturesGmSlotCount);

} // namespace Mod
} // namespace OpenSHC
