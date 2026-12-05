/*=============================================================================
	UnSyntax.cpp: script source as coloured rich text, for the editor's
	script window.
=============================================================================*/

#include "EditorPrivate.h"

/*-----------------------------------------------------------------------------
	Rich text.
-----------------------------------------------------------------------------*/

// The document header: fonts, the colour table and tab stops.
#define RTF_FILE_PREPEND	TEXT("{\\rtf1\\ansi\\deff0\\deftab720{\\fonttbl{\\f0\\fswiss MS Sans Serif;}{\\f1\\froman\\fcharset2 Symbol;}{\\f2\\fmodern Courier New;}{\\f3\\fmodern Courier New;}}\r\n") \
							TEXT("{\\colortbl") \
							TEXT("\\red0\\green0\\blue0;") \
							TEXT("\\red0\\green255\\blue0;") \
							TEXT("\\red0\\green255\\blue255;") \
							TEXT("\\red255\\green255\\blue0;") \
							TEXT("\\red255\\green0\\blue0;") \
							TEXT("\\red0\\green0\\blue255;") \
							TEXT("\\red255\\green0\\blue255;") \
							TEXT("\\red255\\green255\\blue255;") \
							TEXT("\\red128\\green128\\blue128;") \
							TEXT("}\r\n") \
							TEXT("\\deflang1033\\pard\\tx0\\tx420\\tx840\\tx1260\\tx1680\\tx2100\\tx2520\\tx2940\\tx3360\\tx3780\\tx4200\\tx4620\\tx5040\\tx5460\\tx5880\\tx6300\\plain\\f2\\fs17\\cf1 ")

#define RTF_FILE_APPEND		TEXT("\\plain\\f3\\fs17\\cf1 \\par }")
#define RTF_LINE_APPEND		TEXT("\r\n\\par ")

// Switching colour; the numbers index the colour table above.
#define RTF_GREEN			TEXT("\\plain\\f3\\fs17\\cf1 ")
#define RTF_CYAN			TEXT("\\plain\\f3\\fs17\\cf2 ")
#define RTF_YELLOW			TEXT("\\plain\\f3\\fs17\\cf3 ")
#define RTF_RED				TEXT("\\plain\\f3\\fs17\\cf4 ")
#define RTF_BLUE			TEXT("\\plain\\f3\\fs17\\cf5 ")
#define RTF_MAGENTA			TEXT("\\plain\\f3\\fs17\\cf6 ")
#define RTF_WHITE			TEXT("\\plain\\f3\\fs17\\cf7 ")
#define RTF_GREY			TEXT("\\plain\\f3\\fs17\\cf8 ")

// Keywords are the names flagged for highlighting, kept in buckets by
// their first two letters.
// DISCARDED: EDITOR
static inline BYTE CalcHash( const TCHAR* c )
{
	return (appToUpper(c[0]) + appToUpper(c[1]) * 13) & 255;
}
struct FKeyHash
{
	FKeyHash* Next;
	TCHAR* Key;
	FKeyHash( FKeyHash* InNext, TCHAR* InKey )
	:	Next(InNext)
	,	Key(InKey)
	{}
};

/*-----------------------------------------------------------------------------
	The RTF topic: a class's script, highlighted.
-----------------------------------------------------------------------------*/

AUTOREGISTER_TOPIC(TEXT("RTF"),RtfTopicHandler);

