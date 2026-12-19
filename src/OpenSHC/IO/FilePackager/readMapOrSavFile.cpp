#include "../FilePackager.func.hpp"

#include "OpenSHC/Audio/mss/SoundSystem.func.hpp"
#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Global.func.hpp"
#include "OpenSHC/IO/DecoderState.func.hpp"
#include "OpenSHC/IO/LowLevelMemory.func.hpp"
#include "OpenSHC/IO/ResourceManager.func.hpp"
#include "OpenSHC/OS.func.hpp"
#include "OpenSHC/Synchrony.func.hpp"

#include "OpenSHC/Globals/DAT_AICState.hpp"
#include "OpenSHC/Globals/DAT_BlendingDefinedData.hpp"
#include "OpenSHC/Globals/DAT_DecoderState.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_LowLevelMemory.hpp"
#include "OpenSHC/Globals/DAT_MapPropertiesState.hpp"
#include "OpenSHC/Globals/DAT_MinimapViewState.hpp"
#include "OpenSHC/Globals/DAT_ResourceManager.hpp"
#include "OpenSHC/Globals/DAT_SkirmishLobbySetupStructureLongMapName.hpp"
#include "OpenSHC/Globals/DAT_SoundEffectsHelperData1.hpp"
#include "OpenSHC/Globals/DAT_SoundSystemState.hpp"
#include "OpenSHC/Globals/TIME_ReceivedMessage_2.hpp"
#if OPENSHC_MAP_SIZE != OPENSHC_MAP_SIZE_ORIGINAL
#include "OpenSHC/Map/TileMapState.func.hpp"
#include "OpenSHC/Random/RNG.func.hpp"
#include "OpenSHC/Globals/DAT_AIVState.hpp"
#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_EntityState.hpp"
#include "OpenSHC/Globals/DAT_LandscapeState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"
#include "OpenSHC/Globals/DAT_TroopValueState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/SEC_RNG.hpp"
#endif

namespace OpenSHC {
namespace IO {

#if OPENSHC_MAP_SIZE != OPENSHC_MAP_SIZE_ORIGINAL
    // A map of the original's 400 tile grid is centred in the larger grid, as the original centres a 160 or 200 tile
    // map in its own: the tile at (x, y) moves to (x + gridShift, y + gridShift). Crusader DE converts its maps the same
    // way (its map version 0xD2).
    namespace {
        int const originalHalf = OPENSHC_MAP_SIZE_ORIGINAL / 2;
        int const originalTilesCount = 2 * originalHalf * (originalHalf + 1);
        int const gridShift = (OPENSHC_MAP_SIZE - OPENSHC_MAP_SIZE_ORIGINAL) / 2;
        // micro positions have eight steps per tile
        int const microShift = gridShift * 8;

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

        int convertOriginalTile(int tile)
        {
            if (tile < 0 || tile >= originalTilesCount) {
                return tile;
            }
            int row = 0;
            int lastRow = OPENSHC_MAP_SIZE_ORIGINAL - 1;
            while (row < lastRow) {
                int const middle = (row + lastRow + 1) / 2;
                if (firstTileOfRow(middle, OPENSHC_MAP_SIZE_ORIGINAL) <= tile) {
                    row = middle;
                } else {
                    lastRow = middle - 1;
                }
            }
            int const x = firstColumnOfRow(row, OPENSHC_MAP_SIZE_ORIGINAL) + tile
                - firstTileOfRow(row, OPENSHC_MAP_SIZE_ORIGINAL) + gridShift;
            int const y = row + gridShift;
            return firstTileOfRow(y, OPENSHC_MAP_SIZE) + x - firstColumnOfRow(y, OPENSHC_MAP_SIZE);
        }

        int convertOptionalTile(int tile)
        {
            return tile != 0 ? convertOriginalTile(tile) : 0;
        }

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

