// <sys/timeb.h> of cBelle: struct timeb (_timeb on Windows) and ftime (_ftime): the time now in seconds and
// milliseconds since 1970 in UTC (time.c). A header of cBelle is read once.
#include <time.h>

#define _timeb timeb
#define _ftime ftime