// FUNCTION: EDITOR 0x102C6C20
void RtfTopicHandler::Get( ULevel* Level, const TCHAR* Item, FOutputDevice& Ar )
{
	guard(RtfTopicHandler::Get);

	// Build the keyword table the first time.
	static INT Inited=0;
	static FKeyHash* Hash[256];
	if( !Inited )
	{
		Inited = 1;
		appMemzero( Hash, sizeof(Hash) );
		for( INT i=0; i<FName::GetMaxNames(); i++ )
		{
			FNameEntry *Entry = FName::GetEntry(i);
			if( Entry && Entry->Flags & RF_HighlightedName )
				Hash[CalcHash(Entry->Name)] = new(TEXT("FKeyHash"))FKeyHash( Hash[CalcHash(Entry->Name)], Entry->Name );
		}
	}

	// The class's source.
	UClass* Class = FindObject<UClass>( ANY_PACKAGE, Item );
	UTextBuffer* Text = Class ? Class->ScriptText : NULL;
	if( Text && Text->Text.Len() )
	{
		Ar.Log(RTF_FILE_PREPEND);

		// One line at a time.
		INT iLine=1;
		const TCHAR* Stream = *Text->Text;
		TCHAR Line[2048];
		INT CommentCount=0;
		while( *Stream != 0 )
		{
			INT LineComment = 0;
			INT IsLiteral   = 0;
			INT IsQuote     = 0;
			INT FirstWord   = 1;
			TCHAR *End = Line, *Word = NULL;

			// Preprocessor lines are grey; a line inside a comment starts green.
			if( *Stream != '#' )
			{
				End = Line + appSprintf( Line, TEXT("%s"), CommentCount ? RTF_GREEN : RTF_WHITE );
			}
			else
			{
				IsLiteral = 1;
				End = Line + appSprintf( Line, TEXT("%s"), CommentCount ? RTF_GREEN : RTF_GREY );
			}
			for( ; ; )
			{
				// Words in code: labels yellow, keywords cyan.
				if( CommentCount==0 && !IsQuote && !IsLiteral )
				{
					if( Word==NULL )
					{
						if( appIsAlpha(*Stream) || *Stream=='_' )
							Word = End;
					}
					else
					{
						if( !appIsAlnum(*Stream) && *Stream!='_')
						{
							*End = 0;
							if( FirstWord && *Stream==':' && appStricmp(Word,TEXT("default"))!=0 )
							{
								TCHAR Temp[256];
								appStrcpy( Temp, Word );
								End = Word + appSprintf(Word,TEXT("%s%s%s"), RTF_YELLOW, Temp, RTF_WHITE );
							}
							else for( FKeyHash *Item=Hash[CalcHash(Word)]; Item; Item=Item->Next )
							{
								if( appStricmp(Word,Item->Key)==0 )
								{
									TCHAR Temp[256];
									appStrcpy( Temp, Word );
									End = Word + appSprintf(Word,TEXT("%s%s%s"), RTF_CYAN, Temp, RTF_WHITE );
									break;
								}
							}
							Word      = NULL;
							FirstWord = 0;
						}
					}
				}

				if( *Stream==0 || *Stream==13 )
					break;

				// Strings green, rich text's own characters escaped,
				// comments green.
				if( *Stream==34 && CommentCount==0 && !IsLiteral )
				{
					if( IsQuote )	End += appSprintf(End,TEXT("\"") RTF_WHITE);
					else			End += appSprintf(End,RTF_GREEN TEXT("\""));
					IsQuote = !IsQuote;
					Stream++;
				}
				else if( *Stream=='\\' || *Stream=='{' || *Stream=='}' )
				{
					*End++ = '\\';
					*End++ = *Stream++;
				}
				else if( *Stream=='/' && Stream[1]=='/' && CommentCount==0 && !IsQuote )
				{
					End += appSprintf(End,RTF_GREEN);
					*End++ = *Stream++;
					*End++ = *Stream++;
					CommentCount++;
					LineComment=1;
				}
				else if( *Stream=='/' && Stream[1]=='*' )
				{
					End += appSprintf(End,RTF_GREEN);
					*End++ = *Stream++;
					*End++ = *Stream++;
					CommentCount++;
				}
				else if( *Stream=='*' && Stream[1]=='/' )
				{
					*End++ = *Stream++;
					*End++ = *Stream++;
					End += appSprintf(End,RTF_WHITE);
					CommentCount = Max(CommentCount-1,0);
				}
				else
				{
					*End++ = *Stream++;
				}
			}
			if( *Stream==13 ) Stream++;
			if( *Stream==10 ) Stream++;

			// A // comment ends with its line.
			*End++ = 0;
			CommentCount -= LineComment;

			Ar.Logf(TEXT("%s%s"), Line, RTF_LINE_APPEND );
			iLine++;
		}
		Ar.Log(RTF_FILE_APPEND);
	}
	unguard;
}

// FUNCTION: EDITOR 0x102C72E0
void RtfTopicHandler::Set( ULevel* Level, const TCHAR* Item, const TCHAR* Data )
{
	guard(RtfTopicHandler::Set);
	unguard;
}
