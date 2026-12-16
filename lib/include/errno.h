// <errno.h> of cBelle: errno (errno.c) and the numbers of the errors, those of Linux (Windows has the same for these).
// The library of cBelle sets ENOENT when a file cannot be opened, EBADF for a handle that is not open, ERANGE for a
// number strtol cannot give and EINVAL for a wrong argument. A header of cBelle is read once.
#include "errno.c"

#define EPERM 1
#define ENOENT 2
#define EINTR 4
#define EIO 5
#define EBADF 9
#define EAGAIN 11
#define ENOMEM 12
#define EACCES 13
#define EEXIST 17
#define ENOTDIR 20
#define EISDIR 21
#define EINVAL 22
#define EMFILE 24
#define ENOSPC 28
#define ESPIPE 29
#define EDOM 33
#define ERANGE 34
