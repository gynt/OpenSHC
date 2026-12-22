/*
 * shc_mod_abi.h - the only interface between OpenSHC and the script runtime.
 *
 * OpenSHC is C++03 built with MSVC1400-SP1; Luau requires C++17 and is therefore compiled
 * out of tree into shcluau.lib by a modern MSVC. Everything that crosses between the two
 * does so through this header: C linkage, POD types, caller-provided storage, no exceptions
 * and no allocation handed across. See ../../../README.md, "The toolchain boundary".
 *
 * This header is valid C89 so that it can also be included by the modern-toolchain side
 * without dragging any OpenSHC header along with it.
 */
#ifndef SHC_MOD_ABI_H
#define SHC_MOD_ABI_H

#if defined(__cplusplus)
extern "C" {
#endif

/* ------------------------------------------------------------------ values */

/* How bad a log line is. These belong in the ABI rather than in the runtime's own header
 * because it is the *host* that is handed the level and has to act on it: OpenSHC maps them onto
 * its log, and a host that cannot name them has to guess at integers. */
typedef enum shc_log_level {
    SHC_LOG_DEBUG   = 0,
    SHC_LOG_INFO    = 1,
    SHC_LOG_WARNING = 2,
    SHC_LOG_ERROR   = 3
} shc_log_level;

/* The type of one hook argument, return value or tunable. Keep in sync with
 * shc::mod::TypeOf<T> in hook.hpp and with the writer in shc.d.luau. */
typedef enum shc_type {
    SHC_TYPE_NONE    = 0,
    SHC_TYPE_BOOL    = 1,
    SHC_TYPE_INT     = 2,   /* signed, 32 bit */
    SHC_TYPE_UINT    = 3,
    SHC_TYPE_SHORT   = 4,
    SHC_TYPE_BYTE    = 5,
    SHC_TYPE_FLOAT   = 6,
    SHC_TYPE_DOUBLE  = 7,
    SHC_TYPE_CSTRING = 8,   /* const char*, NUL terminated, owned by the caller */
    SHC_TYPE_OPAQUE  = 9,   /* a game pointer; script sees a userdata it cannot deref */
    SHC_TYPE_ENUM    = 10,  /* int whose descriptor names an enum in shc.enums */
    SHC_TYPE_LIST    = 11   /* shc_list, an answer only: see below */
} shc_type;

/* A list, which is the one shape the scalar slots above cannot carry and which the engine
 * genuinely has to answer with: "which content files match this pattern" (strings), "which
 * siege engines are walking" (unit ids). A module iterates the answer, so answering with a
 * number or a flag is not a lesser answer, it is a crash in the module.
 *
 * It is an answer only - a binding's return, never an argument. The items and the array belong
 * to the engine and need only outlive the call: the runtime copies what it hands to script. */
typedef struct shc_list {
    int           count;
    unsigned char item_type; /* SHC_TYPE_CSTRING or SHC_TYPE_INT; nothing else is a list */
    const void*   items;     /* `const char* const*` or `const int*`, by item_type */
} shc_list;

/* One value in a call frame. Values are passed by pointer so that a handler can write
 * back to an in/out argument without a second frame. */
typedef struct shc_value {
    unsigned char type;     /* shc_type */
    unsigned char is_ref;   /* non-zero when the hook declared this argument by reference */
    unsigned short reserved;
    void*         slot;     /* points at the actual argument in the caller's frame */
} shc_value;

/* Result of dispatching to the script side. */
typedef enum shc_dispatch_result {
    SHC_PROCEED   = 0,      /* nothing was overridden; run the original */
    SHC_OVERRIDE  = 1,      /* the return slot was written; skip the original */
    SHC_FAILED    = 2       /* a handler errored; it has been detached, proceed */
} shc_dispatch_result;

/* ------------------------------------------------------------- descriptors */

typedef enum shc_point_kind {
    SHC_POINT_GATE  = 0,
    SHC_POINT_AROUND = 1,
    SHC_POINT_STEP  = 2,
    SHC_POINT_EVENT = 3
} shc_point_kind;

typedef struct shc_point_desc {
    const char*          name;       /* "Map.TileMapState.placeWalls" */
    unsigned char        kind;       /* shc_point_kind */
    unsigned char        arity;      /* number of entries in arg_types */
    unsigned char        ret_type;   /* shc_type of the return slot, SHC_TYPE_NONE for void */
    unsigned char        reserved;
    const unsigned char* arg_types;  /* arity entries, shc_type each */
    const char* const*   arg_names;  /* arity entries, for diagnostics; may be null */
} shc_point_desc;

/* ------------------------------------------------------------------ runtime */

typedef struct shc_runtime shc_runtime;   /* opaque; owns the lua_State(s) */

/* One control a module puts on a panel: a button, a toggle, a number box. Flat on purpose - a
 * table cannot cross this boundary, so the runtime reads the module's table and fills one of
 * these. The strings are owned by the runtime and stay valid for as long as it lives.
 *
 * `kind` is the engine's ItemKind: 0 button, 1 picture button, 2 toggle, 3 number box, 4 slider,
 * 5 label, 6 troop row, 7 page, 8 portrait. `callback` is a handle the runtime resolves, spent
 * through shc_runtime_call_callback; 0 is a control with no action of its own. `name` is what a
 * module finds its control by, and is never its position. */
typedef struct shc_ui_item {
    int         kind;
    const char* name;
    const char* label;
    const char* picture;
    int         x;
    int         y;
    int         width;
    int         height;
    int         value;
    int         minimum;
    int         maximum;
    int         callback;
} shc_ui_item;

/* Logging and filesystem are provided by OpenSHC so the script side never touches the CRT
 * the game uses. */
typedef struct shc_host {
    void  (*log)(int level, const char* module, const char* message);
    /* Reads a module file. Returns the byte count, or a negative error. The runtime owns
     * `buffer` and tells the host how large it is; the host does not allocate. */
    int   (*read_file)(const char* path, char* buffer, int capacity);
    int   (*file_size)(const char* path);
    /* Enumerates module directories under the configured modules root. */
    int   (*list_modules)(char* buffer, int capacity);

    /* The three below serve `shc.api["Content.*"]` and `shc.api["Storage.*"]`: reading the
     * files the modules ship, and writing the ones a module keeps for itself. A host may leave
     * any of them null, and the framework then answers as a host with no such files - an empty
     * listing, a refused write - rather than failing, which is what a bare engine is. */

    /* Names the entries of one directory, one per line, without "." and "..". Returns the byte
     * count, or a negative error when the directory does not exist. */
    int   (*list_dir)(const char* path, char* buffer, int capacity);
    /* Writes `length` bytes, creating the file and the directories above it. Returns the count
     * written, or a negative error. */
    int   (*write_file)(const char* path, const char* data, int length);
    /* Removes one file. Returns 0, or a negative error. */
    int   (*remove_file)(const char* path);

    /* Adds one control to a panel's item list, for `shc.api["UI.add*"]`. `list` is the engine's
     * own list, which the framework handed the module when it dispatched the panel's build
     * point; `before` names the control to insert ahead of, or is null to append. Returns
     * non-zero when it fitted.
     *
     * A host may leave this null, and the framework then answers false to a module adding a
     * control - which is what a host with no panels is: the harness, or a bare engine. */
    int   (*ui_add_item)(void* list, const shc_ui_item* item, const char* before);
} shc_host;

/* Create and destroy. `host` is copied. */
shc_runtime* shc_runtime_create(const shc_host* host);
void         shc_runtime_destroy(shc_runtime* rt);

/* Register one extension point. The descriptor and every string it points at must outlive
 * the runtime; OpenSHC passes statics. Returns a non-negative point id. */
int shc_runtime_add_point(shc_runtime* rt, const shc_point_desc* desc);

/* Load the modules named by the host's list_modules, compile and run their init chunk, then
 * call enable() in dependency order. Returns the number of modules enabled, or a negative
 * error; `err` receives a message when non-null. */
int shc_runtime_load_modules(shc_runtime* rt, char* err, int err_capacity);

/* Dispatch. `values` has desc->arity entries; `ret` points at the caller's return slot, or
 * null for void. Never throws, never longjmps out. */
shc_dispatch_result shc_runtime_dispatch(shc_runtime* rt, int point_id,
                                         shc_value* values, void* ret);

/* An around-hook handler needs to call the original. The host passes a continuation the
 * runtime invokes from script; `ctx` is opaque to the runtime. */
typedef void (*shc_continuation)(void* ctx, shc_value* values, void* ret);

shc_dispatch_result shc_runtime_dispatch_around(shc_runtime* rt, int point_id,
                                                shc_value* values, void* ret,
                                                shc_continuation cont, void* ctx);

/* Events: delivery cannot be refused and nothing is written back. */
void shc_runtime_publish(shc_runtime* rt, int point_id, const shc_value* values);

/* Does any module subscribe to this point? OpenSHC caches the answer in the point object;
 * the runtime calls back through shc_host_point_changed when it changes. */
int shc_runtime_has_subscribers(shc_runtime* rt, int point_id);

/* ----------------------------------------------------------------- callbacks */

/* A function a module handed the framework to be called back: the action of a button it put on
 * one of the game's panels, the onChange of a toggle. The runtime keeps it under a handle,
 * because a Lua function cannot cross this boundary and a handle can.
 *
 * `value` is the control's value at the moment it was used - a toggle's new state, a number
 * box's number - and is zero for a control that has none, such as a button.
 *
 * It never throws and never longjmps out: a module whose button raises is logged and disabled
 * rather than taking the game down in the middle of drawing a panel. Returns non-zero when the
 * callback ran.
 */
int shc_runtime_call_callback(shc_runtime* rt, int callback, int value);

/* Which action a key is bound to, or NULL.
 *
 * The bindings live in the runtime, because `Input.registerAction` and `Input.bind` are framework
 * services rather than engine bindings - so the runtime is the only thing that can answer, and the
 * engine has to ask before it can publish `Input.actionTriggered`. The key is spelled the way a
 * module writes it in a manifest: "Ctrl+Shift+F5", "Wheel+Up".
 *
 * The answer points into the registry, which outlives the call: an action is never removed once
 * registered. */
const char* shc_runtime_action_for(shc_runtime* rt, const char* key);

/* The runtime calls this (supplied by OpenSHC via shc_runtime_set_notify) when the
 * subscriber count of a point goes from zero to non-zero or back, so that the hot-path
 * check stays a plain pointer test. */
typedef void (*shc_notify)(int point_id, int has_subscribers);
void shc_runtime_set_notify(shc_runtime* rt, shc_notify notify);

/* ----------------------------------------------------------------- bindings */

/* An engine function exposed to script. Arguments arrive marshalled; the implementation
 * writes the return slot. `ctx` is whatever was registered with the binding - OpenSHC passes
 * the function pointer itself, so one generated thunk per signature serves every binding
 * with that signature. See shc::mod::bind() in bind.hpp. */
typedef void (*shc_binding_fn)(void* ctx, shc_value* values, void* ret);

int shc_runtime_add_binding(shc_runtime* rt, const shc_point_desc* desc,
                            shc_binding_fn fn, void* ctx);

/* ----------------------------------------------------------------- tunables */

/* Tunables are read by OpenSHC and written by script. The runtime stores the value in
 * memory OpenSHC owns, so reading one is a plain load with no call. */
int shc_runtime_add_tunable(shc_runtime* rt, const shc_point_desc* desc, void* storage);

#if defined(__cplusplus)
}
#endif

#endif /* SHC_MOD_ABI_H */
