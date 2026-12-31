/**
  HAND WRITTEN - not generated.

  path: 'OpenSHC/IO/FilePackager/GridConversion.hpp'

  Moves the map of a file with a smaller grid to the middle of this build's grid, as the original centres a map of 160
  or 200 tiles in its own: the tile at (x, y) moves to (x + gridShift, y + gridShift). Crusader DE converts the
  original's maps the same way. Part of FileConversion.hpp.
*/

#pragma once

#include "OpenSHC/IO/LowLevelMemory.func.hpp"
#include "OpenSHC/Map/TileMapState.func.hpp"
#include "OpenSHC/Random/RNG.func.hpp"

#include "OpenSHC/Globals/DAT_AIVState.hpp"
#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_EntityState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_LandscapeState.hpp"
#include "OpenSHC/Globals/DAT_LowLevelMemory.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"
#include "OpenSHC/Globals/DAT_TroopValueState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/SEC_RNG.hpp"

namespace OpenSHC {
namespace IO {

    namespace {
        int const originalTilesCount = OPENSHC_MAP_SIZE_ORIGINAL * (OPENSHC_MAP_SIZE_ORIGINAL / 2 + 1);

        // the grid of the file that is being read
        int fileGridSize = OPENSHC_MAP_SIZE_ORIGINAL;
        int fileTilesCount = originalTilesCount;
        int gridShift = (OPENSHC_MAP_SIZE - OPENSHC_MAP_SIZE_ORIGINAL) / 2;
        // micro positions have eight steps per tile
        int microShift = gridShift * 8;

        // Takes the file's grid from the number of tiles in its layers. Returns false for a grid larger than this
        // build's or one that cannot be centred in it by whole cells of the AI's heat map.
        bool setFileGrid(int tilesCount)
        {
            for (int size = OPENSHC_MAP_SIZE_ORIGINAL; size <= OPENSHC_MAP_SIZE; size += 2) {
                if (size * (size / 2 + 1) == tilesCount) {
                    fileGridSize = size;
                    fileTilesCount = tilesCount;
                    gridShift = (OPENSHC_MAP_SIZE - size) / 2;
                    microShift = gridShift * 8;
                    return gridShift % OPENSHC_MAP_AI_CELL_SIZE == 0;
                }
            }
            return false;
        }

        // The tiles are numbered row by row through the diamond: the rows grow by two tiles down to the middle, then
        // shrink again.
        int firstTileOfRow(int row, int size)
        {
            int const half = size / 2;
            if (row <= half) {
                return row * (row + 1);
            }
            return half * (half + 1) + (row - half) * (2 * size - half - row + 1);
        }

        int firstColumnOfRow(int row, int size)
        {
            int const half = size / 2;
            return row < half ? half - 1 - row : row - half;
        }

        int convertFileTile(int tile)
        {
            if (tile < 0 || tile >= fileTilesCount) {
                return tile;
            }
            int row = 0;
            int lastRow = fileGridSize - 1;
            while (row < lastRow) {
                int const middle = (row + lastRow + 1) / 2;
                if (firstTileOfRow(middle, fileGridSize) <= tile) {
                    row = middle;
                } else {
                    lastRow = middle - 1;
                }
            }
            int const x = firstColumnOfRow(row, fileGridSize) + tile - firstTileOfRow(row, fileGridSize) + gridShift;
            int const y = row + gridShift;
            return firstTileOfRow(y, OPENSHC_MAP_SIZE) + x - firstColumnOfRow(y, OPENSHC_MAP_SIZE);
        }

        int convertOptionalTile(int tile) { return tile != 0 ? convertFileTile(tile) : 0; }

        void shiftPosition(short& x, short& y)
        {
            x += gridShift;
            y += gridShift;
        }

        void shiftMicroPosition(short& x, short& y)
        {
            x += microShift;
            y += microShift;
        }

