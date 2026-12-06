// malloc, calloc, realloc and free on Windows: those of msvcrt.dll (a program of cBelle gets its addresses below
// 2 GB, also on x64 and ARM64, where a pointer of 32 bits reaches them). A program takes them with #include "malloc.c"
// and -I cBelle\lib\windows -I cBelle\lib; the same line gives them on Linux (lib\linux\malloc.c) and on macOS
// (lib\macos\malloc.c, a heap of the program). The functions declared behind it come from kernel32.dll again.
#pragma import msvcrt.dll cdecl
char *malloc(unsigned n);
char *calloc(unsigned count, unsigned size);
char *realloc(char *p, unsigned n);
void free(char *p);
#pragma import kernel32.dll
