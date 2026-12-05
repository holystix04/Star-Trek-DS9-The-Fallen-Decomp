/*=============================================================================
	rib.c: the Run-time Interface Broker.

	Providers (Miles itself, filters, 3D and ASI codecs in .ASI, .FLT and
	.M3D libraries) register named interfaces: lists of functions,
	attributes and preferences. Clients look entries up by interface and
	entry name and get back a token: a function's address, or the index of
	an attribute or preference.

	Providers and registered entries live in two pools of fixed-size
	records that grow by reallocation. Records are linked into a list of
	those in use and a free list; entries are also chained into a hash
	table keyed on the entry name. Since the pools move when they grow,
	every link is adjusted by the distance moved.
=============================================================================*/

#include "mssint.h"

#define PROVIDER_GROW	32
#define ENTRY_GROW		128
#define HASH_SIZE		512

// A provider: a loaded library, or Miles itself.
typedef struct PROVIDER_
{
	struct PROVIDER_*	next;
	struct PROVIDER_*	prev;
	S32				index;			// the handle, -1 when free
	HMODULE			module;
	U32				user_data[8];
	U32				system_data[8];
} PROVIDER;

typedef struct
{
	S32			count;
	PROVIDER*	used;
	PROVIDER*	free;
	PROVIDER*	array;
} PROVIDER_POOL;

// What a registered entry is looked up by.
typedef struct
{
	char	interface_name[128];
	char	entry_name[128];
	S32		type;
} RIB_KEY;

// A registered entry, as stored.
typedef struct
{
	HPROVIDER	provider;
	RIB_KEY		key;
	S32			subtype;
	U32			token;
} RIB_RECORD;

typedef struct ENTRY_
{
	struct ENTRY_*	next;
	struct ENTRY_*	prev;
	struct ENTRY_*	hash_next;
	struct ENTRY_*	hash_prev;
	U32				hash;
	S32				index;			// -1 when free
	RIB_RECORD		record;
} ENTRY;

typedef struct
{
	S32		count;
	ENTRY*	used;
	ENTRY*	free;
	ENTRY*	hash[HASH_SIZE];
	ENTRY*	array;
} ENTRY_POOL;

// The pools are plain globals, not file statics: VC6 lets values loaded from
// a static that never escapes survive stores through pointers, and the
// pool code is then built differently.
// GLOBAL: MSS32 0x21152040
PROVIDER_POOL providers;

// GLOBAL: MSS32 0x21152050
static char RIB_error_text[256];

// GLOBAL: MSS32 0x21152150
static char type_text[256];

// GLOBAL: MSS32 0x21152250
ENTRY_POOL entries;

// GLOBAL: MSS32 0x21152a60
S32 RIB_users;

// GLOBAL: MSS32 0x21152a64
HPROVIDER last_library;

HPROVIDER AILCALL RIB_alloc_provider_handle( U32 module );
void AILCALL RIB_free_provider_handle( HPROVIDER provider );
HPROVIDER AILCALL RIB_load_provider_library( const char* filename );
S32 AILCALL RIB_request_interface_entry( HPROVIDER provider, const char* name, S32 type, const char* entry, U32* token );

// Sets the text RIB_error returns.
static __inline void set_error( const char* text )
{
	strcpy( RIB_error_text, text );
}

/*-----------------------------------------------------------------------------
	The pools.
-----------------------------------------------------------------------------*/

