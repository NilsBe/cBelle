// %f %e %g %a of lib/printf.c and fp_strtod_bits / fp_strtof_bits of lib/strtod.c: the output is the same as with
// glibc (gcc on Linux, printf_float_test.out), with sscanf of floating numbers, <float.h> and difftime (plan_sprache.md
// H2, H3). A double is made of its bits (D). Only on x86, x64, ARM64 and
// WebAssembly. float_compare.py compares many more cases.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <float.h>
#include <time.h>

// a double of its bits
double D(unsigned long long b) {
    double d;
    memcpy(&d, &b, 8);
    return d;
}

#ifndef __CBELLE__
unsigned long long fp_strtod_bits(const char *s, char **end) {
    double d = strtod(s, end);
    unsigned long long b;
    memcpy(&b, &d, 8);
    return b;
}
unsigned fp_strtof_bits(const char *s, char **end) {
    float f = strtof(s, end);
    unsigned b;
    memcpy(&b, &f, 4);
    return b;
}
#endif

#define PI 0x400921FB54442D18ULL
#define TENTH 0x3FB999999999999AULL
#define BIG 0x7E37E43C8800759CULL       // 1e300
#define TINY 0x0000000000000001ULL      // the smallest double, 4.9e-324
#define MAXD 0x7FEFFFFFFFFFFFFFULL
#define INF 0x7FF0000000000000ULL
#define NEGINF 0xFFF0000000000000ULL
#define NAN_BITS 0x7FF8000000000000ULL
#define NEGNAN 0xFFF8000000000000ULL
#define NEGZERO 0x8000000000000000ULL
#define ONE 0x3FF0000000000000ULL
#define HALF 0x3FE0000000000000ULL
#define TWO_HALF 0x4004000000000000ULL  // 2.5
#define EIGHTH 0x3FC0000000000000ULL    // 0.125
#define E22 0x44B52D02C7E14AF6ULL       // 1e22
#define ALMOST_MILLION 0x412E847F00000000ULL  // 999999.9375

void strtod_line(const char *s) {
    char *end = 0;
    errno = 0;
    unsigned long long b = fp_strtod_bits(s, &end);
    printf("strtod \"%s\": %016llx, %d bytes, errno %d\n", s, b, (int)(end - s), errno);
}

void strtof_line(const char *s) {
    char *end = 0;
    errno = 0;
    unsigned b = fp_strtof_bits(s, &end);
    printf("strtof \"%s\": %08x, %d bytes, errno %d\n", s, b, (int)(end - s), errno);
}

