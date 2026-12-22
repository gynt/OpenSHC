/*
 * Host.cpp - the four services the script runtime asks of OpenSHC.
 *
 * Declared in shc/mod/host.hpp. The runtime links its own CRT, so it never opens a file or
 * writes a log line itself: reading a file and knowing what is installed are the game's
 * business, and this is where the game answers.
 *
 * No STRONGHOLDCRUSADER marker, so cmake/generate-openshc-sources.py lists this after every
 * global.
 */

#include <stdio.h>
#include <string.h>
#include <windows.h>

#include "shc/mod/host.hpp"

namespace shc {
namespace mod {
    namespace host {

        namespace {

            const char* const kLevelName[] = { "debug", "info", "warning", "error" };
            const char* const kLogPath = "ucp-mod.log";
            const char* const kModulesDir = "ucp\\modules";

        }

        void log(int level, const char* module, const char* message)
        {
            const char* name = (level >= 0 && level <= 3) ? kLevelName[level] : "info";
            FILE* logFile = fopen(kLogPath, "a");
            if (logFile == 0) {
                return;
            }
            fprintf(logFile, "[%s] %s: %s\n", name, module != 0 ? module : "?",
                message != 0 ? message : "");
            fclose(logFile);
        }

        int readFile(const char* path, char* buffer, int capacity)
        {
            if (path == 0 || buffer == 0 || capacity <= 0) {
                return -1;
            }
            FILE* file = fopen(path, "rb");
            if (file == 0) {
                return -1;
            }
            size_t read = fread(buffer, 1, (size_t)capacity, file);
            fclose(file);
            return (int)read;
        }

        int fileSize(const char* path)
        {
            if (path == 0) {
                return -1;
            }
            FILE* file = fopen(path, "rb");
            if (file == 0) {
                return -1;
            }
            if (fseek(file, 0, SEEK_END) != 0) {
                fclose(file);
                return -1;
            }
            long size = ftell(file);
            fclose(file);
            return size < 0 ? -1 : (int)size;
        }

        int listModules(char* buffer, int capacity)
        {
            if (buffer == 0 || capacity <= 0) {
                return -1;
            }
            char pattern[MAX_PATH];
            _snprintf(pattern, sizeof(pattern), "%s\\*", kModulesDir);
            pattern[sizeof(pattern) - 1] = '\0';

            WIN32_FIND_DATAA found;
            HANDLE search = FindFirstFileA(pattern, &found);
            if (search == INVALID_HANDLE_VALUE) {
                // No modules directory is the commonest case there is, not a fault.
                buffer[0] = '\0';
                return 0;
            }

            int written = 0;
            do {
                if ((found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
                    continue;
                }
                if (found.cFileName[0] == '.') {
                    continue;
                }
                int length = (int)strlen(found.cFileName);
                if (written + length + 2 > capacity) {
                    log(2, "shc.mod", "the module list did not fit; some are not listed");
                    break;
                }
                memcpy(buffer + written, found.cFileName, (size_t)length);
                written += length;
                buffer[written] = '\n';
                ++written;
            } while (FindNextFileA(search, &found) != 0);
            FindClose(search);

            buffer[written] = '\0';
            return written;
        }

    }
}
}
