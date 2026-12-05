/* namehash: the OLE Automation hash of each name on the command line
   (LHashValOfNameSys, SYS_WIN32, US English), one per line as
   "name<TAB>hash", the hash in hex. VB uses it for its symbol tables. */

#include <windows.h>
#include <oleauto.h>
#include <stdio.h>

int main(int argc, char **argv)
{
	int i;
	for (i = 1; i < argc; i++) {
		WCHAR w[256];
		MultiByteToWideChar(CP_ACP, 0, argv[i], -1, w, 256);
		printf("%s\t%08lx\n", argv[i], LHashValOfNameSys(SYS_WIN32, 0x409, w));
	}
	return 0;
}