// Takes a provider record off the free list, growing the pool if needed.
static __inline PROVIDER* provider_take( PROVIDER_POOL* pool )
{
	PROVIDER* P;
	PROVIDER* old_array;
	PROVIDER* new_array;
	S32 old_count;
	S32 new_count;
	S32 size;
	S32 delta;
	S32 i;

	if( !pool->free )
	{
		old_count = pool->count;
		new_count = old_count + PROVIDER_GROW;
		old_array = pool->array;
		size = new_count * sizeof(PROVIDER);

		new_array = (PROVIDER*)AIL_mem_alloc_lock( size );
		if( !new_array )
			return 0;

		delta = (U8*)new_array - (U8*)old_array;

		for( i = 0; i < old_count; i++ )
		{
			new_array[i] = old_array[i];

			if( new_array[i].next )
				new_array[i].next = (PROVIDER*)( (U8*)new_array[i].next + delta );
			if( new_array[i].prev )
				new_array[i].prev = (PROVIDER*)( (U8*)new_array[i].prev + delta );
		}

		for( i = old_count; i < new_count; i++ )
		{
			new_array[i].index = -1;
			new_array[i].prev = &new_array[i - 1];
			new_array[i].next = &new_array[i + 1];
		}

		new_array[old_count].prev = 0;
		new_array[new_count - 1].next = 0;

		pool->used = (PROVIDER*)( (U8*)pool->used + delta );
		pool->free = &new_array[old_count];
		pool->count = new_count;

		AIL_mem_free_lock( pool->array );
		pool->array = new_array;
	}

	P = pool->free;
	pool->free = P->next;

	P->next = pool->used;
	P->prev = 0;
	if( pool->used )
		pool->used->prev = P;
	pool->used = P;

	P->index = (U32)( (U8*)P - (U8*)pool->array ) / sizeof(PROVIDER);

	return P;
}

// FUNCTION: MSS32 0x2112b480
static PROVIDER* provider_alloc( PROVIDER_POOL* pool )
{
	return provider_take( pool );
}

static __inline void provider_free( PROVIDER_POOL* pool, PROVIDER* P )
{
	P->index = -1;

	if( P->next )
		P->next->prev = P->prev;
	if( P->prev )
		P->prev->next = P->next;
	if( pool->used == P )
		pool->used = P->next;

	P->next = pool->free;
	P->prev = 0;
	if( pool->free )
		pool->free->prev = P;
	pool->free = P;
}

static __inline void entry_free( ENTRY_POOL* pool, ENTRY* E )
{
	if( E->hash_next )
		E->hash_next->hash_prev = E->hash_prev;
	if( E->hash_prev )
		E->hash_prev->hash_next = E->hash_next;

	E->index = -1;

	if( E->next )
		E->next->prev = E->prev;
	if( E->prev )
		E->prev->next = E->next;
	if( pool->used == E )
		pool->used = E->next;
	if( pool->hash[E->hash] == E )
		pool->hash[E->hash] = E->hash_next;

	E->next = pool->free;
	E->prev = 0;
	if( pool->free )
		pool->free->prev = E;
	pool->free = E;
}

// Finds the entry a record names in the hash bucket of a name sum: an
// empty interface name matches any interface.
static __inline ENTRY* entry_find( RIB_RECORD* rec, U32 sum )
{
	ENTRY* E;

	E = entries.hash[sum & ( HASH_SIZE - 1 )];

	while( E )
	{
		if( rec->key.interface_name[0] == 0 )
		{
			if( rec->key.type == E->record.key.type && rec->provider == E->record.provider &&
				!strcmp( rec->key.entry_name, E->record.key.entry_name ) )
				break;
		}
		else
		{
			if( rec->key.type == E->record.key.type && rec->provider == E->record.provider &&
				!strcmp( rec->key.interface_name, E->record.key.interface_name ) &&
				!strcmp( rec->key.entry_name, E->record.key.entry_name ) )
				break;
		}

		if( !( E = E->hash_next ) )
			break;
	}

	return E;
}

