/*=============================================================================
	IpDrv.cpp: the Internet protocol driver's package, and its script classes'
	names and natives.
=============================================================================*/

#include "IpDrvPrivate.h"

/*-----------------------------------------------------------------------------
	Package implementation.
-----------------------------------------------------------------------------*/

// FUNCTION: IPDRV 0x10705400
// GLOBAL: IPDRV 0x10722858
// GLOBAL: IPDRV 0x10724450
IMPLEMENT_PACKAGE(IpDrv);

#define NAMES_ONLY
#define AUTOGENERATE_NAME(name) IPDRV_API FName IPDRV_##name;
#define AUTOGENERATE_FUNCTION(cls,idx,name) IMPLEMENT_FUNCTION(cls,idx,name)
#include "IpDrvClasses.h"
#undef AUTOGENERATE_FUNCTION
#undef AUTOGENERATE_NAME
#undef NAMES_ONLY

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
