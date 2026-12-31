"""
The array bounds, enum values and type sizes that depend on OPENSHC_MAP_SIZE, OPENSHC_MAX_UNITS and the limits a larger
map raises.

Ghidra only knows the original's numbers. The macros are in src/precomp/CompileMacros.h; a branch without the macros of
one of the two options gets the numbers for it.
"""
from typing import Dict, Tuple

from skink.export.styles.style3.exporter import SizeExpression, VariableSize

ROOT = "_HoldStrong"

# type: {field: (bounds in Ghidra, bounds to write)}
Bounds = Dict[str, Dict[str, Tuple[str, str]]]
# type: {constant: (value in Ghidra, value to write)}
Values = Dict[str, Dict[str, Tuple[int, str]]]

TILES = ("[80400]", "[OPENSHC_MAP_TILES_COUNT]")
AI_CELLS = ("[6400]", "[OPENSHC_MAP_AI_CELLS_PER_SIDE * OPENSHC_MAP_AI_CELLS_PER_SIDE]")
SECTORS = ("[1600]", "[OPENSHC_MAP_SECTORS_PER_SIDE * OPENSHC_MAP_SECTORS_PER_SIDE]")
SECTOR_GRID = ("[40][40]", "[OPENSHC_MAP_SECTORS_PER_SIDE][OPENSHC_MAP_SECTORS_PER_SIDE]")
BUILDINGS = ("[2000]", "[OPENSHC_MAX_BUILDINGS]")
MINIMAP_PICTURE = ("[80000]", "[OPENSHC_MAP_HALF * OPENSHC_MAP_SIZE]")
UNITS = ("[2500]", "[OPENSHC_MAX_UNITS]")
UNIT_BITMASK = ("[200]", "[OPENSHC_UNIT_BITMASK_WORDS]")

MAP_BOUNDS: Bounds = {
  "AI::AIVState": {
    "heatMaps": ("[80][80]", "[OPENSHC_MAP_AI_CELLS_PER_SIDE][OPENSHC_MAP_AI_CELLS_PER_SIDE]"),
    "heatMapXArray": AI_CELLS,
    "heatMapYArray": AI_CELLS,
  },
  # on a grid larger than the original's, a fifth button makes a map of the whole grid
  "Game::RenderingDefinedData": {
    "MenuItems_NewMapMapsize": ("[7]", "[7 + (OPENSHC_MAP_SIZE != OPENSHC_MAP_SIZE_ORIGINAL)]"),
  },
  "Map::Navigation::PathFindingState": {"zoneSizesArray": ("[1000]", "[OPENSHC_MAX_AREAS]")},
  "Map::Units::Unit": {"pathPlanStart": ("[400]", "[OPENSHC_PATH_PLAN_BYTES]")},
  "Map::Buildings::BuildingsState": {
    "buildings": BUILDINGS,
    "DAT_BuildingIDsNeedPeasantsQueue": BUILDINGS,
  },
  "Map::LandscapeState": {"trees": ("[2000]", "[OPENSHC_MAX_TREES]")},
  "Map::Navigation::PathFindingStatePartB": dict.fromkeys(
    ("tilesQueue", "yQueue", "xQueue", "unknownAlgLayer"), TILES),
  "Map::TileMapState": {
    "directionTranslationMatrix": ("[400][8]", "[OPENSHC_MAP_SIZE][8]"),
    "yArray1": ("[400]", "[OPENSHC_MAP_SIZE]"),
    **dict.fromkeys(("unusedTileMap", "GfxLayer", "AlphaGFXLayer", "ConstructionGFXLayer", "PillarGFXLayer",
                     "WallGFXLayer", "FloatingLayer", "RandomLayer", "LogicLayer", "Logic2Layer", "ChangedLayer",
                     "OrganismLayer", "BuildingLayer", "BuildingWasLayer", "UnitLayer", "EntityLayer",
                     "EntityLayerLT25", "HeightLayer", "DefaultHeightLayer", "WallOwnerLayer", "LuminesenceLayer",
                     "ShowHiLayer", "MiscDisplayLayer", "DamageLayer", "MacroLayer", "PathConnectionLayer",
                     "PathLinkageLayer", "OccupancyLayer", "CertainPathLayer", "WalkLayer", "AIZoneLayer",
                     "AIInfoLayer", "unitDeathHeatMap", "SEC_TileMap1104"), TILES),
    "SEC_PathfindingCostTileMap1105": ("[9][80400]", "[9][OPENSHC_MAP_TILES_COUNT]"),
    "mapping40x40": SECTOR_GRID,
    "moats": ("[16000]", "[OPENSHC_MAX_MOATS]"),
  },
  "Map::WildlifeState": {
    "grid": SECTOR_GRID,
    "DAT_Y10_Array_Section1034": SECTORS,
    "DAT_X10_Array_Section1034": SECTORS,
  },
  "Rendering::ViewportRenderState": {
    "validTiles": ("[160000]", "[OPENSHC_MAP_GRID_SIZE]"),
    "tileTranslationMatrix_YComponent": TILES,
    "screenPointToTileNumber": ("[321610]", "[OPENSHC_SCREEN_POINT_TABLES_SIZE]"),
    "translationMatrix": ("[401]", "[OPENSHC_MAP_SIZE + 1]"),
  },
  "Synchrony::GameSynchronyState": {
    "HASH_HeatMaps": ("[9][80]", "[9][OPENSHC_MAP_AI_CELLS_PER_SIDE]"),
    "HASH_Buildings": ("[9][2000]", "[9][OPENSHC_MAX_BUILDINGS]"),
    "HASH_Trees": ("[9][2000]", "[9][OPENSHC_MAX_TREES]"),
    "HASH_Moats": ("[9][160]", "[9][OPENSHC_MAX_MOATS / 100]"),
  },
  "UI::MinimapViewState": {
    "pixelBuffer": MINIMAP_PICTURE,
    "minimapPixelBuffer": MINIMAP_PICTURE,
  },
}

