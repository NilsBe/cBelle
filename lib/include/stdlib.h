// <stdlib.h> of cBelle: exit (console_core.c), abs, labs, div, ldiv (div_t, ldiv_t), atoi, atol, strtol, strtoul, rand,
// srand, qsort, bsearch, getenv (stdlib.c; NULL on the boards and on WebAssembly with no environment) and on the PC
// and in the browser malloc, calloc, realloc and free (malloc.c of the system; the boards have none). strtol and
// strtoul set errno (errno.c) to ERANGE for a number too big. On x86, x64, ARM64 and WebAssembly (the targets with
// float and double) strtod, strtof and atof (strtod.c; fp_strtod_bits and fp_strtof_bits give their bits). A header of
// cBelle is read once.
#include "console_core.c"
#include "errno.c"
#include "stdlib.c"
#include "strtod.c"
#if defined(_WIN32) || defined(__linux__) || defined(__APPLE__) || defined(__wasi__)
#include "malloc.c"
#endif

#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
#define RAND_MAX 32767
#define NULL 0
