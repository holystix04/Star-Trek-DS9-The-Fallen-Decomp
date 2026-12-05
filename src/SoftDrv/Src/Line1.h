/*=============================================================================
	Line1.h: expands Line.h twice, solid and dotted (LINE_Transparent).
=============================================================================*/
BYTE*	Screen;
INT		Y, DestX;
if( !(LineFlags & LINE_Transparent) )
{

	#define L_DRAWPIXEL(Dest)	DRAWPIXEL(Dest)
	#define ISDOTTED 0
	#define LABEL2(X) LABEL1(X)##Normal
	#include "Line.h"
	#undef  LABEL2
	#undef  ISDOTTED
	#undef  L_DRAWPIXEL
}
else
{

	int LineToggle=0;
	#define L_DRAWPIXEL(Dest)  if( (LineToggle^=1) != 0 ) DRAWPIXEL(Dest)
	#define ISDOTTED 1
	#define LABEL2(X) LABEL1(X)##Dotted
	#include "Line.h"
	#undef LABEL2
	#undef ISDOTTED
	#undef L_DRAWPIXEL
}




