// cBelle: #if and #elif with conditions (plan_sprache.md A7) on every target, with the console functions all have
// (as values_test.c). Each line is a check; gcc -m32 -funsigned-char -fwrapv prints the same lines (if_test.out).
#include "console.c"

#define LEVEL 3
#define SUM 1 + 2
#define TWICE (LEVEL * 2)
#define FAST
#define NAME LEVEL
#define ZERO 0

void line(char *s) {
    println(s);
}

int main() {
#if 1
    line("1: read");
#endif
#if 0
    line("0: never");
#else
    line("0: else");
#endif

    // arithmetic and its order, as in C
#if 2 + 3 * 4 == 14 && (2 + 3) * 4 == 20
    line("order of * and +");
#endif
#if SUM * 3 == 7
    line("#define 1 + 2 read in place: SUM * 3 is 7");
#endif
#if TWICE == 6 && NAME == 3
    line("values inside values");
#endif
#if 0x1F == 31 && 017 == 15 && 10u == 10 && 'A' == 65 && '\n' == 10
    line("hex, octal, a suffix, characters");
#endif
#if -1 < 0 && ~0 == -1 && !0 == 1 && !5 == 0 && +4 == 4
    line("unary operators");
#endif
#if (1 << 4) == 16 && (256 >> 4) == 16 && (6 & 3) == 2 && (6 | 3) == 7 && (6 ^ 3) == 5
    line("bits");
#endif
#if 7 / 2 == 3 && 7 % 2 == 1 && -7 / 2 == -3 && 3 - 5 == -2
    line("division");
#endif
#if 1 <= 1 && 2 >= 1 && 1 != 2 && 3 > 2
    line("comparisons");
#endif
#if LEVEL > 2 ? 1 : 0
    line("?:");
#endif

    // defined, with and without parentheses; a name without #define is 0
#if defined(FAST) && defined LEVEL && !defined(SLOW)
    line("defined");
#endif
#if UNKNOWN_NAME == 0 && !UNKNOWN_NAME
    line("an unknown name is 0");
#endif

    // the right side of && and || is not computed when the left one decides: no division by 0
#if ZERO && 1 / ZERO
    line("never");
#else
    line("0 && 1 / 0");
#endif
#if 1 || 1 / ZERO
    line("1 || 1 / 0");
#endif
#if ZERO ? 1 / ZERO : 5
    line("0 ? 1 / 0 : 5");
#endif

    // #elif: the first group whose condition holds
#if LEVEL == 1
    line("level 1");
#elif LEVEL == 2
    line("level 2");
#elif LEVEL == 3
    line("level 3");
#elif LEVEL >= 3
    line("level 3 again: never");
#else
    line("other level");
#endif
#if LEVEL == 9
    line("never");
#elif LEVEL == 8
    line("never");
#else
    line("#else behind #elif");
#endif
#ifdef SLOW
    line("never");
#elif LEVEL
    line("#elif behind #ifdef");
#endif

    // inside a group that is left out nothing is computed, also not a division by 0
#if 0
#if 1 / ZERO
    line("never");
#elif 1
    line("never");
#endif
#elif 1
    line("nested groups");
#endif
#if 1
#if 0
    line("never");
#elif 1 // a comment behind the condition
    line("inner #elif");
#endif
#endif
    return 0;
}
