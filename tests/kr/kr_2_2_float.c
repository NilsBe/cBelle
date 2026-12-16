// K&R 2.2: the ranges of float and double from <float.h> (exercise 2-1)
#include <stdio.h>
#include <float.h>

int main() {
    float f;
    double d;
    int n;

    printf("FLT_DIG %d DBL_DIG %d\n", FLT_DIG, DBL_DIG);
    printf("FLT_MANT_DIG %d DBL_MANT_DIG %d\n", FLT_MANT_DIG, DBL_MANT_DIG);
    printf("FLT_MAX %g FLT_MIN %g\n", FLT_MAX, FLT_MIN);
    printf("DBL_MAX %g DBL_MIN %g\n", DBL_MAX, DBL_MIN);
    printf("FLT_EPSILON %g DBL_EPSILON %g\n", FLT_EPSILON, DBL_EPSILON);
    printf("FLT_MAX_EXP %d DBL_MAX_EXP %d\n", FLT_MAX_EXP, DBL_MAX_EXP);

    /* the epsilon computed: halve until 1 + e is 1 */
    f = 1.0f;
    n = 0;
    while ((float)(1.0f + f / 2) != 1.0f) {
        f = f / 2;
        ++n;
    }
    printf("float epsilon 2^-%d = %g\n", n, f);
    d = 1.0;
    n = 0;
    while (1.0 + d / 2 != 1.0) {
        d = d / 2;
        ++n;
    }
    printf("double epsilon 2^-%d = %g\n", n, d);
    return 0;
}
