// <stdlib.h> of cBelle: exit (console.c), abs, atoi, rand, srand (stdlib.c) and on the PC and in the browser malloc,
// calloc, realloc and free (malloc.c of the system; the boards have none). A header of cBelle is read once.
#include "console.c"
#include "stdlib.c"
#if defined(_WIN32) || defined(__linux__) || defined(__APPLE__) || defined(__wasi__)
#include "malloc.c"
#endif

#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
#define RAND_MAX 32767
#define NULL 0
