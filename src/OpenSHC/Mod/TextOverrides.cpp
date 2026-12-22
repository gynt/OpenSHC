#include "OpenSHC/Mod/TextOverrides.hpp"

#include <stdlib.h>
#include <string.h>

#include "OpenSHC/Text/TextManager.func.hpp"
#include "OpenSHC/DE/SHCDE/eTextSections.hpp"

#include "OpenSHC/Globals/DAT_TextManagerObject.hpp"

namespace OpenSHC {
namespace Mod {

    namespace {

        /* Enough for a full translation of the game and then some; a module that wants more is
         * doing something other than replacing strings. */
        const int kMaxOverrides = 8192;

        struct Override {
            const char* at; /* the address in the blob this replaces */
            char* text;     /* the replacement, owned here for the life of the process */
        };

        Override overrides[kMaxOverrides];
        int overrideCount = 0;

        /* Kept sorted by address, so the lookup on the drawing path is a binary search. A
         * negative answer is where the address would be inserted, encoded as -(index + 1). */
        int findIndex(const char* at)
        {
            int low = 0;
            int high = overrideCount - 1;
            while (low <= high) {
                const int mid = low + (high - low) / 2;
                if (overrides[mid].at == at) {
                    return mid;
                }
                if (overrides[mid].at < at) {
                    low = mid + 1;
                } else {
                    high = mid - 1;
                }
            }
            return -(low + 1);
        }

        /* The address of the slot'th string in the blob, or null past its end. The walk is why
         * this happens when a module sets a string and not when the game draws one. */
        const char* addressOfSlot(int slot)
        {
            if (slot < 0) {
                return 0;
            }
            const char* const start = DAT_TextManagerObject.textStart;
            const char* const end = start + sizeof(DAT_TextManagerObject.textStart);
            const char* text = start;
            while (slot > 0 && text < end) {
                --slot;
                for (; text < end && *text != '\0'; ++text) { }
                for (; text < end && *text == '\0'; ++text) { }
            }
            return text < end ? text : 0;
        }

        /* Shared by both ways of naming a string: once the address is known, a replacement is a
         * replacement. */
        bool overrideAt(const char* at, const char* text)
        {
            if (at == 0 || text == 0) {
                return false;
            }

            char* const copy = internString(text);
            if (copy == 0) {
                return false;
            }

            const int found = findIndex(at);
            if (found >= 0) {
                /* Replacing a replacement: the old string may still be on screen this frame, so
                 * it is not freed. A module that rewrites the same slot a thousand times leaks a
                 * thousand strings, which is a fair price for never handing the renderer a
                 * pointer it is in the middle of reading. */
                overrides[found].text = copy;
                return true;
            }

            if (overrideCount >= kMaxOverrides) {
                free(copy);
                return false;
            }
            const int insert = -(found + 1);
            for (int i = overrideCount; i > insert; --i) {
                overrides[i] = overrides[i - 1];
            }
            overrides[insert].at = at;
            overrides[insert].text = copy;
            ++overrideCount;
            return true;
        }

    } // namespace

    const char* textOverrideFor(const char* text)
    {
        if (overrideCount == 0) {
            return text;
        }
        const int found = findIndex(text);
        return found >= 0 ? overrides[found].text : text;
    }

    int textOverrideCount()
    {
        return overrideCount;
    }

    char* internString(const char* text)
    {
        if (text == 0) {
            return 0;
        }
        char* const copy = (char*)malloc(strlen(text) + 1);
        if (copy != 0) {
            strcpy(copy, text);
        }
        return copy;
    }

    bool setTextOverride(int slot, const char* text)
    {
        return overrideAt(addressOfSlot(slot), text);
    }

    bool setTextOverrideInGroup(int group, int indexInGroup, const char* text)
    {
        if (text == 0 || group < 0 || group >= 260 || indexInGroup < 0) {
            return false;
        }
        /* The game's own lookup, so that the groups it quietly redirects - TEXT_MAINOPTIONS 26
         * becomes TEXT_SKIRMISH_CHOOSE2 1, and six more like it - are redirected here too. */
        return overrideAt(DAT_TextManagerObject.getTextStringInGroupAtOffset(
                              (DE::SHCDE::eTextSections)group, indexInGroup),
            text);
    }

    const char* textAtSlot(int slot)
    {
        const char* const at = addressOfSlot(slot);
        return at != 0 ? textOverrideFor(at) : "";
    }

} // namespace Mod
} // namespace OpenSHC