/*-----------------------------------------------------------------------------
	Providers.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x2112b1e0
HPROVIDER AILCALL RIB_alloc_provider_handle( U32 module )
{
	PROVIDER* P;
	PROVIDER_POOL* pool;
	S32 i;

	if( !RIB_users++ )
	{
		entries.count = ENTRY_GROW;
		entries.array = (ENTRY*)AIL_mem_alloc_lock( entries.count * sizeof(ENTRY) );

		for( i = 0; i < entries.count; i++ )
		{
			entries.array[i].prev = &entries.array[i - 1];
			entries.array[i].next = &entries.array[i + 1];
			entries.array[i].index = -1;
		}

		entries.array[0].prev = 0;
		entries.array[entries.count - 1].next = 0;
		entries.free = entries.array;
		entries.used = 0;

		memset( entries.hash, 0, sizeof(entries.hash) );

		providers.count = PROVIDER_GROW;
		providers.array = (PROVIDER*)AIL_mem_alloc_lock( providers.count * sizeof(PROVIDER) );

		for( i = 0; i < providers.count; i++ )
		{
			providers.array[i].prev = &providers.array[i - 1];
			providers.array[i].next = &providers.array[i + 1];
			providers.array[i].index = -1;
		}

		providers.array[0].prev = 0;
		providers.array[providers.count - 1].next = 0;
		pool = &providers;
		pool->used = 0;
		pool->free = pool->array;

		// Handle 0 stands for no provider.
		provider_take( pool );
	}

	P = provider_alloc( &providers );
	P->module = (HMODULE)module;

	return P->index;
}

// FUNCTION: MSS32 0x2112b5c0
void AILCALL RIB_free_provider_handle( HPROVIDER provider )
{
	if( provider != (HPROVIDER)-1 )
	{
		if( providers.array[provider].index != -1 )
			provider_free( &providers, &providers.array[provider] );
	}

	if( RIB_users && !--RIB_users )
	{
		if( entries.array )
		{
			while( entries.used )
				entry_free( &entries, entries.used );

			entries.count = 0;
			AIL_mem_free_lock( entries.array );
			entries.array = 0;
		}

		if( providers.array )
		{
			while( providers.used )
				provider_free( &providers, providers.used );

			providers.count = 0;
			AIL_mem_free_lock( providers.array );
			providers.array = 0;
		}
	}
}

// FUNCTION: MSS32 0x2112b770
HPROVIDER AILCALL RIB_load_provider_library( const char* filename )
{
	HPROVIDER provider;
	UINT mode;
	HMODULE module;

	provider = RIB_alloc_provider_handle( 0 );
	last_library = provider;

	// No message boxes for libraries that fail to load.
	mode = SetErrorMode( SEM_NOOPENFILEERRORBOX );
	module = LoadLibraryA( filename );
	SetErrorMode( mode & 0xFFFF );

	if( !module )
	{
		RIB_free_provider_handle( provider );
		return 0;
	}

	providers.array[provider].module = module;

	return provider;
}

// Frees a provider's library and handle; provider 0 frees them all.
// FUNCTION: MSS32 0x2112b7e0
void AILCALL RIB_free_provider_library( HPROVIDER provider )
{
	U32 i;

	if( !provider )
	{
		for( i = 0; RIB_users && i < (U32)providers.count; i++ )
		{
			if( i && providers.array[i].index != -1 )
				RIB_free_provider_library( i );
		}
	}
	else
	{
		if( providers.array[provider].module )
			FreeLibrary( providers.array[provider].module );

		RIB_free_provider_handle( provider );
	}
}

// The provider of the library being loaded, for its startup code.
// FUNCTION: MSS32 0x2112b850
HPROVIDER AILCALL RIB_provider_library_handle( void )
{
	return last_library;
}

/*-----------------------------------------------------------------------------
	Interfaces.
-----------------------------------------------------------------------------*/

