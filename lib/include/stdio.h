// <stdio.h> of cBelle: printf and its kin (printf.c), scanf, sscanf, fscanf (scanf.c), getchar, putchar, puts and FILE
// with fopen, fclose, fgetc, fgets, fread, fputc, fputs, fwrite, fprintf, fseek, ftell, fgetpos, fsetpos, remove, rename,
// fdopen, fileno ... (stdio.c) over the console of the target (console_core.c of the folder of -I for it, with the
// names con_print ...: a program may have a print of its own, as in C): stdin, stdout and stderr everywhere, files on
// the PC (Windows, Linux, macOS, WebAssembly), on the boards fopen gives NULL. A header of cBelle is read once, as with
// its guards in C.
#include <stddef.h>
#include "console_core.c"
#include "errno.c"
#include "printf.c"
#include "stdio.c"

#define EOF (-1)
#define NULL 0

#define stdin (&sd_files[0])
#define stdout (&sd_files[1])
#define stderr (&sd_files[2])

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#define FOPEN_MAX SD_FILES
#define FILENAME_MAX 260
#define BUFSIZ SD_BUF
#define _IOFBF 0
#define _IOLBF 1
#define _IONBF 2

// scanf and its kin (behind the names above: stdin)
#include "scanf.c"

// the names of Windows
#define _snprintf snprintf
#define _vsnprintf vsnprintf
#define _fileno fileno
#define _fdopen fdopen
