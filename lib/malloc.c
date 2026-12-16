// malloc.c for a program translated with -I lib alone (a program for Windows, as with <windows.h>): the folder lib
// holds the console of Windows (console.c), so this is the malloc of Windows (lib\windows\malloc.c, msvcrt.dll). The
// other systems have theirs in their own folder in front of lib (-I lib\linux -I lib ...), the boards have none.
#ifdef _WIN32
#include "windows/malloc.c"
#else
#error malloc.c: the folder of the target in front of lib (-I lib\linux -I lib ...); the boards have no malloc
#endif