        // A tile layer of the original grid holds originalTilesCount elements per plane, row by row; each row moves
        // as a whole to its place in the larger grid.
        void scatterOriginalLayer(char* source, char* destination, int elementSize)
        {
            for (int row = 0; row < OPENSHC_MAP_SIZE_ORIGINAL; ++row) {
                int const first = firstTileOfRow(row, OPENSHC_MAP_SIZE_ORIGINAL);
                int const width = firstTileOfRow(row + 1, OPENSHC_MAP_SIZE_ORIGINAL) - first;
                int const target = firstTileOfRow(row + gridShift, OPENSHC_MAP_SIZE)
                    + firstColumnOfRow(row, OPENSHC_MAP_SIZE_ORIGINAL) + gridShift
                    - firstColumnOfRow(row + gridShift, OPENSHC_MAP_SIZE);
                DAT_LowLevelMemory.copyData(
                    width * elementSize, source + first * elementSize, destination + target * elementSize);
            }
        }

        // The AI heat maps hold one cell per five by five tiles, indexed [x][y]; each column of cells moves as a whole.
        void readOriginalHeatMaps(void* data, int dataSize, bool isCompressed, char* layerBuffer)
        {
            int const originalCellsPerSide = OPENSHC_MAP_SIZE_ORIGINAL / OPENSHC_MAP_AI_CELL_SIZE;
            int const cellShift = gridShift / OPENSHC_MAP_AI_CELL_SIZE;
            int const columnSize = originalCellsPerSide * (int)sizeof(DAT_AIVState.heatMaps[0][0]);
            if (gridShift % OPENSHC_MAP_AI_CELL_SIZE != 0 || dataSize != originalCellsPerSide * columnSize) {
                return;
            }
            char* source = (char*)data;
            if (isCompressed) {
                DAT_DecoderState.decodeData(data, layerBuffer);
                source = layerBuffer;
            }
            DAT_LowLevelMemory.fillMemory_ByteValue(sizeof(DAT_AIVState.heatMaps), 0, DAT_AIVState.heatMaps);
            for (int x = 0; x < originalCellsPerSide; ++x) {
                DAT_LowLevelMemory.copyData(
                    columnSize, source + x * columnSize, &DAT_AIVState.heatMaps[x + cellShift][cellShift]);
            }
        }

        // Reads a section of an original grid's file whose size depends on the grid. Tile layers and the AI heat maps
        // (1114) are converted; the wildlife grid (1034) is left out, prepareMap rebuilds it. Returns false for any
        // other section, which is read as it is.
        bool readOriginalGridSection(int sectionId, void* memory, int memorySize, void* data, int dataSize,
            bool isCompressed, char* layerBuffer)
        {
            if (sectionId == 1034) {
                return true;
            }
            if (sectionId == 1114) {
                readOriginalHeatMaps(data, dataSize, isCompressed, layerBuffer);
                return true;
            }
            int const elementsPerTile = memorySize / OPENSHC_MAP_TILES_COUNT;
            if (memorySize % OPENSHC_MAP_TILES_COUNT != 0 || dataSize != elementsPerTile * originalTilesCount) {
                return false;
            }
            char* source = (char*)data;
            if (isCompressed) {
                DAT_DecoderState.decodeData(data, layerBuffer);
                source = layerBuffer;
            }

            if (memory == DAT_TileMapState.RandomLayer) {
                // the tiles outside the old map get random numbers as in setupTileMapSections
                for (int tile = 0; tile < countof(DAT_TileMapState.RandomLayer); tile++) {
                    SEC_RNG.nextRandomNumber2();
                    DAT_TileMapState.RandomLayer[tile] = SEC_RNG.currentNumber2;
                }
            } else {
                DAT_LowLevelMemory.fillMemory_ByteValue(memorySize, 0, memory);
            }

            // the pathfinding costs (1105) are nine planes of bytes, every other layer a single plane
            int const planes = elementsPerTile == 9 ? 9 : 1;
            int const elementSize = elementsPerTile / planes;
            for (int plane = 0; plane < planes; ++plane) {
                scatterOriginalLayer(source + plane * originalTilesCount * elementSize,
                    (char*)memory + plane * OPENSHC_MAP_TILES_COUNT * elementSize, elementSize);
            }
            return true;
        }

