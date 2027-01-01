#ifndef COMPILE_MACROS
#define COMPILE_MACROS

// fail if none or both are defined
#if !defined(OPEN_SHC_DLL) && !defined(OPEN_SHC_EXE)
#error "Either OPEN_SHC_DLL or OPEN_SHC_EXE must be defined!"
#elif defined(OPEN_SHC_DLL) && defined(OPEN_SHC_EXE)
#error "Only one of OPEN_SHC_DLL or OPEN_SHC_EXE can be defined!"
#endif

// The definition of a header function of cmake/function-visibility.txt: one the original defined in a header. Release
// builds #include its .cpp into every unit that sees it, so it must be `inline` there. Without the units (Debug
// builds) every .cpp is its own translation unit, an `inline` body that no function of its own file uses is never
// emitted, and the callers would not link; the .cpp then gives an ordinary definition.
#ifdef OPENSHC_FUNCTION_VISIBILITY_UNITS
#define HEADER_INLINE inline
#else
#define HEADER_INLINE
#endif

// The section for constants that nothing reads and the original does not have, but the compiler emits. In the Original
// preset the linker drops them: it takes no section named .debug into the exe. With /DEBUG that name gives an exe
// mt.exe cannot add the manifest to, so in other builds they go to the end of .rdata, where they move nothing.
#ifdef OPENSHC_ORIGINAL_LAYOUT
#define UNUSED_CONSTANTS_SECTION ".debug$z"
#else
#define UNUSED_CONSTANTS_SECTION ".edata$z"
#endif

// The size of the map, and everything derived from it: see docs/wiki/map-size.md.
//
// These are macros, not enumerators, and they are here rather than in a header of their own, on purpose. Every
// enumerator or typedef a translation unit declares moves the numbers MSVC gives the symbols after it, and those
// numbers reach its register allocator (see "The TU symbol count decides some register choices" in
// tools/compiler-internals/msvc-backend.md): new enumerators in the map headers changed the code of sixteen functions.
// A #define declares nothing, but a header file a translation unit did not open before changes code as well (six
// functions), so the macros live in this header, which every translation unit already has through the precompiled
// header. MapConstants.hpp and ViewportConstants.hpp keep their enumerators and take their values from here.

// The width and height of the square grid the map is a diamond in. The original's is 400; CMakeLists.txt sets it
// from the OPENSHC_MAP_SIZE option.
#ifndef OPENSHC_MAP_SIZE
#define OPENSHC_MAP_SIZE 400
#endif

// The original's grid. The sizes asserted for the structures that hold map data, and the offsets in their comments,
// are those of this grid, so those asserts only apply while OPENSHC_MAP_SIZE is the same.
#define OPENSHC_MAP_SIZE_ORIGINAL 400

// The map is the diamond inside the grid: row y < HALF holds the 2 * (y + 1) tiles from x = HALF - 1 - y on, and the
// rows below mirror the rows above. Tile 0 is (HALF - 1, 0), tile 1 is (HALF, 0), tile 2 is (HALF - 2, 1). The two
// middle rows, HALF - 1 and HALF, are the widest.
#define OPENSHC_MAP_HALF (OPENSHC_MAP_SIZE / 2)
// the tiles of the diamond, numbered row by row
#define OPENSHC_MAP_TILES_COUNT (2 * OPENSHC_MAP_HALF * (OPENSHC_MAP_HALF + 1))
// one entry per cell of the grid, inside the diamond or not
#define OPENSHC_MAP_GRID_SIZE (OPENSHC_MAP_SIZE * OPENSHC_MAP_SIZE)

