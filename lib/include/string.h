// <string.h> of cBelle: strlen, strcpy, strncpy, strcat, strncat, strcmp, strncmp, strchr, strrchr, strstr, strspn,
// strcspn, strpbrk, strtok, memcpy, memmove, memset, memcmp, memchr, strerror and from POSIX and Windows strcasecmp, strncasecmp, stricmp, strnicmp,
// strlwr, strupr (string.c): the mem functions take void *, as in C; a length is an int. On the PC and in the browser
// also strdup and strndup (strdup.c, with malloc.c of the system). A header of cBelle is read once.
#include "string.c"
#if defined(_WIN32) || defined(__linux__) || defined(__APPLE__) || defined(__wasi__)
#include "malloc.c"
#include "strdup.c"
#endif

#define NULL 0
#define _stricmp stricmp
#define _strnicmp strnicmp
#define _strlwr strlwr
#define _strupr strupr
#define _strdup strdup
