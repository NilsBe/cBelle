// K&R 4.11.1/4.11.3: conditional inclusion: #if, #elif, #ifdef, #ifndef, defined() and a guarded "header"
#include <stdio.h>

#ifndef HDR_H
#define HDR_H
int helper(int x) { return x + 1; }
#endif

#ifndef HDR_H
int helper(int x) { return x + 2; }
#endif

#define SYSTEM 2
#if SYSTEM == 1
#define NAME "one"
#elif SYSTEM == 2
#define NAME "two"
#else
#define NAME "other"
#endif

#if !defined(DEBUG)
#define DEBUG 0
#endif

#ifdef VERBOSE
#define TALK "verbose"
#else
#define TALK "quiet"
#endif

#if defined(HDR_H) && SYSTEM > 1 && (DEBUG || 1)
#define BOTH 1
#else
#define BOTH 0
#endif

#if 0
this is not C and must be skipped
#endif

int main() {
    printf("helper %d\n", helper(5));
    printf("system %s, debug %d, %s, both %d\n", NAME, DEBUG, TALK, BOTH);
#if DEBUG
    printf("debug on\n");
#else
    printf("debug off\n");
#endif
    return 0;
}