// the sectors of 10 x 10 tiles along one side of the grid
#define OPENSHC_MAP_SECTOR_SIZE 10
#define OPENSHC_MAP_SECTORS_PER_SIDE (OPENSHC_MAP_SIZE / OPENSHC_MAP_SECTOR_SIZE)
// the cells of 5 x 5 tiles of the AI's building heat map along one side of the grid
#define OPENSHC_MAP_AI_CELL_SIZE 5
#define OPENSHC_MAP_AI_CELLS_PER_SIDE (OPENSHC_MAP_SIZE / OPENSHC_MAP_AI_CELL_SIZE)
// how many of these cells from its campground the AI looks for trees, stone, iron, oil and oases: half the grid's width,
// as in the original. HeatMap::searchDistance, a signed byte, holds one more.
#ifndef OPENSHC_AI_SEARCH_DISTANCE
#if OPENSHC_MAP_AI_CELLS_PER_SIDE / 2 > 126
#define OPENSHC_AI_SEARCH_DISTANCE 126
#else
#define OPENSHC_AI_SEARCH_DISTANCE (OPENSHC_MAP_AI_CELLS_PER_SIDE / 2)
#endif
#endif
#define OPENSHC_AI_SEARCH_DISTANCE_ORIGINAL 40
#if OPENSHC_AI_SEARCH_DISTANCE < 1 || OPENSHC_AI_SEARCH_DISTANCE > 126
#error "OPENSHC_AI_SEARCH_DISTANCE has to be from 1 to 126"
#endif
// findAppropriateWoodCutterGridLocation only takes a cell that scores more than this. Every cell of distance costs
// AIVWS_DISTANCE_WEIGHT points, so the original's number rules out a cell with few trees from about 40 cells on.
#if OPENSHC_AI_SEARCH_DISTANCE > OPENSHC_AI_SEARCH_DISTANCE_ORIGINAL
#define OPENSHC_AI_WOODCUTTER_SCORE_ABOVE -10000
#else
#define OPENSHC_AI_WOODCUTTER_SCORE_ABOVE -100
#endif

// A screen-point table lists the tiles of one orientation in screen order, in rows that alternate between HALF and
// HALF + 1 tiles (VC_SCREEN_POINT_SHORT_ROW and VC_SCREEN_POINT_LONG_ROW), so a pair of them, the step between two
// screen rows of VC_TILE_PIXEL_HEIGHT, holds SIZE + 1. The four orientations' tables follow eight leading entries
// (VC_SCREEN_POINT_TABLE_START) and are followed by two more.
#define OPENSHC_SCREEN_POINT_ROW_PAIR (2 * OPENSHC_MAP_HALF + 1)
#define OPENSHC_SCREEN_POINT_TABLE_START 8
#define OPENSHC_SCREEN_POINT_TABLE_SIZE OPENSHC_MAP_TILES_COUNT
#define OPENSHC_SCREEN_POINT_TABLES_SIZE (OPENSHC_SCREEN_POINT_TABLE_START + 4 * OPENSHC_SCREEN_POINT_TABLE_SIZE + 2)

// The desync hash and the resync cover every tile layer in a fixed number of chunks, as many as the hash arrays of
// GameSynchronyState have entries: 32 for a layer of bytes, 64 for one of shorts and 128 for the logic layer of ints.
// A chunk is this many bytes, 2512 on the original's grid; the last tiles of a layer (16 there) are in none. A resync
// command carries one chunk and two parameters of 4 bytes.
#define OPENSHC_MAP_HASH_CHUNK_BYTES (OPENSHC_MAP_TILES_COUNT / 128 * 4)

// Maps and saves are read and written through a buffer that holds every section of the file (OPENSHC_FILE_BUFFER_SIZE
// below). The tile layers take 39 bytes a tile uncompressed, so each tile a larger grid adds to the original's 80400
// makes it 40 bytes larger.
#define OPENSHC_MAP_FILE_BUFFER_GROWTH ((OPENSHC_MAP_TILES_COUNT - 80400) * 40)

// The path planning (docs/wiki/map-size.md, "The path planning"). The original's numbers suit its grid and stay with it;
// a larger grid gets its share. CMakeLists.txt has an option for each of the first four, for either grid.
//
// The steps a unit's path plan holds (Unit::pathPlanStart), two to a byte: twice the grid's width, as in the original.
#ifndef OPENSHC_PATH_PLAN_STEPS
#define OPENSHC_PATH_PLAN_STEPS (2 * OPENSHC_MAP_SIZE)
#endif
#define OPENSHC_PATH_PLAN_STEPS_ORIGINAL 800
#define OPENSHC_PATH_PLAN_BYTES (OPENSHC_PATH_PLAN_STEPS / 2)
#define OPENSHC_UNIT_BYTES_ORIGINAL 1168
#define OPENSHC_UNIT_BYTES                                                                                             \
    (OPENSHC_UNIT_BYTES_ORIGINAL + OPENSHC_PATH_PLAN_BYTES - OPENSHC_PATH_PLAN_STEPS_ORIGINAL / 2)