// FUNCTION: MSS32 0x2112b860
S32 AILCALL RIB_register_interface( HPROVIDER provider, const char* name, S32 count, const RIB_INTERFACE_ENTRY* list )
{
	RIB_RECORD record;
	ENTRY* E;
	ENTRY* old_array;
	ENTRY* new_array;
	char* p;
	U32 sum;
	U32 hash;
	S32 old_count;
	S32 new_count;
	S32 size;
	S32 delta;
	S32 i;
	S32 n;

	record.provider = provider;
	strcpy( record.key.interface_name, name );

	for( n = 0; n < count; n++ )
	{
		strcpy( record.key.entry_name, list[n].entry_name );
		record.key.type = list[n].type;
		record.subtype = list[n].subtype;
		record.token = list[n].token;

		// The hash: the sum of the entry name's bytes.
		p = record.key.entry_name;
		__asm
		{
			mov		ebx, p
			xor		eax, eax
			xor		edx, edx
			align	16
		next_char:
			mov		dl, [ebx]
			add		eax, edx
			inc		ebx
			test	edx, edx
			jne		next_char
			mov		sum, eax
		}
		hash = sum & ( HASH_SIZE - 1 );

		if( !entries.free )
		{
			old_count = entries.count;
			new_count = old_count + ENTRY_GROW;
			old_array = entries.array;
			size = new_count * sizeof(ENTRY);

			new_array = (ENTRY*)AIL_mem_alloc_lock( size );
			if( !new_array )
				continue;

			delta = (U8*)new_array - (U8*)old_array;

			for( i = 0; i < old_count; i++ )
			{
				new_array[i] = old_array[i];

				if( new_array[i].hash_next )
					new_array[i].hash_next = (ENTRY*)( (U8*)new_array[i].hash_next + delta );
				if( new_array[i].hash_prev )
					new_array[i].hash_prev = (ENTRY*)( (U8*)new_array[i].hash_prev + delta );
				if( new_array[i].next )
					new_array[i].next = (ENTRY*)( (U8*)new_array[i].next + delta );
				if( new_array[i].prev )
					new_array[i].prev = (ENTRY*)( (U8*)new_array[i].prev + delta );
			}

			// The hash heads are walked by their byte offset in the pool.
			for( i = (S32)&( (ENTRY_POOL*)0 )->hash; i < (S32)&( (ENTRY_POOL*)0 )->array; i += sizeof(ENTRY*) )
			{
				if( *(ENTRY**)( (U8*)&entries + i ) )
					*(ENTRY**)( (U8*)&entries + i ) = (ENTRY*)( (U8*)*(ENTRY**)( (U8*)&entries + i ) + delta );
			}

			for( i = old_count; i < new_count; i++ )
			{
				new_array[i].index = -1;
				new_array[i].prev = &new_array[i - 1];
				new_array[i].next = &new_array[i + 1];
			}

			new_array[old_count].prev = 0;
			new_array[new_count - 1].next = 0;

			entries.used = (ENTRY*)( (U8*)entries.used + delta );
			entries.free = &new_array[old_count];
			entries.count = new_count;

			AIL_mem_free_lock( entries.array );
			entries.array = new_array;
		}

		E = entries.free;
		entries.free = E->next;

		E->next = entries.used;
		E->prev = 0;
		if( entries.used )
			entries.used->prev = E;
		entries.used = E;

		E->hash = hash;
		E->hash_next = entries.hash[hash];
		E->hash_prev = 0;
		if( entries.hash[hash] )
			entries.hash[hash]->hash_prev = E;
		entries.hash[hash] = E;

		E->index = (U32)( (U8*)E - (U8*)entries.array ) / sizeof(ENTRY);

		E->record = record;
	}

	return 0;
}

// FUNCTION: MSS32 0x2112bb20
S32 AILCALL RIB_request_interface( HPROVIDER provider, const char* name, S32 count, RIB_INTERFACE_ENTRY* list )
{
	RIB_RECORD rec;
	ENTRY* E;
	char* p;
	U32 sum;
	S32 missing;
	S32 i;

	rec.provider = provider;
	strcpy( rec.key.interface_name, name );

	missing = 0;

	for( i = 0; i < count; i++ )
	{
		strcpy( rec.key.entry_name, list[i].entry_name );
		rec.key.type = list[i].type;

		// The hash: the sum of the entry name's bytes.
		p = rec.key.entry_name;
		__asm
		{
			mov		ebx, p
			xor		eax, eax
			xor		edx, edx
			align	16
		next_char:
			mov		dl, [ebx]
			add		eax, edx
			inc		ebx
			test	edx, edx
			jne		next_char
			mov		sum, eax
		}

		E = entry_find( &rec, sum );
		if( !E )
		{
			// Functions not found are null, attributes and preferences -1.
			if( list[i].type == RIB_FUNCTION )
				*(U32*)list[i].token = 0;
			else
				*(U32*)list[i].token = (U32)-1;

			missing++;
		}
		else
			*(U32*)list[i].token = E->record.token;
	}

	if( !missing )
		return 0;

	set_error( "One or more requested entries not found" );
	return 1;
}