        // A tile layer of the file holds fileTilesCount elements per plane, row by row; each row moves
        // as a whole to its place in the larger grid.
        void scatterLayer(char* source, char* destination, int elementSize)
        {
            for (int row = 0; row < fileGridSize; ++row) {
                int const first = firstTileOfRow(row, fileGridSize);
                int const width = firstTileOfRow(row + 1, fileGridSize) - first;
                int const target = firstTileOfRow(row + gridShift, OPENSHC_MAP_SIZE)
                    + firstColumnOfRow(row, fileGridSize) + gridShift
                    - firstColumnOfRow(row + gridShift, OPENSHC_MAP_SIZE);
                DAT_LowLevelMemory.copyData(
                    width * elementSize, source + first * elementSize, destination + target * elementSize);
            }
        }

        // The AI heat maps hold one cell per five by five tiles, indexed [x][y]; each column of cells moves as a whole.
        void readHeatMaps(char* data, int dataSize)
        {
            int const cellsPerSide = fileGridSize / OPENSHC_MAP_AI_CELL_SIZE;
            int const cellShift = gridShift / OPENSHC_MAP_AI_CELL_SIZE;
            int const columnSize = cellsPerSide * (int)sizeof(DAT_AIVState.heatMaps[0][0]);
            DAT_LowLevelMemory.fillMemory_ByteValue(sizeof(DAT_AIVState.heatMaps), 0, DAT_AIVState.heatMaps);
            if (dataSize != cellsPerSide * columnSize) {
                return;
            }
            for (int x = 0; x < cellsPerSide; ++x) {
                DAT_LowLevelMemory.copyData(
                    columnSize, data + x * columnSize, &DAT_AIVState.heatMaps[x + cellShift][cellShift]);
            }
        }

        // Reads a tile layer of so many bytes per tile; the tiles around the file's grid are empty.
        void readTileLayer(void* memory, int bytesPerTile, char* data, int fileBytesPerTile)
        {
            if (memory == DAT_TileMapState.RandomLayer) {
                // the tiles outside the old map get random numbers as in setupTileMapSections
                for (int tile = 0; tile < countof(DAT_TileMapState.RandomLayer); tile++) {
                    SEC_RNG.nextRandomNumber2();
                    DAT_TileMapState.RandomLayer[tile] = SEC_RNG.currentNumber2;
                }
            } else {
                DAT_LowLevelMemory.fillMemory_ByteValue(bytesPerTile * OPENSHC_MAP_TILES_COUNT, 0, memory);
            }
            // The path costs (1105) are nine planes of bytes, every other layer a single plane. Crusader DE keeps the
            // costs in shorts.
            int const planes = bytesPerTile == 9 ? 9 : 1;
            int const elementSize = bytesPerTile / planes;
            if (planes == 9 && fileBytesPerTile == 18) {
                ushort const* const costs = (ushort const*)data;
                for (int i = 0; i < 9 * fileTilesCount; ++i) {
                    data[i] = (char)(costs[i] > 255 ? 255 : costs[i]);
                }
            } else if (fileBytesPerTile != bytesPerTile) {
                return;
            }
            for (int plane = 0; plane < planes; ++plane) {
                scatterLayer(data + plane * fileTilesCount * elementSize,
                    (char*)memory + plane * OPENSHC_MAP_TILES_COUNT * elementSize, elementSize);
            }
        }

