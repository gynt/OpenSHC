#include "../FilePackager.func.hpp"

#include "OpenSHC/Global.func.hpp"
#include "OpenSHC/IO/DecoderState.func.hpp"
#include "OpenSHC/IO/ResourceManager.func.hpp"
#include "OpenSHC/OS.func.hpp"
#include "OpenSHC/UI/MinimapViewState.func.hpp"

#include "OpenSHC/Globals/DAT_DecoderState.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_MapPropertiesState.hpp"
#include "OpenSHC/Globals/DAT_MinimapViewState.hpp"
#include "OpenSHC/Globals/DAT_ResourceManager.hpp"
#if OPENSHC_CONVERTS_FILES
#include "FileConversion.hpp"
#endif

namespace OpenSHC {
namespace IO {

    // FUNCTION: STRONGHOLDCRUSADER 0x004752D0
    void FilePackager::readMapHeader(BOOLEnum loadPreviewUnk)
    {
        void* _dynamicHeaderBuffer = NULL;
        if (loadPreviewUnk) {
            _dynamicHeaderBuffer = OS::_malloc(100000);
            if (!_dynamicHeaderBuffer) {
                return;
            }
            OS::_memset(DAT_MinimapViewState.loadedMiniMap, 0, sizeof(DAT_MinimapViewState.loadedMiniMap));
        }

        DAT_GameCore.mapDescription[0] = '\0';
        DAT_GameCore.mapType = 0;
        DAT_GameCore.savedMapLocked = Map::MLS_EDITABLE;
        DAT_GameCore.mapU4Int0_2 = 0;
        DAT_GameCore.mapU4Int1_2 = 0;
        DAT_GameCore.savedMapBalance = 0;
        DAT_GameCore.savedMapEndInt2 = 0;

        for (int i = 0; i < 8; i++) {
            DAT_GameCore.keepPositions[i].x = -1;
            DAT_GameCore.keepPositions[i].y = -1;
        }

        char* _nameOfActiveResource = DAT_ResourceManager.getFileNameOfCurrentActiveResource();
        int _fileHandle = OS::_ucrt_open(_nameOfActiveResource, _O_BINARY, 0);
        if (_fileHandle == -1) {
            if (_dynamicHeaderBuffer) {
                OS::_free_base(_dynamicHeaderBuffer);
            }
            this->tempMem = NULL;
            return;
        }

        // General logic of this formats seems to be "size of content" -> "content" -> "size of content" -> etc.
        // The last element in this line is a "size of content" == 0, indicating the end of the structure.

        OS::_ucrt_read(_fileHandle, &this->directorySize, sizeof(this->directorySize));
#if OPENSHC_CONVERTS_FILES
        if (this->directorySize == definitiveHeaderMarker) {
            DefinitiveHeader header;
            readDefinitiveHeader(
                _fileHandle, header, (char*)_dynamicHeaderBuffer, _dynamicHeaderBuffer != NULL ? 100000 : 0);
            if (header.preview != NULL && header.previewSize <= 100000) {
                DAT_DecoderState.decodeData(header.preview, DAT_MinimapViewState.loadedMiniMap);
                DAT_MinimapViewState.convertLoadedMinimapColors();
            }
            strcpy(DAT_GameCore.mapDescription, header.description);
            DAT_GameSynchronyState.savedMapTimeInTicks = header.timeInTicks;
            DAT_GameSynchronyState.savedUnitsCRC32Hash = header.unitsHash;
            *(int*)&DAT_GameCore.mapType = header.mapType;
            memcpy(DAT_GameCore.sh1MapKeeps, header.keeps, sizeof(DAT_GameCore.sh1MapKeeps));
            *(int*)&DAT_GameCore.mapPlayerCount = header.playersCount;
            *(int*)&DAT_MapPropertiesState.scenarionMissionType = header.missionType;
            *(int*)&DAT_MapPropertiesState.scenarioMissionSiegeOrInvasion = header.siegeOrInvasion;
            *(int*)&DAT_GameCore.savedMapLocked = header.lockedState;
            strcpy(DAT_GameCore.standaloneFilename, header.name);
            DAT_GameCore.savedMapEndInt2 = header.lastInt;
            *(int*)&DAT_GameCore.mapU4Int0_2 = header.balance[0];
            *(int*)&DAT_GameCore.mapU4Int1_2 = header.balance[1];
            *(int*)&DAT_GameSynchronyState.DAT_MapU4Int2_2 = header.balance[2];
            *(int*)&DAT_GameCore.savedMapBalance = header.balance[3];
            memcpy(DAT_GameCore.keepPositions, header.keepPositions, sizeof(DAT_GameCore.keepPositions));
        } else
#endif
            if (this->directorySize < 0) {
            int _dataLength;

            OS::_ucrt_read(_fileHandle, &_dataLength, sizeof(_dataLength));
            if (_dataLength) {

                if (loadPreviewUnk) {
                    OS::_ucrt_read(_fileHandle, _dynamicHeaderBuffer, _dataLength);
                    DAT_DecoderState.decodeData(_dynamicHeaderBuffer, DAT_MinimapViewState.loadedMiniMap);
                    DAT_MinimapViewState.convertLoadedMinimapColors();
                } else {
                    OS::_ucrt_lseek(_fileHandle, _dataLength, FILE_CURRENT);
                }

                OS::_ucrt_read(_fileHandle, &_dataLength, sizeof(_dataLength));
                if (_dataLength) {
                    OS::_ucrt_read(
                        _fileHandle, &DAT_GameCore.mapDescUseStringTable, sizeof(DAT_GameCore.mapDescUseStringTable));
                    OS::_ucrt_read(_fileHandle, &DAT_GameCore.mapDescUseStringTableIndex,
                        sizeof(DAT_GameCore.mapDescUseStringTableIndex));

                    char _compressedDescriptionBuffer[1100];
                    OS::_ucrt_read(_fileHandle, _compressedDescriptionBuffer,
                        _dataLength - sizeof(DAT_GameCore.mapDescUseStringTable)
                            - sizeof(DAT_GameCore.mapDescUseStringTableIndex));
                    if (loadPreviewUnk) {
                        DAT_DecoderState.decodeData(_compressedDescriptionBuffer, DAT_GameCore.mapDescription);
                    }

                    OS::_ucrt_read(_fileHandle, &_dataLength, sizeof(_dataLength));
                    if (_dataLength) {
                        OS::_ucrt_read(_fileHandle, &DAT_GameSynchronyState.savedMapTimeInTicks,
                            sizeof(DAT_GameSynchronyState.savedMapTimeInTicks));
                        OS::_ucrt_read(_fileHandle, &DAT_GameSynchronyState.savedUnitsCRC32Hash,
                            sizeof(DAT_GameSynchronyState.savedUnitsCRC32Hash));

                        OS::_ucrt_read(_fileHandle, &_dataLength, sizeof(_dataLength));
                        if (_dataLength) {
                            OS::_ucrt_read(_fileHandle, &DAT_GameCore.mapType, sizeof(DAT_GameCore.mapType));
                            OS::_ucrt_read(_fileHandle, DAT_GameCore.sh1MapKeeps, sizeof(DAT_GameCore.sh1MapKeeps));
                            OS::_ucrt_read(
                                _fileHandle, &DAT_GameCore.mapPlayerCount, sizeof(DAT_GameCore.mapPlayerCount));

                            OS::_ucrt_read(_fileHandle, &_dataLength, sizeof(_dataLength));
                            if (_dataLength) {
                                OS::_ucrt_read(_fileHandle, &DAT_MapPropertiesState.scenarionMissionType,
                                    sizeof(DAT_MapPropertiesState.scenarionMissionType));

                                if (_dataLength > 4) {
                                    OS::_ucrt_read(_fileHandle, &DAT_MapPropertiesState.scenarioMissionSiegeOrInvasion,
                                        sizeof(DAT_MapPropertiesState.scenarioMissionSiegeOrInvasion));

                                    if (_dataLength > 8) {
                                        OS::_ucrt_read(_fileHandle, &DAT_GameCore.savedMapLocked,
                                            sizeof(DAT_GameCore.savedMapLocked));

                                        if (_dataLength > 12) {
                                            OS::_ucrt_read(
                                                _fileHandle, DAT_GameCore.standaloneFilename, _dataLength - 16);

                                            // different then similar structure in readMapOrSavFile (_size >= 93)
                                            if (_dataLength > 93) {
                                                OS::_ucrt_read(_fileHandle, &DAT_GameCore.savedMapEndInt2,
                                                    sizeof(DAT_GameCore.savedMapEndInt2));
                                            }
                                        }
                                    }
                                }

                                OS::_ucrt_read(_fileHandle, &_dataLength, sizeof(_dataLength));
                                if (_dataLength) {
                                    OS::_ucrt_read(
                                        _fileHandle, &DAT_GameCore.mapU4Int0_2, sizeof(DAT_GameCore.mapU4Int0_2));

                                    if (_dataLength > 4) {
                                        OS::_ucrt_read(
                                            _fileHandle, &DAT_GameCore.mapU4Int1_2, sizeof(DAT_GameCore.mapU4Int1_2));

                                        if (_dataLength > 8) {
                                            OS::_ucrt_read(_fileHandle, &DAT_GameSynchronyState.DAT_MapU4Int2_2,
                                                sizeof(DAT_GameSynchronyState.DAT_MapU4Int2_2));

                                            if (_dataLength > 12) {
                                                OS::_ucrt_read(_fileHandle, &DAT_GameCore.savedMapBalance,
                                                    sizeof(DAT_GameCore.savedMapBalance));

                                                OS::_ucrt_read(_fileHandle, &DAT_GameCore.keepPositions,
                                                    sizeof(DAT_GameCore.keepPositions));
                                            }
                                        }
                                    }

                                    OS::_ucrt_read(_fileHandle, &_dataLength, sizeof(_dataLength));
                                }
                            }
                        }
                    }
                }
            }
        }
        OS::_ucrt_close(_fileHandle);
        DAT_GameCore.mapDescUseStringTable = 0;

        {
            int _hardcodedMapTextAddressUnk;
            Global::GetStringBasedOnHardcodedMaps(
                DAT_ResourceManager.getCurrentResourceBaseName(), &_hardcodedMapTextAddressUnk);
        }

        if (_dynamicHeaderBuffer) {
            OS::_free_base(_dynamicHeaderBuffer);
        }
    }

} // namespace IO
} // namespace OpenSHC