// The areas updateSeparateAreaTileMap counts, area 0 included; the tiles of any further area stay without one. An area
// ID is a short.
#ifndef OPENSHC_MAX_AREAS
#if OPENSHC_MAP_SIZE == OPENSHC_MAP_SIZE_ORIGINAL
#define OPENSHC_MAX_AREAS 1000
#else
#define OPENSHC_MAX_AREAS (OPENSHC_MAP_TILES_COUNT / 80)
#endif
#endif

// Whether the count of the areas reads an area's whole ID, not only its low byte as the original does, and whether a
// path longer than a unit's plan is walked in parts.
#ifndef OPENSHC_FIX_AREA_LAYER
#define OPENSHC_FIX_AREA_LAYER (OPENSHC_MAP_SIZE != OPENSHC_MAP_SIZE_ORIGINAL)
#endif
#ifndef OPENSHC_CUTS_LONG_PATHS
#define OPENSHC_CUTS_LONG_PATHS (OPENSHC_MAP_SIZE != OPENSHC_MAP_SIZE_ORIGINAL)
#endif

// The tiles a search for a path visits, more than the grid has, and the path cost it gives up at, where a straight step
// costs one and a diagonal one two. Another grid's cost only has to fit the short CertainPathLayer keeps it in.
#if OPENSHC_MAP_SIZE == OPENSHC_MAP_SIZE_ORIGINAL
#define OPENSHC_PATH_SEARCH_LIMIT 100000
#define OPENSHC_PATH_SEARCH_DISTANCE 800
#else
#define OPENSHC_PATH_SEARCH_LIMIT (OPENSHC_MAP_TILES_COUNT / 4 * 5)
#define OPENSHC_PATH_SEARCH_DISTANCE 32000
#endif

#if OPENSHC_PATH_PLAN_STEPS % 8 != 0 || OPENSHC_PATH_PLAN_STEPS < OPENSHC_PATH_PLAN_STEPS_ORIGINAL                     \
    || OPENSHC_PATH_PLAN_STEPS > 32000
#error "OPENSHC_PATH_PLAN_STEPS has to be a multiple of 8 from 800 to 32000"
#endif
#if OPENSHC_MAX_AREAS < 1000 || OPENSHC_MAX_AREAS > 32767
#error "OPENSHC_MAX_AREAS has to be from 1000 to 32767"
#endif

// The diamond needs an even grid and the sectors and heat-map cells a whole number of them per side. The map sizes a
// game can be started with go up to 400 (MC_MAP_SIZE_400), and they have to fit.
#if OPENSHC_MAP_SIZE % 10 != 0
#error "OPENSHC_MAP_SIZE has to be a multiple of 10"
#endif
#if OPENSHC_MAP_SIZE < 400
#error "OPENSHC_MAP_SIZE has to be at least 400"
#endif
// a resync command has to fit GameSynchronyState::DAT_GameCommandFixedParameterLocation (61000 bytes)
#if OPENSHC_MAP_HASH_CHUNK_BYTES + 8 > 61000
#error "OPENSHC_MAP_SIZE is too large for a resync command to carry a chunk of a tile layer"
#endif

// The unit limit, and everything derived from it: see docs/wiki/unit-limit.md.
//
// These are macros, not enumerators, and they are here rather than in a header of their own, on purpose. Every
// enumerator or typedef a translation unit declares moves the numbers MSVC gives the symbols after it, and those
// numbers reach its register allocator (see "The TU symbol count decides some register choices" in
// tools/compiler-internals/msvc-backend.md). A #define declares nothing, but a header file a translation unit did not
// open before changes code as well, so the macros live in this header, which every translation unit already has
// through the precompiled header.

// Stronghold Crusader Extreme raised the unit limit to 10000 and kept the tribes and the noticed enemies
// (CMakePresets.json), doubled the entities, and sized the rest its own way: the packets of the original, which the
// hashes shared after a desync no longer fit in, the original's 18 parts of the desync check, each larger by its share
// of the enemies' unique IDs, and the original's buffer for maps and saves.
#ifdef OPENSHC_EXTREME
#define OPENSHC_MAX_ENTITIES 6000
#define OPENSHC_COMMAND_BUFFER_SIZE 61000
#define OPENSHC_MAP_AND_TIME_SYNC_PART_BYTES 29566
#define OPENSHC_FILE_BUFFER_SIZE (6000000 + OPENSHC_MAP_FILE_BUFFER_GROWTH)
#endif