        // Moves what stands on the map: the fields Crusader DE converts for its files of version 0xD2 and older.
        void convertGridObjects()
        {
            for (int id = 1; id < countof(DAT_BuildingsState.buildings); ++id) {
                Map::Buildings::Building& building = DAT_BuildingsState.buildings[id];
                if (building.logicalState == 0) {
                    continue;
                }
                shiftPosition(building.x, building.y);
                building.currentTilePositionAdjusted = convertFileTile(building.currentTilePositionAdjusted);
                if (building.buildingEntryX != 0 || building.buildingEntryY != 0) {
                    shiftPosition(building.buildingEntryX, building.buildingEntryY);
                }
                building.microX += microShift;
                building.microY += microShift;
                for (int i = 0; i < countof(building.tileRefs); ++i) {
                    building.tileRefs[i] = convertOptionalTile(building.tileRefs[i]);
                }
                // not converted by Crusader DE: the towers' defence point and the tiles setMiscDisplayLayer marks
                if (building.defensePointX != 0) {
                    shiftPosition(building.defensePointX, building.defensePointY);
                }
                building.gmOverlayTile = convertOptionalTile(building.gmOverlayTile);
                building.miscDisplayLayerTile = convertOptionalTile(building.miscDisplayLayerTile);
            }

            for (int id = 1; id < countof(DAT_LandscapeState.trees); ++id) {
                Map::Trees::Tree& tree = DAT_LandscapeState.trees[id];
                if (tree.state == 0) {
                    continue;
                }
                shiftPosition(tree.xPosition, tree.yPosition);
                tree.tile = convertFileTile(tree.tile);
                shiftMicroPosition(tree.microX, tree.microY);
            }

            for (int id = 1; id < countof(DAT_LandscapeState.rocks); ++id) {
                Map::Rocks::Rock& rock = DAT_LandscapeState.rocks[id];
                if (rock.isInUse == 0) {
                    continue;
                }
                shiftPosition(rock.x, rock.y);
                rock.tile = convertFileTile(rock.tile);
            }

            for (int id = 1; id < countof(DAT_UnitsState.units); ++id) {
                Map::Units::Unit& unit = DAT_UnitsState.units[id];
                if (unit.logicalState != Map::Units::ULS_NORMAL) {
                    continue;
                }
                shiftMicroPosition(unit.microXPosition, unit.microYPosition);
                if (unit.shootTargetMicroX != 0) {
                    shiftMicroPosition(unit.shootTargetMicroX, unit.shootTargetMicroY);
                }
                shiftPosition(unit.x, unit.y);
                if (unit.destinationXPosition != 0) {
                    shiftPosition(unit.destinationXPosition, unit.destinationYPosition);
                }
                if (unit.ladderExitXPosition != 0) {
                    shiftPosition(unit.ladderExitXPosition, unit.ladderExitYPosition);
                }
                if (unit.mimicCurrentXPosition != 0) {
                    shiftPosition(unit.mimicCurrentXPosition, unit.mimicCurrentYPosition);
                }
                if (unit.requestedDestinationX != 0) {
                    shiftPosition(unit.requestedDestinationX, unit.requestedDestinationY);
                }
                if (unit.savedDestinationX != 0) {
                    shiftPosition(unit.savedDestinationX, unit.savedDestinationY);
                }
                if (unit.targetX != 0) {
                    shiftPosition(unit.targetX, unit.targetY);
                }
                if (unit.targetX_2 != 0) {
                    shiftPosition(unit.targetX_2, unit.targetY_2);
                }
                if (unit.attackAtTileX != 0) {
                    shiftPosition(unit.attackAtTileX, unit.attackAtTileY);
                }
                if (unit.plannedDestinationX != 0) {
                    shiftPosition(unit.plannedDestinationX, unit.plannedDestinationY);
                }
                unit.tile = convertFileTile(unit.tile);
                unit.destinationTilePosition = convertOptionalTile(unit.destinationTilePosition);
                unit.previousTilePosition = convertOptionalTile(unit.previousTilePosition);
                unit.nextTile = convertOptionalTile(unit.nextTile);
                unit.stepStartTile = convertOptionalTile(unit.stepStartTile);
                unit.field_0x60 = convertOptionalTile(unit.field_0x60);
                unit.targetedBuildingTile = convertOptionalTile(unit.targetedBuildingTile);
                // the siege engines and the lord's household use the dig tile fields for counts
                int const type = unit.unitType;
                if (unit.isSelectable_OR_matchTime != 0
                    && unit.digTileX__OR__countCurrentlyManningEnginers__OR__forCowsRandomBelow300 != 0
                    && type != Map::Units::UT_S_CATAPULT && type != Map::Units::UT_S_TREBUCHET
                    && type != Map::Units::UT_S_MANGONEL && type != Map::Units::UT_GHOST && type != Map::Units::UT_LORD
                    && type != Map::Units::UT_LADY && type != Map::Units::UT_JESTER
                    && type != Map::Units::UT_S_FBALLISTA) {
                    shiftPosition(unit.digTileX__OR__countCurrentlyManningEnginers__OR__forCowsRandomBelow300,
                        unit.digTileY__OR__countLifeCycleEngineersSentToManSiegeEngine);
                }
            }

            for (int id = 1; id < countof(DAT_EntityState.entityArray); ++id) {
                Map::Entities::Entity& entity = DAT_EntityState.entityArray[id];
                if (entity.logicalState == 0) {
                    continue;
                }
                shiftMicroPosition(entity.microX, entity.microY);
                if (entity.targetX != 0 || entity.targetY != 0) {
                    shiftMicroPosition(entity.targetX, entity.targetY);
                }
                shiftMicroPosition(entity.x_2, entity.y_2);
                if (entity.pathTargetX != 0 || entity.pathTargetY != 0) {
                    shiftMicroPosition(entity.pathTargetX, entity.pathTargetY);
                }
                shiftPosition(entity.xPosition, entity.yPosition);
                entity.tile = convertFileTile(entity.tile);
            }

            for (int id = 0; id < countof(DAT_EntityState.seagullArray); ++id) {
                Map::Entities::ExtraEntityInfo& seagull = DAT_EntityState.seagullArray[id];
                if (seagull.slotState == 0) {
                    continue;
                }
                shiftMicroPosition(seagull.x, seagull.y);
                shiftMicroPosition(seagull.x_2, seagull.y_2);
                shiftMicroPosition(seagull.x_3, seagull.y_3);
            }

            for (int id = 1; id < countof(DAT_TileMapState.moats); ++id) {
                Map::Moat& moat = DAT_TileMapState.moats[id];
                if (moat.owner == 0) {
                    continue;
                }
                shiftPosition(moat.x, moat.y);
                moat.tile = convertFileTile(moat.tile);
            }

            for (int id = 0; id < countof(DAT_TileMapState.pitchDitches); ++id) {
                Map::PitchDitch& ditch = DAT_TileMapState.pitchDitches[id];
                if (ditch.owner == 0) {
                    continue;
                }
                shiftPosition(ditch.x, ditch.y);
                ditch.tile = convertFileTile(ditch.tile);
            }

            for (int id = 1; id < countof(DAT_PathFindingState.climbData); ++id) {
                Map::ClimbData& climb = DAT_PathFindingState.climbData[id];
                if (climb.canBeUsed != TRUE) {
                    continue;
                }
                climb.bottomXPosition += gridShift;
                climb.bottomYPosition += gridShift;
                climb.bottomTilePosition = convertFileTile(climb.bottomTilePosition);
                climb.topXPosition += gridShift;
                climb.topYPosition += gridShift;
                climb.topTilePosition = convertFileTile(climb.topTilePosition);
            }
        }

