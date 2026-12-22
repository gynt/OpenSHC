/*
 * RuntimeLink.cpp - how OpenSHC reaches the script runtime.
 *
 * The runtime cannot be linked into this binary. Luau needs C++17 and OpenSHC is built by
 * MSVC1400, and the two compilers bring their own C runtimes: linking a modern static library
 * into this one puts two CRTs in one image, which the linker refuses for good reason. The answer
 * is the one the ABI was shaped for from the start - `shc/mod/shc_mod_abi.h` is pure C, with no
 * type that either side has to allocate for the other - so the runtime can live in its own module
 * with its own CRT and be reached across that boundary.
 *
 * So this file defines every ABI function the engine calls and forwards it to `shcluau.dll`,
 * loaded once beside the executable. With the DLL absent the same functions answer as the stub
 * did: registrations are accepted, nothing ever subscribes, no module loads. That is not a
 * degraded mode but the ordinary one - a player with no modules installed, and a build of OpenSHC
 * where every wired point costs a load and a not-taken branch (framework/docs/performance.md).
 * It is what makes putting a point in a hot function defensible.
 *
 * Nothing crosses the boundary that cannot: a buffer the engine owns and the runtime fills, a
 * descriptor the engine keeps alive, a function pointer called with C linkage. No allocation is
 * freed on the other side, no FILE*, no C++ exception, no std:: type.
 */

#include "shc/mod/shc_mod_abi.h"

