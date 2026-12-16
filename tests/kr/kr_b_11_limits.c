// K&R B11/B6/stddef: <limits.h>, <float.h>, <stddef.h> (size_t, ptrdiff_t, offsetof) and assert
#include <stdio.h>
#include <limits.h>
#include <float.h>
#include <stddef.h>
#include <assert.h>

struct rec {
    char tag;
    int value;
    char name[10];
    double weight;
};

int main() {
    int a[10];
    ptrdiff_t d;
    size_t s;

    /* the values that are the same on all usual machines */
    printf("CHAR_BIT %d\n", CHAR_BIT);
    printf("SCHAR %d %d UCHAR_MAX %d\n", SCHAR_MIN, SCHAR_MAX, UCHAR_MAX);
    printf("SHRT %d %d USHRT_MAX %d\n", SHRT_MIN, SHRT_MAX, USHRT_MAX);
    printf("INT %d %d UINT_MAX %u\n", INT_MIN, INT_MAX, UINT_MAX);
    printf("LONG_MAX at least 2^31-1: %d\n", LONG_MAX >= 2147483647L);
    printf("CHAR range fits: %d\n", CHAR_MIN <= 0 && CHAR_MAX >= 127);

    printf("FLT_RADIX %d FLT_DIG %d DBL_DIG %d\n", FLT_RADIX, FLT_DIG, DBL_DIG);
    printf("FLT_MANT_DIG %d DBL_MANT_DIG %d\n", FLT_MANT_DIG, DBL_MANT_DIG);
    printf("FLT_MAX %g DBL_MAX %g\n", FLT_MAX, DBL_MAX);
    printf("FLT_MIN %g DBL_MIN %g\n", FLT_MIN, DBL_MIN);
    printf("FLT_EPSILON %g DBL_EPSILON %g\n", FLT_EPSILON, DBL_EPSILON);
    printf("DBL_MAX_EXP %d DBL_MIN_EXP %d DBL_MAX_10_EXP %d\n", DBL_MAX_EXP, DBL_MIN_EXP, DBL_MAX_10_EXP);
    printf("1 + DBL_EPSILON > 1: %d, 1 + DBL_EPSILON/2 == 1: %d\n", 1.0 + DBL_EPSILON > 1.0,
           1.0 + DBL_EPSILON / 2 == 1.0);

    /* stddef */
    d = &a[7] - &a[2];
    s = sizeof a;
    printf("ptrdiff %d, sizeof a %u\n", (int) d, (unsigned) s);
    printf("offsetof tag %u, value after tag: %d, name after value: %d\n", (unsigned) offsetof(struct rec, tag),
           offsetof(struct rec, value) >= 1, offsetof(struct rec, name) == offsetof(struct rec, value) + sizeof(int));
    printf("NULL is null: %d\n", (char *) NULL == 0);

    /* assert: true conditions do nothing */
    assert(d == 5);
    assert(sizeof(char) == 1);
    printf("asserts passed\n");
    return 0;
}
