// round, trunc, fmin, fmax, copysign and signbit of <math.h> (lib/include/math.h) in cBelle, from the bits of the
// double, the same on every system (msvcrt.dll of x86 has none of them): round rounds half away from zero, trunc
// toward zero, both keep the sign of a zero and give an inf or a NaN back as it is; fmin and fmax give the other
// number when one is a NaN (as C99). Only on the targets with float and double (x86, x64, ARM64, wasm).
// The names of the globals, parameters and locals begin with mt_ (a local may not have the name of a global of the
// program that includes this file).

union mt_bits {
    double d;
    unsigned long long u;
};

// NAN of <math.h>: the quiet NaN of glibc and gcc, positive
union mt_nan_bits {
    unsigned long long u;
    double d;
} mt_nan = {0x7FF8000000000000ULL};

// the 64 bits of mt_x
unsigned long long mt_bits_of(double mt_x) {
    union mt_bits mt_b;
    mt_b.d = mt_x;
    return mt_b.u;
}

// the double of the 64 bits mt_u
double mt_double_of(unsigned long long mt_u) {
    union mt_bits mt_b;
    mt_b.u = mt_u;
    return mt_b.d;
}

double trunc(double mt_x) {
    unsigned long long mt_u = mt_bits_of(mt_x);
    int mt_e = (int)((mt_u >> 52) & 0x7FF) - 1023;
    if (mt_e >= 52)
        return mt_x;                                    // no fraction (also inf and NaN)
    if (mt_e < 0)
        return mt_double_of(mt_u & 0x8000000000000000ULL);  // 0 with the sign
    return mt_double_of(mt_u & ~((1ULL << (52 - mt_e)) - 1));
}

double round(double mt_x) {
    unsigned long long mt_u = mt_bits_of(mt_x);
    int mt_e = (int)((mt_u >> 52) & 0x7FF) - 1023;
    if (mt_e >= 52)
        return mt_x;
    if (mt_e < -1)
        return mt_double_of(mt_u & 0x8000000000000000ULL);  // below 0.5: 0 with the sign
    if (mt_e == -1)
        return mt_double_of((mt_u & 0x8000000000000000ULL) | 0x3FF0000000000000ULL);    // 0.5 up to 1: 1
    // add a half of the last place that stays, then cut off what is behind it (a carry goes into the exponent)
    mt_u = mt_u + (1ULL << (51 - mt_e));
    return mt_double_of(mt_u & ~((1ULL << (52 - mt_e)) - 1));
}

double fmin(double mt_x, double mt_y) {
    if (mt_x != mt_x)
        return mt_y;
    if (mt_y != mt_y)
        return mt_x;
    if (mt_x < mt_y)
        return mt_x;
    return mt_y;
}

double fmax(double mt_x, double mt_y) {
    if (mt_x != mt_x)
        return mt_y;
    if (mt_y != mt_y)
        return mt_x;
    if (mt_x > mt_y)
        return mt_x;
    return mt_y;
}

double copysign(double mt_x, double mt_y) {
    return mt_double_of((mt_bits_of(mt_x) & 0x7FFFFFFFFFFFFFFFULL) | (mt_bits_of(mt_y) & 0x8000000000000000ULL));
}

// 1 when the sign bit of mt_x is set (also -0 and a NaN with the sign), else 0
int mt_signbit(double mt_x) {
    return (int)(mt_bits_of(mt_x) >> 63);
}
