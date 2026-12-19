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

// Maps and saves are read and written through a buffer that holds every section of the file, 6000000 bytes in the
// original, which holds compressed sections where it can. The tile layers take 39 bytes a tile uncompressed, so each
// tile a larger grid adds to the original's 80400 makes it 40 bytes larger.
#define OPENSHC_MAP_FILE_BUFFER_SIZE (6000000 + (OPENSHC_MAP_TILES_COUNT - 80400) * 40)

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

#endif // COMPILE_MACROS
