// <unistd.h> of cBelle: read, write, lseek, close, dup, unlink, getcwd (and open of <fcntl.h>) over the handles of
// the console of the target (unistd.c): on the PC and in WebAssembly; on the boards they give -1 (write to 1 and 2
// goes to the console). The names are those of the functions un_read ... of unistd.c. A header of cBelle is read once.
#include <stddef.h>
#include "console_core.c"
#include "errno.c"
#include "unistd.c"

#define NULL 0
#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

typedef int ssize_t;
typedef long off_t;

#define open un_open
#define read un_read
#define write un_write
#define lseek un_lseek
#define close un_close
#define dup un_dup
#define unlink un_unlink
#define getcwd un_getcwd
