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

#include "OpenSHC/Mod/ItemList.hpp"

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

        // The three below serve Content.* and Storage.*: the files the modules ship, and the
        // ones a module keeps for itself. Paths arrive relative to the install, as the runtime
        // builds them, and go to the C runtime unchanged - the game's working directory is the
        // install directory.

        int listDir(const char* path, char* buffer, int capacity)
        {
            if (path == 0 || buffer == 0 || capacity <= 0) {
                return -1;
            }
            char pattern[MAX_PATH];
            _snprintf(pattern, sizeof(pattern), "%s\\*", path);
            pattern[sizeof(pattern) - 1] = '\0';

            WIN32_FIND_DATAA found;
            HANDLE search = FindFirstFileA(pattern, &found);
            if (search == INVALID_HANDLE_VALUE) {
                // A module that ships no such folder is the common case; -1 says the folder is
                // not there, which is what the caller needs to tell it from an empty one.
                return -1;
            }

            int written = 0;
            do {
                if (found.cFileName[0] == '.') {
                    continue;
                }
                int length = (int)strlen(found.cFileName);
                if (written + length + 2 > capacity) {
                    log(2, "shc.mod", "a directory listing did not fit; some files are missing");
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

        int writeFile(const char* path, const char* data, int length)
        {
            if (path == 0 || data == 0 || length < 0) {
                return -1;
            }
            // A module's first write is into a folder that does not exist yet, so the folders
            // above the file are created on the way.
            char directories[MAX_PATH];
            _snprintf(directories, sizeof(directories), "%s", path);
            directories[sizeof(directories) - 1] = '\0';
            for (char* p = directories; *p != '\0'; ++p) {
                if (*p == '/' || *p == '\\') {
                    char separator = *p;
                    *p = '\0';
                    CreateDirectoryA(directories, 0);
                    *p = separator;
                }
            }

            FILE* file = fopen(path, "wb");
            if (file == 0) {
                return -1;
            }
            size_t written = fwrite(data, 1, (size_t)length, file);
            fclose(file);
            return (int)written;
        }

        int removeFile(const char* path)
        {
            if (path == 0) {
                return -1;
            }
            return remove(path) == 0 ? 0 : -1;
        }

        /* The one service that is not a file. The runtime has read a module's table and filled a
         * flat item; this puts it in the list the panel will draw from. Inserting by name is why
         * the list exists: a module that inserts ahead of another module's control changes
         * nothing for it, where UCP3's modules had to agree about positions. */
        int uiAddItem(void* list, const shc_ui_item* item, const char* before)
        {
            if (list == 0 || item == 0) {
                return 0;
            }
            ::OpenSHC::mod::ItemList* const items = (::OpenSHC::mod::ItemList*) list;
            ::OpenSHC::mod::Item entry;
            entry.kind = (::OpenSHC::mod::ItemKind) item->kind;
            entry.name = item->name;
            entry.label = item->label;
            entry.picture = item->picture;
            entry.x = item->x;
            entry.y = item->y;
            entry.width = item->width;
            entry.height = item->height;
            entry.value = item->value;
            entry.minimum = item->minimum;
            entry.maximum = item->maximum;
            entry.callback = item->callback;
            const bool added
                = before != 0 ? items->insertBefore(before, entry) : items->add(entry);
            if (!added) {
                log(2, "shc.mod", "a panel has no room for another control");
            }
            return added ? 1 : 0;
        }

    }
}
}
