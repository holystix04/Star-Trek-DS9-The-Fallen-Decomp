/*=============================================================================
	AStatLog.cpp: game statistics logging.
=============================================================================*/

#include "EnginePrivate.h"

IMPLEMENT_CLASS(AMutator);

/*-----------------------------------------------------------------------------
	AStatLog.
-----------------------------------------------------------------------------*/

// Runs the local batcher on the local log.
// FUNCTION: ENGINE 0x10308E30
void AStatLog::execExecuteLocalLogBatcher( FFrame& Stack, RESULT_DECL )
{
	guard(AStatLog::execExecuteLocalLogBatcher);
	P_FINISH;
	appCreateProc( *LocalBatcherURL, *Level->Game->LocalLogFileName );
	unguardexec;
}

// The same, without asking.
// FUNCTION: ENGINE 0x10308F60
void AStatLog::execExecuteSilentLogBatcher( FFrame& Stack, RESULT_DECL )
{
	guard(AStatLog::execExecuteSilentLogBatcher);
	P_FINISH;
	FString Parms = FString::Printf( TEXT("-b false %s"), *Level->Game->LocalLogFileName );
	appCreateProc( *LocalBatcherURL, *Parms );
	unguardexec;
}

// Runs the batcher on the log directory, both as the defaults have them.
// FUNCTION: ENGINE 0x10309140
void AStatLog::execBatchLocal( FFrame& Stack, RESULT_DECL )
{
	guard(AStatLog::execBatchLocal);
	P_FINISH;
	appCreateProc( *((AStatLog*)GetClass()->GetDefaultObject())->LocalBatcherURL, *((AStatLog*)GetClass()->GetDefaultObject())->LocalLogDir );
	unguardexec;
}

// FUNCTION: ENGINE 0x103092D0
void AStatLog::execBrowseRelativeLocalURL( FFrame& Stack, RESULT_DECL )
{
	guard(AStatLog::execBrowseRelativeLocalURL);
	P_GET_STR(URL);
	P_FINISH;
	appLaunchURL( *(GFileManager->GetDefaultDirectory() * URL) );
	unguardexec;
}

// FUNCTION: ENGINE 0x103094E0
void AStatLog::execExecuteWorldLogBatcher( FFrame& Stack, RESULT_DECL )
{
	guard(AStatLog::execExecuteWorldLogBatcher);
	P_FINISH;
	appCreateProc( *WorldBatcherURL, *WorldBatcherParams );
	unguardexec;
}

// Logs the game's class, from here so a script can't lie about it.
// FUNCTION: ENGINE 0x10309600
void AStatLog::execInitialCheck( FFrame& Stack, RESULT_DECL )
{
	guard(AStatLog::execInitialCheck);
	P_GET_OBJECT(AGameInfo,Game);
	P_FINISH;
	eventLogGameSpecial( TEXT("GameClass"), Game->GetClass()->GetFullName() );
	unguardexec;
}

// FUNCTION: ENGINE 0x103098B0
void AStatLog::execLogMutator( FFrame& Stack, RESULT_DECL )
{
	guard(AStatLog::execInitialCheck);
	P_GET_OBJECT(AMutator,Mutator);
	P_FINISH;
	eventLogGameSpecial( TEXT("GameMutator"), Mutator->GetClass()->GetFullName() );
	unguardexec;
}

// FUNCTION: ENGINE 0x10309B60
void AStatLog::execGetGMTRef( FFrame& Stack, RESULT_DECL )
{
	guard(AStatLog::execGetGMTRef);
	P_FINISH;
	*(FString*)Result = appGetGMTRef();
	unguardexec;
}

// FUNCTION: ENGINE 0x10309D40
void AStatLog::execGetMapFileName( FFrame& Stack, RESULT_DECL )
{
	guard(AStatLog::execGetMapFileName);
	P_FINISH;
	*(FString*)Result = XLevel->URL.Map;
	unguardexec;
}

/*-----------------------------------------------------------------------------
	AStatLogFile.
-----------------------------------------------------------------------------*/

