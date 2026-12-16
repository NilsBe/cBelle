// The bits of the numbers of strtod and strtof (strtod.c) and of scanf (scanf.c) in cBelle: fp_strtod_bits gives the
// 64 bits of the double strtod gives (IEEE 754) and fp_strtof_bits the 32 bits of the
// float of strtof, exactly as glibc: spaces first (isspace), a sign, then a decimal number (digits with a point,
// an exponent e), a hex one (0x, hex digits with a point, an exponent p of 2), inf, infinity or nan, nan(...) (the
// number in the brackets in the bits of the nan, as glibc); upper or lower case. Correctly rounded, half to even:
// with big numbers (words of 32 bits, the lowest first), at most 780 digits count, one behind them that is not 0
// only says "a bit more" (a number exactly halfway between two doubles has at most 767 digits). *td_end (if it is not
// NULL) the byte behind the number, td_s without one; errno ERANGE (34) for a number too big (inf) and one too small
// that loses bits (0 or below the normal numbers). Only on the targets with long long (x86, x64, ARM64, wasm).
// strtod, strtof and atof (strtod.c) give the double (float) of these bits; this file has no names of C, so a program
// with an atof of its own may include <stdio.h> (scanf).
// The names of the globals, parameters and locals begin with td_ (a local may not have the name of a global of the
// program that includes this file).
#if defined(__x86_64__) || defined(__aarch64__) || defined(__i386__) || defined(__wasm__)
#include "errno.c"

#define TD_WORDS 130    // 4160 bits: 10^1104 (the smallest number with 780 digits) shifted by 55 bits

// the number of bits of the td_n words at td_w (the highest one not 0, or td_n 0)
int td_bits(unsigned *td_w, int td_n) {
    if (td_n == 0)
        return 0;
    int td_b = (td_n - 1) * 32;
    unsigned td_top = td_w[td_n - 1];
    while (td_top != 0) {
        td_b++;
        td_top = td_top >> 1;
    }
    return td_b;
}

// td_w = td_w * td_m + td_a; its number of words
int td_mul_add(unsigned *td_w, int td_n, unsigned td_m, unsigned td_a) {
    unsigned long long td_carry = td_a;
    for (int td_i = 0; td_i < td_n; td_i++) {
        unsigned long long td_p = (unsigned long long)td_w[td_i] * td_m + td_carry;
        td_w[td_i] = (unsigned)td_p;
        td_carry = td_p >> 32;
    }
    if (td_carry != 0) {
        td_w[td_n] = (unsigned)td_carry;
        td_n++;
    }
    return td_n;
}

// td_w = td_w * 10^td_e; its number of words
int td_mul_pow10(unsigned *td_w, int td_n, int td_e) {
    while (td_e >= 9) {
        td_n = td_mul_add(td_w, td_n, 1000000000, 0);
        td_e = td_e - 9;
    }
    unsigned td_m = 1;
    while (td_e > 0) {
        td_m = td_m * 10;
        td_e--;
    }
    return td_mul_add(td_w, td_n, td_m, 0);
}

// td_w shifted left by td_s bits (the words above td_n must be 0); its number of words
int td_shl(unsigned *td_w, int td_n, int td_s) {
    int td_q = td_s >> 5;
    int td_r = td_s & 31;
    if (td_n == 0)
        return 0;
    td_w[td_n + td_q] = 0;
    for (int td_i = td_n - 1; td_i >= 0; td_i--) {
        unsigned td_v = td_w[td_i];
        if (td_r != 0)
            td_w[td_i + td_q + 1] = td_w[td_i + td_q + 1] | (td_v >> (32 - td_r));
        td_w[td_i + td_q] = td_v << td_r;
    }
    for (int td_i = 0; td_i < td_q; td_i++)
        td_w[td_i] = 0;
    td_n = td_n + td_q + 1;
    while (td_n > 0 && td_w[td_n - 1] == 0)
        td_n--;
    return td_n;
}

