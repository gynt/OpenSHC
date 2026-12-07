#include "../OS.func.hpp"

#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

namespace OpenSHC {

using OpenSHC::WindowsHelper::Enums::BOOLEnum;

// FUNCTION: STRONGHOLDCRUSADER 0x0047C5D0
BOOLEnum OS::isEqualGUID(GUID* guid1, GUID* guid2) { return !memcmp(guid1, guid2, sizeof(GUID)); }

}
