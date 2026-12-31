# The size of the map

The original game plays on a grid of 400 by 400 tiles. OpenSHC derives every number that depends on that size from
one build option, `OPENSHC_MAP_SIZE`, so that a build can use a larger grid. The default, 400, builds byte for byte
the original game. A larger grid plays maps of its whole size, the original's maps in its middle, and, from 800 on, the
maps of Crusader Definitive Edition ("DE" below). What is still missing is listed under
[What a larger map still needs](#what-a-larger-map-still-needs).

The preset `BiggerMaps` builds a grid of 800 tiles with 10000 units (see [the unit limit](unit-limit.md)):
`build.bat BiggerMaps`.

## The grid and the diamond

The map is a diamond inside the square grid. With `HALF = SIZE / 2`, row `y < HALF` holds the `2 * (y + 1)` tiles
from `x = HALF - 1 - y` on, and the rows below the middle mirror the rows above it. The two middle rows, `HALF - 1`
and `HALF`, are the widest, at `SIZE` tiles each. The tiles are numbered row by row:

| tile | x | y |
|------|---|---|
| 0 | HALF - 1 (199) | 0 |
| 1 | HALF (200) | 0 |
| 2 | HALF - 2 (198) | 1 |
| 3 | HALF - 1 (199) | 1 |

There are `2 * HALF * (HALF + 1)` tiles, 80400 on the original's grid. That is the length of every per-tile layer in
`TileMapState` and its neighbours. A tile number comes from a position with
`DAT_ViewportRenderState.translationMatrix[y].addXgetTile + x`; the matrix has `SIZE + 1` rows.
`setTileSystemMemoryLookupArrays` fills it, and fills the per-grid-cell `DAT_BinaryTileMap400x400`, which is non-zero
for the cells inside the diamond. The inline copies of `xyAreValid` test a position against both:
`(uint)x > SIZE - 1 || (uint)y > SIZE - 1 || DAT_BinaryTileMap400x400[y * SIZE + x] == 0`.

Two coarser grids cover the same square:

- The **sectors** are 10 by 10 tiles, 40 to a side on the original's grid. The wildlife state keeps one entry per
  sector, and so does the 40 by 40 layer that `setChangedLayerZeroBasedOn40x40Layer` reads.
- The AI's **heat map** has cells of 5 by 5 tiles, 80 to a side on the original's grid.

The renderer looks tiles up by screen position in `screenPointToTileNumber`: eight leading entries, then one table of
`TILES` entries for each of the four orientations, then two more. A table's rows alternate between `HALF` and
`HALF + 1` tiles, so two screen rows hold `SIZE + 1` of them.

## The constants

`CMakeLists.txt` passes the option to the compiler. `src/precomp/CompileMacros.h` derives everything else from it:

| macro | 400 grid | meaning |
|-------|---------:|---------|
| `OPENSHC_MAP_SIZE` | 400 | the grid's width and height |
| `OPENSHC_MAP_SIZE_ORIGINAL` | 400 | the original's grid; the sizes the structure asserts check are its sizes |
| `OPENSHC_MAP_HALF` | 200 | half the grid |
| `OPENSHC_MAP_TILES_COUNT` | 80400 | the tiles of the diamond |
| `OPENSHC_MAP_GRID_SIZE` | 160000 | the cells of the grid |
| `OPENSHC_MAP_SECTOR_SIZE` | 10 | a sector's side in tiles |
| `OPENSHC_MAP_SECTORS_PER_SIDE` | 40 | the sectors along a side |
| `OPENSHC_MAP_AI_CELL_SIZE` | 5 | a heat-map cell's side in tiles |
| `OPENSHC_MAP_AI_CELLS_PER_SIDE` | 80 | the heat-map cells along a side |
| `OPENSHC_SCREEN_POINT_TABLE_START` | 8 | the leading entries of `screenPointToTileNumber` |
| `OPENSHC_SCREEN_POINT_TABLE_SIZE` | 80400 | one orientation's table |
| `OPENSHC_SCREEN_POINT_TABLES_SIZE` | 321610 | the whole of `screenPointToTileNumber` |
| `OPENSHC_SCREEN_POINT_ROW_PAIR` | 401 | the tiles in two screen rows |
| `OPENSHC_MAP_HASH_CHUNK_BYTES` | 2512 | one chunk of a tile layer in the desync hash and a resync command |

The enumerators that code already used take their values from these: `MC_MAP_XY_LIMIT`, `MC_MAP_XY_LIMIT_MIN_1`,
`MC_MAP_XY_LIMIT_INCLUSIVE`, `MC_MAP_TILES_COUNT`, `MC_MAP_TILES_COUNT_MIN_1` and `MC_MAP_SECTOR_SIZE` in
`MapConstants.hpp`, and `VC_SCREEN_POINT_TABLE_START`, `VC_SCREEN_POINT_TABLE_SIZE`, `VC_SCREEN_POINT_SHORT_ROW` and
`VC_SCREEN_POINT_LONG_ROW` in `ViewportConstants.hpp`.

New constants should be macros in `CompileMacros.h`, not enumerators or a header of their own. The reason is the
compiler: every enumerator or typedef a translation unit declares moves the numbers MSVC gives the symbols after it,
and those numbers reach its register allocator (see "The TU symbol count decides some register choices" in
`tools/compiler-internals/msvc-backend.md`). A header file the unit did not open before changes its code as well,
even one that holds only macros. Both were tried: new enumerators changed sixteen functions of the 400 build, and a
separate header of macros changed six. `CompileMacros.h` is part of the precompiled header, so every unit already
has it, and a `#define` declares nothing.

### What 400 does not mean

Not every 400 in the code is the grid:

- **The map sizes a game can be started with**, `MC_MAP_SIZE_100` to `MC_MAP_SIZE_400` and the `MapSizes` table of
  `DAT_TerrainDefinedData`, are game options. A smaller map is a smaller diamond in the middle of the same grid, with a
  border of `SIZE - mapSize` cells around it. The largest option stays 400, and the game starts on it, as it reads
  a map saved without a size as one; the code that means the grid, such as that border, uses `OPENSHC_MAP_SIZE`.
- **Screen and menu coordinates, timers, distances, counters and graphics numbers** that happen to be 400, 200, 80 or
  40. `AttackInfo[201]`, `aiTribeIDs[200]` and the AIV's `steps[100][100]` are not the
  grid either.
- **The data tables** of the `DAT_*DefinedData` globals hold the original's values.
- **Counts of things rather than tiles**: the moats, pitch ditches and climb data the desync hash covers in blocks,
  `HASH_Unknown2[9][40]`, the 32, 64 and 128 chunks per tile layer (the sizes of the hash arrays), and the 200 tiles
  `TroopValueState::decayTileMap1104Slice` handles a tick.

### The desync hash

The desync hash and the resync cover each tile layer in a fixed number of chunks, as many as the hash arrays in
`GameSynchronyState` have entries: 32 for a layer of bytes, 64 for one of shorts and 128 for the logic layer of ints.
What scales is the chunk: `OPENSHC_MAP_HASH_CHUNK_BYTES`, `TILES / 128 * 4` bytes, 2512 on the original's grid and
10024 at 800. A short layer's chunk holds half as many tiles and the logic layer's a quarter. The last tiles of a
layer fall in no chunk, 16 on the original's grid and 32 at 800, as in the original. A resync command
(`SendResyncCharLayer`, `ResyncShortLayer`, `SendResyncIntLayer`) carries one chunk and two parameters of 4 bytes,
and has to fit the 61000 bytes of `DAT_GameCommandFixedParameterLocation`; `CompileMacros.h` stops a build whose
chunk does not (a grid of about 1970 or more).

### Work spread over ticks

`TroopValueState::decayTileMap1104Slice` handles the tile layer in blocks of 200 tiles, one a tick, and starts over at
tile 0 after the last. The tile count is a multiple of 200 on grids of 400, 600, 800 and 1000, but not at 500
(125500 tiles): there the last block stops at the end of the layer. The check is compiled in only for such a grid, so
the 400 build is unchanged.

## Building at another size

The option has to be even, a multiple of 10 (so the sectors and heat-map cells fit a whole number of times) and at
least 400 (so every map-size option fits). `CompileMacros.h` stops the build otherwise.

Use a build directory of its own, so the 400 build stays as it is. A `CMakeUserPresets.json` in the repository root
(cmake reads it and git should not track it) can define one:

```json
{
  "version": 3,
  "configurePresets": [
    { "name": "Map800", "inherits": "RelWithDebInfo",
      "cacheVariables": { "CMAKE_BUILD_TYPE": "RelWithDebInfo", "OPENSHC_MAP_SIZE": "800" } }
  ],
  "buildPresets": [ { "name": "Map800", "inherits": "RelWithDebInfo", "configurePreset": "Map800" } ]
}
```

`cmakew --preset Map800` and `build.bat Map800` then build it in `build-Map800`. `build_parallel.py` builds it with
`OPENSHC_PRESET=Map800`.

The structures that hold map data assert their sizes, and the offsets in their comments are those of the original's
grid. The asserts only apply while `OPENSHC_MAP_SIZE` is `OPENSHC_MAP_SIZE_ORIGINAL`. reccmp compares only the 400
build with the original.

## How it was checked

- The 400 build is byte-identical to the build before the change, in `.text`, `.data` and `.rdata`.
- Builds at 500 and 800 compile and link.
- Their disassembly was compared function by function with the 400 build's. A constant that derives from the size
  differs between the 500 and the 800 build, so a leftover is a value of the 400 grid's family (200, 201, 398 to 402,
  the tile and grid counts and their multiples, 40, 80 and their squares, 2512, 3840) that a function holds in all
  three builds. Global addresses move with the larger arrays, so only immediates below the image base count.