// below 0, 0 or above 0 as td_a is less than, equal to or greater than td_b
int td_cmp(unsigned *td_a, int td_na, unsigned *td_b, int td_nb) {
    if (td_na != td_nb)
        return td_na - td_nb;
    for (int td_i = td_na - 1; td_i >= 0; td_i--) {
        if (td_a[td_i] != td_b[td_i]) {
            if (td_a[td_i] < td_b[td_i])
                return -1;
            return 1;
        }
    }
    return 0;
}

// td_a = td_a - td_b (td_a not less than td_b); its number of words
int td_sub(unsigned *td_a, int td_na, unsigned *td_b, int td_nb) {
    unsigned td_borrow = 0;
    for (int td_i = 0; td_i < td_na; td_i++) {
        unsigned long long td_v = (unsigned long long)td_a[td_i] - td_borrow;
        if (td_i < td_nb)
            td_v = td_v - td_b[td_i];
        td_a[td_i] = (unsigned)td_v;
        td_borrow = (unsigned)(td_v >> 32) & 1;
    }
    while (td_na > 0 && td_a[td_na - 1] == 0)
        td_na--;
    return td_na;
}

// td_w shifted right by one bit; its number of words
int td_shr1(unsigned *td_w, int td_n) {
    for (int td_i = 0; td_i < td_n; td_i++) {
        td_w[td_i] = td_w[td_i] >> 1;
        if (td_i + 1 < td_n)
            td_w[td_i] = td_w[td_i] | (td_w[td_i + 1] << 31);
    }
    while (td_n > 0 && td_w[td_n - 1] == 0)
        td_n--;
    return td_n;
}

// the bits of (td_q + a bit more if td_more) * 2^td_t, td_q not 0, rounded half to even to a number with td_mbits bits
// of mantissa (53 or 24, the hidden one counted) and exponents td_emin to td_emax (-1022 to 1023 or -126 to 127);
// errno ERANGE for inf and for a number below the normal ones that loses bits
unsigned long long td_make(unsigned long long td_q, int td_t, int td_more, int td_mbits, int td_emin, int td_emax) {
    int td_l = 0;
    unsigned long long td_v = td_q;
    while (td_v != 0) {
        td_l++;
        td_v = td_v >> 1;
    }
    int td_ue = td_l - 1 + td_t;        // the exponent of the highest bit
    unsigned long long td_inf = (unsigned long long)(2 * td_emax + 1) << (td_mbits - 1);
    if (td_ue > td_emax) {
        errno = 34;
        return td_inf;
    }
    int td_drop = td_l - td_mbits;
    int td_base = td_ue;
    if (td_ue < td_emin) {
        td_drop = td_emin - (td_mbits - 1) - td_t;
        td_base = td_emin;
    }
    unsigned long long td_kept = 0;
    int td_half = 0;
    int td_rest = td_more;
    if (td_drop <= 0)
        td_kept = td_q << -td_drop;
    else if (td_drop > 64)
        td_rest = 1;
    else {
        if (td_drop < 64)
            td_kept = td_q >> td_drop;
        td_half = (int)(td_q >> (td_drop - 1)) & 1;
        if (td_drop > 1 && (td_q << (65 - td_drop)) != 0)
            td_rest = 1;
    }
    // below the normal numbers and bits lost: ERANGE; tiny as glibc on x86 sees it, after rounding: not a number that
    // rounds to the smallest normal one with the bits of a normal one
    int td_tiny = td_ue < td_emin;
    int td_dn = td_l - td_mbits;
    if (td_ue == td_emin - 1 && td_dn > 0) {
        unsigned long long td_kn = td_q >> td_dn;
        int td_rn = td_more;
        if (td_dn > 1 && (td_q << (65 - td_dn)) != 0)
            td_rn = 1;
        if (((td_q >> (td_dn - 1)) & 1) != 0 && (td_rn || (td_kn & 1) != 0) && td_kn + 1 == 1ULL << td_mbits)
            td_tiny = 0;
    }
    if (td_tiny && (td_half || td_rest))
        errno = 34;
    if (td_half && (td_rest || (td_kept & 1) != 0))
        td_kept++;
    unsigned long long td_bits = ((unsigned long long)(td_base - td_emin) << (td_mbits - 1)) + td_kept;
    if (td_bits >= td_inf)
        errno = 34;
    return td_bits;
}

