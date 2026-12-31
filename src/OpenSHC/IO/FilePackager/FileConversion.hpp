/**
  HAND WRITTEN - not generated.

  path: 'OpenSHC/IO/FilePackager/FileConversion.hpp'

  Reads maps and saved games of other sizes than this build's: those of the original, of Crusader Extreme, of
  Crusader Definitive Edition and of OpenSHC builds with smaller limits. Only builds with OPENSHC_CONVERTS_FILES include
  it (src/precomp/CompileMacros.h). docs/wiki/map-size.md describes the formats.

  Every section says how large it is, so the number of records it holds follows from its size. The records of a list are
  copied one by one, each in the pieces its layout consists of; the slots a larger list adds stay empty. A file that
  uses more slots than this build has, or a larger grid, is not read.
*/

#pragma once

#include "OpenSHC/Map/Buildings/BuildingType.hpp"
#include "OpenSHC/Map/Entities/EntityType.hpp"
#include "OpenSHC/Map/Units/UnitType.hpp"

#include "OpenSHC/Globals/DAT_GameCore.hpp"

#include "GridConversion.hpp"

namespace OpenSHC {
namespace IO {

    namespace {
        // The first number of a file by Crusader DE, in place of the original's -1. Its header has more fields.
        int const definitiveHeaderMarker = -2;
        // the limits of Crusader DE and the sizes of its records
        // its map and time state: up to version 227 or later, and with one more int in version 236
        int const definitiveMapAndTimeBytes = 533616;
        int const definitivePlayerBytes = 22588;
        int const definitiveTribeBytes = 1672;
        int const originalMapAndTimeBytes = 262608;
        int const originalPlayerBytes = 14836;
        int const originalTribeBytes = 820;
        int const heatMapCellBytes = sizeof(DAT_AIVState.heatMaps[0][0]);
        int const playersCount = countof(DAT_GameState.playerDataArray);

        // What the file that is being read holds.
        struct FileFormat {
            bool isDefinitive;
            int version;
            int unitBytes;
            int buildingSlots;
            int treeSlots;
        };
        FileFormat fileFormat;

        // ---- the directory ----

        // The section of ours that a section of a file belongs to, 0 for none. Crusader DE added 1000, 2000 or 3000 to
        // the ID of a section whenever it made it larger, so 2005 and 3005 are 1005, the height layer. 3101 and 4101
        // are sections of its own, and 3934 is the wildlife grid, which prepareMap rebuilds.
        int sectionOfFile(int id, bool isDefinitive)
        {
            if (id >= 2000) {
                int const section = id % 1000;
                if (section == 101 || section == 934 || section == 34) {
                    return 0;
                }
                return 1000 + section;
            }
            if (isDefinitive) {
                // Music and sounds are numbered differently there; the last sections of ours are 1001 to 1136, and
                // three in between are its own.
                if (id == 1034 || id == 1055 || id == 1079 || id == 1096 || id == 1128 || id > 1136) {
                    return 0;
                }
            }
            return id;
        }

        // Reads the rest of a directory whose size has been read. Crusader DE's has room for 200 sections, ours for
        // 150; the sections we do not know are left out. Returns false for a directory that makes no sense.
        bool readFileDirectory(int fileDescriptor, int directorySize, DirectoryStructNew& directory)
        {
            // seven numbers, the five lists and a last number, and the size itself
            int const slots = (directorySize - 9 * (int)sizeof(int)) / (5 * (int)sizeof(int));
            if (slots < 1 || slots > 1000) {
                return false;
            }
            int* const data = (int*)OS::_malloc(directorySize);
            if (!data) {
                return false;
            }
            int const dataSize = directorySize - sizeof(int);
            bool isRead = OS::_ucrt_read(fileDescriptor, data, dataSize) == dataSize;
            int const sectionCount = data[1];
            if (sectionCount < 0 || sectionCount > slots) {
                isRead = false;
            }
            if (isRead) {
                int const* const uncompressedSize = data + 7;
                int const* const compressedSize = uncompressedSize + slots;
                int const* const id = compressedSize + slots;
                int const* const isCompressed = id + slots;
                int const* const offset = isCompressed + slots;
                memset(&directory, 0, sizeof(directory));
                directory.filePayloadSize = data[0];
                directory.magicNumOfFileType = data[2];
                fileFormat.isDefinitive = slots > countof(directory.id);
                for (int i = 0; i < sectionCount; ++i) {
                    if (id[i] >= 2000) {
                        fileFormat.isDefinitive = true;
                    }
                }
                int count = 0;
                for (int i = 0; i < sectionCount && count < countof(directory.id); ++i) {
                    int const section = sectionOfFile(id[i], fileFormat.isDefinitive);
                    if (section != 0) {
                        directory.uncompressedSize[count] = uncompressedSize[i];
                        directory.compressedSize[count] = compressedSize[i];
                        directory.id[count] = section;
                        directory.isCompressed[count] = isCompressed[i];
                        directory.offset[count] = offset[i];
                        ++count;
                    }
                }
                directory.sectionCount = count;
            }
            OS::_free_base(data);
            return isRead;
        }