        void shiftPosition(int& x, int& y)
        {
            x += gridShift;
            y += gridShift;
        }

        // The attack lists hold tile pairs; count is the number of entries in use.
        template <typename Element> void convertAttackTiles(Element* values, int count, int capacity)
        {
            for (int i = 0; i < count && i < capacity; ++i) {
                values[i].tile = convertOptionalTile(values[i].tile);
                values[i].tile2 = convertOptionalTile(values[i].tile2);
            }
        }

        template <typename Element> void convertAttackPoints(Element* points, int count, int capacity)
        {
            for (int i = 0; i < count && i < capacity; ++i) {
                if (points[i].x != 0) {
                    shiftPosition(points[i].x, points[i].y);
                    points[i].tile = convertOptionalTile(points[i].tile);
                }
            }
        }

        // Moves what the players, their AI and their tribes remember of the map, which a saved game holds once the game
        // has started: the fields Crusader DE converts for its files of version 0xD2 and older, named by our
        // structures. DE's MapAndTimeState holds four more bytes before the signposts, so its offsets differ from there
        // on.
        void convertGridState()
        {
            Map::AttackInfo& attack = DAT_TroopValueState.attackInfo;
            convertAttackTiles(attack.high2ValuesArray, attack.high2, countof(attack.high2ValuesArray));
            convertAttackTiles(attack.arch2ValuesArray, attack.arch2, countof(attack.arch2ValuesArray));
            convertAttackTiles(attack.lordValuesArray, attack.lord3, countof(attack.lordValuesArray));
            convertAttackTiles(attack.peopleValuesArray, attack.people2, countof(attack.peopleValuesArray));
            convertAttackPoints(attack.archerPointArray, attack.archerPoints, countof(attack.archerPointArray));
            convertAttackPoints(attack.supportPointsArray, attack.supportPoints, countof(attack.supportPointsArray));
            convertAttackPoints(attack.tentPointsValues, attack.tentPoints, countof(attack.tentPointsValues));
            for (int i = 0; i < attack.targetedBuildingTilesArraySize && i < countof(attack.targetedBuildingTilesArray);
                ++i) {
                attack.targetedBuildingTilesArray[i] = convertOptionalTile(attack.targetedBuildingTilesArray[i]);
            }
            for (int i = 0; i < attack.nof_fpoints && i < countof(attack.nof_fpointsArray); ++i) {
                shiftPosition(attack.nof_fpointsArray[i][0], attack.nof_fpointsArray[i][1]);
            }
            for (int i = 0; i < countof(attack.spottedEnemyTiles); ++i) {
                attack.spottedEnemyTiles[i].tile = convertOptionalTile(attack.spottedEnemyTiles[i].tile);
            }
            for (int i = 0; i < attack.archerPostCount && i < countof(attack.archerPostTiles); ++i) {
                attack.archerPostTiles[i] = convertOptionalTile(attack.archerPostTiles[i]);
            }
            for (int player = 0; player < countof(attack.playerInfo); ++player) {
                Map::AttackInfoSubElement& info = attack.playerInfo[player];
                convertAttackTiles(info.hackValuesArray, info.hack2, countof(info.hackValuesArray));
                convertAttackTiles(info.scaleValuesArray, info.scale2, countof(info.scaleValuesArray));
                convertAttackTiles(info.townValuesArray, info.town2, countof(info.townValuesArray));
                convertAttackTiles(info.gateValuesArray, info.gateValuesCount, countof(info.gateValuesArray));
                convertAttackTiles(info.moatValuesArray, info.moat2, countof(info.moatValuesArray));
                convertAttackTiles(info.wideValuesArray, info.wide2, countof(info.wideValuesArray));
                // not converted by Crusader DE
                convertAttackTiles(info.peopleValuesArray, info.people2, countof(info.peopleValuesArray));
            }

            for (int playerID = 1; playerID < countof(DAT_GameState.playerDataArray); ++playerID) {
                Game::Player::PlayerData& player = DAT_GameState.playerDataArray[playerID];
                for (int i = 0; i < countof(player.buildingEntryInfos); ++i) {
                    Game::Player::BuildingEntryInfo& entry = player.buildingEntryInfos[i];
                    if (entry.id > 0 && entry.id < countof(DAT_BuildingsState.buildings)) {
                        shiftPosition(entry.xEntry, entry.yEntry);
                        entry.tileEntry = convertOptionalTile(entry.tileEntry);
                    }
                }
                for (int i = 0; i < countof(player.barracksParadegroundLocations); ++i) {
                    for (int j = 0; j < countof(player.barracksParadegroundLocations[i]); ++j) {
                        if (player.barracksParadegroundLocations[i][j].x != 0) {
                            shiftPosition(player.barracksParadegroundLocations[i][j].x,
                                player.barracksParadegroundLocations[i][j].y);
                        }
                    }
                }
                for (int i = 0; i < countof(player.engineersParadegroundLocations); ++i) {
                    if (player.engineersParadegroundLocations[i].x != 0) {
                        shiftPosition(
                            player.engineersParadegroundLocations[i].x, player.engineersParadegroundLocations[i].y);
                    }
                }
                for (int i = 0; i < countof(player.tunnelersGuildParadegroundLocations); ++i) {
                    if (player.tunnelersGuildParadegroundLocations[i].x != 0) {
                        shiftPosition(player.tunnelersGuildParadegroundLocations[i].x,
                            player.tunnelersGuildParadegroundLocations[i].y);
                    }
                }
                for (int i = 0; i < countof(player.barracksAssemblyPoints); ++i) {
                    if (player.barracksAssemblyPoints[i].x > 0) {
                        shiftPosition(player.barracksAssemblyPoints[i].x, player.barracksAssemblyPoints[i].y);
                    }
                }
                for (int i = 0; i < countof(player.specialBuildingAssemblyPoints); ++i) {
                    if (player.specialBuildingAssemblyPoints[i].x > 0) {
                        shiftPosition(
                            player.specialBuildingAssemblyPoints[i].x, player.specialBuildingAssemblyPoints[i].y);
                    }
                }
                // not converted by Crusader DE
                for (int i = 0; i < countof(player.mercenaryAssemblyPoints); ++i) {
                    if (player.mercenaryAssemblyPoints[i][0] > 0) {
                        shiftPosition(player.mercenaryAssemblyPoints[i][0], player.mercenaryAssemblyPoints[i][1]);
                    }
                }
                for (int i = 0; i < countof(player.aivUnitLocationSlots); ++i) {
                    for (int j = 0; j < countof(player.aivUnitLocationSlots[i]); ++j) {
                        player.aivUnitLocationSlots[i][j] = convertOptionalTile(player.aivUnitLocationSlots[i][j]);
                    }
                }
            }

            Game::State::MapAndTimeState& mapAndTime = DAT_GameState.mapAndTime;
            for (int i = 0; i < countof(mapAndTime.playerKeepTile); ++i) {
                if (mapAndTime.playerKeepTile[i] > 0) {
                    // an x and y despite the name
                    shiftPosition(mapAndTime.playerKeepTile[i], mapAndTime.field_0x80[i]);
                }
            }
            for (int i = 0; i < countof(mapAndTime.spacedSearchLocations); ++i) {
                if (mapAndTime.spacedSearchLocations[i].x > 0) {
                    shiftPosition(mapAndTime.spacedSearchLocations[i].x, mapAndTime.spacedSearchLocations[i].y);
                }
            }
            for (int i = 0; i < countof(mapAndTime.deerSpawnLocationsXY); ++i) {
                if (mapAndTime.deerSpawnLocationsXY[i].x > 0) {
                    shiftPosition(mapAndTime.deerSpawnLocationsXY[i].x, mapAndTime.deerSpawnLocationsXY[i].y);
                }
                if (mapAndTime.lionLocationsXY[i].x > 0) {
                    shiftPosition(mapAndTime.lionLocationsXY[i].x, mapAndTime.lionLocationsXY[i].y);
                }
                if (mapAndTime.rabbitSpawnXY[i][0] > 0) {
                    shiftPosition(mapAndTime.rabbitSpawnXY[i][0], mapAndTime.rabbitSpawnXY[i][1]);
                }
                if (mapAndTime.camelSpawnXY[i].x > 0) {
                    shiftPosition(mapAndTime.camelSpawnXY[i].x, mapAndTime.camelSpawnXY[i].y);
                }
            }
            for (int i = 0; i < countof(mapAndTime.signpostEntryData); ++i) {
                Game::Signpost::SignpostLocation& signpost = mapAndTime.signpostEntryData[i];
                if (signpost.x > 0) {
                    shiftPosition(signpost.x, signpost.y);
                    signpost.tile = convertOptionalTile(signpost.tile);
                }
            }
            for (int i = 0; i < countof(mapAndTime.signpostsMapEdge); ++i) {
                for (int j = 0; j < countof(mapAndTime.signpostsMapEdge[i]); ++j) {
                    Map::Navigation::Algorithms::XYTileObject& signpost = mapAndTime.signpostsMapEdge[i][j];
                    if (signpost.x > 0) {
                        shiftPosition(signpost.x, signpost.y);
                        signpost.tile = convertOptionalTile(signpost.tile);
                    }
                }
            }
            for (int i = 0; i < countof(mapAndTime.unitMoveDestinationXYPairs); ++i) {
                for (int j = 0; j < countof(mapAndTime.unitMoveDestinationXYPairs[i]); ++j) {
                    if (mapAndTime.unitMoveDestinationXYPairs[i][j].x > 0) {
                        shiftPosition(mapAndTime.unitMoveDestinationXYPairs[i][j].x,
                            mapAndTime.unitMoveDestinationXYPairs[i][j].y);
                    }
                }
            }
            for (int i = 0; i < countof(mapAndTime.attackVectors); ++i) {
                for (int j = 0; j < countof(mapAndTime.attackVectors[i]); ++j) {
                    if (mapAndTime.attackVectors[i][j].x > 0) {
                        shiftPosition(mapAndTime.attackVectors[i][j].x, mapAndTime.attackVectors[i][j].y);
                    }
                }
            }

            for (int id = 1; id < countof(DAT_TribesState.tribes); ++id) {
                Map::Units::Tribe& tribe = DAT_TribesState.tribes[id];
                if (tribe.tribeState == 0) {
                    continue;
                }
                if (tribe.targetX != 0 || tribe.targetY != 0) {
                    shiftPosition(tribe.targetX, tribe.targetY);
                }
                for (int i = 0; i < tribe.rallyPointCount && i < countof(tribe.rallyPointArray); ++i) {
                    shiftPosition(tribe.rallyPointArray[i][0], tribe.rallyPointArray[i][1]);
                }
                tribe.attackTargetTile = convertOptionalTile(tribe.attackTargetTile);
                // not converted by Crusader DE
                tribe.attackTargetDestinationTile = convertOptionalTile(tribe.attackTargetDestinationTile);
            }

            // Walls, crenels, moats and pitch ditches keep an index into locationsArray instead of a tile.
            for (int id = 1; id < countof(DAT_AIVState.aivs); ++id) {
                AI::AIV::AIVSpec& aiv = DAT_AIVState.aivs[id];
                for (int i = 0; i < aiv.totalSteps && i < countof(aiv.aivBuildingSteps); ++i) {
                    AI::AIVBuildingStep& step = aiv.aivBuildingSteps[i];
                    int const type = step.buildingType;
                    if (step.buildStatus != AI::AIVBSS_disabled && type != Map::M_MAPPER_WALL
                        && type != Map::M_MAPPER_CRENAL && type != Map::M_MAPPER_CRENAL2
                        && type != Map::M_MAPPER_WOODWALL && type != Map::M_MAPPER_PITCH_DITCH
                        && type != Map::M_MAPPER_MOAT) {
                        step.location.tile.tile = convertOptionalTile(step.location.tile.tile);
                    }
                }
                for (int i = 0; i < aiv.wallLocationsArrayIndex && i < countof(aiv.locationsArray); ++i) {
                    aiv.locationsArray[i] = convertOptionalTile(aiv.locationsArray[i]);
                }
                // not converted by Crusader DE
                if (aiv.keepX != 0) {
                    shiftPosition(aiv.keepX, aiv.keepY);
                    shiftPosition(aiv.keepXOffset, aiv.keepYOffset);
                }
            }
        }
    }

} // namespace IO
} // namespace OpenSHC