#ifndef SHC_MOD_WITH_RUNTIME

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace {

/* The DLL's side of the ABI, in the order the header declares it. */
typedef shc_runtime* (*CreateFn)(const shc_host*);
typedef void (*DestroyFn)(shc_runtime*);
typedef void (*SetNotifyFn)(shc_runtime*, shc_notify);
typedef int (*AddPointFn)(shc_runtime*, const shc_point_desc*);
typedef int (*AddBindingFn)(shc_runtime*, const shc_point_desc*, shc_binding_fn, void*);
typedef int (*AddTunableFn)(shc_runtime*, const shc_point_desc*, void*);
typedef int (*LoadModulesFn)(shc_runtime*, char*, int);
typedef shc_dispatch_result (*DispatchFn)(shc_runtime*, int, shc_value*, void*);
typedef shc_dispatch_result (*DispatchAroundFn)(
    shc_runtime*, int, shc_value*, void*, shc_continuation, void*);
typedef void (*PublishFn)(shc_runtime*, int, const shc_value*);
typedef int (*HasSubscribersFn)(shc_runtime*, int);
typedef int (*CallCallbackFn)(shc_runtime*, int, int);
typedef const char* (*ActionForFn)(shc_runtime*, const char*);
typedef const char* (*VersionFn)(void);

struct Entries {
    CreateFn create;
    DestroyFn destroy;
    SetNotifyFn setNotify;
    AddPointFn addPoint;
    AddBindingFn addBinding;
    AddTunableFn addTunable;
    LoadModulesFn loadModules;
    DispatchFn dispatch;
    DispatchAroundFn dispatchAround;
    PublishFn publish;
    HasSubscribersFn hasSubscribers;
    CallCallbackFn callCallback;
    ActionForFn actionFor;
    VersionFn version;
};

Entries g_dll;
int g_tried = 0;

/* What the engine falls back to. Identical to the stub this file replaced: ids are handed out
 * densely in registration order, so the registry's id-to-point array is exercised the same way
 * whether or not a runtime is there. */
struct Fallback {
    const shc_host* host;
    int pointCount;
    int bindingCount;
    int tunableCount;
};

Fallback g_fallback;

int loaded()
{
    if (g_tried) {
        return g_dll.create != 0;
    }
    g_tried = 1;

    /* Beside the executable, not on the search path: the runtime is part of this install, and
     * picking up some other shcluau.dll from a directory the process happens to be in is a thing
     * to prevent rather than a convenience. */
    char path[MAX_PATH];
    const DWORD length = GetModuleFileNameA(0, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) {
        return 0;
    }
    char* lastSlash = 0;
    for (char* p = path; *p != '\0'; ++p) {
        if (*p == '\\' || *p == '/') {
            lastSlash = p;
        }
    }
    if (lastSlash == 0) {
        return 0;
    }
    static const char dllName[] = "shcluau.dll";
    if ((size_t)(lastSlash - path) + 1 + sizeof(dllName) > MAX_PATH) {
        return 0;
    }
    lastSlash[1] = '\0';
    lstrcatA(path, dllName);

    HMODULE module = LoadLibraryA(path);
    if (module == 0) {
        return 0;
    }

    g_dll.create = (CreateFn) GetProcAddress(module, "shc_runtime_create");
    g_dll.destroy = (DestroyFn) GetProcAddress(module, "shc_runtime_destroy");
    g_dll.setNotify = (SetNotifyFn) GetProcAddress(module, "shc_runtime_set_notify");
    g_dll.addPoint = (AddPointFn) GetProcAddress(module, "shc_runtime_add_point");
    g_dll.addBinding = (AddBindingFn) GetProcAddress(module, "shc_runtime_add_binding");
    g_dll.addTunable = (AddTunableFn) GetProcAddress(module, "shc_runtime_add_tunable");
    g_dll.loadModules = (LoadModulesFn) GetProcAddress(module, "shc_runtime_load_modules");
    g_dll.dispatch = (DispatchFn) GetProcAddress(module, "shc_runtime_dispatch");
    g_dll.dispatchAround
        = (DispatchAroundFn) GetProcAddress(module, "shc_runtime_dispatch_around");
    g_dll.publish = (PublishFn) GetProcAddress(module, "shc_runtime_publish");
    g_dll.hasSubscribers = (HasSubscribersFn) GetProcAddress(module, "shc_runtime_has_subscribers");
    g_dll.callCallback = (CallCallbackFn) GetProcAddress(module, "shc_runtime_call_callback");
    g_dll.actionFor = (ActionForFn) GetProcAddress(module, "shc_runtime_action_for");
    g_dll.version = (VersionFn) GetProcAddress(module, "shc_runtime_version");

    /* All or nothing. A DLL missing one of these is a version mismatch, and half a runtime is
     * worse than none: the engine would register points that never dispatch. */
    if (g_dll.create == 0 || g_dll.destroy == 0 || g_dll.setNotify == 0 || g_dll.addPoint == 0
        || g_dll.addBinding == 0 || g_dll.addTunable == 0 || g_dll.loadModules == 0
        || g_dll.dispatch == 0 || g_dll.dispatchAround == 0 || g_dll.publish == 0
        || g_dll.hasSubscribers == 0 || g_dll.version == 0) {
        g_dll.create = 0;
        FreeLibrary(module);
        return 0;
    }
    return 1;
}

/* The fallback runtime handle, which is never passed to the DLL and never confused with one of
 * its own: either the DLL answered `create` and every later call goes to it, or it did not and
 * every later call comes here. */
shc_runtime* fallbackRuntime()
{
    return (shc_runtime*) (void*) &g_fallback;
}

int usingFallback(shc_runtime* runtime)
{
    return runtime == fallbackRuntime();
}

} // namespace