// The unit slots. The original has 2500, slot 0 unused; CMakeLists.txt sets it from the OPENSHC_MAX_UNITS option.
#ifndef OPENSHC_MAX_UNITS
#define OPENSHC_MAX_UNITS 2500
#endif
#define OPENSHC_MAX_UNITS_ORIGINAL 2500

// Whether the armies in a skirmish or multiplayer game share the original's number of soldiers, 2400 for 2500 unit slots
// (Crusader Extreme's 9900 for 10000), or only the unit slots limit them.
#ifndef OPENSHC_SHARED_ARMY_LIMIT
#ifdef OPENSHC_EXTREME
#define OPENSHC_SHARED_ARMY_LIMIT 1
#else
#define OPENSHC_SHARED_ARMY_LIMIT (OPENSHC_MAX_UNITS == OPENSHC_MAX_UNITS_ORIGINAL)
#endif
#endif

// The units that can stand on one tile. Beyond 2000 the original's setMoveDelayForUnitsOnSameTiles breaks the tile's list
// of units, which crashes the game or never ends. With more unit slots an army on its way can get there.
#if OPENSHC_MAX_UNITS == OPENSHC_MAX_UNITS_ORIGINAL                                                                        || (defined(OPENSHC_EXTREME) && OPENSHC_MAP_SIZE == OPENSHC_MAP_SIZE_ORIGINAL)
#define OPENSHC_UNITS_PER_TILE 2000
#else
#define OPENSHC_UNITS_PER_TILE OPENSHC_MAX_UNITS
#endif

// The tribes, the groups the units move and fight in. The original has one per two unit slots, 1250.
#ifndef OPENSHC_MAX_TRIBES
#define OPENSHC_MAX_TRIBES (OPENSHC_MAX_UNITS / 2)
#endif
#define OPENSHC_MAX_TRIBES_ORIGINAL 1250

// The enemy units a player notices: recomputeTroopValuesForPlayer lists them, and the units look for a target among
// them. Once the list is full, further enemies replace random entries. The original lists 2500, one per unit slot.
#ifndef OPENSHC_MAX_NOTICED_ENEMIES
#define OPENSHC_MAX_NOTICED_ENEMIES OPENSHC_MAX_UNITS
#endif
#define OPENSHC_MAX_NOTICED_ENEMIES_ORIGINAL 2500
// The map and time state keeps the unique ID of each noticed enemy in a list of one entry per unit slot, which has to
// hold the noticed enemies as well. Crusader Extreme notices 2500 enemies but has an entry for each of its 10000 units.
#define OPENSHC_NOTICED_ENEMY_UID_SLOTS                                                                                \
    (OPENSHC_MAX_NOTICED_ENEMIES > OPENSHC_MAX_UNITS ? OPENSHC_MAX_NOTICED_ENEMIES : OPENSHC_MAX_UNITS)

// The entities: projectiles, fires, smoke and the other things on the map that are not units or buildings. The
// original has 3000, entity 0 unused.
#ifndef OPENSHC_MAX_ENTITIES
#if OPENSHC_MAP_SIZE == OPENSHC_MAP_SIZE_ORIGINAL
#define OPENSHC_MAX_ENTITIES 3000
#else
#define OPENSHC_MAX_ENTITIES 6000
#endif
#endif
#define OPENSHC_MAX_ENTITIES_ORIGINAL 3000

