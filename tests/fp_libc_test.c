// float and double into and out of the C library of the system: printf and sprintf of the system with %f %e %g %E
// %G and widths, precisions and flags (a float argument is promoted to double behind ..., ints, long long and doubles
// mixed, more doubles than registers), sqrt, fabs, floor, ceil, pow, fmod (a double returned: in st(0) on x86, xmm0
// on x64, d0 on ARM64), a float argument into a double parameter, strtod and atof. This tests the calling convention
// to the library: doubles in xmm/d registers, the rules for ... (al = number of vector registers on System V x64,
// a double also in the integer register on Windows x64, in the x registers on Windows ARM64, on the stack on macOS
// ARM64).
// No header: the prototypes stand here (cBelle's lib/include has no math.h, and <stdio.h> of cBelle is its own printf
// in C, not that of the system). The math functions come from msvcrt.dll on Windows and from libm.so.6 on Linux.
// strtod writes a pointer of the system (8 bytes on 64 bits) through its second argument: it gets an array of two
// pointers, the first one holds the low 32 bits of the end. That is the pointer of cBelle where the program lies below
// 2 GB, but not on macos-arm64 (a pointer there is an offset to the start of the program, which dyld puts anywhere
// above 4 GB): so the end is taken relative to the one strtod gives for a string without a number (its start).
//
// The output is in two parts. Part 1 is the same with glibc and msvcrt.dll. Part 2 differs between them: msvcrt
// writes an exponent with three digits (1e+006), rounds a decimal half away from zero (%.0f of 2.5 gives 3), fills
// digits past the 17th with zeros, writes 1.#INF00 for infinity, and its strtod reads neither hex nor "inf". A NaN is
// not printed: 0.0 / 0.0 is negative on x86 (glibc writes -nan) and positive on ARM64 (nan). So there are two
// outputs: fp_libc_test.out (glibc: gcc on linux-x86, -x64, -arm64, identical on the three; the UCRT of Windows
// writes the same) and fp_libc_test.msvcrt.out (msvcrt.dll: clang of llvm-mingw for windows-x64 with printf, sprintf,
// strtod and atof from msvcrt.dll; the math functions of msvcrt.dll give the same bits as glibc). Exit code 42.
#ifdef _WIN32
#pragma import msvcrt.dll cdecl
#endif
#ifdef __cplusplus
extern "C" {
#endif
int printf(const char *format, ...);
int sprintf(char *buf, const char *format, ...);
double strtod(const char *s, char **end);
double atof(const char *s);
#ifdef __linux__
#pragma import libm.so.6
#endif
double sqrt(double x);
double fabs(double x);
double floor(double x);
double ceil(double x);
double pow(double x, double y);
double fmod(double x, double y);
#ifdef __cplusplus
}
#endif

union dbits {
    double d;
    unsigned long long u;
};

unsigned long long bits(double d) {
    union dbits b;
    b.d = d;
    return b.u;
}

void show(char *name, double d) {
    printf("%s %016llx\n", name, bits(d));
}