MAP_VALUES: Values = {
  "Map::MapConstants": {
    "MC_MAP_SECTOR_SIZE": (10, "OPENSHC_MAP_SECTOR_SIZE"),
    "MC_MAP_XY_LIMIT_INCLUSIVE": (399, "OPENSHC_MAP_SIZE - 1"),
    "MC_MAP_XY_LIMIT_MIN_1": (399, "OPENSHC_MAP_SIZE - 1"),
    "MC_MAP_XY_LIMIT": (400, "OPENSHC_MAP_SIZE"),
    "MC_MAP_TILES_COUNT_MIN_1": (80399, "OPENSHC_MAP_TILES_COUNT - 1"),
    "MC_MAP_TILES_COUNT": (80400, "OPENSHC_MAP_TILES_COUNT"),
  },
  "Rendering::Enums::ViewportConstants": {
    "VC_SCREEN_POINT_TABLE_START": (8, "OPENSHC_SCREEN_POINT_TABLE_START"),
    "VC_SCREEN_POINT_SHORT_ROW": (200, "OPENSHC_MAP_HALF"),
    "VC_SCREEN_POINT_LONG_ROW": (201, "OPENSHC_MAP_HALF + 1"),
    "VC_SCREEN_POINT_TABLE_SIZE": (80400, "OPENSHC_SCREEN_POINT_TABLE_SIZE"),
  },
  "UI::Enums::MinimapConstants": {
    "MMC_BUFFER_ROW_BYTES": (400, "OPENSHC_MAP_SIZE"),
  },
}

