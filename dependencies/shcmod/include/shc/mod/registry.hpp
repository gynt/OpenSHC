/*
 * shc/mod/registry.hpp - starting and stopping the framework.
 *
 * Two functions, called once each by the host. Everything else about the framework is reached
 * through the points themselves.
 *
 * C++03, MSVC1400. Implemented in src/OpenSHC/Mod/Registry.cpp.
 */
#ifndef SHC_MOD_REGISTRY_HPP
#define SHC_MOD_REGISTRY_HPP

namespace shc {
namespace mod {

/* Registers every point, binding and tunable with the script runtime, then loads the modules.
 * Called after the user configuration is read, so a module sees the player's settings, and
 * before content is loaded, so a module may replace it.
 *
 * Returns false when the runtime could not be created or a module failed to load; the reason is
 * logged. A false return is not a reason to stop the game: with no runtime every point is in the
 * unsubscribed state, which is the game as it ships.
 *
 * Calling it twice is a no-op and returns true, so a host that is unsure may call it again. */
bool startup(const char* modulesRoot);

/* Unsubscribes every point and destroys the runtime. After this the game is again exactly the
 * game with no modules, which is what makes it safe to call while shutting down. */
void shutdown();

/* Calls back a function a module handed the framework - the action of a button it put on one of
 * the game's panels, the onChange of a toggle. `callback` is the handle the module's item
 * carries; `value` is the control's value at the moment it was used, and zero for a control that
 * has none. Answers whether the callback ran: a handle from a module that has since been
 * unloaded does not, and reports so rather than calling into nothing. */
int callCallback(int callback, int value);

// Which action a key is bound to, or 0. The actions live in the runtime, so the engine asks
// before publishing Input.actionTriggered; the key is spelled as a manifest spells it, e.g.
// "Ctrl+Shift+F5" or "Wheel+Up".
const char* actionFor(const char* key);

} /* namespace mod */
} /* namespace shc */

#endif /* SHC_MOD_REGISTRY_HPP */
