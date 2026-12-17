// <time.h> of cBelle: time_t (an int: the seconds since 1970 in UTC, up to 2038), struct tm, time, gmtime, localtime
// (the same as gmtime: cBelle knows no time zone), mktime, clock, strftime, asctime, ctime and, on the targets with
// double, difftime (time.c). time gives -1 on the boards (they have
// no clock of the day). A header of cBelle is read once.
#include <stddef.h>
#include "console_core.c"
#include "time.c"

#define NULL 0
#define CLOCKS_PER_SEC 1000