int main() {
    double a = 1.5, b = -0.1, pi = 3.14159265358979, big = 123456789.125, small = 0.000123456, z = 0.0;
    double two = 2.0, ten = 10.0, half = 0.5, m25 = -2.5;
    float f = 0.1f, fh = 2.75f;
    int i = 7;
    long long ll = -1234567890123LL;
    char buf[100];

    printf("part 1\n");
    printf("f: %f %f %f %f %f\n", a, b, pi, big, small);
    printf("f float: %f %f\n", f, fh);
    printf("f prec: %.0f %.1f %.3f %.10f %.1f\n", a + 1.75, pi, pi, b, big);
    printf("f width: [%10.3f] [%-10.2f] [%+.2f] [% .1f] [%010.4f] [%#.0f]\n", pi, a, a, a, b, ten);
    printf("f star: [%*.*f]\n", 12, 5, pi);
    printf("f lf: %lf %lf\n", a, small);
    printf("f zero: %f %.2f %f\n", z, -z, 1e-7);
    printf("g: %g %g %g %g %g %g\n", a, b, pi, small, 100000.0, 0.0001);
    printf("g prec: %.3g %.10g %#g %.1g\n", pi, pi, a, 0.25 + 0.01);
    printf("G: %G %G\n", a, 0.000125);
    printf("mixed: %d %f %d %f %lld %f %s %.2f\n", i, a, i * 2, (double)f, ll, b, "ok", pi);
    printf("many: %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f\n", 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0,
           8.0, 9.0, 10.0, 11.0, 12.0);
    printf("many mixed: %d %.1f %d %.1f %d %.1f %d %.1f %d %.1f %d %.1f %d %.1f %d %.1f %d %.1f %d\n", 1, 1.5, 2,
           2.5, 3, 3.5, 4, 4.5, 5, 5.5, 6, 6.5, 7, 7.5, 8, 8.5, 9, 9.5, 10);
    int n = sprintf(buf, "%.4f|%8.3f|%d", pi, b, i);
    printf("sprintf: %s (%d)\n", buf, n);

    // the math library: values exact in IEEE (sqrt is rounded correctly everywhere)
    show("sqrt 2", sqrt(two));
    show("sqrt 0.25", sqrt(0.25));
    show("sqrt float", sqrt(f));
    show("sqrt int", sqrt(i * 7));
    printf("sqrt -1 is nan: %d\n", sqrt(-a) != sqrt(-a));
    show("fabs", fabs(b));
    show("fabs -0", fabs(-z));
    show("floor", floor(m25));
    show("floor 2", floor(pi));
    show("ceil", ceil(m25));
    show("ceil 2", ceil(pi));
    show("ceil -0.5", ceil(-half));
    show("pow 2^10", pow(two, ten));
    show("pow 2^-3", pow(two, -3));
    show("pow 9^0.5", pow(9, half));
    show("pow 1.5^2", pow(a, 2));
    show("fmod", fmod(10.5, 3));
    show("fmod neg", fmod(-7.5, two));
    show("fmod frac", fmod(pi, 1));
    show("nested", sqrt(pow(3, 2) + pow(4, 2)) + fabs(floor(-0.5)));
    double r = sqrt(two) * sqrt(two);
    printf("sqrt2^2 %.15f\n", r);

    // strings to numbers
    char *end[2];
    char *text = "  -12.5abc";
    double v = strtod(text, end);
    show("strtod", v);
    char *after = end[0];
    strtod(text + 7, end);                          // no number: the end is text + 7 itself, as the system sees it
    printf("strtod end: %s\n", text + 7 + (after - end[0]));
    show("strtod 0.1", strtod("0.1", end));
    show("strtod 1e-310", strtod("1e-310", end));
    show("strtod 1.7976931348623157e308", strtod("1.7976931348623157e308", end));
    show("strtod 2^53+1", strtod("9007199254740993", end));
    show("strtod exp", strtod("6.02214076E23", end));
    show("atof", atof("2.5e3"));
    show("atof neg", atof("-0.000123"));
    printf("atof printed: %f\n", atof("314.159"));

    printf("part 2\n");
    printf("e: %e %e %e %e\n", a, b, pi, big);
    printf("e prec: %.2e %10.4e %-12.1e| %+E\n", small, pi, big, b);
    printf("e float: %e %.3e\n", f, 0.0);
    printf("g exp: %g %g %g %g\n", 1e6, 1e-5, 1e100, 123456789.0);
    printf("halves: %.0f %.0f %.0f %.1f %.2f %.2f %.2f\n", 0.5, 1.5, m25, 0.25, 0.125, 0.375, big);
    printf("long: %.20f %.25e\n", 0.1, 1.0 / 3);
    printf("big: %f\n", 1e22);
    printf("inf: %f %f %e %g\n", 1 / z, -1 / z, 1 / z, -1 / z);
    show("strtod hex", strtod("0x1.8p3", end));
    show("strtod inf", strtod("inf", end));
    return 42;
}