        // Reads the sections into the packager's buffer, a larger one if the file needs it.
        bool readFilePayload(int fileDescriptor, FilePackager& packager)
        {
            int const size = packager.directory.filePayloadSize;
            if (size < 0) {
                return false;
            }
            if (size > OPENSHC_FILE_BUFFER_SIZE) {
                void* const buffer = OS::_malloc(size);
                if (!buffer) {
                    return false;
                }
                OS::_free_base(packager.tempMem);
                packager.tempMem = buffer;
            }
            return OS::_ucrt_read(fileDescriptor, packager.tempMem, size) == size;
        }

        int findSection(DirectoryStructNew const& directory, int id)
        {
            for (int i = 0; i < directory.sectionCount; ++i) {
                if (directory.id[i] == id) {
                    return i;
                }
            }
            return -1;
        }

        int sizeOfSection(DirectoryStructNew const& directory, int id, int defaultSize)
        {
            int const section = findSection(directory, id);
            return section < 0 ? defaultSize : directory.uncompressedSize[section];
        }

        // Works out what the file holds from the sizes of its sections. Returns false if its grid does not fit.
        bool recogniseFile(DirectoryStructNew const& directory)
        {
            if (!setFileGrid(
                    sizeOfSection(directory, 1003, originalTilesCount * (int)sizeof(DAT_TileMapState.LogicLayer[0]))
                    / (int)sizeof(DAT_TileMapState.LogicLayer[0]))) {
                return false;
            }
            fileFormat.version = directory.magicNumOfFileType;
            fileFormat.buildingSlots
                = sizeOfSection(
                      directory, 1013, OPENSHC_MAX_BUILDINGS_ORIGINAL * (int)sizeof(DAT_BuildingsState.buildings[0]))
                / (int)sizeof(DAT_BuildingsState.buildings[0]);
            fileFormat.treeSlots
                = sizeOfSection(directory, 1014, OPENSHC_MAX_TREES_ORIGINAL * (int)sizeof(DAT_LandscapeState.trees[0]))
                / (int)sizeof(DAT_LandscapeState.trees[0]);
            // the oldest maps hold fewer of both, but their rocks follow the original's 2000 trees all the same
            if (fileFormat.buildingSlots < OPENSHC_MAX_BUILDINGS_ORIGINAL) {
                fileFormat.buildingSlots = OPENSHC_MAX_BUILDINGS_ORIGINAL;
            }
            if (fileFormat.treeSlots < OPENSHC_MAX_TREES_ORIGINAL) {
                fileFormat.treeSlots = OPENSHC_MAX_TREES_ORIGINAL;
            }
            // An OpenSHC build of a larger grid gives its units a longer path plan, two steps for each tile of the
            // width.
            int const unitsSize = sizeOfSection(directory, 1015, 0);
            fileFormat.unitBytes = OPENSHC_UNIT_BYTES_ORIGINAL;
            if (!fileFormat.isDefinitive) {
                int const scaledUnitBytes = OPENSHC_UNIT_BYTES_ORIGINAL + fileGridSize - OPENSHC_MAP_SIZE_ORIGINAL;
                if (unitsSize == sizeof(DAT_UnitsState.units)) {
                    fileFormat.unitBytes = OPENSHC_UNIT_BYTES;
                } else if (unitsSize % scaledUnitBytes == 0) {
                    fileFormat.unitBytes = scaledUnitBytes;
                }
            }
            // maps of versions before 161 hold smaller units, which are read as they are, as the original does
            if (unitsSize % fileFormat.unitBytes != 0) {
                fileFormat.unitBytes = 0;
            }
            return true;
        }

        // ---- the lists ----

        struct Piece {
            int fileOffset;
            int offset;
            int bytes;
        };

