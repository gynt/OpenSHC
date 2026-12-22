/*
 * shc/mod/tunable.hpp - a named value the engine reads and a module may set.
 *
 * This is what most of UCP3's code patching actually means. `rebalancer` writes 174 byte
 * patterns across 372 core.* calls, and almost every one replaces an immediate: a price, a
 * build time, a unit's hit points, a fire rate. `startResources` patches the numbers a
 * skirmish starts with. None of that is control flow, so none of it needs a hook.
 *
 *     // src/OpenSHC/Map/Buildings/BuildingCosts.cpp
 *     namespace mod { namespace tunables {
 *         shc::mod::Tunable<int> hopFarmLimit("Buildings.hopFarmLimit", 5);
 *     }}
 *
 *     // where the original had the constant 5
 *     if (count >= mod::tunables::hopFarmLimit) return false;
 *
 * Reading a tunable is a load from a static: no call, no branch, the same cost the original
 * constant had give or take an immediate-versus-memory operand. That is why tunables are
 * their own kind rather than a zero-argument hook - a hook on a value read in an inner loop
 * would cost a branch per iteration, and `rebalancer` touches values read per unit per tick.
 *
 * A tunable is written while modules are being enabled, or in response to an event; never
 * from a hook handler mid-frame, because a game rule that changes halfway through a tick is
 * a multiplayer desynchronisation.
 */
#pragma once

#include "shc/mod/hook.hpp"

namespace shc {
namespace mod {

/* The non-template part, so that the registry can walk every tunable regardless of type.
 * Construction links into an intrusive list and touches nothing else, so it adds no
 * cross-translation-unit ordering dependency to the game's own dynamic initialisers. */
class TunableBase {
public:
    const char* name() const { return desc_.name; }
    const shc_point_desc* desc() const { return &desc_; }
    void* storage() const { return storage_; }
    TunableBase* nextTunable() const { return next_; }
    static TunableBase* firstTunable();

protected:
    TunableBase(const char* name, shc_type type, void* storage);

private:
    shc_point_desc desc_;
    void*          storage_;
    TunableBase*   next_;
};

template <typename T>
class Tunable : public TunableBase {
public:
    Tunable(const char* name, T initial)
        : TunableBase(name, TypeOf<T>::value, &value_), value_(initial) {}

    /* The read path. Deliberately trivial and inline. */
    const T& get() const { return value_; }
    operator const T&() const { return value_; }

private:
    T value_;
};

} /* namespace mod */
} /* namespace shc */