// FUNCTION: MSS32 0x2112bd60
S32 AILCALL RIB_request_interface_entry( HPROVIDER provider, const char* name, S32 type, const char* entry, U32* token )
{
	RIB_RECORD rec;
	ENTRY* E;
	char* p;
	U32 sum;

	rec.provider = provider;
	rec.key.type = type;
	strcpy( rec.key.interface_name, name );
	strcpy( rec.key.entry_name, entry );

	// The hash: the sum of the entry name's bytes.
	p = rec.key.entry_name;
	__asm
	{
		mov		ebx, p
		xor		eax, eax
		xor		edx, edx
		align	16
	next_char:
		mov		dl, [ebx]
		add		eax, edx
		inc		ebx
		test	edx, edx
		jne		next_char
		mov		sum, eax
	}

	E = entry_find( &rec, sum );
	if( !E )
	{
		*token = 0;
		return 2;
	}

	*token = E->record.token;
	return 0;
}

// FUNCTION: MSS32 0x2112bf30
S32 AILCALL RIB_unregister_interface( HPROVIDER provider, const char* name, S32 count, const RIB_INTERFACE_ENTRY* list )
{
	RIB_RECORD rec;
	ENTRY* E;
	char* p;
	U32 sum;
	ENTRY* next;
	S32 missing;
	S32 i;

	missing = 0;

	if( list && name )
	{
		rec.provider = provider;
		strcpy( rec.key.interface_name, name );

		for( i = 0; i < count; i++ )
		{
			strcpy( rec.key.entry_name, list[i].entry_name );
			rec.key.type = list[i].type;

			// The hash: the sum of the entry name's bytes.
			p = rec.key.entry_name;
			__asm
			{
				mov		ebx, p
				xor		eax, eax
				xor		edx, edx
				align	16
			next_char:
				mov		dl, [ebx]
				add		eax, edx
				inc		ebx
				test	edx, edx
				jne		next_char
				mov		sum, eax
			}

			E = entry_find( &rec, sum );
			if( !E )
				missing++;
			else
				entry_free( &entries, E );
		}
	}
	else
	{
		// Everything the provider registered, or all of one interface.
		for( i = 0; i < HASH_SIZE; i++ )
		{
			for( E = entries.hash[i]; E; E = next )
			{
				next = E->hash_next;

				if( E->record.provider == provider && ( !name || !strcmp( name, E->record.key.interface_name ) ) )
					entry_free( &entries, E );
			}
		}
	}

	if( !missing )
		return 0;

	set_error( "One or more entries not found" );
	return 1;
}

// Walks the entries of one type in an interface. *next holds the place:
// the entry's index above the hash bucket.
// FUNCTION: MSS32 0x2112c2e0
S32 AILCALL RIB_enumerate_interface( HPROVIDER provider, const char* name, S32 type, HINTENUM* next, RIB_INTERFACE_ENTRY* dest )
{
	ENTRY* E;
	U32 place;
	S32 bucket;

	place = *next;

	if( !place )
	{
		E = entries.hash[0];
		bucket = 0;
	}
	else
	{
		// Carry on after the entry the last call returned.
		bucket = place & ( HASH_SIZE - 1 );
		E = entries.array[place >> 9].hash_next;

		while( !E && bucket < HASH_SIZE )
			E = entries.hash[++bucket];
	}

	for( ; bucket < HASH_SIZE; E = entries.hash[++bucket] )
	{
		for( ; E; E = E->hash_next )
		{
			if( ( !provider || E->record.provider == provider ) && E->record.key.type == type &&
				!strcmp( E->record.key.interface_name, name ) )
			{
				*next = ( E->index << 9 ) | bucket;
				dest->type = E->record.key.type;
				dest->entry_name = E->record.key.entry_name;
				dest->token = E->record.token;
				dest->subtype = E->record.subtype;
				return 1;
			}
		}
	}

	*next = 0;
	return 0;
}