// td_c as a hex digit, -1 if it is none
int td_hex(int td_c) {
    if (td_c >= '0' && td_c <= '9')
        return td_c - '0';
    if (td_c >= 'a' && td_c <= 'f')
        return td_c - 'a' + 10;
    if (td_c >= 'A' && td_c <= 'F')
        return td_c - 'A' + 10;
    return -1;
}

// 1 if td_s begins with td_word (in lower case), in upper or lower case
int td_starts(const char *td_s, const char *td_word) {
    while (*td_word != 0) {
        int td_c = *td_s;
        if (td_c >= 'A' && td_c <= 'Z')
            td_c = td_c + 32;
        if (td_c != *td_word)
            return 0;
        td_s++;
        td_word++;
    }
    return 1;
}

// the number in the brackets of nan(...) from td_s to td_stop as strtoull with the base 0 reads it; 0 if it is
// not one (glibc then keeps its plain nan)
unsigned long long td_nan_payload(const char *td_s, const char *td_stop) {
    int td_base = 10;
    if (td_s[0] == '0' && (td_s[1] == 'x' || td_s[1] == 'X') && td_s + 2 < td_stop && td_hex(td_s[2]) >= 0) {
        td_base = 16;
        td_s = td_s + 2;
    } else if (td_s[0] == '0')
        td_base = 8;
    if (td_s == td_stop)
        return 0;
    unsigned long long td_v = 0;
    int td_over = 0;
    while (td_s < td_stop) {
        int td_d = td_hex(*td_s);
        if (td_d < 0 || td_d >= td_base)
            return 0;
        // (without a division of 64 bits: on x86 it would bring the routine for it into every program of stdlib.h)
        unsigned long long td_lo = (td_v & 0xFFFFFFFFULL) * td_base + td_d;
        if ((((td_v >> 32) * td_base + (td_lo >> 32)) >> 32) != 0)
            td_over = 1;
        td_v = td_v * td_base + td_d;
        td_s++;
    }
    if (td_over) {
        errno = 34;                      // as strtoull
        return 0xFFFFFFFFFFFFFFFFULL;
    }
    return td_v;
}