// The buildings, trees and moat tiles, which a larger map has more of: see docs/wiki/map-size.md. Slot 0 of each is
// unused. The numbers of a larger grid are those of Crusader DE at 800. A tile's OrganismLayer holds the ID of its tree,
// or that of its rock behind the trees' (OPENSHC_MAX_TREES + the rock's ID), so the two have to fit a short together.
#define OPENSHC_MAX_BUILDINGS_ORIGINAL 2000
#define OPENSHC_MAX_TREES_ORIGINAL 2000
#define OPENSHC_MAX_MOATS_ORIGINAL 16000
#ifndef OPENSHC_MAX_BUILDINGS
#define OPENSHC_MAX_BUILDINGS (OPENSHC_MAP_SIZE / 100 * 500)
#endif
#ifndef OPENSHC_MAX_TREES
#define OPENSHC_MAX_TREES (OPENSHC_MAP_SIZE / 100 * 500)
#endif
#ifndef OPENSHC_MAX_MOATS
#define OPENSHC_MAX_MOATS (OPENSHC_MAP_SIZE / 100 * OPENSHC_MAP_SIZE / 100 * 1000)
#endif
#if OPENSHC_MAX_BUILDINGS < OPENSHC_MAX_BUILDINGS_ORIGINAL || OPENSHC_MAX_BUILDINGS > 32767
#error "OPENSHC_MAX_BUILDINGS has to be from 2000 to 32767"
#endif
#if OPENSHC_MAX_TREES < OPENSHC_MAX_TREES_ORIGINAL || OPENSHC_MAX_TREES > 28767
#error "OPENSHC_MAX_TREES has to be from 2000 to 28767"
#endif
#if OPENSHC_MAX_MOATS < OPENSHC_MAX_MOATS_ORIGINAL || OPENSHC_MAX_MOATS % 100 != 0
#error "OPENSHC_MAX_MOATS has to be a multiple of 100, at least 16000"
#endif

// Whether all limits are the original's. The sizes asserted for the structures that hold units, tribes, enemies,
// entities and lists of buildings, and the offsets in their comments, are the original's, so those asserts only apply
// then.
#define OPENSHC_UNIT_LIMIT_IS_ORIGINAL                                                                                 \
    (OPENSHC_MAX_UNITS == OPENSHC_MAX_UNITS_ORIGINAL && OPENSHC_MAX_TRIBES == OPENSHC_MAX_TRIBES_ORIGINAL              \
        && OPENSHC_MAX_NOTICED_ENEMIES == OPENSHC_MAX_NOTICED_ENEMIES_ORIGINAL                                         \
        && OPENSHC_MAX_ENTITIES == OPENSHC_MAX_ENTITIES_ORIGINAL                                                       \
        && OPENSHC_MAX_BUILDINGS == OPENSHC_MAX_BUILDINGS_ORIGINAL && OPENSHC_MAX_TREES == OPENSHC_MAX_TREES_ORIGINAL  \
        && OPENSHC_MAX_MOATS == OPENSHC_MAX_MOATS_ORIGINAL && OPENSHC_UNIT_BYTES == OPENSHC_UNIT_BYTES_ORIGINAL)

// Whether maps and saved games of other sizes are converted as they are read (FilePackager/FileConversion.hpp): those of
// the original, Crusader Extreme and Crusader DE, and of builds with smaller limits. Crusader Extreme reads its own files,
// of its own limits, as they are.
#ifdef OPENSHC_EXTREME
#define OPENSHC_CONVERTS_FILES (OPENSHC_MAP_SIZE != OPENSHC_MAP_SIZE_ORIGINAL)
#else
#define OPENSHC_CONVERTS_FILES (OPENSHC_MAP_SIZE != OPENSHC_MAP_SIZE_ORIGINAL || !OPENSHC_UNIT_LIMIT_IS_ORIGINAL)
#endif

// A selection, and the units of a tribe, are a bitmask of one bit per unit slot in words of 16 bits. The original's
// 200 words hold 3200 bits, more than its 2500 slots.
#define OPENSHC_UNIT_BITMASK_WORDS_ORIGINAL 200
#ifdef OPENSHC_UNIT_BITMASK_WORDS
#elif (OPENSHC_MAX_UNITS + 15) / 16 > OPENSHC_UNIT_BITMASK_WORDS_ORIGINAL
#define OPENSHC_UNIT_BITMASK_WORDS ((OPENSHC_MAX_UNITS + 15) / 16)
#else
#define OPENSHC_UNIT_BITMASK_WORDS OPENSHC_UNIT_BITMASK_WORDS_ORIGINAL
#endif