        // A list of records. A slot of the file is in use when the number at stateOffset, one or two bytes, is not
        // zero.
        struct RecordList {
            char* memory;
            int recordBytes;
            int slots;
            int fileRecordBytes;
            int stateOffset;
            int stateBytes;
            int pieceCount;
            Piece pieces[12];
        };

        void addPiece(RecordList& list, int fileOffset, int offset, int bytes)
        {
            Piece const piece = { fileOffset, offset, bytes };
            list.pieces[list.pieceCount++] = piece;
        }

        template <typename Element, typename State>
        RecordList listOf(Element* memory, int slots, int stateOffset, State const&)
        {
            RecordList list;
            memset(&list, 0, sizeof(list));
            list.memory = (char*)memory;
            list.recordBytes = sizeof(Element);
            list.slots = slots;
            list.fileRecordBytes = sizeof(Element);
            list.stateOffset = stateOffset;
            list.stateBytes = sizeof(State);
            return list;
        }

#define LIST_OF(array, state) listOf(array, countof(array), offsetof_member(array[0], state), array[0].state)
#define offsetof_member(object, member) ((int)((char*)&(object).member - (char*)&(object)))

        // Describes the section as a list; returns false for any other section.
        bool describeList(int section, int dataSize, RecordList& list)
        {
            switch (section) {
            case 1013:
                list = LIST_OF(DAT_BuildingsState.buildings, logicalState);
                break;
            case 1014:
                list = LIST_OF(DAT_LandscapeState.trees, state);
                break;
            case 1038:
                list = LIST_OF(DAT_LandscapeState.rocks, isInUse);
                break;
            case 1041:
                list = LIST_OF(DAT_TileMapState.moats, owner);
                break;
            case 1025:
                list = LIST_OF(DAT_EntityState.entityArray, logicalState);
                break;
            case 1015: {
                if (fileFormat.unitBytes == 0) {
                    return false;
                }
                list = LIST_OF(DAT_UnitsState.units, logicalState);
                int const plan = offsetof_member(DAT_UnitsState.units[0], pathPlanStart);
                int const planBytes = sizeof(DAT_UnitsState.units[0].pathPlanStart);
                int const filePlanBytes
                    = fileFormat.unitBytes - OPENSHC_UNIT_BYTES_ORIGINAL + OPENSHC_PATH_PLAN_STEPS_ORIGINAL / 2;
                list.fileRecordBytes = fileFormat.unitBytes;
                addPiece(list, 0, 0, plan);
                addPiece(list, plan, plan, filePlanBytes < planBytes ? filePlanBytes : planBytes);
                addPiece(list, plan + filePlanBytes, plan + planBytes, fileFormat.unitBytes - plan - filePlanBytes);
                return true;
            }
            case 1016: {
                // The maps of versions below 169 hold smaller tribes still; they are read as they are, and
                // upgradeTribeArrayLayoutForMapVersion widens them.
                if (fileFormat.version < 169) {
                    return false;
                }
                list = LIST_OF(DAT_TribesState.tribes, tribeState);
                Map::Units::Tribe const& tribe = DAT_TribesState.tribes[0];
                int const mask = offsetof_member(tribe, unitSelectionBitMasked);
                // Behind the units' bitmask the tribe goes on with field_0x1c8 and, at a multiple of four,
                // supportTribeUID.
                int const middle = offsetof_member(tribe, field_0x1c8);
                int const rest = offsetof_member(tribe, supportTribeUID);
                int const middleBytes = 0x1F4 - 0x1C8;
                int const restBytes = originalTribeBytes - 0x1F4;
                int fileMaskBytes = OPENSHC_UNIT_BITMASK_WORDS_ORIGINAL * 2;
                int fileMiddle = 0x1C8;
                if (dataSize == sizeof(DAT_TribesState.tribes) && !fileFormat.isDefinitive) {
                    return false;
                }
                if (dataSize % definitiveTribeBytes == 0) {
                    // 625 words, and two bytes to a multiple of four: Crusader DE has them right behind the bitmask,
                    // Crusader Extreme in front of supportTribeUID
                    list.fileRecordBytes = definitiveTribeBytes;
                    fileMaskBytes = 625 * 2;
                    fileMiddle = mask + fileMaskBytes + (fileFormat.isDefinitive ? 2 : 0);
                } else {
                    list.fileRecordBytes = originalTribeBytes;
                }
                int const maskBytes = sizeof(tribe.unitSelectionBitMasked);
                addPiece(list, 0, 0, mask);
                addPiece(list, mask, mask, fileMaskBytes < maskBytes ? fileMaskBytes : maskBytes);
                addPiece(list, fileMiddle, middle, middleBytes);
                addPiece(list, list.fileRecordBytes - restBytes, rest, restBytes);
                return true;
            }
            case 1022: {
                Game::Player::PlayerData const& player = DAT_GameState.playerDataArray[0];
                list = LIST_OF(DAT_GameState.playerDataArray, countInns);
                list.stateBytes = 0;
                list.fileRecordBytes
                    = dataSize < playersCount * originalPlayerBytes ? originalPlayerBytes : dataSize / playersCount;
                int const enemies = offsetof_member(player, enemyIDArray);
                int const enemiesBytes = sizeof(player.enemyIDArray);
                int const afterEnemies = offsetof_member(player, enemies);
                int const originalAfterEnemies = 0x2088;
                int fileEnemiesBytes = OPENSHC_MAX_NOTICED_ENEMIES_ORIGINAL * 2;
                if (fileFormat.isDefinitive && list.fileRecordBytes == definitivePlayerBytes) {
                    // The original's record with larger copies of some lists behind it, which start in the original's
                    // unused last 24 bytes. The offsets in the original's record are those in PlayerData.hpp.
                    int const moved = afterEnemies - originalAfterEnemies;
                    addPiece(list, 0, 0, enemies + (fileEnemiesBytes < enemiesBytes ? fileEnemiesBytes : enemiesBytes));
                    addPiece(list, originalAfterEnemies, afterEnemies, originalPlayerBytes - 24 - originalAfterEnemies);
                    addPiece(list, 0x39DC, 0x2D1C + moved, sizeof(player.aivUnitLocationSlots));
                    addPiece(list, 0x3E8C, 0x308C + moved, sizeof(player.aivUnitLocationSlotLocationCount));
                    addPiece(list, 0x482C, 0x2A00 + moved, 20 * sizeof(int));
                    if (fileFormat.version >= 0xD7) {
                        addPiece(list, 0x48A0, 0x310C + moved, sizeof(player.aiTribeIDs));
                        addPiece(list, 0x4AF8, 0x329C + moved, sizeof(player.aiTribeUIDs));
                    }
                } else {
                    fileEnemiesBytes += list.fileRecordBytes - originalPlayerBytes;
                    addPiece(list, 0, 0, enemies);
                    addPiece(list, enemies, enemies, fileEnemiesBytes < enemiesBytes ? fileEnemiesBytes : enemiesBytes);
                    addPiece(
                        list, enemies + fileEnemiesBytes, afterEnemies, originalPlayerBytes - originalAfterEnemies);
                }
                return true;
            }
            default:
                return false;
            }
            addPiece(list, 0, 0, list.recordBytes);
            return true;
        }