int main() {
    printf("[%f] [%e] [%g] [%a]\n", D(PI), D(PI), D(PI), D(PI));
    printf("[%F] [%E] [%G] [%A]\n", D(PI), D(PI), D(PI), D(PI));
    printf("[%.0f] [%.1f] [%.2f] [%.10f] [%.20f] [%.30e]\n", D(PI), D(PI), D(PI), D(PI), D(PI), D(PI));
    printf("[%f] [%.20f] [%.3e] [%g] [%.17g] [%a]\n", D(TENTH), D(TENTH), D(TENTH), D(TENTH), D(TENTH), D(TENTH));
    printf("[%e] [%.60f]\n", D(BIG), D(BIG));
    printf("[%.40e] [%g] [%a]\n", D(TINY), D(TINY), D(TINY));
    printf("[%.1100f]\n", D(TINY));
    printf("[%f]\n", D(MAXD));
    printf("[%e] [%.20g] [%a]\n", D(MAXD), D(MAXD), D(MAXD));
    printf("[%f] [%e] [%g] [%a] [%F] [%E] [%G] [%A]\n", D(INF), D(INF), D(INF), D(INF), D(INF), D(INF), D(INF), D(INF));
    printf("[%f] [%+e] [% g] [%010a] [%-6F]\n", D(NEGINF), D(INF), D(INF), D(NEGINF), D(INF));
    printf("[%f] [%E] [%+g] [%a] [%010f] [%-6F]\n", D(NAN_BITS), D(NAN_BITS), D(NAN_BITS), D(NEGNAN), D(NEGNAN),
           D(NAN_BITS));
    printf("[%f] [%e] [%g] [%a] [%+.0f] [%#.0e]\n", D(NEGZERO), D(NEGZERO), D(NEGZERO), D(NEGZERO), D(NEGZERO),
           D(NEGZERO));
    printf("[%f] [%e] [%g] [%a] [%#g] [%#.0f] [%.0e] [%#a]\n", D(0ULL), D(0ULL), D(0ULL), D(0ULL), D(0ULL), D(0ULL),
           D(0ULL), D(0ULL));
    // half to even on the exact value
    printf("[%.0f] [%.0f] [%.0f] [%.2f] [%.3f] [%.0e] [%.21e]\n", D(HALF), D(TWO_HALF), D(ONE + 0x8000000000000ULL),
           D(EIGHTH), D(0x3FB0000000000000ULL), D(TWO_HALF), D(E22));
    printf("[%.22f] [%.0f] [%.3a] [%.0a] [%.1a]\n", D(E22), D(E22), D(PI), D(0x3FF8000000000000ULL),
           D(0x3FFF800000000000ULL));
    // the flags, the width, the precision
    printf("[%10.3f] [%-10.3f] [%+10.3f] [% 10.3f] [%010.3f] [%-+010.3f] [%+010.3f]\n", D(PI), D(PI), D(PI), D(PI),
           D(PI), D(PI), D(PI));
    printf("[%#.0f] [%#.0e] [%#g] [%#.3g] [%#a] [%#.0a]\n", D(PI), D(PI), D(PI), D(PI), D(ONE), D(ONE));
    printf("[%*.*f] [%-*.*e] [%*g] [%.*g] [%*.*a]\n", 12, 4, D(PI), 14, 2, D(PI), -10, D(PI), -1, D(PI), 20, 3,
           D(PI));
    printf("[%015e] [%+015a] [%-15G] [% 015.4g]\n", D(PI), D(PI), D(TENTH), D(BIG));
    // %g switches between %e and %f
    printf("[%g] [%g] [%g] [%g] [%g] [%g]\n", D(0x3F1A36E2EB1C432DULL), D(0x3EE4F8B588E368F1ULL),
           D(0x412E848000000000ULL), D(0x412E847E00000000ULL), D(ALMOST_MILLION), D(0x40F869FFFFF583A4ULL));
    printf("[%#g] [%#.3g] [%.3g] [%#.8g] [%g] [%G]\n", D(ALMOST_MILLION), D(0x408F3FEB851EB852ULL),
           D(0x408F3FEB851EB852ULL), D(0x4197D783FFFEF9DAULL), D(0x3F1A36E2EB1C432CULL), D(0x3EE4F8B588E368F1ULL));
    // sprintf and snprintf with what they return
    char buf[40];
    int n = sprintf(buf, "%.3f|%e", D(PI), D(TENTH));
    printf("sprintf: %s (%d)\n", buf, n);
    n = snprintf(buf, 10, "%.10f", D(PI));
    printf("snprintf 10: %s (%d)\n", buf, n);
    // %d, %s and %lld beside a double
    printf("%d %.2f %s %lld %g %d\n", 7, D(PI), "x", -5LL, D(TENTH), 9);
    // strtod and strtof
    strtod_line("3.14159");
    strtod_line("  -0.1e-5xyz");
    strtod_line("1e309");
    strtod_line("2.4703282292062328e-324");
    strtod_line("2.4703282292062327e-324");
    strtod_line("0x1.921fb54442d18p+1");
    strtod_line("-INFINITY");
    strtod_line("nan(0x123)");
    strtod_line("9007199254740993");
    strtod_line(".e5");
    strtod_line("1.7976931348623158e308");
    strtof_line("0.1");
    strtof_line("3.4028236e38");
    strtof_line("1.17549435e-38");
    strtof_line("-0x1.fffffep127");
    float f = 0, g = 0;
    double d = 0, e = 0;
    n = sscanf(" 2.5 -3.75e2 0x1.8p1 inf", "%f %lf %lf %e", &f, &d, &e, &g);
    printf("sscanf %d: %.9g %.17g %.17g %g\n", n, f, d, e, g);
    n = sscanf("0.1 0.1 1e-320 12.5x", "%f %lf %lf %3lf", &f, &d, &e, &d);
    printf("sscanf %d: %.9g %.17g %.17g\n", n, f, d, e);
    n = sscanf("-.5e+1,7", "%lf,%f", &d, &f);
    printf("sscanf %d: %g %g, none %d\n", n, d, f, sscanf("abc", "%f", &f));
    printf("FLT %d %d %d %.9g %.9g %.9g\n", FLT_RADIX, FLT_DIG, FLT_MANT_DIG, FLT_MAX, FLT_MIN, FLT_EPSILON);
    printf("DBL %d %d %d %d %.17g %.17g %.17g\n", DBL_DIG, DBL_MANT_DIG, DBL_MAX_EXP, DBL_MIN_EXP, DBL_MAX, DBL_MIN,
           DBL_EPSILON);
    printf("1 + DBL_EPSILON > 1 %d, 1 + DBL_EPSILON / 2 == 1 %d\n", 1.0 + DBL_EPSILON > 1.0, 1.0 + DBL_EPSILON / 2 == 1.0);
    printf("difftime %.1f\n", difftime(86400 * 3, 3600));
    return 42;
}