// A command for a later tick keeps its parameters in its GameCommand, which has 1260 bytes for them. The largest is
// the selection command: the selection's bitmask and two bytes more.
#ifdef OPENSHC_GAME_COMMAND_PARAMETERS_SIZE
#elif OPENSHC_UNIT_BITMASK_WORDS * 2 + 2 > 1260
#define OPENSHC_GAME_COMMAND_PARAMETERS_SIZE (OPENSHC_UNIT_BITMASK_WORDS * 2 + 2)
#else
#define OPENSHC_GAME_COMMAND_PARAMETERS_SIZE 1260
#endif

// The desync check hashes the map and time state from its syncedStateBase on in parts of 14566 bytes, 18 of them and a
// last one of 16 bytes in the original. The enemy lists in it make it larger.
#define OPENSHC_MAP_AND_TIME_SYNCED_BYTES                                                                              \
    (262204 + 9 * 4 * (OPENSHC_NOTICED_ENEMY_UID_SLOTS - OPENSHC_MAX_NOTICED_ENEMIES_ORIGINAL)                         \
        + 9 * 2 * 4 * (OPENSHC_MAX_BUILDINGS - OPENSHC_MAX_BUILDINGS_ORIGINAL))
#ifndef OPENSHC_MAP_AND_TIME_SYNC_PART_BYTES
#define OPENSHC_MAP_AND_TIME_SYNC_PART_BYTES 14566
#endif
#define OPENSHC_MAP_AND_TIME_SYNC_PARTS (OPENSHC_MAP_AND_TIME_SYNCED_BYTES / OPENSHC_MAP_AND_TIME_SYNC_PART_BYTES)
#define OPENSHC_MAP_AND_TIME_SYNC_LAST_PART_BYTES                                                                      \
    (OPENSHC_MAP_AND_TIME_SYNCED_BYTES % OPENSHC_MAP_AND_TIME_SYNC_PART_BYTES)

// An immediate command keeps its parameters in GameSynchronyState's buffer of 61000 bytes, and goes out in a packet
// of the same size. The largest are the hashes a player shares after a desync, 60592 bytes in the original, which
// hold one for every unit slot, every tribe and every part of the map and time state; the next largest is a resync of
// one player's data, which holds the enemy list.
#define OPENSHC_SHARED_HASHES_GROWTH                                                                                   \
    (4 * (OPENSHC_MAX_UNITS - OPENSHC_MAX_UNITS_ORIGINAL) + 4 * (OPENSHC_MAX_TRIBES - OPENSHC_MAX_TRIBES_ORIGINAL)     \
        + 4 * (OPENSHC_MAX_BUILDINGS - OPENSHC_MAX_BUILDINGS_ORIGINAL)                                                 \
        + 4 * (OPENSHC_MAX_TREES - OPENSHC_MAX_TREES_ORIGINAL)                                                         \
        + 4 * (OPENSHC_MAP_AI_CELLS_PER_SIDE - 80)                                                                     \
        + 4 * (OPENSHC_MAX_ENTITIES - OPENSHC_MAX_ENTITIES_ORIGINAL)                                                   \
        + 4 * (OPENSHC_MAX_MOATS - OPENSHC_MAX_MOATS_ORIGINAL) / 100 + 4 * (OPENSHC_MAP_AND_TIME_SYNC_PARTS - 18))
#define OPENSHC_PLAYER_DATA_RESYNC_BYTES                                                                               \
    (14840 + 2 * (OPENSHC_MAX_NOTICED_ENEMIES - OPENSHC_MAX_NOTICED_ENEMIES_ORIGINAL))
#ifdef OPENSHC_COMMAND_BUFFER_SIZE
#elif OPENSHC_PLAYER_DATA_RESYNC_BYTES > 61000 + OPENSHC_SHARED_HASHES_GROWTH
#define OPENSHC_COMMAND_BUFFER_SIZE OPENSHC_PLAYER_DATA_RESYNC_BYTES
#else
#define OPENSHC_COMMAND_BUFFER_SIZE (61000 + OPENSHC_SHARED_HASHES_GROWTH)
#endif

// The packet such a command goes out in. It is compressed, but one with few repeated bytes grows: a run of three takes
// three bytes and splits the bytes around it, each part of which takes two more, so in the worst case four bytes become
// six. The original leaves no room for that.
#if OPENSHC_COMMAND_BUFFER_SIZE > 61000
#define OPENSHC_PACKET_BYTES (OPENSHC_COMMAND_BUFFER_SIZE / 2 * 3 + 100)
#else
#define OPENSHC_PACKET_BYTES OPENSHC_COMMAND_BUFFER_SIZE
#endif