        // Moves what stands on the map: the fields Crusader DE converts for its files of version 0xD2 and older.
        void convertOriginalGridObjects()
        {
            for (int id = 1; id < countof(DAT_BuildingsState.buildings); ++id) {
                Map::Buildings::Building& building = DAT_BuildingsState.buildings[id];
                if (building.logicalState == 0) {
                    continue;
                }
                shiftPosition(building.x, building.y);
                building.currentTilePositionAdjusted = convertOriginalTile(building.currentTilePositionAdjusted);
                if (building.buildingEntryX != 0 || building.buildingEntryY != 0) {
                    shiftPosition(building.buildingEntryX, building.buildingEntryY);
                }
                building.microX += microShift;
                building.microY += microShift;
                for (int i = 0; i < countof(building.tileRefs); ++i) {
                    building.tileRefs[i] = convertOptionalTile(building.tileRefs[i]);
                }
                // not converted by Crusader DE: the towers' corner and the tiles setMiscDisplayLayer marks
                if (building.someX != 0) {
                    shiftPosition(building.someX, building.someY);
                }
                building.secondTileUnk = convertOptionalTile(building.secondTileUnk);
                building.miscDisplayLayerTile = convertOptionalTile(building.miscDisplayLayerTile);
            }

            for (int id = 1; id < countof(DAT_LandscapeState.trees); ++id) {
                Map::Trees::Tree& tree = DAT_LandscapeState.trees[id];
                if (tree.state == 0) {
                    continue;
                }
                shiftPosition(tree.xPosition, tree.yPosition);
                tree.tile = convertOriginalTile(tree.tile);
                shiftMicroPosition(tree.microX, tree.microY);
            }

            for (int id = 1; id < countof(DAT_LandscapeState.rocks); ++id) {
                Map::Rocks::Rock& rock = DAT_LandscapeState.rocks[id];
                if (rock.one == 0) {
                    continue;
                }
                shiftPosition(rock.x, rock.y);
                rock.tile = convertOriginalTile(rock.tile);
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
                if (unit.destinationX_2Unk != 0) {
                    shiftPosition(unit.destinationX_2Unk, unit.destinationY_2Unk);
                }
                if (unit._someX_2 != 0) {
                    shiftPosition(unit._someX_2, unit._someY_2);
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
                unit.tile = convertOriginalTile(unit.tile);
                unit.destinationTilePosition = convertOptionalTile(unit.destinationTilePosition);
                unit.previousTilePosition = convertOptionalTile(unit.previousTilePosition);
                unit.nextTileUnk = convertOptionalTile(unit.nextTileUnk);
                unit.currentTilePosition_2Unk = convertOptionalTile(unit.currentTilePosition_2Unk);
                unit.field_0x60 = convertOptionalTile(unit.field_0x60);
                unit.targetedBuildingTile = convertOptionalTile(unit.targetedBuildingTile);
                // the siege engines and the lord's household use the dig tile fields for counts
                int const type = unit.unitType;
                if (unit.isSelectable_OR_matchTime != 0
                    && unit.digTileX__OR__countCurrentlyManningEnginers__OR__forCowsRandomBelow300 != 0
                    && type != Map::Units::UT_S_CATAPULT && type != Map::Units::UT_S_TREBUCHET
                    && type != Map::Units::UT_S_MANGONEL && type != Map::Units::UT_GHOST
                    && type != Map::Units::UT_LORD && type != Map::Units::UT_LADY
                    && type != Map::Units::UT_JESTER && type != Map::Units::UT_S_FBALLISTA) {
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
                entity.tile = convertOriginalTile(entity.tile);
            }

            for (int id = 0; id < countof(DAT_EntityState.seagullArray); ++id) {
                Map::Entities::ExtraEntityInfo& seagull = DAT_EntityState.seagullArray[id];
                if (seagull.field_0x8 == 0) {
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
                moat.tile = convertOriginalTile(moat.tile);
            }

            for (int id = 0; id < countof(DAT_TileMapState.pitchDitches); ++id) {
                Map::PitchDitch& ditch = DAT_TileMapState.pitchDitches[id];
                if (ditch.owner == 0) {
                    continue;
                }
                shiftPosition(ditch.x, ditch.y);
                ditch.tile = convertOriginalTile(ditch.tile);
            }

            for (int id = 1; id < countof(DAT_PathFindingState.climbData); ++id) {
                Map::ClimbData& climb = DAT_PathFindingState.climbData[id];
                if (climb.canBeUsed != TRUE) {
                    continue;
                }
                climb.bottomXPosition += gridShift;
                climb.bottomYPosition += gridShift;
                climb.bottomTilePosition = convertOriginalTile(climb.bottomTilePosition);
                climb.topXPosition += gridShift;
                climb.topYPosition += gridShift;
                climb.topTilePositionUnk = convertOriginalTile(climb.topTilePositionUnk);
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
        // has started: the fields Crusader DE converts for its files of version 0xD2 and older, named by our structures.
        // DE's MapAndTimeState holds four more bytes before the signposts, so its offsets differ from there on.
        void convertOriginalGridState()
        {
            Map::AttackInfo& attack = DAT_TroopValueState.attackInfo;
            convertAttackTiles(attack.high2ValuesArray, attack.high2, countof(attack.high2ValuesArray));
            convertAttackTiles(attack.arch2ValuesArray, attack.arch2, countof(attack.arch2ValuesArray));
            convertAttackTiles(attack.lordValuesArray, attack.lord3, countof(attack.lordValuesArray));
            convertAttackTiles(attack.peopleValuesArray, attack.people2, countof(attack.peopleValuesArray));
            convertAttackPoints(attack.archerPointArray, attack.archerPoints, countof(attack.archerPointArray));
            convertAttackPoints(attack.supportPointsArray, attack.supportPoints, countof(attack.supportPointsArray));
            convertAttackPoints(attack.tentPointsValues, attack.tentPoints, countof(attack.tentPointsValues));
            for (int i = 0;
                i < attack.targetedBuildingTilesArraySize && i < countof(attack.targetedBuildingTilesArray); ++i) {
                attack.targetedBuildingTilesArray[i] = convertOptionalTile(attack.targetedBuildingTilesArray[i]);
            }
            for (int i = 0; i < attack.nof_fpoints && i < countof(attack.nof_fpointsArray); ++i) {
                shiftPosition(attack.nof_fpointsArray[i][0], attack.nof_fpointsArray[i][1]);
            }
            for (int i = 0; i < countof(attack.spottedEnemyTiles); ++i) {
                attack.spottedEnemyTiles[i].tile = convertOptionalTile(attack.spottedEnemyTiles[i].tile);
            }
            for (int i = 0; i < attack.unitIDIndex_0x2c520 && i < countof(attack.tileArray_0x2bd50); ++i) {
                attack.tileArray_0x2bd50[i] = convertOptionalTile(attack.tileArray_0x2bd50[i]);
            }
            // an x and y at 0x46A00, in the padding: naming them in AttackInfo.hpp changes the code the original's
            // grid builds
            int* const pairInPadding = (int*)&attack.padding_0x469f8[0x46A00 - 0x469F8];
            if (pairInPadding[0] != 0) {
                shiftPosition(pairInPadding[0], pairInPadding[1]);
            }
            for (int player = 0; player < countof(attack.playerInfo); ++player) {
                Map::AttackInfoSubElement& info = attack.playerInfo[player];
                convertAttackTiles(info.hackValuesArray, info.hack2, countof(info.hackValuesArray));
                convertAttackTiles(info.scaleValuesArray, info.scale2, countof(info.scaleValuesArray));
                convertAttackTiles(info.townValuesArray, info.town2, countof(info.townValuesArray));
                convertAttackTiles(info.gateValuesArray, info.some1000ArrayIndex_2, countof(info.gateValuesArray));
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
            for (int i = 0; i < countof(mapAndTime.somePairArray); ++i) {
                if (mapAndTime.somePairArray[i].x > 0) {
                    shiftPosition(mapAndTime.somePairArray[i].x, mapAndTime.somePairArray[i].y);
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
                tribe.someTile = convertOptionalTile(tribe.someTile);
                // not converted by Crusader DE
                tribe.someTile2 = convertOptionalTile(tribe.someTile2);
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
#endif

    // FUNCTION: STRONGHOLDCRUSADER 0x00474A20
    void FilePackager::readMapOrSavFile(MapSectionAddress* mapSectionAddrArray)
    {
        RenderLoadAndSaveBar* _loadAndSaveBarFunc = this->loadAndSaveBarFunc;
        this->loadAndSaveBarFunc = NULL;

        this->tempMem = OS::_malloc(OPENSHC_MAP_FILE_BUFFER_SIZE);
        if (!this->tempMem) {
            return;
        }

        void* _previewOrDescriptionUnk = OS::_malloc(100000);
        if (!_previewOrDescriptionUnk) {
            return;
        }

        char* _mapName = DAT_ResourceManager.getFileNameOfCurrentActiveResource();
        int const _fileDescriptor = OS::_ucrt_open(_mapName, _O_BINARY, 0);
        if (_fileDescriptor == -1) {
            OS::_free_base(_previewOrDescriptionUnk);
            OS::_free_base(this->tempMem);
            this->tempMem = NULL;
            return;
        }

        if (DAT_SoundEffectsHelperData1.SEC_Section1079.musicState == 5) {
            DAT_SoundEffectsHelperData1.SEC_Section1079.musicState = 1;
            DAT_SoundSystemState.setSomeSoundTime();
        }

        DAT_SoundSystemState.mapLoadingAndLaunchGameRelated1();

        DAT_LowLevelMemory.fillMemory_IntegerValue(sizeof(DAT_GameState.mapAndTime), 0, &DAT_GameState.mapAndTime);

        DAT_GameCore.temporaryTextBufferOfSize1000[0] = '\0';
        DAT_GameCore.mapU4Int0 = 0;
        DAT_GameCore.mapU4Int1 = 0;

        for (int i = 0; i < 9; ++i) {
            DAT_BlendingDefinedData.PlayerSlotUnitColor[i] = DAT_BlendingDefinedData.DefaultPlayerSlotUnitColor[i];
        }

        DAT_GameState.fillWith0xFF();

        DAT_GameCore.mapU4Int3_balanced = 0;
        DAT_GameState.mapAndTime.skirmishExtremeMode = 0;
        DAT_GameState.mapAndTime.skirmishExtremeMode2 = 0;
        DAT_GameCore.isVictoryOrDefeatUnk = 0;
        DAT_GameCore.altRToggleMinimapHideWildlife = 0;

        for (int i = 0; i < 8; ++i) {
            DAT_MinimapViewState.DAT_MapU4B64.keepPositions[i].x = -1;
            DAT_MinimapViewState.DAT_MapU4B64.keepPositions[i].y = -1;
        }
        for (int i = 0; i < 9; ++i) {
            DAT_GameState.mapAndTime.playerGroupArray[i] = 0;
        }
        for (int i = 0; i < 1000; ++i) {
            DAT_AICState.tribeIDArray[i] = 0;
            DAT_AICState.tribeUIDArray[i] = 0;
        }

        OS::_ucrt_read(_fileDescriptor, &this->directorySize, sizeof(this->directorySize));
        if (this->directorySize < 0) {
            int _size;

            // preview size
            OS::_ucrt_read(_fileDescriptor, &_size, sizeof(_size));
            if (_size) {
                OS::_ucrt_read(_fileDescriptor, _previewOrDescriptionUnk, _size);

                // description size
                OS::_ucrt_read(_fileDescriptor, &_size, sizeof(_size));
                if (_size) {
                    OS::_ucrt_read(_fileDescriptor, &DAT_GameCore.descriptionUseStringTable,
                        sizeof(DAT_GameCore.descriptionUseStringTable));
                    OS::_ucrt_read(_fileDescriptor, &DAT_GameCore.descriptionStringTableIndex,
                        sizeof(DAT_GameCore.descriptionStringTableIndex));
                    OS::_ucrt_read(_fileDescriptor, _previewOrDescriptionUnk, _size - 8);
                    DAT_DecoderState.decodeData(_previewOrDescriptionUnk, DAT_GameCore.temporaryTextBufferOfSize1000);

                    // Map.u1 size
                    OS::_ucrt_read(_fileDescriptor, &_size, sizeof(_size));
                    if (_size) {
                        OS::_ucrt_read(_fileDescriptor, &DAT_GameSynchronyState.savedMapTimeInTicks,
                            sizeof(DAT_GameSynchronyState.savedMapTimeInTicks));
                        OS::_ucrt_read(_fileDescriptor, &DAT_GameSynchronyState.savedUnitsCRC32Hash,
                            sizeof(DAT_GameSynchronyState.savedUnitsCRC32Hash));

                        // Map.u2 size
                        OS::_ucrt_read(_fileDescriptor, &_size, sizeof(_size));
                        if (_size != 0) {
                            OS::_ucrt_read(_fileDescriptor, &DAT_GameCore.U2_mapType_singleOrMulti,
                                sizeof(DAT_GameCore.U2_mapType_singleOrMulti));
                            OS::_ucrt_read(
                                _fileDescriptor, &DAT_GameCore.mapU2MiddleBytes, sizeof(DAT_GameCore.mapU2MiddleBytes));
                            OS::_ucrt_read(_fileDescriptor, &DAT_GameCore.mapU2PlayersCount,
                                sizeof(DAT_GameCore.mapU2PlayersCount));

                            // Map.u3 size
                            OS::_ucrt_read(_fileDescriptor, &_size, sizeof(_size));
                            if (_size) {
                                OS::_ucrt_read(_fileDescriptor, &DAT_MapPropertiesState.scenarionMissionType,
                                    sizeof(DAT_MapPropertiesState.scenarionMissionType));

                                if (_size > 4) {
                                    OS::_ucrt_read(_fileDescriptor, &DAT_MapPropertiesState.SEC_U3_MapType2_1,
                                        sizeof(DAT_MapPropertiesState.SEC_U3_MapType2_1));

                                    if (_size > 8) {
                                        OS::_ucrt_read(_fileDescriptor, &DAT_GameCore.U3_mapLockedState,
                                            sizeof(DAT_GameCore.U3_mapLockedState));

                                        if (_size > 12) {
                                            OS::_ucrt_read(
                                                _fileDescriptor, DAT_GameCore.standaloneFilename, _size - 16);

                                            if (_size >= 93) {
                                                OS::_ucrt_read(_fileDescriptor, &DAT_GameCore.mapU3EndInt,
                                                    sizeof(DAT_GameCore.mapU3EndInt));
                                            }
                                        }
                                    }
                                }

                                OS::_ucrt_read(_fileDescriptor, &_size, sizeof(_size));
                                if (_size) {
                                    OS::_ucrt_read(
                                        _fileDescriptor, &DAT_GameCore.mapU4Int0, sizeof(DAT_GameCore.mapU4Int0));

                                    if (_size > 4) {
                                        OS::_ucrt_read(
                                            _fileDescriptor, &DAT_GameCore.mapU4Int1, sizeof(DAT_GameCore.mapU4Int1));

                                        if (_size > 8) {
                                            OS::_ucrt_read(_fileDescriptor,
                                                &DAT_GameSynchronyState.skirmishAutoSaveEveryMinutes,
                                                sizeof(DAT_GameSynchronyState.skirmishAutoSaveEveryMinutes));

                                            if (_size > 12) {
                                                OS::_ucrt_read(_fileDescriptor, &DAT_GameCore.mapU4Int3_balanced,
                                                    sizeof(DAT_GameCore.mapU4Int3_balanced));
                                                OS::_ucrt_read(_fileDescriptor, &DAT_MinimapViewState.DAT_MapU4B64,
                                                    sizeof(DAT_MinimapViewState.DAT_MapU4B64));
                                            }
                                        }
                                    }
                                    OS::_ucrt_read(_fileDescriptor, &_size, sizeof(_size));
                                }
                            }
                        }
                    }
                }
            }
            OS::_ucrt_read(_fileDescriptor, &this->directorySize, sizeof(this->directorySize));
        }

        if (this->directorySize == sizeof(this->directorySize) + sizeof(this->oldDirectory)) {
            OS::_ucrt_read(_fileDescriptor, &this->oldDirectory, sizeof(this->oldDirectory));
            this->copyFromOldToNewMapDirectory();
        } else {
            OS::_ucrt_read(_fileDescriptor, &this->directory, this->directorySize - sizeof(this->directorySize));
        }

#if OPENSHC_MAP_SIZE != OPENSHC_MAP_SIZE_ORIGINAL
        // A file of another grid has tile layers of another size, and everything in it stands on that grid's tiles. A
        // map or saved game of the original's grid is converted; a file of any other grid is not read: an empty map of
        // the whole grid takes its place.
        bool fromOriginalGrid = false;
        char* layerBuffer = NULL;
        for (int section = 0; section < this->directory.sectionCount; ++section) {
            if (this->directory.id[section] == 1003 // the logic layer
                && this->directory.uncompressedSize[section] != sizeof(DAT_TileMapState.LogicLayer)) {
                if (this->directory.uncompressedSize[section]
                    == originalTilesCount * (int)sizeof(DAT_TileMapState.LogicLayer[0])) {
                    // the largest layer of the original grid: the nine planes of pathfinding costs
                    layerBuffer = (char*)OS::_malloc(sizeof(DAT_TileMapState.SEC_PathfindingCostTileMap1105)
                        / OPENSHC_MAP_TILES_COUNT * originalTilesCount);
                    if (layerBuffer) {
                        fromOriginalGrid = true;
                        break;
                    }
                }
                OS::_ucrt_close(_fileDescriptor);
                OS::_free_base(_previewOrDescriptionUnk);
                OS::_free_base(this->tempMem);
                this->tempMem = NULL;
                DAT_TileMapState.setupAllMapSections();
                DAT_TileMapState.mapSize = OPENSHC_MAP_SIZE;
                DAT_TileMapState.resetHeightAndMapBorders(OPENSHC_MAP_SIZE);
                return;
            }
        }
#endif

        OS::_ucrt_read(_fileDescriptor, this->tempMem, this->directory.filePayloadSize);
        OS::_ucrt_close(_fileDescriptor);

        DAT_GameCore.descriptionUseStringTable = 0;

        // Block needed to remove referenced variable from global stack. Otherwise it would contribute to stack size.
        {
            int _hardcodedMapTextAddressUnk;
            Global::GetStringBasedOnHardcodedMaps(
                DAT_ResourceManager.getCurrentResourceCoreNameUnk(), &_hardcodedMapTextAddressUnk);
            if (_hardcodedMapTextAddressUnk) {
                DAT_GameCore.descriptionUseStringTable = 1;
                DAT_GameCore.descriptionStringTableIndex = _hardcodedMapTextAddressUnk;
            }
        }

        this->versionNumOfCurrentFileTypeUnk = this->directory.magicNumOfFileType;
        if (_loadAndSaveBarFunc) {
            (*_loadAndSaveBarFunc)(50);
        }
        this->currentlyReadFileSectionIndex = 0;
        this->directory.filePayloadSize = 0;

        MapSectionAddress* _sectionAddressListStart = mapSectionAddrArray;
        while (this->currentlyReadFileSectionIndex < this->directory.sectionCount) {
            mapSectionAddrArray = _sectionAddressListStart;

            if (this->directory.id[this->currentlyReadFileSectionIndex] == 1095
                && this->directory.uncompressedSize[this->currentlyReadFileSectionIndex] > 4) {
                ++this->currentlyReadFileSectionIndex;
                continue;
            }

            while (this->currentlyReadFileSectionIndex < 150) {
                this->currentlyReadFileSectionMemory = mapSectionAddrArray->address;
                this->currentlyReadFileSectionSize = mapSectionAddrArray->size;
                if (this->currentlyReadFileSectionMemory <= NULL
                    || this->directory.id[this->currentlyReadFileSectionIndex] == mapSectionAddrArray->sectionId) {
                    break;
                }
                ++mapSectionAddrArray;
            }

#if OPENSHC_MAP_SIZE != OPENSHC_MAP_SIZE_ORIGINAL
            bool const isConverted = fromOriginalGrid && this->currentlyReadFileSectionMemory > NULL
                && !mapSectionAddrArray->unknown
                && readOriginalGridSection(mapSectionAddrArray->sectionId, this->currentlyReadFileSectionMemory,
                    this->currentlyReadFileSectionSize,
                    (void*)((int)this->tempMem + this->directory.offset[this->currentlyReadFileSectionIndex]),
                    this->directory.uncompressedSize[this->currentlyReadFileSectionIndex],
                    this->directory.isCompressed[this->currentlyReadFileSectionIndex]
                        && !this->CRASHES_saveUncompressedUnk,
                    layerBuffer);
            if (!isConverted && this->currentlyReadFileSectionMemory > NULL && !mapSectionAddrArray->unknown) {
#else
            if (this->currentlyReadFileSectionMemory > NULL && !mapSectionAddrArray->unknown) {
#endif
                if (!this->directory.isCompressed[this->currentlyReadFileSectionIndex]
                    || this->CRASHES_saveUncompressedUnk) {

                    if (mapSectionAddrArray->sectionId == 1124
                        && this->directory.uncompressedSize[this->currentlyReadFileSectionIndex]
                            == sizeof(SkirmishLobbySetupStructureLongName)) {
                        DAT_LowLevelMemory.copyData(sizeof(SkirmishLobbySetupStructureLongName),
                            (void*)((int)this->tempMem + this->directory.offset[this->currentlyReadFileSectionIndex]),
                            &DAT_SkirmishLobbySetupStructureLongMapName);
                        OpenSHC::Synchrony::VersionUpgradeOldSection1124();
                    } else {
                        DAT_LowLevelMemory.copyData(
                            this->directory.uncompressedSize[this->currentlyReadFileSectionIndex],
                            (void*)((int)this->tempMem + this->directory.offset[this->currentlyReadFileSectionIndex]),
                            this->currentlyReadFileSectionMemory);
                    }

                } else {
                    DAT_DecoderState.decodeData(
                        (void*)((int)this->tempMem + this->directory.offset[this->currentlyReadFileSectionIndex]),
                        this->currentlyReadFileSectionMemory);
                }
            }

            if (_loadAndSaveBarFunc) {
                (*_loadAndSaveBarFunc)(
                    (this->currentlyReadFileSectionIndex * 950) / (this->directory.sectionCount - 1) + 50);
            }
            ++this->currentlyReadFileSectionIndex;
        }

        OS::_free_base(this->tempMem);
        OS::_free_base(_previewOrDescriptionUnk);
#if OPENSHC_MAP_SIZE != OPENSHC_MAP_SIZE_ORIGINAL
        if (fromOriginalGrid) {
            OS::_free_base(layerBuffer);
            convertOriginalGridObjects();
            convertOriginalGridState();
        }
#endif

        this->tempMem = NULL;
        DAT_SoundEffectsHelperData1.DAT_NegativeCountdownMin1ToMin4Becomes0 = 0;
        DAT_SoundEffectsHelperData1.field_0x50 = 0;
        DAT_SoundSystemState.currentSoundID_0x3278 = -1;
        DAT_GameCore.field_0xa0 = DAT_GameCore.mapTimeInTicks;
        if (DAT_GameCore.gameMode_2 == Game::GM_CAMPAIGN_MISSION) {
            DAT_GameCore.historicCampaignNumber = 4;

            if (DAT_GameCore.missionNumber1to20 <= 15) {
                DAT_GameCore.historicCampaignNumber = 3;
            }

            if (DAT_GameCore.missionNumber1to20 <= 10) {
                DAT_GameCore.historicCampaignNumber = 2;
            }

            if (DAT_GameCore.missionNumber1to20 <= 5) {
                DAT_GameCore.historicCampaignNumber = 1;
            }
        }

        DAT_GameCore.timeSum_2 = timeGetTime() - DAT_GameCore.gameDuration;
        TIME_ReceivedMessage_2 = 0;
    }

} // namespace IO
} // namespace OpenSHC
