// malloc, calloc, realloc and free on Linux: those of the libc (the start of a program of cBelle keeps malloc below
// 2 GB with mallopt, where a pointer of 32 bits reaches it). A program takes them with #include "malloc.c" and
// -I cBelle\lib\linux -I cBelle\lib; the same line gives them on macOS (lib\macos\malloc.c, a heap of the program) and
// on Windows (lib\windows\malloc.c).
char *malloc(unsigned n);
char *calloc(unsigned count, unsigned size);
char *realloc(char *p, unsigned n);
void free(char *p);