        bool isSlotInUse(RecordList const& list, char const* record)
        {
            char const* const state = record + list.stateOffset;
            return list.stateBytes == 1 ? *state != 0 : *(short const*)state != 0;
        }

        // A section as it is before compression, in memory the caller frees. Older versions of the game wrote less of
        // some sections; what is missing up to size is zero.
        char* unpackSection(FilePackager const& packager, int section, int size)
        {
            DirectoryStructNew const& directory = packager.directory;
            char* const source = (char*)packager.tempMem + directory.offset[section];
            int const dataSize = max(size, directory.uncompressedSize[section]) + 16;
            char* const data = (char*)OS::_malloc(dataSize);
            if (data) {
                memset(data, 0, dataSize);
                if (directory.isCompressed[section] && !packager.isCompressionDisabled) {
                    DAT_DecoderState.decodeData(source, data);
                } else {
                    DAT_LowLevelMemory.copyData(directory.uncompressedSize[section], source, data);
                }
            }
            return data;
        }

        // Whether the slots a file uses fit this build's lists.
        bool fitsLimits(FilePackager const& packager)
        {
            DirectoryStructNew const& directory = packager.directory;
            for (int section = 0; section < directory.sectionCount; ++section) {
                RecordList list;
                if (!describeList(directory.id[section], directory.uncompressedSize[section], list)
                    || list.stateBytes == 0) {
                    continue;
                }
                int const fileSlots = directory.uncompressedSize[section] / list.fileRecordBytes;
                if (fileSlots <= list.slots) {
                    continue;
                }
                char* const data = unpackSection(packager, section, 0);
                if (!data) {
                    return false;
                }
                bool isFitting = true;
                for (int slot = list.slots; slot < fileSlots && isFitting; ++slot) {
                    isFitting = !isSlotInUse(list, data + slot * list.fileRecordBytes);
                }
                OS::_free_base(data);
                if (!isFitting) {
                    return false;
                }
            }
            return true;
        }