// The version players announce to each other in the lobby, which only starts a game if all are the same. The original's
// is 2752588; a build whose structures, path planning, AI search or army limit differ takes another, as it cannot play
// with the original.
#if OPENSHC_MAP_SIZE == OPENSHC_MAP_SIZE_ORIGINAL && OPENSHC_UNIT_LIMIT_IS_ORIGINAL && OPENSHC_MAX_AREAS == 1000       \
    && !OPENSHC_FIX_AREA_LAYER && !OPENSHC_CUTS_LONG_PATHS && OPENSHC_SHARED_ARMY_LIMIT                                \
    && OPENSHC_AI_SEARCH_DISTANCE == OPENSHC_AI_SEARCH_DISTANCE_ORIGINAL
#define OPENSHC_MULTIPLAYER_VERSION 2752588
#elif defined(OPENSHC_EXTREME) && OPENSHC_MAP_SIZE == OPENSHC_MAP_SIZE_ORIGINAL && OPENSHC_SHARED_ARMY_LIMIT           \
    && OPENSHC_AI_SEARCH_DISTANCE == OPENSHC_AI_SEARCH_DISTANCE_ORIGINAL
#define OPENSHC_MULTIPLAYER_VERSION 2752588
#else
#define OPENSHC_MULTIPLAYER_VERSION                                                                                    \
    ((int)(((((((((((OPENSHC_MAP_SIZE * 31u + OPENSHC_MAX_UNITS) * 31u + OPENSHC_MAX_TRIBES) * 31u                     \
                        + OPENSHC_MAX_NOTICED_ENEMIES) * 31u + OPENSHC_MAX_ENTITIES) * 31u + OPENSHC_MAX_BUILDINGS)    \
                      * 31u + OPENSHC_MAX_TREES) * 31u + OPENSHC_MAX_MOATS) * 31u + OPENSHC_MAX_AREAS) * 31u           \
                   + OPENSHC_AI_SEARCH_DISTANCE) * 31u                                                                 \
                  + OPENSHC_PATH_PLAN_STEPS * 4 + (OPENSHC_SHARED_ARMY_LIMIT) * 4 + (OPENSHC_FIX_AREA_LAYER) * 2       \
                  + (OPENSHC_CUTS_LONG_PATHS))                                                                         \
        & 0x3FFFFFFF))
#endif

// A tribe is 820 bytes in the original and two more per bitmask word above 200, rounded up to a multiple of four.
#define OPENSHC_TRIBE_BYTES ((820 + 2 * (OPENSHC_UNIT_BITMASK_WORDS - OPENSHC_UNIT_BITMASK_WORDS_ORIGINAL) + 3) / 4 * 4)

// Maps and saves are read and written through a buffer that holds every section of the file, 6000000 bytes in the
// original. Each section that holds units, tribes or enemies adds what it grows by, uncompressed: the units (1168
// bytes each, or more with a longer path plan) and the hotkey groups (ten of 8 bytes a unit slot), the tribes, the players' enemy lists (nine of 2
// bytes an enemy) and the map and time state's (nine of 4 bytes). So do
// the buildings (812 bytes and nine list entries of 8), trees, moats and entities, and a larger grid's tiles.
#ifndef OPENSHC_FILE_BUFFER_SIZE
#define OPENSHC_FILE_BUFFER_SIZE                                                                                       \
    (6000000 + (OPENSHC_UNIT_BYTES + 80) * OPENSHC_MAX_UNITS                                                           \
        - (OPENSHC_UNIT_BYTES_ORIGINAL + 80) * OPENSHC_MAX_UNITS_ORIGINAL                                              \
        + (812 + 72) * (OPENSHC_MAX_BUILDINGS - OPENSHC_MAX_BUILDINGS_ORIGINAL)                                        \
        + 156 * (OPENSHC_MAX_TREES - OPENSHC_MAX_TREES_ORIGINAL)                                                       \
        + 16 * (OPENSHC_MAX_MOATS - OPENSHC_MAX_MOATS_ORIGINAL)                                                        \
        + 232 * (OPENSHC_MAX_ENTITIES - OPENSHC_MAX_ENTITIES_ORIGINAL)                                                 \
        + OPENSHC_MAX_TRIBES * OPENSHC_TRIBE_BYTES - OPENSHC_MAX_TRIBES_ORIGINAL * 820                                 \
        + 18 * (OPENSHC_MAX_NOTICED_ENEMIES - OPENSHC_MAX_NOTICED_ENEMIES_ORIGINAL)                                    \
        + 36 * (OPENSHC_NOTICED_ENEMY_UID_SLOTS - OPENSHC_MAX_NOTICED_ENEMIES_ORIGINAL)                                        + OPENSHC_MAP_FILE_BUFFER_GROWTH)