// FUNCTION: ENGINE 0x10309E80
void AStatLogFile::execOpenLog( FFrame& Stack, RESULT_DECL )
{
	guard(AStatLogFile::execOpenLog);
	P_FINISH;
	GFileManager->MakeDirectory( TEXT("..\\Logs") );
	LogAr = (INT)GFileManager->CreateFileWriter( *StatLogFile, FILEWRITE_EvenIfReadOnly );
	if( bWorld )
	{
		Context = (INT)new FMD5Context;
		appMD5Init( (FMD5Context*)Context );
	}
	unguardexec;
}

// Closes the log and gives it its final name.
// FUNCTION: ENGINE 0x1030A020
void AStatLogFile::execCloseLog( FFrame& Stack, RESULT_DECL )
{
	guard(AStatLogFile::execCloseLog);
	P_FINISH;
	if( Context )
		delete (FMD5Context*)Context;
	Context = 0;
	if( LogAr )
		delete (FArchive*)LogAr;
	LogAr = 0;
	GFileManager->Move( *StatLogFinal, *StatLogFile );
	unguardexec;
}

// Counts a line into the checksum.
// FUNCTION: ENGINE 0x1030A1C0
void AStatLogFile::execWatermark( FFrame& Stack, RESULT_DECL )
{
	guard(AStatLogFile::execWatermark);
	P_GET_STR(EventString);
	P_FINISH;
	EventString += TEXT("\r\n");
	appMD5Update( (FMD5Context*)Context, (BYTE*)*EventString, EventString.Len()*sizeof(TCHAR) );
	unguardexec;
}

// The log's checksum, seeded with a secret, as hexadecimal.
// FUNCTION: ENGINE 0x1030A3D0
void AStatLogFile::execGetChecksum( FFrame& Stack, RESULT_DECL )
{
	guard(AStatLogFile::execGetChecksum);
	P_GET_STR_REF(Checksum);
	P_FINISH;
	BYTE Secret[16];
	Secret[ 0] = 'M';
	Secret[ 5] = 'p';
	Secret[ 2] = 'y';
	Secret[ 3] = 'f';
	Secret[ 1] = '4';
	Secret[11] = 'd';
	Secret[ 7] = '9';
	Secret[ 4] = 'G';
	Secret[12] = 'D';
	Secret[ 6] = '6';
	Secret[ 9] = 'e';
	Secret[10] = 'J';
	Secret[14] = '1';
	Secret[15] = 'q';
	Secret[ 8] = 'k';
	Secret[13] = 'V';
	BYTE Digest[16];
	appMD5Update( (FMD5Context*)Context, Secret, 16 );
	appMD5Final( Digest, (FMD5Context*)Context );
	for( INT i=0; i<16; i++ )
		*Checksum += FString::Printf( TEXT("%02x"), Digest[i] );
	unguardexec;
}

// FUNCTION: ENGINE 0x1030A6A0
void AStatLogFile::execFileFlush( FFrame& Stack, RESULT_DECL )
{
	guard(AStatLogFile::execFileFlush);
	P_FINISH;
	if( LogAr )
		((FArchive*)LogAr)->Flush();
	unguardexec;
}

// Writes a line. World logs are scrambled.
// FUNCTION: ENGINE 0x1030A780
void AStatLogFile::execFileLog( FFrame& Stack, RESULT_DECL )
{
	guard(AStatLogFile::execFileLog);
	P_GET_STR(EventString);
	P_FINISH;
	FString Line = EventString + TEXT("\r\n");
	if( bWorld )
	{
		FString Encoded;
		for( INT i=0; i<Line.Len(); i++ )
		{
			TCHAR Ch = 0;
			BYTE* Src = (BYTE*)&(*Line)[i];
			BYTE* Dst = (BYTE*)&Ch;
			for( INT j=0; j<sizeof(TCHAR); j++ )
				Dst[j] = Src[j] ^ 0xa7;
			Encoded += FString::Printf( TEXT("%c"), Ch );
		}
		((FArchive*)LogAr)->Serialize( (void*)*Encoded, Encoded.Len()*sizeof(TCHAR) );
	}
	else
	{
		if( LogAr )
			((FArchive*)LogAr)->Serialize( (void*)*Line, Line.Len()*sizeof(TCHAR) );
	}
	unguardexec;
}

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