        void readList(RecordList const& list, char const* data, int dataSize)
        {
            memset(list.memory, 0, list.slots * list.recordBytes);
            int const fileSlots = dataSize / list.fileRecordBytes;
            for (int slot = 0; slot < fileSlots && slot < list.slots; ++slot) {
                for (int i = 0; i < list.pieceCount; ++i) {
                    Piece const& piece = list.pieces[i];
                    memcpy(list.memory + slot * list.recordBytes + piece.offset,
                        data + slot * list.fileRecordBytes + piece.fileOffset, piece.bytes);
                }
            }
        }

        // ---- the other sections ----

        // The enemies each player has room for in the file's map and time state. The state ends in a table that older
        // versions, and Crusader Extreme, wrote a few bytes less of; the oldest leave out the lists altogether.
        int noticedEnemiesOfFile(int dataSize)
        {
            int const enemyBytes = playersCount * sizeof(int);
            int const listsBytes = dataSize
                - (originalMapAndTimeBytes
                    - (2 * OPENSHC_MAX_BUILDINGS_ORIGINAL + OPENSHC_MAX_NOTICED_ENEMIES_ORIGINAL) * enemyBytes);
            return max((listsBytes + enemyBytes - 1) / enemyBytes - 2 * fileFormat.buildingSlots,
                OPENSHC_MAX_NOTICED_ENEMIES_ORIGINAL);
        }

        // The size of the section without anything left out, as unpackSection wants it.
        int wholeSizeOf(int sectionId, int dataSize)
        {
            if (sectionId == 1022) {
                return playersCount * originalPlayerBytes;
            }
            if (sectionId == 1023) {
                return originalMapAndTimeBytes
                    + playersCount * (int)sizeof(int)
                    * (2 * (fileFormat.buildingSlots - OPENSHC_MAX_BUILDINGS_ORIGINAL) + noticedEnemiesOfFile(dataSize)
                        - OPENSHC_MAX_NOTICED_ENEMIES_ORIGINAL);
            }
            return dataSize;
        }

        // The map and time state holds lists of the buildings and the units each player notices.
        void readMapAndTime(char const* data, int dataSize)
        {
            Game::State::MapAndTimeState& state = DAT_GameState.mapAndTime;
            char* const memory = (char*)&state;
            int const lists = offsetof_member(state, playerEnemyBuildingIDs);
            int const tail = offsetof_member(state, dayTicks);
            int const originalTail = 0x3FEF4;
            int const tailBytes = originalMapAndTimeBytes - originalTail;
            memset(memory, 0, sizeof(state));
            if (fileFormat.isDefinitive && dataSize >= definitiveMapAndTimeBytes) {
                // The original's state, in later versions with one more int in front of armySizeLimit. The lists are in
                // a section of their own; the game fills them again every tick, so they stay empty here.
                int const inserted = 0x27D0;
                int const moved = dataSize - definitiveMapAndTimeBytes;
                memcpy(memory, data, inserted);
                memcpy(memory + inserted, data + inserted + moved, lists - inserted);
                memset(state.playerBuildingInfoIndex, 0, sizeof(state.playerBuildingInfoIndex));
                memcpy(memory + tail, data + originalTail + moved, tailBytes);
                if (fileFormat.version >= 0xD6) {
                    // a longer table of the starting troops, 28 unit types for each player, player 0 included
                    for (int player = 0; player < countof(state.startingTroops); ++player) {
                        memcpy(state.startingTroops[player], data + 0x401D0 + moved + (player + 1) * 28 * sizeof(int),
                            sizeof(state.startingTroops[player]));
                    }
                }
                return;
            }
            int const fileBuildings = fileFormat.buildingSlots;
            int const fileEnemies = noticedEnemiesOfFile(dataSize);
            memcpy(memory, data, lists);
            int const* list = (int const*)(data + lists);
            int const buildings = min(fileBuildings, countof(state.playerEnemyBuildingIDs[0]));
            int const enemies = min(fileEnemies, countof(state.playerEnemenyUnitUIDShortList[0]));
            int player;
            for (player = 0; player < playersCount; ++player, list += fileBuildings) {
                memcpy(state.playerEnemyBuildingIDs[player], list, buildings * sizeof(int));
            }
            for (player = 0; player < playersCount; ++player, list += fileBuildings) {
                memcpy(state.playerEnemyBuildingUID[player], list, buildings * sizeof(int));
            }
            for (player = 0; player < playersCount; ++player, list += fileEnemies) {
                memcpy(state.playerEnemenyUnitUIDShortList[player], list, enemies * sizeof(int));
            }
            memcpy(memory + tail, list, tailBytes);
        }

