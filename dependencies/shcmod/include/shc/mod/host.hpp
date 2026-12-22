/*
 * shc/mod/host.hpp - the services the script runtime asks of the host.
 *
 * The runtime links its own CRT and never opens a file or writes a log line itself, so these
 * four are supplied by OpenSHC (src/OpenSHC/Mod/Host.cpp). Keeping them in a named namespace
 * rather than inside the registry's translation unit is deliberate: reading a file and listing
 * what is installed are the host's business, and a host that is not OpenSHC - a test harness,
 * say - provides its own without touching the registry.
 *
 * C++03, MSVC1400.
 */
#ifndef SHC_MOD_HOST_HPP
#define SHC_MOD_HOST_HPP

/* For shc_ui_item: a control is the one service that is not a file, and its shape is part of the
 * ABI rather than of the engine, because the runtime fills it. */
#include "shc/mod/shc_mod_abi.h"

namespace shc {
namespace mod {
namespace host {

/* level: 0 debug, 1 info, 2 warning, 3 error. `module` is the module's name, or "shc.mod" for
 * the framework itself. */
void log(int level, const char* module, const char* message);

/* Reads at most `capacity` bytes; returns how many, or -1. The runtime asks fileSize() first,
 * so a short read is an error rather than something it has to handle. */
int readFile(const char* path, char* buffer, int capacity);
int fileSize(const char* path);

/* The installed modules, newline separated. Which are enabled and in what order is the
 * loader's business (framework/luau/bootstrap.luau); this reports what is on disk. */
int listModules(char* buffer, int capacity);

/* The files the modules ship and the files a module keeps, which is what Content.* and
 * Storage.* are built on. listDir names one directory's entries, newline separated, and
 * answers -1 when the directory is not there - a module that ships no such folder is the
 * common case and the caller needs to tell that from an empty folder. */
int listDir(const char* path, char* buffer, int capacity);
int writeFile(const char* path, const char* data, int length);
int removeFile(const char* path);

/* Adds one control to a panel's item list, for `shc.api["UI.add*"]`. The list is the engine's
 * own, handed to the module when the panel's build point was dispatched; `before` names the
 * control to insert ahead of, or is null to append. Answers whether it fitted. */
int uiAddItem(void* list, const shc_ui_item* item, const char* before);

} /* namespace host */
} /* namespace mod */
} /* namespace shc */

#endif /* SHC_MOD_HOST_HPP */