#endif

// The original's maps and saves are converted when they are read, so none of the three can be smaller than the
// original's.
#if OPENSHC_MAX_UNITS < OPENSHC_MAX_UNITS_ORIGINAL
#error "OPENSHC_MAX_UNITS has to be at least 2500"
#endif
#if OPENSHC_MAX_TRIBES < OPENSHC_MAX_TRIBES_ORIGINAL
#error "OPENSHC_MAX_TRIBES has to be at least 1250"
#endif
#if OPENSHC_MAX_NOTICED_ENEMIES < OPENSHC_MAX_NOTICED_ENEMIES_ORIGINAL
#error "OPENSHC_MAX_NOTICED_ENEMIES has to be at least 2500"
#endif
// unit and tribe IDs are kept in shorts
#if OPENSHC_MAX_UNITS > 32767 || OPENSHC_MAX_TRIBES > 32767
#error "OPENSHC_MAX_UNITS and OPENSHC_MAX_TRIBES have to be at most 32767"
#endif

// Match-driven code: these macros change nothing about what the code does, only which registers and stack slots the
// compiler picks. The original source surely looked different there; it used a variable more often than the machine
// code still shows, and we can only guess how. Once the exe no longer has to match, each use can be replaced by its
// statements.

// IDENTICAL_ARMS_N(test, ..., statements) runs the statements whatever the N - 1 tests say: each of the N arms is the
// same. The compiler merges the arms and drops the tests, but only after it has handed out the registers, so up to then
// every test and every arm counts as a use of its variables.
#define IDENTICAL_ARMS_2(test1, ...)                                                                                   \
    if (test1) {                                                                                                       \
        __VA_ARGS__;                                                                                                   \
    } else {                                                                                                           \
        __VA_ARGS__;                                                                                                   \
    }
#define IDENTICAL_ARMS_3(test1, test2, ...)                                                                            \
    if (test1) {                                                                                                       \
        __VA_ARGS__;                                                                                                   \
    } else                                                                                                             \
        IDENTICAL_ARMS_2(test2, __VA_ARGS__)
#define IDENTICAL_ARMS_4(test1, test2, test3, ...)                                                                     \
    if (test1) {                                                                                                       \
        __VA_ARGS__;                                                                                                   \
    } else                                                                                                             \
        IDENTICAL_ARMS_3(test2, test3, __VA_ARGS__)
#define IDENTICAL_ARMS_5(test1, test2, test3, test4, ...)                                                              \
    if (test1) {                                                                                                       \
        __VA_ARGS__;                                                                                                   \
    } else                                                                                                             \
        IDENTICAL_ARMS_4(test2, test3, test4, __VA_ARGS__)
#define IDENTICAL_ARMS_6(test1, test2, test3, test4, test5, ...)                                                       \
    if (test1) {                                                                                                       \
        __VA_ARGS__;                                                                                                   \
    } else                                                                                                             \
        IDENTICAL_ARMS_5(test2, test3, test4, test5, __VA_ARGS__)

// KEEP_ALIVE(value, statements) runs the statements and gives `value` two more uses there: it stays in its register up
// to this place, and it is served earlier when the registers are handed out.
#define KEEP_ALIVE(value, ...) IDENTICAL_ARMS_3((value) > 12345678, (value) > 87654321, __VA_ARGS__)

// The variable in its place in memory: the compiler has to read or write it there, instead of using a copy it still has
// in a register or a constant it knows.
#define IN_MEMORY(type, variable) (*(type volatile*)&(variable))

#endif // COMPILE_MACROS