        void readHotkeyGroups(char const* data, int dataSize)
        {
            int const groups = countof(DAT_GameState.hotkeyTribes);
            int const entryBytes = sizeof(DAT_GameState.hotkeyTribes[0].units[0]);
            int const fileEntries = dataSize / groups / entryBytes;
            memset(DAT_GameState.hotkeyTribes, 0xFF, sizeof(DAT_GameState.hotkeyTribes)); // -1 is an empty slot
            for (int group = 0; group < groups; ++group) {
                memcpy(DAT_GameState.hotkeyTribes[group].units, data + group * fileEntries * entryBytes,
                    min(fileEntries, countof(DAT_GameState.hotkeyTribes[group].units)) * entryBytes);
            }
        }

        // Whether a section is a tile layer, a number of bytes for each tile.
        bool isTileLayer(int memorySize) { return memorySize % OPENSHC_MAP_TILES_COUNT == 0; }

        // Reads a section that is not laid out as this build's. Returns false for a section to be read as it is.
        bool readConvertedSection(
            FilePackager const& packager, int section, int sectionId, void* memory, int memorySize)
        {
            int const dataSize = packager.directory.uncompressedSize[section];
            bool const isSameGrid = fileGridSize == OPENSHC_MAP_SIZE;
            if (sectionId == 1034) {
                return !isSameGrid || fileFormat.isDefinitive || dataSize != memorySize;
            }
            if (!fileFormat.isDefinitive && isSameGrid && dataSize == memorySize) {
                return false;
            }
            RecordList list;
            bool const isList = describeList(sectionId, dataSize, list);
            bool const isLayer = !isList && isTileLayer(memorySize) && dataSize % fileTilesCount == 0;
            bool const isHeatMap = sectionId == 1114;
            if (!isList && !isLayer && !isHeatMap && sectionId != 1023 && sectionId != 1099) {
                // the original upgrades the lobby settings, whose size changed, itself
                return dataSize > memorySize && sectionId != 1124;
            }
            char* const data = unpackSection(packager, section, wholeSizeOf(sectionId, dataSize));
            if (!data) {
                return true;
            }
            if (isList) {
                readList(list, data, max(dataSize, wholeSizeOf(sectionId, dataSize)));
            } else if (isLayer) {
                readTileLayer(memory, memorySize / OPENSHC_MAP_TILES_COUNT, data, dataSize / fileTilesCount);
            } else if (isHeatMap) {
                readHeatMaps(data, dataSize);
            } else if (sectionId == 1023) {
                readMapAndTime(data, dataSize);
            } else {
                readHotkeyGroups(data, dataSize);
            }
            OS::_free_base(data);
            return true;
        }

        // ---- after the sections ----

        // The IDs of the units or the entities on a tile form a chain. Takes one out of it.
        template <typename Element>
        void unlinkFromTile(Element* elements, int count, short* layer, int tile, short Element::* next, int id)
        {
            if ((uint)tile >= OPENSHC_MAP_TILES_COUNT) {
                return;
            }
            short* link = &layer[tile];
            for (int steps = 0; steps < count && *link > 0 && *link < count; ++steps) {
                if (*link == id) {
                    *link = elements[id].*next;
                    return;
                }
                link = &(elements[*link].*next);
            }
        }

        bool isKnownEntity(int type)
        {
            return (type >= 0 && type <= Map::Entities::ET_FIREBALLISTA)
                || (type >= Map::Entities::ET_GOLD_POPUP && type <= Map::Entities::ET_TRADE_SELL_POPUP)
                || (type >= Map::Entities::ET_FIRE_ARROW
                    && type <= Map::Entities::ET_FIRE_ARROW_LIGHT_PITCH_UNTARGETED);
        }

