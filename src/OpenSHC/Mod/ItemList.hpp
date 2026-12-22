/**
  The menu item list a module may add to.

  Six of the converted UCP3 modules want a control inside one of the game's own menus or panels:
  autosave (an interval box and a toggle in the Save dialog), smarter-recruits (a stance selector
  and a rally button per portrait), smarter-buildings (a Repair button), automarket (a toggle and
  a gold reserve), improved-tunnelers (an attack-here button), outpost-control (a second page),
  map-editor-improvements (counters and an apple tree button).

  In UCP3 each of them gets there by copying the game's static item table into allocated memory
  and repointing the constructor's push operand - and then two of them interfere, because
  automarket indexes the list by position while smarter-recruits must not disturb it, so
  smarter-recruits paints over the portraits instead and intercepts clicks by coordinate.
  framework/modules/smarter-recruits/engine/points.md has that story in full.

  The fix is that items have names. A module finds its own by name and inserts by name, so
  inserting ahead of another module's item changes nothing for it.

  This is a fixed-capacity list on purpose: it is built once per menu, it is small, and a menu
  that silently grew an allocation would be a menu that can fail to open.
*/

#pragma once

#include "OpenSHC/Mod/Types.hpp"

namespace OpenSHC {
namespace mod {

    enum ItemKind {
        IK_BUTTON = 0,
        IK_IMAGE_BUTTON = 1,
        IK_TOGGLE = 2,
        IK_NUMBER_BOX = 3,
        IK_SLIDER = 4,
        IK_LABEL = 5,
        IK_TROOP_ROW = 6,
        IK_PAGE = 7,
        IK_PORTRAIT = 8
    };

    struct Item {
        ItemKind kind;
        const char* name;       // what a module finds it by; never its position
        int x;
        int y;
        int width;
        int height;
        const char* label;      // a text slot or a "@module.key" locale key
        const char* picture;
        int value;
        int minimum;
        int maximum;
        int callback;           // a handle the script runtime resolves; 0 for the game's own

        Item()
            : kind(IK_BUTTON), name(0), x(0), y(0), width(0), height(0),
              label(0), picture(0), value(0), minimum(0), maximum(0), callback(0) {}
    };

    class ItemList {
    public:
        enum { CAPACITY = 64 };

        ItemList() : count_(0), overflowed_(false) {}

        int count() const { return count_; }
        const Item& at(int index) const { return items_[index]; }
        Item& at(int index) { return items_[index]; }

        // Returns the index of the item with this name, or -1. This is how a module reaches its
        // own item and how the game reaches the ones it put there itself.
        int find(const char* name) const
        {
            if (name == 0) {
                return -1;
            }
            for (int i = 0; i < count_; ++i) {
                if (items_[i].name != 0 && sameName(items_[i].name, name)) {
                    return i;
                }
            }
            return -1;
        }

        // Appends, and reports whether it fitted. A module that overruns the list gets false and
        // a logged refusal rather than a menu that is quietly missing a control.
        bool add(const Item& item)
        {
            if (count_ >= CAPACITY) {
                overflowed_ = true;
                return false;
            }
            items_[count_] = item;
            ++count_;
            return true;
        }

        // Inserts before the named item, or appends when there is no such item. Used by a module
        // that wants to sit next to one of the game's controls rather than at the end.
        bool insertBefore(const char* name, const Item& item)
        {
            const int at = find(name);
            if (at < 0) {
                return add(item);
            }
            if (count_ >= CAPACITY) {
                overflowed_ = true;
                return false;
            }
            for (int i = count_; i > at; --i) {
                items_[i] = items_[i - 1];
            }
            items_[at] = item;
            ++count_;
            return true;
        }

        bool overflowed() const { return overflowed_; }

    private:
        static bool sameName(const char* a, const char* b)
        {
            while (*a != '\0' && *a == *b) {
                ++a;
                ++b;
            }
            return *a == *b;
        }

        Item items_[CAPACITY];
        int count_;
        bool overflowed_;
    };

}
}