UNIT_BOUNDS: Bounds = {
  "Game::Player::PlayerData": {"enemyIDArray": ("[2500]", "[OPENSHC_MAX_NOTICED_ENEMIES]")},
  "Game::State::MapAndTimeState": {
    "playerEnemenyUnitUIDShortList": ("[9][2500]", "[9][OPENSHC_NOTICED_ENEMY_UID_SLOTS]"),
    "playerEnemyBuildingIDs": ("[9][2000]", "[9][OPENSHC_MAX_BUILDINGS]"),
    "playerEnemyBuildingUID": ("[9][2000]", "[9][OPENSHC_MAX_BUILDINGS]"),
  },
  "Game::State::UnitSelectionHotKeyEntry": {"units": UNITS},
  "Map::Units::Tribe": {"unitSelectionBitMasked": UNIT_BITMASK},
  "Map::Units::TribesState": {"tribes": ("[1250]", "[OPENSHC_MAX_TRIBES]")},
  "Map::Units::UnitsState": {"selectedUnitsBitFlags": UNIT_BITMASK, "units": UNITS, "unusedUnitIDArray": UNITS},
  "Synchrony::GameCommand": {"padding_0xb": ("[1261]", "[OPENSHC_GAME_COMMAND_PARAMETERS_SIZE + 1]")},
  "Synchrony::GameSynchronyState": {
    "DAT_PacketDecodingDestination": ("[61100]", "[OPENSHC_COMMAND_BUFFER_SIZE + 100]"),
    "DAT_GameCommandFixedParameterLocation": ("[61000]", "[OPENSHC_COMMAND_BUFFER_SIZE]"),
    "HASH_Units": ("[9][2500]", "[9][OPENSHC_MAX_UNITS]"),
    "HASH_Tribes": ("[9][1250]", "[9][OPENSHC_MAX_TRIBES]"),
    "HASH_Section1023": ("[9][20]", "[9][OPENSHC_MAP_AND_TIME_SYNC_PARTS + 2]"),
  },
  "Synchrony::Networking::Packet": {"payload": ("[60995]", "[OPENSHC_PACKET_BYTES - 5]")},
}

# types that only hold another type that depends on the option
MAP_HOLDERS = ()
UNIT_HOLDERS = ("Game::GameStateStructures", "Synchrony::Networking::PacketUnion",
                "Synchrony::Networking::PrefixedPacket")

MAP_UNLESS = "OPENSHC_MAP_SIZE != OPENSHC_MAP_SIZE_ORIGINAL"
MAP_NOTE = "the original's grid (OPENSHC_MAP_SIZE_ORIGINAL)"
MAP_OWNER = "that grid"
UNIT_UNLESS = "!OPENSHC_UNIT_LIMIT_IS_ORIGINAL"
UNIT_NOTE = "the original's unit limit (OPENSHC_UNIT_LIMIT_IS_ORIGINAL)"
UNIT_OWNER = "that limit"


def size_options(compile_macros: str) -> Dict[str, Dict]:
  """The Exporter options; compile_macros is the text of src/precomp/CompileMacros.h."""
  bounds, values, sizes = {}, {}, {}
  for macro, option_bounds, option_values, holders, unless, note, owner in (
      ("OPENSHC_MAP_SIZE", MAP_BOUNDS, MAP_VALUES, MAP_HOLDERS, MAP_UNLESS, MAP_NOTE, MAP_OWNER),
      ("OPENSHC_MAX_UNITS", UNIT_BOUNDS, {}, UNIT_HOLDERS, UNIT_UNLESS, UNIT_NOTE, UNIT_OWNER)):
    if f"#define {macro} " not in compile_macros:
      continue
    for result, entries in ((bounds, option_bounds), (values, option_values)):
      for type_name, members in entries.items():
        for name, (original, expression) in members.items():
          result[f"{ROOT}::{type_name}::{name}"] = SizeExpression(original, expression)
    for type_name in (*option_bounds, *holders):
      sizes.setdefault(f"{ROOT}::{type_name}", []).append((unless, note, owner))
  return {
    "array_bounds": bounds,
    "enum_values": values,
    "variable_sizes": {
      path: VariableSize(" || ".join(unless for unless, _, _ in options),
                         f"with {' and '.join(note for _, note, _ in options)}; the offsets below are "
                         f"{options[0][2] if len(options) == 1 else 'the original'}'s too")
      for path, options in sizes.items()
    },
  }