        // Crusader DE has units (its new animals among them), buildings and entities the original does not know. They
        // are taken off the map, and so are the tribes they leave empty.
        void removeUnknownObjects()
        {
            for (int id = 1; id < countof(DAT_UnitsState.units); ++id) {
                Map::Units::Unit& unit = DAT_UnitsState.units[id];
                if (unit.logicalState == 0 || (unit.unitType >= 0 && unit.unitType <= Map::Units::UT_S_FBALLISTA)) {
                    continue;
                }
                unlinkFromTile(DAT_UnitsState.units, countof(DAT_UnitsState.units), DAT_TileMapState.UnitLayer,
                    unit.tile, &Map::Units::Unit::nextUnitOnTheSameTile, id);
                if (unit.tribeID > 0 && unit.tribeID < countof(DAT_TribesState.tribes)) {
                    Map::Units::Tribe& tribe = DAT_TribesState.tribes[unit.tribeID];
                    short const bit = (short)(1 << (id % 16));
                    if ((tribe.unitSelectionBitMasked[id / 16] & bit) != 0) {
                        tribe.unitSelectionBitMasked[id / 16] &= ~bit;
                        --tribe.size;
                        if (tribe.size <= 0) {
                            memset(&tribe, 0, sizeof(tribe));
                        }
                    }
                }
                memset(&unit, 0, sizeof(unit));
            }
            for (int id = 1; id < countof(DAT_EntityState.entityArray); ++id) {
                Map::Entities::Entity& entity = DAT_EntityState.entityArray[id];
                if (entity.logicalState == 0 || isKnownEntity(entity.entityType)) {
                    continue;
                }
                unlinkFromTile(DAT_EntityState.entityArray, countof(DAT_EntityState.entityArray),
                    DAT_TileMapState.EntityLayer, entity.tile, &Map::Entities::Entity::nextEntityOnThisTileByID, id);
                memset(&entity, 0, sizeof(entity));
            }
            for (int id = 1; id < countof(DAT_BuildingsState.buildings); ++id) {
                Map::Buildings::Building& building = DAT_BuildingsState.buildings[id];
                if (building.logicalState == 0
                    || (building.buildingType >= 0 && building.buildingType <= Map::Buildings::BT_OUTPOST_ARABIAN)) {
                    continue;
                }
                for (int tile = 0; tile < OPENSHC_MAP_TILES_COUNT; ++tile) {
                    if (DAT_TileMapState.BuildingLayer[tile] == id) {
                        DAT_TileMapState.BuildingLayer[tile] = 0;
                        DAT_TileMapState.LogicLayer[tile] &= ~Map::LogicHelpers::L_BUILDING;
                    }
                }
                memset(&building, 0, sizeof(building));
            }
        }

        // The organism layer numbers the rocks behind the trees, as many as the file has slots for.
        void renumberRocks()
        {
            if (fileFormat.treeSlots == OPENSHC_MAX_TREES) {
                return;
            }
            for (int tile = 0; tile < OPENSHC_MAP_TILES_COUNT; ++tile) {
                if (DAT_TileMapState.OrganismLayer[tile] >= fileFormat.treeSlots) {
                    DAT_TileMapState.OrganismLayer[tile] += (short)(OPENSHC_MAX_TREES - fileFormat.treeSlots);
                }
            }
        }

        void finishConversion(FilePackager& packager)
        {
            renumberRocks();
            if (fileFormat.isDefinitive) {
                // Its files leave out the layers of pictures (1001, 1002 and 1033); prepareMap works them out again.
                memset(DAT_TileMapState.GfxLayer, 0, sizeof(DAT_TileMapState.GfxLayer));
                memset(DAT_TileMapState.AlphaGFXLayer, 0, sizeof(DAT_TileMapState.AlphaGFXLayer));
                DAT_LowLevelMemory.fillMemory_ShortValue(OPENSHC_MAP_TILES_COUNT, 1, DAT_TileMapState.PillarGFXLayer);
                removeUnknownObjects();
                // Its versions count on from the original's, so there is nothing to upgrade.
                if (packager.loadedFileVersion > packager.currentFileVersion) {
                    packager.loadedFileVersion = packager.currentFileVersion;
                }
            }
            if (gridShift != 0) {
                convertGridObjects();
                convertGridState();
            }
        }

        // What takes the place of a file that does not fit this build: an empty map of the whole grid.
        void setupEmptyMap()
        {
            DAT_TileMapState.setupAllMapSections();
            DAT_TileMapState.mapSize = OPENSHC_MAP_SIZE;
            DAT_TileMapState.resetHeightAndMapBorders(OPENSHC_MAP_SIZE);
        }