// Walks the providers that registered an interface (any, for name 0).
// FUNCTION: MSS32 0x2112c410
S32 AILCALL RIB_enumerate_providers( const char* name, HPROENUM* next, HPROVIDER* dest )
{
	HPROENUM place;
	U32 provider;
	ENTRY* E;
	S32 found;
	S32 i;

	place = 0;
	if( !next )
		next = &place;

	provider = !*next ? 1 : *next + 1;

	for( ; provider < (U32)providers.count; provider++ )
	{
		found = 0;

		if( !name )
		{
			for( i = 0, E = entries.hash[0]; i < HASH_SIZE; E = entries.hash[++i] )
			{
				if( found )
					break;

				for( ; E; E = E->hash_next )
				{
					if( E->record.provider == provider )
					{
						found = 1;
						break;
					}
				}
			}
		}
		else
		{
			for( i = 0, E = entries.hash[0]; i < HASH_SIZE; E = entries.hash[++i] )
			{
				if( found )
					break;

				for( ; E; E = E->hash_next )
				{
					if( E->record.provider == provider && !strcmp( E->record.key.interface_name, name ) )
					{
						found = 1;
						break;
					}
				}
			}
		}

		if( found )
		{
			*next = provider;
			*dest = provider;
			return 1;
		}
	}

	*next = 0;
	*dest = 0;
	return 0;
}

// An attribute's value as text.
// FUNCTION: MSS32 0x2112c550
char* AILCALL RIB_type_string( U32 data, S32 subtype )
{
	F32 f;

	switch( subtype )
	{
		case 3:
			AIL_sprintf( type_text, "0x%X", data );
			break;

		case 4:
			*(U32*)&f = data;
			AIL_sprintf( type_text, "%f", f );
			break;

		case 5:
			*(U32*)&f = data;
			AIL_sprintf( type_text, "%3.1f%%", f );
			break;

		case 6:
			AIL_sprintf( type_text, data ? "True" : "False" );
			break;

		case 7:
			AIL_sprintf( type_text, "%s", data );
			break;

		default:
			AIL_sprintf( type_text, "%d", data );
			break;
	}

	return type_text;
}

// The provider of an interface whose file-type list holds a file name's
// extension.
// FUNCTION: MSS32 0x2112c640
HPROVIDER AILCALL RIB_find_file_provider( const char* interface_name, const char* attribute_name, const char* file_suffix )
{
	ENTRY* E;
	PROVIDER_QUERY_ATTRIBUTE query;
	U32 token;
	const char* types;
	const char* ext;
	S32 i;
	S32 len;
	S32 n;

	for( i = 0, E = entries.hash[0]; i < HASH_SIZE; E = entries.hash[++i] )
	{
		while( E )
		{
			if( E->record.key.type == RIB_FUNCTION &&
				!strcmp( E->record.key.interface_name, interface_name ) &&
				!strcmp( E->record.key.entry_name, "PROVIDER_query_attribute" ) )
			{
				query = (PROVIDER_QUERY_ATTRIBUTE)E->record.token;

				// A provider without the attribute is skipped.
				if( RIB_request_interface_entry( E->record.provider, E->record.key.interface_name, RIB_ATTRIBUTE, attribute_name, &token ) )
				{
					E = E->hash_next;
					continue;
				}

				// Pairs of strings: a description, then "*.ext;*.ext".
				types = (const char*)query( token );

				for( n = strlen( file_suffix ) - 1; n > 0 && file_suffix[n] != '.'; n-- )
					;

				ext = file_suffix + n;
				len = strlen( ext );

				while( 1 )
				{
					types += strlen( types ) + 1;

					n = strlen( types );
					if( !n )
						break;

					if( n >= len && !_strcmpi( types + n - len, ext ) )
						return E->record.provider;

					types += n + 1;

					if( !*types )
						break;
				}
			}

			E = E->hash_next;
		}
	}

	return 0;
}

