#include "../OS.func.hpp"

namespace OpenSHC {

// FUNCTION: STRONGHOLDCRUSADER 0x00580A1D
wchar_t* OS::_wcsncpy(wchar_t* _Dest, wchar_t* _Source, size_t _Count)
{
    wchar_t* start = _Dest;
    while (_Count && (*_Dest++ = *_Source++))
        _Count--;
    if (_Count)
        while (--_Count)
            *_Dest++ = L'\0';
    return start;
}

}