        // ---- Crusader DE's header ----

        // The header is a row of blocks, each behind its size, up to a size of zero.
        struct DefinitiveHeader {
            int previewSize;
            char* preview; // compressed; NULL unless asked for
            char description[1000];
            int timeInTicks;
            int unitsHash;
            int mapType;
            int keeps[5];
            int playersCount;
            int missionType;
            int siegeOrInvasion;
            int lockedState;
            char name[1000];
            int lastInt;
            int balance[4];
            OpenSHC::Map::Navigation::Algorithms::XYPair keepPositions[8];
        };

        // Reads the next block, as much of it as fits, and returns its size.
        int readHeaderBlock(int fileDescriptor, void* memory, int capacity)
        {
            int size = 0;
            if (OS::_ucrt_read(fileDescriptor, &size, sizeof(size)) != sizeof(size) || size <= 0) {
                return 0;
            }
            int const wanted = min(size, capacity);
            if (wanted > 0) {
                OS::_ucrt_read(fileDescriptor, memory, wanted);
            }
            if (size > wanted) {
                OS::_ucrt_lseek(fileDescriptor, size - wanted, FILE_CURRENT);
            }
            return size;
        }

        // The description is UTF-16; a character the code page does not have becomes a question mark.
        void convertText(char const* text, int bytes, char* target, int capacity)
        {
            int const length
                = WideCharToMultiByte(CP_ACP, 0, (wchar_t const*)text, bytes / 2, target, capacity - 1, NULL, NULL);
            target[length] = '\0';
        }

        // Reads the header behind its marker, up to the size of the directory. preview has room for previewCapacity
        // bytes.
        void readDefinitiveHeader(int fileDescriptor, DefinitiveHeader& header, char* preview, int previewCapacity)
        {
            memset(&header, 0, sizeof(header));
            for (int player = 0; player < countof(header.keepPositions); ++player) {
                header.keepPositions[player].x = -1;
                header.keepPositions[player].y = -1;
            }
            // the preview, with the description and its size in bytes behind it
            header.previewSize = readHeaderBlock(fileDescriptor, preview, previewCapacity);
            if (header.previewSize == 0) {
                return;
            }
            header.preview = preview;

            // Where the original has the compressed description: whether a text of the game takes its place, and which.
            // The number 1234567 there tells that the description is behind the preview.
            int const descriptionBehindPreview = 0x12D687;
            char block[2000];
            memset(block, 0, sizeof(block));
            int const descriptionSize = readHeaderBlock(fileDescriptor, block, sizeof(block));
            if (descriptionSize == 0) {
                return;
            }
            if (((int*)block)[0] == 0 && ((int*)block)[1] == descriptionBehindPreview
                && header.previewSize <= previewCapacity && header.previewSize > 4) {
                char const* const end = preview + header.previewSize - sizeof(int);
                int const bytes = *(int const*)end;
                if (bytes > 0 && bytes <= header.previewSize - (int)sizeof(int)) {
                    convertText(end - bytes, bytes, header.description, sizeof(header.description));
                }
            }

            if (readHeaderBlock(fileDescriptor, &header.timeInTicks, 2 * sizeof(int)) == 0) {
                return;
            }
            if (readHeaderBlock(fileDescriptor, &header.mapType, 7 * sizeof(int)) == 0) {
                return;
            }
            if (header.mapType < 0) {
                header.mapType = 1; // a mission of one of its trails
            }

            memset(block, 0, sizeof(block));
            int const propertiesSize = readHeaderBlock(fileDescriptor, block, sizeof(block));
            if (propertiesSize == 0) {
                return;
            }
            int const* const properties = (int const*)block;
            header.missionType = properties[0];
            header.siegeOrInvasion = properties[1];
            header.lockedState = properties[2];
            int const nameBytes = properties[3];
            if (nameBytes >= 0 && nameBytes < (int)sizeof(header.name)) {
                memcpy(header.name, block + 4 * sizeof(int), nameBytes);
                memcpy(&header.lastInt, block + 4 * sizeof(int) + nameBytes, sizeof(int));
            }

            if (readHeaderBlock(fileDescriptor, header.balance, sizeof(header.balance) + sizeof(header.keepPositions))
                == 0) {
                return;
            }
            // a picture may follow
            while (readHeaderBlock(fileDescriptor, NULL, 0) != 0) {}
        }
    }

} // namespace IO
} // namespace OpenSHC