// the number at td_s (see above) with td_mbits bits of mantissa and the exponents td_emin to td_emax
unsigned long long td_strto(const char *td_s, char **td_end, int td_mbits, int td_emin, int td_emax) {
    const char *td_p = td_s;
    while (*td_p == ' ' || (*td_p >= 9 && *td_p <= 13))
        td_p++;
    unsigned long long td_sign = 0;     // the sign bit
    if (*td_p == '-' || *td_p == '+') {
        if (*td_p == '-')
            td_sign = 1ULL << (td_mbits + (td_mbits == 53 ? 10 : 7));
        td_p++;
    }
    unsigned long long td_inf = (unsigned long long)(2 * td_emax + 1) << (td_mbits - 1);
    if (td_starts(td_p, "inf")) {
        td_p = td_p + 3;
        if (td_starts(td_p, "inity"))
            td_p = td_p + 5;
        if (td_end != 0)
            *td_end = (char *)td_p;
        return td_sign | td_inf;
    }
    if (td_starts(td_p, "nan")) {
        td_p = td_p + 3;
        unsigned long long td_quiet = 1ULL << (td_mbits - 2);
        unsigned long long td_nan = td_inf | td_quiet;
        if (*td_p == '(') {
            const char *td_q = td_p + 1;
            while ((*td_q >= '0' && *td_q <= '9') || (*td_q >= 'a' && *td_q <= 'z') || (*td_q >= 'A' && *td_q <= 'Z')
                   || *td_q == '_')
                td_q++;
            if (*td_q == ')') {
                unsigned long long td_pay = td_nan_payload(td_p + 1, td_q) & (td_quiet - 1);
                if (td_pay != 0)
                    td_nan = td_inf | td_quiet | td_pay;
                td_p = td_q + 1;
            }
        }
        if (td_end != 0)
            *td_end = (char *)td_p;
        return td_sign | td_nan;
    }
    if (td_p[0] == '0' && (td_p[1] == 'x' || td_p[1] == 'X')
        && (td_hex(td_p[2]) >= 0 || (td_p[2] == '.' && td_hex(td_p[3]) >= 0))) {
        td_p = td_p + 2;                 // hex: up to 16 digits from the first one that is not 0 count
        unsigned long long td_h = 0;
        int td_e2 = 0;
        int td_more = 0;
        while (td_hex(*td_p) >= 0) {
            int td_d = td_hex(*td_p);
            if ((td_h >> 60) == 0)
                td_h = td_h * 16 + td_d;
            else {
                if (td_d != 0)
                    td_more = 1;
                td_e2 = td_e2 + 4;
            }
            td_p++;
        }
        if (*td_p == '.') {
            td_p++;
            while (td_hex(*td_p) >= 0) {
                int td_d = td_hex(*td_p);
                if ((td_h >> 60) == 0) {
                    td_h = td_h * 16 + td_d;
                    td_e2 = td_e2 - 4;
                } else if (td_d != 0)
                    td_more = 1;
                td_p++;
            }
        }
        if (*td_p == 'p' || *td_p == 'P') {
            const char *td_x = td_p + 1;
            int td_neg = 0;
            if (*td_x == '-' || *td_x == '+') {
                td_neg = *td_x == '-';
                td_x++;
            }
            if (*td_x >= '0' && *td_x <= '9') {
                int td_v = 0;
                while (*td_x >= '0' && *td_x <= '9') {
                    if (td_v < 1000000)
                        td_v = td_v * 10 + *td_x - '0';
                    td_x++;
                }
                if (td_neg)
                    td_v = -td_v;
                td_e2 = td_e2 + td_v;
                td_p = td_x;
            }
        }
        if (td_end != 0)
            *td_end = (char *)td_p;
        if (td_h == 0)
            return td_sign;
        return td_sign | td_make(td_h, td_e2, td_more, td_mbits, td_emin, td_emax);
    }
    char td_d[780];                      // the digits from the first one that is not 0
    int td_nd = 0;
    int td_e10 = 0;                      // the number is the digits times 10^td_e10
    int td_more = 0;                     // a digit that is not 0 behind the 780
    int td_any = 0;
    while (*td_p >= '0' && *td_p <= '9') {
        td_any = 1;
        if (td_nd == 0 && *td_p == '0') {
        } else if (td_nd < 780)
            td_d[td_nd++] = *td_p - '0';
        else {
            if (*td_p != '0')
                td_more = 1;
            td_e10++;
        }
        td_p++;
    }
    if (*td_p == '.') {
        td_p++;
        while (*td_p >= '0' && *td_p <= '9') {
            td_any = 1;
            if (td_nd == 0 && *td_p == '0')
                td_e10--;
            else if (td_nd < 780) {
                td_d[td_nd++] = *td_p - '0';
                td_e10--;
            } else if (*td_p != '0')
                td_more = 1;
            td_p++;
        }
    }
    if (!td_any) {
        if (td_end != 0)
            *td_end = (char *)td_s;
        return 0;
    }
    if (*td_p == 'e' || *td_p == 'E') {
        const char *td_x = td_p + 1;
        int td_neg = 0;
        if (*td_x == '-' || *td_x == '+') {
            td_neg = *td_x == '-';
            td_x++;
        }
        if (*td_x >= '0' && *td_x <= '9') {
            int td_v = 0;
            while (*td_x >= '0' && *td_x <= '9') {
                if (td_v < 1000000)
                    td_v = td_v * 10 + *td_x - '0';
                td_x++;
            }
            if (td_neg)
                td_v = -td_v;
            td_e10 = td_e10 + td_v;
            td_p = td_x;
        }
    }
    if (td_end != 0)
        *td_end = (char *)td_p;
    if (td_nd == 0)
        return td_sign;
    while (td_d[td_nd - 1] == 0) {       // zeros at the end only make the numbers longer
        td_nd--;
        td_e10++;
    }
    if (td_nd + td_e10 > 310) {          // 10^309 and more: inf
        errno = 34;
        return td_sign | td_inf;
    }
    if (td_nd + td_e10 < -324) {         // below 10^-325: 0
        errno = 34;
        return td_sign;
    }
    unsigned td_x[TD_WORDS];
    unsigned td_y[TD_WORDS];
    for (int td_i = 0; td_i < TD_WORDS; td_i++) {
        td_x[td_i] = 0;
        td_y[td_i] = 0;
    }
    int td_nx = 0;
    for (int td_i = 0; td_i < td_nd; td_i++)
        td_nx = td_mul_add(td_x, td_nx, 10, td_d[td_i]);
    if (td_e10 >= 0) {                   // an integer: its highest 64 bits
        td_nx = td_mul_pow10(td_x, td_nx, td_e10);
        int td_l = td_bits(td_x, td_nx);
        int td_sh = 0;
        if (td_l > 64)
            td_sh = td_l - 64;
        int td_at = td_sh >> 5;
        int td_r = td_sh & 31;
        unsigned long long td_q = (unsigned long long)td_x[td_at] >> td_r;
        td_q = td_q | ((unsigned long long)td_x[td_at + 1] << (32 - td_r));
        if (td_r != 0)
            td_q = td_q | ((unsigned long long)td_x[td_at + 2] << (64 - td_r));
        if (td_r != 0 && (td_x[td_at] << (32 - td_r)) != 0)
            td_more = 1;
        for (int td_i = 0; td_i < td_at; td_i++)
            if (td_x[td_i] != 0)
                td_more = 1;
        return td_sign | td_make(td_q, td_sh, td_more, td_mbits, td_emin, td_emax);
    }
    td_y[0] = 1;                         // a fraction: digits / 10^-td_e10, 54 or 55 bits of it by long division
    int td_ny = td_mul_pow10(td_y, 1, -td_e10);
    int td_s2 = td_bits(td_y, td_ny) - td_bits(td_x, td_nx) + 54;
    if (td_s2 > 0)
        td_nx = td_shl(td_x, td_nx, td_s2);
    else
        td_ny = td_shl(td_y, td_ny, -td_s2);
    td_ny = td_shl(td_y, td_ny, 54);
    unsigned long long td_q = 0;
    for (int td_i = 54; td_i >= 0; td_i--) {
        if (td_cmp(td_x, td_nx, td_y, td_ny) >= 0) {
            td_nx = td_sub(td_x, td_nx, td_y, td_ny);
            td_q = td_q | (1ULL << td_i);
        }
        td_ny = td_shr1(td_y, td_ny);
    }
    if (td_nx != 0)
        td_more = 1;
    return td_sign | td_make(td_q, -td_s2, td_more, td_mbits, td_emin, td_emax);
}

// the bits of the double strtod gives for td_s
unsigned long long fp_strtod_bits(const char *td_s, char **td_end) {
    return td_strto(td_s, td_end, 53, -1022, 1023);
}

// the bits of the float strtof gives for td_s
unsigned fp_strtof_bits(const char *td_s, char **td_end) {
    return (unsigned)td_strto(td_s, td_end, 24, -126, 127);
}
#endif
