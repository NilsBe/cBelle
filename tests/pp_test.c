// pp_test.c: the preprocessor and lexer as in C (the small points of the tcc trial run, plan_tcc.md): a
// comment behind #endif and #else, #include inside { } and the same file twice (X macros), #pragma once, a form
// feed as a blank, \ at the end of an #if line, octal numbers, an unknown #pragma (left out with a warning, as gcc
// -Wall), #warning. Output pp_test.out, the same as gcc.
#include <stdio.h>
#include "pp_once.h"
#include "pp_once.h"

#pragma weak_unknown_thing 1
#warning a warning of the program

#define FAST 1
#ifdef FAST /* a comment */
int fast = 1;
#else /* another one */
int fast = 0;
#endif /* FAST */
#ifndef SLOW /* a comment that goes on
                below */
int slow = 0;
#endif

#if defined(FAST) && \
    !defined(SLOW) && \
    FAST == 1
int joined = 1;
#else
int joined = 0;
#endif

enum color {
#define COLOR(name, text, rgb) name,
#include "pp_colors.def"
#undef COLOR
    COLORS
};

const char *color_names[] = {
#define COLOR(name, text, rgb) text,
#include "pp_colors.def"
#undef COLOR
};

unsigned color_rgb[] = {
#define COLOR(name, text, rgb) rgb,
#include "pp_colors.def"
#undef COLOR
};

int main() {
    int mode = 0666, all = 0777, zero = 00, one = 01;
    unsigned big = 037777777777;
    printf("once %d fast %d slow %d joined %d\n", ONCE_VALUE, fast, slow, joined);
    for (int i = 0; i < COLORS; i++) printf("%d %s %06X\n", i, color_names[i], color_rgb[i]);
    printf("octal %d %d %d %d %u %d\n", mode, all, zero, one, big, 017 + 010);
#if 0777 == 511 /* octal in #if */
    printf("octal in #if\n");
#endif
    return 0;
}