extern "C" {

shc_runtime* shc_runtime_create(const shc_host* host)
{
    if (loaded()) {
        shc_runtime* runtime = g_dll.create(host);
        if (runtime != 0) {
            return runtime;
        }
    }
    g_fallback.host = host;
    g_fallback.pointCount = 0;
    g_fallback.bindingCount = 0;
    g_fallback.tunableCount = 0;
    return fallbackRuntime();
}

void shc_runtime_destroy(shc_runtime* runtime)
{
    if (runtime == 0) {
        return;
    }
    if (usingFallback(runtime)) {
        g_fallback.host = 0;
        return;
    }
    g_dll.destroy(runtime);
}

void shc_runtime_set_notify(shc_runtime* runtime, shc_notify notify)
{
    if (runtime == 0 || usingFallback(runtime)) {
        /* Nothing can subscribe, so the callback would never fire and every point keeps the
         * unsubscribed fast path it starts with. */
        return;
    }
    g_dll.setNotify(runtime, notify);
}

int shc_runtime_add_point(shc_runtime* runtime, const shc_point_desc* desc)
{
    if (runtime == 0 || desc == 0) {
        return -1;
    }
    if (usingFallback(runtime)) {
        return g_fallback.pointCount++;
    }
    return g_dll.addPoint(runtime, desc);
}

int shc_runtime_add_binding(
    shc_runtime* runtime, const shc_point_desc* desc, shc_binding_fn fn, void* ctx)
{
    if (runtime == 0 || desc == 0 || fn == 0) {
        return -1;
    }
    if (usingFallback(runtime)) {
        return g_fallback.bindingCount++;
    }
    return g_dll.addBinding(runtime, desc, fn, ctx);
}

int shc_runtime_add_tunable(shc_runtime* runtime, const shc_point_desc* desc, void* storage)
{
    if (runtime == 0 || desc == 0 || storage == 0) {
        return -1;
    }
    if (usingFallback(runtime)) {
        /* The storage keeps the value the Tunable was constructed with, which is what the
         * unmodded game behaves as, so leaving it untouched is correct here. */
        return g_fallback.tunableCount++;
    }
    return g_dll.addTunable(runtime, desc, storage);
}

int shc_runtime_load_modules(shc_runtime* runtime, char* error, int capacity)
{
    if (runtime == 0 || usingFallback(runtime)) {
        if (error != 0 && capacity > 0) {
            error[0] = '\0';
        }
        /* No runtime, so no modules - and that is not a failure: a player with no modules is the
         * commonest case there is. */
        return 0;
    }
    return g_dll.loadModules(runtime, error, capacity);
}

shc_dispatch_result shc_runtime_dispatch(
    shc_runtime* runtime, int point_id, shc_value* values, void* result)
{
    if (runtime == 0 || usingFallback(runtime)) {
        /* Unreachable in practice: a point dispatches only while it has a subscriber. */
        return SHC_PROCEED;
    }
    return g_dll.dispatch(runtime, point_id, values, result);
}

shc_dispatch_result shc_runtime_dispatch_around(shc_runtime* runtime, int point_id,
    shc_value* values, void* result, shc_continuation body, void* ctx)
{
    if (runtime == 0 || usingFallback(runtime)) {
        return SHC_PROCEED;
    }
    return g_dll.dispatchAround(runtime, point_id, values, result, body, ctx);
}

void shc_runtime_publish(shc_runtime* runtime, int point_id, const shc_value* values)
{
    if (runtime == 0 || usingFallback(runtime)) {
        return;
    }
    g_dll.publish(runtime, point_id, values);
}

int shc_runtime_has_subscribers(shc_runtime* runtime, int point_id)
{
    if (runtime == 0 || usingFallback(runtime)) {
        return 0;
    }
    return g_dll.hasSubscribers(runtime, point_id);
}

int shc_runtime_call_callback(shc_runtime* runtime, int callback, int value)
{
    if (runtime == 0 || usingFallback(runtime) || g_dll.callCallback == 0) {
        return 0;
    }
    return g_dll.callCallback(runtime, callback, value);
}

const char* shc_runtime_action_for(shc_runtime* runtime, const char* key)
{
    if (runtime == 0 || usingFallback(runtime) || g_dll.actionFor == 0) {
        return 0;
    }
    return g_dll.actionFor(runtime, key);
}

const char* shc_runtime_version(void)
{
    if (loaded()) {
        return g_dll.version();
    }
    return "none";
}

} /* extern "C" */

#endif /* SHC_MOD_WITH_RUNTIME */
