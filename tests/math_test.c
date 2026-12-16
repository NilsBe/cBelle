// <math.h> of cBelle (lib/include/math.h): the functions of C89 from the C library of the system, round, trunc,
// fmin, fmax, copysign of lib/math.c, hypot, the macros isnan, isinf, isfinite, signbit, HUGE_VAL, INFINITY, NAN,
// M_PI ... Functions with an exact result (sqrt, fabs, floor, ceil, fmod, frexp, ldexp, modf, round, trunc, fmin,
// fmax, copysign, hypot of 3 and 4) as their bits; the others (sin, exp, log ...) with 14 digits, as the libraries of
// the systems may differ in the last bit. Reference: gcc on Linux (math_test.out), the same on Windows (msvcrt.dll),
// Linux and macOS. Exit code 42.
#include <stdio.h>
#include <math.h>

union bits_of {
    double d;
    unsigned long long u;
};

unsigned long long bits(double d) {
    union bits_of b;
    b.d = d;
    return b.u;
}

void show(char *name, double d) {
    printf("%s %016llx\n", name, bits(d));
}

void near(char *name, double d) {
    printf("%s %.14g\n", name, d);
}

double r_in[] = {0.5, -0.5, 1.5, 2.5, -2.5, 0.49999999999999994, 1.4999999999999998, 4503599627370495.5,
                 4503599627370497.0, -0.0, 0.0, 1e300, -7.75, 123456.5, 0.0000001};

int main() {
    show("sqrt 2", sqrt(2.0));
    show("sqrt 1e-300", sqrt(1e-300));
    show("fabs", fabs(-3.25));
    show("floor", floor(-2.5));
    show("ceil", ceil(-2.5));
    show("floor 2.7", floor(2.7));
    show("ceil 2.2", ceil(2.2));
    show("fmod", fmod(10.5, 3.0));
    show("fmod neg", fmod(-10.5, 3.0));
    int e;
    double m = frexp(48.0, &e);
    printf("frexp 48: %016llx %d\n", bits(m), e);
    show("ldexp", ldexp(0.75, 10));
    double ip;
    double fp = modf(-3.75, &ip);
    printf("modf: %016llx %016llx\n", bits(fp), bits(ip));
    show("pow exact", pow(2.0, 10.0));
    show("pow half", pow(16.0, 0.5));
    for (int i = 0; i < 15; i++) {
        printf("round/trunc %d: %016llx %016llx\n", i, bits(round(r_in[i])), bits(trunc(r_in[i])));
    }
    show("round inf", round(INFINITY));
    printf("round nan: %d\n", isnan(round(NAN)));
    show("fmin", fmin(2.0, -3.0));
    show("fmax", fmax(2.0, -3.0));
    show("fmin nan", fmin(NAN, 5.0));
    show("fmax nan", fmax(7.0, NAN));
    show("copysign", copysign(3.0, -0.0));
    show("copysign 2", copysign(-2.5, 1.0));
    show("hypot", hypot(3.0, 4.0));
    near("sin 1", sin(1.0));
    near("cos 1", cos(1.0));
    near("tan 0.5", tan(0.5));
    near("asin 0.5", asin(0.5));
    near("acos 0.5", acos(0.5));
    near("atan 1 * 4", atan(1.0) * 4);
    near("atan2", atan2(1.0, -1.0));
    near("exp 1", exp(1.0));
    near("log 10", log(10.0));
    near("log10 1000", log10(1000.0));
    near("pow 2 0.5", pow(2.0, 0.5));
    near("sinh", sinh(0.5));
    near("cosh", cosh(0.5));
    near("tanh", tanh(0.5));
    near("hypot 1 1", hypot(1.0, 1.0));
    printf("isnan: %d %d %d\n", isnan(NAN), isnan(1.0), isnan(INFINITY));
    printf("isinf: %d %d %d %d\n", isinf(INFINITY) != 0, isinf(-HUGE_VAL) != 0, isinf(1e308), isinf(NAN));
    printf("isfinite: %d %d %d\n", isfinite(1.0), isfinite(INFINITY), isfinite(NAN));
    printf("signbit: %d %d %d %d\n", signbit(-0.0) != 0, signbit(0.0) != 0, signbit(-2.0) != 0, signbit(3.0) != 0);
    show("INFINITY", INFINITY);
    show("HUGE_VAL", HUGE_VAL);
    show("M_PI", M_PI);
    show("M_E", M_E);
    show("M_SQRT2", M_SQRT2);
    show("M_LN2", M_LN2);
    printf("NAN sign: %d\n", signbit(NAN) != 0);
    return 42;
}
