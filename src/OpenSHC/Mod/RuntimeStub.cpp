/*
 * RuntimeStub.cpp - what the framework does when the script runtime is not linked.
 *
 * The runtime (shcluau.lib) is built by a modern MSVC, because Luau needs C++17 while this
 * target is MSVC1400; cmake/shcluau.cmake has that split. A build without it still compiles and
 * links every extension point, and this file is what those points talk to: a runtime that
 * accepts registrations, reports no subscribers, and loads no modules.
 *
 * That is not a placeholder for missing work - it is the state the framework is designed to be
 * cheap in. With no subscriber, every point is a load and a not-taken branch
 * (framework/docs/performance.md), so a build of OpenSHC with the points wired in and no runtime
 * behaves exactly as one without them, which is the property that makes wiring a point into a
 * hot function defensible in the first place.
 *
 * SHC_MOD_WITH_RUNTIME is defined when shcluau.lib is linked; this file then defines nothing.
 */

#include "shc/mod/shc_mod_abi.h"

#ifndef SHC_MOD_WITH_RUNTIME

#include <stdio.h>

extern "C" {

struct shc_runtime {
    const shc_host* host;
    int point_count;
    int binding_count;
    int tunable_count;
};

static shc_runtime g_stub_runtime;

shc_runtime* shc_runtime_create(const shc_host* host)
{
    g_stub_runtime.host = host;
    g_stub_runtime.point_count = 0;
    g_stub_runtime.binding_count = 0;
    g_stub_runtime.tunable_count = 0;
    return &g_stub_runtime;
}

void shc_runtime_destroy(shc_runtime* runtime)
{
    if (runtime != 0) {
        runtime->host = 0;
    }
}

void shc_runtime_set_notify(shc_runtime* runtime, shc_notify notify)
{
    /* Nothing ever subscribes, so the notify callback is never called and every point keeps
     * the unsubscribed fast path it starts with. */
    (void) runtime;
    (void) notify;
}

int shc_runtime_add_point(shc_runtime* runtime, const shc_point_desc* desc)
{
    if (runtime == 0 || desc == 0) {
        return -1;
    }
    /* Ids are handed out densely in registration order, as the real runtime does, so that the
     * registry's id-to-point array is exercised identically in a build without the runtime. */
    return runtime->point_count++;
}

int shc_runtime_add_binding(shc_runtime* runtime, const shc_point_desc* desc,
                            shc_binding_fn fn, void* ctx)
{
    if (runtime == 0 || desc == 0 || fn == 0) {
        return -1;
    }
    (void) ctx;
    return runtime->binding_count++;
}

int shc_runtime_add_tunable(shc_runtime* runtime, const shc_point_desc* desc, void* storage)
{
    if (runtime == 0 || desc == 0 || storage == 0) {
        return -1;
    }
    /* The storage keeps the value the Tunable was constructed with, which is what the unmodded
     * game behaves as, so leaving it untouched is the correct behaviour here. */
    return runtime->tunable_count++;
}

int shc_runtime_load_modules(shc_runtime* runtime, char* error, int capacity)
{
    (void) runtime;
    if (error != 0 && capacity > 0) {
        error[0] = '\0';
    }
    /* No runtime, so no modules - and that is not a failure: a player with no modules is the
     * commonest case there is. The registry logs the count, not an error. */
    return 0;
}

shc_dispatch_result shc_runtime_dispatch(shc_runtime* runtime, int point_id,
                                         shc_value* values, void* result)
{
    (void) runtime;
    (void) point_id;
    (void) values;
    (void) result;
    /* Unreachable in practice: a point only dispatches while it has a subscriber, and nothing
     * can subscribe here. Answering PROCEED keeps it correct if it is ever reached. */
    return SHC_PROCEED;
}

shc_dispatch_result shc_runtime_dispatch_around(shc_runtime* runtime, int point_id,
                                                shc_value* values, void* result,
                                                shc_continuation body, void* ctx)
{
    (void) runtime;
    (void) point_id;
    (void) values;
    (void) result;
    (void) body;
    (void) ctx;
    return SHC_PROCEED;
}

void shc_runtime_publish(shc_runtime* runtime, int point_id, const shc_value* values)
{
    (void) runtime;
    (void) point_id;
    (void) values;
}

int shc_runtime_has_subscribers(shc_runtime* runtime, int point_id)
{
    (void) runtime;
    (void) point_id;
    return 0;
}

const char* shc_runtime_version(void)
{
    return "shcluau not linked (see cmake/shcluau.cmake)";
}

} /* extern "C" */

#endif /* SHC_MOD_WITH_RUNTIME */
