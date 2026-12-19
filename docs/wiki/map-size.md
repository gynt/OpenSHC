# The size of the map

The original game plays on a grid of 400 by 400 tiles. OpenSHC derives every number that depends on that size from
one build option, `OPENSHC_MAP_SIZE`, so that a build can use a larger grid. The default, 400, builds byte for byte
the same game as before the option existed. A larger grid compiles and links, but it does not make a playable game yet: what is
still missing is listed under [What a larger map still needs](#what-a-larger-map-still-needs).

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
  40. `Unit::pathPlanStart[400]`, `AttackInfo[201]`, `aiTribeIDs[200]` and the AIV's `steps[100][100]` are not the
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
    `pathFindingWithBuildingsIncluded`, the 400 steps of a unit's path plan;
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
- **Files of another grid.** Maps and saves store each layer by its `sizeof`, so the original's files have layers of
  another size. `readMapOrSavFile` compares the logic layer's size with its own. A map or saved game of the original's
  grid is converted: it is centred in the larger grid, as the original centres a 160 or 200 tile map in its own, so
  the tile at (x, y) moves to (x + 200, y + 200) at 800. Each tile layer is read into a buffer and copied row by row
  to its place (the pathfinding costs of section 1105 are nine planes); the tiles around it are zero, and the random
  layer gets random numbers there. The AI heat maps (1114), one cell per five by five tiles, move by 40 cells; the
  wildlife grid (1034) is left out, `prepareMap` rebuilds it. Then everything that holds a position moves: tile
  coordinates by 200, micro positions (eight per tile) by 1600, and tile numbers to their new tile.
  `convertOriginalGridObjects` moves the buildings, trees, rocks, units, entities, seagulls, moats, pitch ditches and
  climb data; `convertOriginalGridState` the attack information (1091), the players' entries, parade grounds,
  assembly points and AIV unit slots (1022), the keeps, animal spawns, signposts, move destinations and attack
  vectors of section 1023, the tribes' targets and rally points (1016) and the AIV build steps and wall locations
  (1107). A file of the original's grid, map or save, therefore keeps its size from section 1050 and plays as a 400
  map in the middle of the grid. A file of any other grid is not read: it still gives an empty map of the whole grid.

  Crusader DE did the same for its larger maps: it converts files older than its version 0xD2 with the same offset
  (`FUN_180046030` and `FUN_180046150` in CrusaderDE.dll). The conversion follows its list of fields, named by
  OpenSHC's structures, and adds a few it leaves out: a tower's `defensePointX`/`defensePointY`, a building's
  `gmOverlayTile` and `miscDisplayLayerTile`, the mercenary assembly points, the people lists of each player's attack
  information, a tribe's `attackTargetDestinationTile` and an AIV's keep position. DE's `MapAndTimeState` holds four
  more bytes before the signposts, so its offsets from there on are four higher than OpenSHC's; DE's section 1096 has
  no counterpart here. DE also gave the converted sections new IDs (1001 becomes 3003) to tell the formats apart;
  OpenSHC tells them apart by the logic layer's size and keeps the IDs.

At 800 this was tried in the game: a new map of the whole grid, edited in its far corners, saved and loaded again;
two keeps placed in the editor, so the map shows in the skirmish list as a two-player map with its keeps on the
preview; and a skirmish on it against an AI lord, who built a walled castle and recruited troops while the player
built a granary. An original map, Close Encounters, played as a skirmish against an AI lord: the keeps, stockpiles,
trees, rocks and animals stood in their places, and the lord built a walled castle, a quarry and orchards. A saved
game of the original's, Door01 (a game well under way with several AI castles), loaded with its castles, troops,
siege engines and workshops in place, and went on playing: fires burnt, units moved and a siege went on.

`VC_MAP_SURFACE_HEIGHT` (2076) is not the grid's: its uses clamp a screen y in two building renderers.

## What a larger map still needs

- **The map-size settings.** `MapSizes`, `MC_MAP_SIZE_*`, the editor's quick map-type change and the settings that
  depend on the map size, such as `getCastleBuildRangeForMapSize`, know only 100 to 400.
- **Narrow tile numbers and coordinates.** Some structures, commands and network packets keep a tile number or a
  coordinate in 16 bits or fewer. A tile number above 65535 or a coordinate above 32767 does not fit.
- **Network packets.** The resync commands grow with the grid: a chunk of a tile layer is 10024 bytes at 800, and the
  heat-map hashes are `OPENSHC_MAP_AI_CELLS_PER_SIDE` cells. Checked in the code, not in a game: a chunk and its
  eight bytes of header fit the packet's 60995 bytes and the 61100 bytes it is decoded into, and `transmitCommand`
  sends it guaranteed, which DirectPlay splits up. The heat-map hashes are 320 bytes at 800, the size
  `ShareDesyncedHashes` sets aside for them. The click commands send x and y in two bytes and tile numbers in four.
  A game between builds of different sizes cannot work.
