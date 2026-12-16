// strtod, strtof and atof of <stdlib.h> (lib/include/stdlib.h) in cBelle: the double (float) of the bits that
// fp_strtod_bits and fp_strtof_bits of fp_strtod.c give, exactly as glibc. Only on the targets with long long (x86,
// x64, ARM64, wasm). The names of the globals, parameters and locals begin with td_.
#include "fp_strtod.c"
#if defined(__x86_64__) || defined(__aarch64__) || defined(__i386__) || defined(__wasm__)

// the bits of a double and of a float, and the number they are
union td_double {
    unsigned long long td_bits;
    double td_value;
};

union td_float {
    unsigned td_bits;
    float td_value;
};

double strtod(const char *td_s, char **td_end) {
    union td_double td_d;
    td_d.td_bits = fp_strtod_bits(td_s, td_end);
    return td_d.td_value;
}

float strtof(const char *td_s, char **td_end) {
    union td_float td_f;
    td_f.td_bits = fp_strtof_bits(td_s, td_end);
    return td_f.td_value;
}

double atof(const char *td_s) {
    return strtod(td_s, 0);
}
#endif