- Every such leftover was looked up in the source. They are not the grid:
  - screen and menu coordinates, widths and font sizes of the interface (most of them);
  - timers, countdowns, distances and thresholds: `closestEnemyMicroDistance > 400` in the unit updates, the
    `countdown = 400` of `WallAndPitchState`, the seagulls' timers, `searchGeneration > 32000`
    (`PFC_SEARCH_GENERATION_LIMIT`), `highestPopularity = 8000`, a search distance of 400 in
    `pathFindingWithBuildingsIncluded` (since then the grid's size), the 400 bytes of a unit's path plan (since then an
    option);
  - unit, building and graphics numbers (`UT_*` compares, `gfxNumber = 400`, `animationFrame + 400`) and heights;
  - structure field offsets and the sizes of structures that are not per tile (`signpostsMapEdge`, 6400 bytes;
    `GameSynchronyState`'s per-player hash container, 3840 ints; a unit selection command of 402 bytes);
  - the counts of the previous section;
  - the map-size options (`MC_MAP_SIZE_200` and `MC_MAP_SIZE_400` compares and the startup map size);
  - the minimap's 200-pixel picture (`drawMinimap`, `renderMinimapTileColors` and their neighbours), which is the
    next level's.
- The functions a first scan of the 800 build listed, such as `buildRallyPointPathForTribe` (1600, 2500 and 6400
  sectors), `updateNofFpoints` and `setupMovementDirectionTranslationMatrix` (strides of 12800, 16000 and 25600
  bytes), `setTileSystemMemoryLookupArrays` (160000, 250000 and 640000 cells) and `focusOnTile`, change with the
  size in all their constants.

To repeat the scan after a change, build the 400 build and two at other sizes, and look for functions with a value
of the 400 grid's family in all three.

## A map of the whole grid

On a grid larger than the original's (`OPENSHC_MAP_SIZE` above 400), the game handles a map of the whole grid:

- **The map-size option.** The new-map size screen has a fifth button, for a map of `OPENSHC_MAP_SIZE` tiles.
- **The minimap.** The two minimap pictures (`MinimapViewState`) hold a pixel for each screen column of the grid,
  `MMC_BUFFER_ROW_BYTES` a row: 200 rows of 200 pixels on the original's grid, more on a larger one. The in-game
  minimap shows the original's scale and scrolls over a larger map. A preview (the load and skirmish lists) shows a
  map larger than 400 tiles by stepping through the picture, and converts the keep positions saved with it to its
  pixels.
- **The wildlife sectors.** The editor's map-type screen updated 40 rows of sectors, and the game one row a tick for
  40 ticks. Both now cover `OPENSHC_MAP_SECTORS_PER_SIDE` rows; on another grid the 40 ticks share them out.
- **The terrain renderer.** `renderMap` steps from one screen row of the screen-point table to the next by the row's
  length, which was written as 200 and 201. It is now `OPENSHC_MAP_HALF` and one more.
- **The file buffer.** Reading and writing a map's or a save's sections goes through a buffer of 6000000 bytes,
  enough for the original's grid. `OPENSHC_MAP_FILE_BUFFER_SIZE` adds room for the larger grid's tiles.
- **The stack.** `setTileSystemMemoryLookupArrays` builds the tile lookup in a local array of `SIZE * SIZE` ints:
  640 KB on the original's grid, 2.5 MB at 800, more than the original's stack of 1 MB. CMakeLists.txt links a
  build of another size with a stack that leaves the original's room beside that array (`/STACK`, 2.8 MB at 800).
  `UpgradeMapLogicToVersion_102` copies the logic layer to the stack too (640 KB at 800); it runs before the lookup
  is built, not inside it. Moving both arrays off the stack would remove the need.
- **Files of another grid** are converted, see [Maps and saved games of other sizes](#maps-and-saved-games-of-other-sizes).

At 800 this was tried in the game: a new map of the whole grid, edited in its far corners, saved and loaded again;
two keeps placed in the editor, so the map shows in the skirmish list as a two-player map with its keeps on the
preview; and a skirmish on it against an AI lord, who built a walled castle and recruited troops while the player
built a granary. An original map, Close Encounters, played as a skirmish against an AI lord: the keeps, stockpiles,
trees, rocks and animals stood in their places, and the lord built a walled castle, a quarry and orchards. A saved
game of the original's, Door01 (a game well under way with several AI castles), loaded with its castles, troops,
siege engines and workshops in place, and went on playing: fires burnt, units moved and a siege went on.

`VC_MAP_SURFACE_HEIGHT` (2076) is not the grid's: its uses clamp a screen y in two building renderers.

## The path planning

The original's path planning has limits of its own, written for a map of 400 tiles. On the original's grid they stay; a
larger grid takes numbers that suit it. All but the two `OPENSHC_PATH_SEARCH_*` are CMake options, for either grid.

| macro | 400 grid | 800 grid | meaning |
|-------|---------:|---------:|---------|
| `OPENSHC_PATH_PLAN_STEPS` | 800 | 1600 | the steps a unit plans ahead, two to a byte in `Unit::pathPlanStart` |
| `OPENSHC_MAX_AREAS` | 1000 | 4010 | the areas `updateSeparateAreaTileMap` tells apart |
| `OPENSHC_PATH_SEARCH_LIMIT` | 100000 | 401000 | the tiles a search visits, more than the grid has (DE: 400000) |
| `OPENSHC_PATH_SEARCH_DISTANCE` | 800 | 32000 | the path cost `findLinkageBasedPathOrWalkRadius` gives up at; a diagonal step costs two |
| `OPENSHC_CUTS_LONG_PATHS` | 0 | 1 | whether a path longer than the plan is walked in parts |
| `OPENSHC_FIX_AREA_LAYER` | 0 | 1 | whether the areas above number 255 are counted correctly |

Two more limits are the grid's size: the steps of a straight walk (`tracePathPlanToDestinationViaUnoccupiedTiles`) and
the distance an assassin looks for a way over walls (`pathFindingWithBuildingsIncluded`).

**Long paths.** The path is traced back from the destination. When the plan is full, the original stops there, so of a
longer path it keeps the steps nearest the destination and the unit takes them from where it stands. With
`OPENSHC_CUTS_LONG_PATHS` the plan keeps the steps nearest the unit instead, and `processUnitMove` plans the rest of the
way when they are done. The original's grid can have this with `OPENSHC_CUTS_LONG_PATHS=1`, but every player of a
multiplayer game then needs it.

**The area layer.** `updateSeparateAreaTileMap` numbers the areas of tiles that are connected, and whether a unit can get
somewhere is decided by comparing those numbers. It takes a tile without a number as the start of the next area, but the
original reads only the low byte of the number: a tile of area 256, 512 or 768 looks as if it had none. Each of its tiles
starts another area, which leaves an area in pieces that count as unconnected, and uses up the 1000 numbers, after which
the rest of the map has no area at all. The DE map Crater Lake has 420 areas: the original's count makes 633 of them, with
1416 pairs of connected tiles in different areas. DE reads the whole number as well. The original's grid can have the fix
with `OPENSHC_FIX_AREA_LAYER=1`, but every player of a multiplayer game then needs it.

## Where the AI looks for resources

An AI player looks for trees, stone, iron, oil and oases cell by cell on its heat map, starting at its campground. The
original stops after 40 cells, 200 tiles, which is half the width of its grid. On a larger grid that left an AI without
woodcutters once the trees nearby were cut. `OPENSHC_AI_SEARCH_DISTANCE` is that number of cells. It is half the grid's
width unless the CMake option of the same name sets another, so 80 cells at 800. 126 is the most
`HeatMap::searchDistance` has room for.

A woodcutter's hut needs a second change. The search scores a cell by its trees minus its distance, and the original
only takes a score above -100, which a cell with one tree misses from 39 cells on. A build that looks further than the
original has no such floor (`OPENSHC_AI_WOODCUTTER_SCORE_ABOVE`). Near trees still win over far ones, unless the far cell
has clearly more of them.

## Buildings, trees, moats and entities

A larger map has more of everything. `OPENSHC_MAX_BUILDINGS` and `OPENSHC_MAX_TREES` grow with the width of the grid (2000
on the original's, 4000 at 800), `OPENSHC_MAX_MOATS` with its area (16000 and 64000), and there are 6000 entities in place
of 3000. At 800 these are DE's numbers. The organism layer holds a tree's ID, or a rock's behind the trees'
(`OPENSHC_MAX_TREES` + the rock's ID), so the IDs of the rocks move with the number of trees. The lists of the buildings
each player notices, the hashes of the desync check and the buffers for packets and files grow with them.

## Maps and saved games of other sizes

A file says how large each of its sections is. `FilePackager/FileConversion.hpp` works out from that how many records a
section has and how they are laid out, and copies them into this build's structures; `FilePackager/GridConversion.hpp`
then moves the map to the middle of the grid. Builds with another grid or other limits than the original's read

- the original's files of every version,
- Crusader Extreme's,
- DE's, if the grid is 800 or larger,
- those of OpenSHC builds with a smaller grid or smaller limits.

A file of a larger grid, or one that uses more units, buildings, trees or moats than the build has slots for, gives an
empty map of the whole grid.

**The grid.** A map is centred in the larger grid, as the original centres a 160 or 200 tile map in its own: at 800 the
tile (x, y) of an original map moves to (x + 200, y + 200). Each tile layer is copied row by row to its place (the
pathfinding costs of section 1105 are nine planes); the tiles around it are zero, and the random layer gets random numbers
there. The AI heat maps (1114) move by whole cells of five tiles; the wildlife grid (1034) is left out, `prepareMap`
rebuilds it. Then everything that holds a position moves: tile coordinates, micro positions (eight per tile) and tile
numbers. `convertGridObjects` moves the buildings, trees, rocks, units, entities, seagulls, moats, pitch ditches and climb
data; `convertGridState` the attack information (1091), the players' entries, parade grounds, assembly points and AIV unit
slots (1022), the keeps, animal spawns, signposts, move destinations and attack vectors of section 1023, the tribes'
targets and rally points (1016) and the AIV build steps and wall locations (1107). The map keeps its size from section
1050 and plays as a 400 map in the middle of the grid. DE converts the original's files the same way (`FUN_180046030` and
`FUN_180046150` in CrusaderDE.dll); the conversion follows its list of fields and adds a few it leaves out: a tower's
`defensePointX`/`defensePointY`, a building's `gmOverlayTile` and `miscDisplayLayerTile`, the mercenary assembly points,
the people lists of each player's attack information, a tribe's `attackTargetDestinationTile` and an AIV's keep position.

**The versions of the original.** Older versions wrote less of the map and time state (1023): 262600 bytes up to version
170 and 27832 in version 161, in place of 262608. What is missing is at the end and counts as zero.

### Crusader Definitive Edition

DE's own maps have a grid of 800 tiles. The differences, from CrusaderDE.dll and maps of its versions 227 and 236:

- **The header** starts with -2 in place of -1. Its blocks are the original's with more fields: the name of the map is as
  long as the number in front of it says, and the description, if there is one, is UTF-16 text behind the preview picture,
  with its size after it and 1234567 in place of the number of a text.
- **The directory** has room for 200 sections (4036 bytes) in version 236 and for 150 in version 227.
- **The section IDs.** A section that became larger got a new ID, 1000, 2000 or 3000 higher: 1005, the height layer, is
  3005. A file can hold a section under more than one ID (1016 and 2016, the tribes); the last one counts.

| section | DE's ID | what differs |
|---------|---------|--------------|
| tile layers | 3003 to 3118 | 800 grid; the layers of pictures (1001, 1002, 1033) are not in the file and are worked out again |
| 1034 wildlife grid | 3934 | not read, rebuilt |
| 1013 buildings | 1013, 4013 | 2000 slots, 4000 in version 236 |
| 1014 trees | 1014 | 4000 slots, so the rocks start at 4000 in the organism layer |
| 1041 moats | 3041 | 64000 slots |
| 1015 units | 3015 | 10000 slots of the original's 1168 bytes |
| 1025 entities | 2025 | 6000 slots |
| 1016 tribes | 2016 | 4500 slots of 1672 bytes, with a bitmask of 10000 units |
| 1099 hotkey groups | 3099 | 10000 entries |
| 1022 players | 2022 | 22588 bytes: the original's record and larger copies of some lists behind it |
| 1023 map and time state | 1023 | in version 236 one more int in front of `armySizeLimit`; a longer table of starting troops |
| 1105 path costs | 3105, 4105 | shorts in version 236 |
| 1114 AI heat maps | 1114 | 800 grid |

- **What the original does not have**, such as DE's new animals (units 87 and 88), building 109 and entity 50, is taken off
  the map. DE's other sections are left out.

### How it was checked

The maps Archipelago, Back to Back, Crater Lake (version 227), Confusing Cliffs and TriRiver Island (version 236) were
loaded in the exe, on their own and as skirmishes against up to seven AI lords for up to 3000 ticks. Every unit and building
stood on the tile its coordinates give, every tree and rock was the organism of its tile, connected tiles were in the same
area, and the terrain and the minimap looked like DE's preview. A skirmish with 512 units was saved and loaded again. Maps
of the original's versions 161, 168 and 170 and of Crusader Extreme were loaded the same way, at 800 and on the original's
grid with 10000 units. A path of 858 steps was walked to its end with a plan of 400 steps, in three parts. These runs drove
the game's functions directly, without its menus.

## Multiplayer

The commands that repair a desync carry whole records, rows of the grids and the hashes of everything, so they grow with
the structures, up to 134788 bytes for the hashes at 800 tiles and 10000 units. `OPENSHC_COMMAND_BUFFER_SIZE` is that of
the largest, and `OPENSHC_PACKET_BYTES` leaves room for a packet that the compression makes larger. DirectPlay sends
packets of this size.

Only builds of the same sizes can play together. `OPENSHC_MULTIPLAYER_VERSION` is the original's version number for the
original's sizes and another for each other combination, so the lobby's version check does not let players with
different builds get ready.

This was tried with two instances on one computer, connected through DirectPlay's TCP/IP, with their game loop driven by a
test in place of the menus: two players and two to six AI lords on Crater Lake and Confusing Cliffs at 800, and on Close
Encounters on the original's grid with 10000 units, for up to 5000 ticks. The hashes of both games were the same at every
check. One game then spoiled its units, buildings, trees, entities, tribes, moats, heat maps, map and time state and
heights in the slots the original does not have: the games noticed at the next check, resynchronised in under half a second
and stayed the same from then on. Sending a map to a player who does not have it was not tried.

## What a larger map still needs

- **The map-size settings.** `MapSizes`, `MC_MAP_SIZE_*`, the editor's quick map-type change and the settings that
  depend on the map size, such as `getCastleBuildRangeForMapSize`, know only 100 to 400.
- **DE's additions.** Its new units, animals and buildings, and the rules that came with them, do not exist here. Files are
  written in the original's format, with the original's section IDs, which DE does not read at this size.
