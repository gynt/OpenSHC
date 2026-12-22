/*
 * Registry.cpp - the OpenSHC side of the modding framework. C++03, MSVC1400.
 *
 * Carries no STRONGHOLDCRUSADER marker, so cmake/generate-openshc-sources.py lists it after
 * every global: nothing here may run before the game's own globals are initialised, and their
 * order is load-bearing (docs/wiki/initialization-order.md).
 *
 * Global::WinMain calls startup() once the user configuration has been read and shutdown()
 * before it returns. The four services the runtime asks of the game - a log line, a file, a
 * file's size, the list of modules - are OpenSHC's, so they live in Mod/Host.cpp.
 *
 * Responsibilities, and nothing else:
 *   - keep the intrusive lists that the point, binding and tunable constructors build
 *   - hand those to the script runtime once, from startup()
 *   - route dispatch from a point to the runtime
 *   - keep each point's `subscribed_` flag current, so the hot-path check stays a load
 */

#include "shc/mod/host.hpp"
#include "shc/mod/hook.hpp"
#include "shc/mod/event.hpp"
#include "shc/mod/bind.hpp"
#include "shc/mod/tunable.hpp"

namespace shc {
namespace mod {

namespace {

/* The runtime, null until startup() succeeds. Every dispatch path tests it, because a point
 * can be reached before startup (the title screen renders before modules load) and during
 * shutdown. */
shc_runtime* g_runtime = 0;

/* point id -> point, filled in startup(). A plain array: ids are handed out densely by the
 * runtime in registration order. */
const int   kMaxPoints = 2048;
PointBase*  g_byId[kMaxPoints];
int         g_pointCount = 0;

PointBase*& pointListHead() {
    static PointBase* head = 0;
    return head;
}

Binding*& bindingListHead() {
    static Binding* head = 0;
    return head;
}

TunableBase*& tunableListHead() {
    static TunableBase* head = 0;
    return head;
}

/* Called by the runtime when a point gains or loses its first subscriber. */
void notify(int pointId, int hasSubscribers) {
    if (pointId < 0 || pointId >= g_pointCount) return;
    if (g_byId[pointId] != 0) g_byId[pointId]->setSubscribed(hasSubscribers);
}

} /* namespace */

/* ------------------------------------------------------------- PointBase */

PointBase::PointBase(const char* name, shc_point_kind kind, unsigned char arity,
                     shc_type ret, const unsigned char* argTypes)
    : id_(-1), subscribed_(0), nextPoint_(pointListHead())
{
    desc_.name = name;
    desc_.kind = (unsigned char) kind;
    desc_.arity = arity;
    desc_.ret_type = (unsigned char) ret;
    desc_.reserved = 0;
    desc_.arg_types = argTypes;
    desc_.arg_names = 0;
    pointListHead() = this;
}

PointBase* PointBase::firstPoint() { return pointListHead(); }

shc_dispatch_result PointBase::send(shc_value* values, void* ret) const {
    if (g_runtime == 0 || id_ < 0) return SHC_PROCEED;
    return shc_runtime_dispatch(g_runtime, id_, values, ret);
}

shc_dispatch_result PointBase::sendAround(shc_value* values, void* ret,
                                          shc_continuation cont, void* ctx) const {
    if (g_runtime == 0 || id_ < 0) return SHC_PROCEED;
    return shc_runtime_dispatch_around(g_runtime, id_, values, ret, cont, ctx);
}

void PointBase::publishValues(const shc_value* values) const {
    if (g_runtime == 0 || id_ < 0) return;
    shc_runtime_publish(g_runtime, id_, values);
}

/* ---------------------------------------------------------------- Binding */

Binding::Binding(const char* name, unsigned char arity, shc_type ret,
                 const unsigned char* argTypes, shc_binding_fn fn, void* ctx)
    : fn_(fn), ctx_(ctx), id_(-1), next_(bindingListHead())
{
    desc_.name = name;
    desc_.kind = (unsigned char) SHC_POINT_GATE;   /* unused for bindings */
    desc_.arity = arity;
    desc_.ret_type = (unsigned char) ret;
    desc_.reserved = 0;
    desc_.arg_types = argTypes;
    desc_.arg_names = 0;
    bindingListHead() = this;
}

Binding* Binding::firstBinding() { return bindingListHead(); }

/* ------------------------------------------------------------- Tunable */

TunableBase::TunableBase(const char* name, shc_type type, void* storage)
    : storage_(storage), next_(tunableListHead())
{
    desc_.name = name;
    desc_.kind = (unsigned char) SHC_POINT_GATE;   /* unused for tunables */
    desc_.arity = 0;
    desc_.ret_type = (unsigned char) type;
    desc_.reserved = 0;
    desc_.arg_types = 0;
    desc_.arg_names = 0;
    tunableListHead() = this;
}

TunableBase* TunableBase::firstTunable() { return tunableListHead(); }

/* ---------------------------------------------------------------- startup */

bool startup(const char* modulesRoot) {
    if (g_runtime != 0) return true;

    shc_host services;
    services.log = &host::log;
    services.read_file = &host::readFile;
    services.file_size = &host::fileSize;
    services.list_modules = &host::listModules;
    services.list_dir = &host::listDir;
    services.write_file = &host::writeFile;
    services.remove_file = &host::removeFile;
    services.ui_add_item = &host::uiAddItem;

    g_runtime = shc_runtime_create(&services);
    if (g_runtime == 0) return false;

    shc_runtime_set_notify(g_runtime, &notify);

    /* The lists were built back to front by the constructors; registration order decides
     * the ids and therefore the order the runtime reports points in, so walk it and let
     * the ids fall out densely. */
    for (PointBase* p = PointBase::firstPoint(); p != 0; p = p->nextPoint()) {
        if (g_pointCount >= kMaxPoints) {
            host::log(3, "shc.mod", "too many extension points; raise kMaxPoints");
            break;
        }
        int id = shc_runtime_add_point(g_runtime, p->desc());
        if (id < 0) continue;
        p->setId(id);
        if (id < kMaxPoints) {
            g_byId[id] = p;
            if (id >= g_pointCount) g_pointCount = id + 1;
        }
    }

    for (Binding* b = Binding::firstBinding(); b != 0; b = b->nextBinding()) {
        int id = shc_runtime_add_binding(g_runtime, b->desc(), b->fn(), b->ctx());
        if (id >= 0) b->setId(id);
    }

    for (TunableBase* t = TunableBase::firstTunable(); t != 0; t = t->nextTunable()) {
        shc_runtime_add_tunable(g_runtime, t->desc(), t->storage());
    }

    /* Modules are loaded only once every point, binding and tunable is known, so that a
     * module's enable() can subscribe to anything and set any tunable. */
    char err[512];
    err[0] = '\0';
    int enabled = shc_runtime_load_modules(g_runtime, err, (int) sizeof(err));
    if (enabled < 0) {
        host::log(3, "shc.mod", err[0] != '\0' ? err : "module loading failed");
        return false;
    }

    (void) modulesRoot;   /* the host's list_modules already knows where to look */
    return true;
}

void shutdown() {
    if (g_runtime == 0) return;
    for (int i = 0; i < g_pointCount; ++i) {
        if (g_byId[i] != 0) g_byId[i]->setSubscribed(0);
    }
    shc_runtime_destroy(g_runtime);
    g_runtime = 0;
}

/* A module's button, pressed. The panel code holds a handle rather than a function, because a Lua
 * function cannot cross the ABI; this is where the handle is spent. See Mod/Panels.cpp. */
int callCallback(int callback, int value) {
    if (g_runtime == 0 || callback == 0) return 0;
    return shc_runtime_call_callback(g_runtime, callback, value);
}

/* Which action a key is bound to, or 0. The registry of actions lives in the runtime, because
 * registering and binding one are framework services; the engine asks here so that it can publish
 * `Input.actionTriggered` with the action's name. */
const char* actionFor(const char* key) {
    if (g_runtime == 0 || key == 0) return 0;
    return shc_runtime_action_for(g_runtime, key);
}

} /* namespace mod */
} /* namespace shc */
