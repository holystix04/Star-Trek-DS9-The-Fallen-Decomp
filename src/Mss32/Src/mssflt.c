/*=============================================================================
	mssflt.c: pipeline filters.

	A filter is a RIB provider with the "MSS pipeline filter" interface.
	Opening one on a digital driver asks the broker for its entry points
	and has it open its per-driver state; the open filters of every driver
	are kept in one list, which the mixer walks before and after each mix.
=============================================================================*/

#include "mssint.h"

// Fills in one entry of a list of entry points to ask the broker for: the
// token is where the entry point is to be written.
#define ENTRY( list, n, name, field )		\
	list[n].type = RIB_FUNCTION;			\
	list[n].entry_name = name;				\
	list[n].token = (U32)&F->field;			\
	list[n].subtype = 0

// GLOBAL: MSS32 0x21152a68
static FLTPROVIDER* FLT_first;

// FUNCTION: MSS32 0x2112e110
void MSS_init_3D( void )
{
	FLT_first = 0;
}

// FUNCTION: MSS32 0x2112e120
FLTPROVIDER* FLT_find( HPROVIDER provider, HDIGDRIVER dig )
{
	FLTPROVIDER* F;

	for( F = FLT_first; F; F = F->next )
	{
		if( F->driver == dig && F->provider == provider )
			return F;
	}

	return 0;
}

// FUNCTION: MSS32 0x2112e140
void FLT_close_driver_filters( HDIGDRIVER dig )
{
	FLTPROVIDER* F = FLT_first;

	// Closing one changes the list: start again from its head.
	while( F )
	{
		if( F->driver == dig )
		{
			AIL_close_filter( (U32)F );
			F = FLT_first;
		}
		else
			F = F->next;
	}
}

// FUNCTION: MSS32 0x2112e170
void FLT_call_premix_processors( HDIGDRIVER dig )
{
	FLTPROVIDER* F;

	for( F = FLT_first; F; F = F->next )
	{
		if( F->driver == dig )
			F->premix_process( F->driver_state );
	}
}

// FUNCTION: MSS32 0x2112e1a0
void FLT_call_postmix_processors( HDIGDRIVER dig )
{
	FLTPROVIDER* F;

	for( F = FLT_first; F; F = F->next )
	{
		if( F->driver == dig )
			F->postmix_process( F->driver_state );
	}
}

// FUNCTION: MSS32 0x2112e1d0
S32 AILCALL AIL_API_enumerate_filters( U32 next, U32 dest, U32 name )
{
	PROVIDER_QUERY_ATTRIBUTE query;
	RIB_INTERFACE_ENTRY list[2];
	HATTRIB attr;

	query = 0;
	list[0].type = RIB_ATTRIBUTE;
	list[0].entry_name = "Name";
	list[0].token = (U32)&attr;
	list[0].subtype = 0;
	list[1].type = RIB_FUNCTION;
	list[1].entry_name = "PROVIDER_query_attribute";
	list[1].token = (U32)&query;
	list[1].subtype = 0;

	if( RIB_enumerate_providers( "MSS pipeline filter", (HPROENUM*)next, (HPROVIDER*)dest ) )
	{
		RIB_request_interface( *(HPROVIDER*)dest, "MSS pipeline filter", 2, list );

		*(char**)name = (char*)query( attr );
		return 1;
	}

	return 0;
}

// FUNCTION: MSS32 0x2112e260
S32 AILCALL AIL_API_open_filter( HPROVIDER lib, HDIGDRIVER dig )
{
	FLTPROVIDER* F;
	RIB_INTERFACE_ENTRY FILTER[9];
	RIB_INTERFACE_ENTRY SAMPLE[5];

	// Once per driver.
	for( F = FLT_first; F; F = F->next )
	{
		if( F->driver == dig && F->provider == lib )
			return 0;
	}

	F = (FLTPROVIDER*)AIL_mem_alloc_lock( sizeof(FLTPROVIDER) );
	if( !F )
	{
		AIL_set_error( "Out of memory" );
		return 0;
	}

	memset( F, 0, sizeof(FLTPROVIDER) );

	// What every filter has, and what it has for each sample.
	ENTRY( FILTER, 0, "PROVIDER_query_attribute", PROVIDER_query_attribute );
	ENTRY( FILTER, 1, "FLT_startup", startup );
	ENTRY( FILTER, 2, "FLT_error", error );
	ENTRY( FILTER, 3, "FLT_shutdown", shutdown );
	ENTRY( FILTER, 4, "FLT_set_provider_preference", set_provider_preference );
	ENTRY( FILTER, 5, "FLT_open_driver", open_driver );
	ENTRY( FILTER, 6, "FLT_close_driver", close_driver );
	ENTRY( FILTER, 7, "FLT_premix_process", premix_process );
	ENTRY( FILTER, 8, "FLT_postmix_process", postmix_process );

	ENTRY( SAMPLE, 0, "FLTSMP_open_sample", open_sample );
	ENTRY( SAMPLE, 1, "FLTSMP_close_sample", close_sample );
	ENTRY( SAMPLE, 2, "FLTSMP_sample_process", sample_process );
	ENTRY( SAMPLE, 3, "FLTSMP_sample_attribute", sample_attribute );
	ENTRY( SAMPLE, 4, "FLTSMP_set_sample_preference", set_sample_preference );

	if( RIB_request_interface( lib, "MSS pipeline filter", 9, FILTER ) )
	{
		AIL_set_error( "Not a filter provider" );
		return 0;
	}

	RIB_request_interface( lib, "Pipeline filter sample services", 5, SAMPLE );

	OUT_AIL;

	F->driver_state = F->open_driver( dig, dig->build_buffer, dig->build_size );

	IN_AIL;

	if( !F->driver_state )
	{
		AIL_mem_free_lock( F );
		AIL_set_error( "Error loading filter" );
		return 0;
	}

	F->driver = dig;
	F->provider = lib;

	F->next = FLT_first;
	FLT_first = F;

	return (S32)F;
}

// FUNCTION: MSS32 0x2112e560
void AILCALL AIL_API_close_filter( U32 filter )
{
	FLTPROVIDER* F = (FLTPROVIDER*)filter;
	FLTPROVIDER* cur;
	FLTPROVIDER* prev;

	if( F )
	{
		F->close_driver( F->driver_state );

		cur = FLT_first;
		if( cur == F )
		{
			FLT_first = F->next;
			AIL_mem_free_lock( F );
			return;
		}

		do
		{
			prev = cur;
			cur = cur->next;
		}
		while( cur != F );

		prev->next = F->next;

		AIL_mem_free_lock( F );
	}
}