// The provider of an interface with an attribute of a given value.
// FUNCTION: MSS32 0x2112c7f0
HPROVIDER AILCALL RIB_find_provider( const char* interface_name, const char* attribute_name, const char* attribute_value )
{
	ENTRY* E;
	PROVIDER_QUERY_ATTRIBUTE query;
	const char* value;
	U32 token;
	S32 i;

	for( i = 0, E = entries.hash[0]; i < HASH_SIZE; E = entries.hash[++i] )
	{
		for( ; E; E = E->hash_next )
		{
			if( E->record.key.type == RIB_FUNCTION &&
				!strcmp( E->record.key.interface_name, interface_name ) &&
				!strcmp( E->record.key.entry_name, "PROVIDER_query_attribute" ) )
			{
				query = (PROVIDER_QUERY_ATTRIBUTE)E->record.token;

				if( !RIB_request_interface_entry( E->record.provider, E->record.key.interface_name, RIB_ATTRIBUTE, attribute_name, &token ) )
				{
					value = (const char*)query( token );
					if( !_strcmpi( value, attribute_value ) )
						return E->record.provider;
				}
			}
		}
	}

	return 0;
}

// Loads every library in a directory that matches a file spec.
// FUNCTION: MSS32 0x2112ca40
static S32 load_providers( const char* dir, const char* filespec )
{
	char path[264];
	WIN32_FIND_DATAA found;
	HANDLE find;
	S32 n;

	n = 0;

	strcpy( path, dir );
	strcat( path, filespec );

	find = FindFirstFileA( path, &found );
	if( find && find != INVALID_HANDLE_VALUE )
	{
		do
		{
			strcpy( path, dir );
			strcat( path, found.cFileName );

			if( RIB_load_provider_library( path ) )
				n++;
		}
		while( FindNextFileA( find, &found ) );

		FindClose( find );
	}

	return n;
}

// Loads the providers in Miles' directory and in the redistribution
// directory, if one is set.
// FUNCTION: MSS32 0x2112c900
S32 AILCALL RIB_load_application_providers( const char* filespec )
{
	char path[512];
	S32 n;

	strcpy( path, MSS_Directory );
	strcat( path, "\\" );

	n = load_providers( path, filespec );

	if( AIL_redist_directory[0] )
	{
		if( AIL_redist_directory[0] == '\\' || AIL_redist_directory[1] == ':' )
		{
			n += load_providers( AIL_redist_directory, filespec );
		}
		else
		{
			strcpy( path, MSS_Directory );
			strcat( path, "\\" );
			strcat( path, AIL_redist_directory );
			n += load_providers( path, filespec );
		}
	}

	return n;
}

// FUNCTION: MSS32 0x2112cb60
void AILCALL RIB_set_provider_user_data( HPROVIDER provider, S32 index, U32 value )
{
	if( provider )
		providers.array[provider].user_data[index] = value;
}

// FUNCTION: MSS32 0x2112cb90
U32 AILCALL RIB_provider_user_data( HPROVIDER provider, S32 index )
{
	if( !provider )
		return 0;

	return providers.array[provider].user_data[index];
}

// FUNCTION: MSS32 0x2112cbc0
void AILCALL RIB_set_provider_system_data( HPROVIDER provider, S32 index, U32 value )
{
	if( provider )
		providers.array[provider].system_data[index] = value;
}

// FUNCTION: MSS32 0x2112cbf0
U32 AILCALL RIB_provider_system_data( HPROVIDER provider, S32 index )
{
	if( !provider )
		return 0;

	return providers.array[provider].system_data[index];
}

// FUNCTION: MSS32 0x2112cc20
char* AILCALL RIB_error( void )
{
	return RIB_error_text;
}
