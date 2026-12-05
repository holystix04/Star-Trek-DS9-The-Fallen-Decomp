/*=============================================================================
	C3DGlobals.cpp: the C3D library's settings.
=============================================================================*/

#include "C3DPrivate.h"
#include <typeinfo.h>
#include "C3DString.h"
#include "C3DGlobals.h"

// FUNCTION: MILES 0x10633890
C3DGLOBALS::C3DGLOBALS()
{
	Version = 22;
	Unknown04 = 0;
}

// FUNCTION: MILES 0x106338a0
C3DMEMORY& operator<<( C3DMEMORY& Mem, C3DGLOBALS& Globals )
{
	Mem.AddType( C3DSTRING(typeid(C3DGLOBALS).name()), sizeof(C3DGLOBALS) );
	Mem.AddType( C3DSTRING(typeid(int).name()), sizeof(int) );
	Mem.Total += sizeof(int);
	return Mem;
}

// GLOBAL: MILES 0x10666bd0
C3DGLOBALS C3DGlobals;
