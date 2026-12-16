// The text of a C floating literal into the bits of a double or a float (IEEE 754, rounded to nearest, ties to even,
// as gcc and the strtod of glibc give them), without floating point and with 32-bit int and unsigned only (for the
// lexer of cbelle.c, which also runs where there is no long long: linux-arm, WebAssembly).
//
//     int fp_to_double(char *s, int len, unsigned *hi, unsigned *lo);
//     int fp_to_float(char *s, int len, unsigned *bits);
//
// s, len: the literal without its suffix (f, F, l, L): decimal (1.5, .5, 1., 1e10, 2.5E-3) or hexadecimal of C99
// (0x1.8p3, 0X.Cp-2, the p part may be missing). They give 1, or 0 if the text is not such a literal (the bits are
// then those of what was read up to there). A float is rounded from the exact value, not from a double.
//
// How: the digits are a big integer D and the literal is D * 10^E (decimal) or D * 2^E (hex). With 10^E = 5^E * 2^E
// the value is N / M * 2^B with big integers N and M (one of them a power of 5, the other D). M is shifted against N
// until N / M lies in [1, 2); then the bits of the quotient come one by one by compare, subtract and shift, as many as
// the precision has at that exponent (fewer for a subnormal), one more to round, and a remainder that is not 0 is the
// sticky bit. A decimal keeps at most FP_DIGITS significant digits: a digit 1 behind them stands for any further digit
// that is not 0, which rounds the same (a halfway point of a double has at most 767 significant digits). Exponents
// far out of range give infinity or 0 before any big number is made.
//
// The big integers are arrays of 16-bit limbs in unsigned words, the lowest first (a limb times a limb fits in 32
// bits); a length counts the limbs in use, the highest of them not 0.

#define FP_DIGITS 800
#define FP_HEXDIGITS 30
#define FP_LIMBS 320

char fp_dig[FP_DIGITS + 2];     // the significant digits, the first not 0 (values 0 .. 9 or 0 .. 15)
int fp_ndig;                    // how many
int fp_exp;                     // the literal is the digits as an integer times 10^fp_exp (hex: 2^fp_exp)
int fp_hex;                     // 1 for a hexadecimal literal
unsigned fp_n[FP_LIMBS];        // the numerator N
int fp_nlen;
unsigned fp_m[FP_LIMBS];        // the denominator M
int fp_mlen;
unsigned fp_mant_hi;            // the result of fp_round: the significand (bits 63 .. 32 and 31 .. 0)
unsigned fp_mant_lo;
int fp_e2;                      // and the exponent: the value is in [2^fp_e2, 2^(fp_e2 + 1)) before rounding

// a times k plus add (k, add below 65536) in place: the new length
int fp_mul_small(unsigned *a, int len, unsigned k, unsigned add) {
    unsigned carry = add;
    int i;
    for (i = 0; i < len; i++) {
        unsigned t = a[i] * k + carry;
        a[i] = t & 0xFFFF;
        carry = t >> 16;
    }
    while (carry != 0) {
        a[len] = carry & 0xFFFF;
        carry = carry >> 16;
        len++;
    }
    return len;
}

// the number of bits of a (0 for 0)
int fp_bitlen(unsigned *a, int len) {
    int bits;
    unsigned top;
    if (len == 0) return 0;
    bits = (len - 1) * 16;
    top = a[len - 1];
    while (top != 0) {
        bits++;
        top = top >> 1;
    }
    return bits;
}

// a shifted left by k bits in place: the new length
int fp_shl(unsigned *a, int len, int k) {
    int words = k >> 4;
    int bits = k & 15;
    int i;
    if (len == 0) return 0;
    if (bits != 0) {
        unsigned carry = 0;
        for (i = 0; i < len; i++) {
            unsigned t = (a[i] << bits) | carry;
            a[i] = t & 0xFFFF;
            carry = t >> 16;
        }
        if (carry != 0) {
            a[len] = carry;
            len++;
        }
    }
    if (words != 0) {
        for (i = len - 1; i >= 0; i--) a[i + words] = a[i];
        for (i = 0; i < words; i++) a[i] = 0;
        len = len + words;
    }
    return len;
}

// -1, 0 or 1 as a is below, equal to or above b
int fp_cmp(unsigned *a, int alen, unsigned *b, int blen) {
    int i;
    if (alen != blen) return alen < blen ? -1 : 1;
    for (i = alen - 1; i >= 0; i--) {
        if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
    }
    return 0;
}

// a minus b in place (a not below b): the new length
int fp_sub(unsigned *a, int alen, unsigned *b, int blen) {
    unsigned borrow = 0;
    int i;
    for (i = 0; i < alen; i++) {
        unsigned t = a[i] - borrow;
        if (i < blen) t = t - b[i];
        a[i] = t & 0xFFFF;
        borrow = (t >> 16) & 1;
    }
    while (alen > 0 && a[alen - 1] == 0) alen--;
    return alen;
}

// a times 5^k in place: the new length
int fp_mul_pow5(unsigned *a, int len, int k) {
    while (k >= 6) {
        len = fp_mul_small(a, len, 15625, 0);
        k = k - 6;
    }
    while (k > 0) {
        len = fp_mul_small(a, len, 5, 0);
        k--;
    }
    return len;
}

// the value of the hex digit c, -1 if c is none
int fp_hexval(int c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// s, len into fp_dig, fp_ndig, fp_exp and fp_hex: 1 if all of it is a literal, 0 if not
int fp_parse(char *s, int len) {
    int i = 0, point = 0, sticky = 0, any = 0, base = 10, step = 1, keep = FP_DIGITS;
    int v, eneg = 0, eval = 0, edigits = 0;
    fp_ndig = 0;
    fp_exp = 0;
    fp_hex = 0;
    if (len >= 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        fp_hex = 1;
        base = 16;
        step = 4;
        keep = FP_HEXDIGITS;
        i = 2;
    }
    while (i < len) {
        int c = s[i];
        if (c == '.') {
            if (point) return 0;
            point = 1;
            i++;
            continue;
        }
        v = fp_hexval(c);
        if (v < 0 || v >= base) break;
        any = 1;
        i++;
        if (fp_ndig == 0 && v == 0) {
            if (point) fp_exp = fp_exp - step;      // a leading zero behind the point
            continue;
        }
        if (fp_ndig < keep) {
            fp_dig[fp_ndig] = v;
            fp_ndig++;
            if (point) fp_exp = fp_exp - step;
        } else {
            if (v != 0) sticky = 1;
            if (!point) fp_exp = fp_exp + step;     // a digit left out in front of the point
        }
    }
    if (!any) return 0;
    if (i < len && (s[i] == 'e' || s[i] == 'E' || s[i] == 'p' || s[i] == 'P')) {
        if ((s[i] == 'p' || s[i] == 'P') != fp_hex) return 0;
        i++;
        if (i < len && (s[i] == '+' || s[i] == '-')) {
            eneg = s[i] == '-';
            i++;
        }
        while (i < len && s[i] >= '0' && s[i] <= '9') {
            if (eval < 100000000) eval = eval * 10 + s[i] - '0';
            edigits++;
            i++;
        }
        if (edigits == 0) return 0;
    }
    if (eneg) fp_exp = fp_exp - eval;
    else fp_exp = fp_exp + eval;
    // trailing zeros into the exponent; not when digits were left out: the digit for them comes right behind
    if (!fp_hex && !sticky) {
        while (fp_ndig > 0 && fp_dig[fp_ndig - 1] == 0) {
            fp_ndig--;
            fp_exp++;
        }
    }
    if (sticky) {
        fp_dig[fp_ndig] = 1;
        fp_ndig++;
        fp_exp = fp_exp - step;
    }
    return i == len;
}

// the parsed literal rounded to prec bits of significand with the smallest normal exponent emin and the largest
// emax: 0 for zero, 2 for infinity, 1 for a number in fp_mant_hi, fp_mant_lo and fp_e2 (the significand is an
// integer; for a normal number prec bits long, else shorter, it may also have become 2^prec by rounding)
int fp_round(int prec, int emin, int emax) {
    int i, e, b2, nbits, bit, round;
    if (fp_ndig == 0) return 0;
    fp_mant_hi = 0;
    fp_mant_lo = 0;
    // ranges where no big number is needed: the value is in [base^(ndig - 1 + exp), base^(ndig + exp))
    if (fp_hex) {
        if ((fp_ndig - 1) * 4 + fp_exp > emax + 1) return 2;
        if (fp_ndig * 4 + fp_exp < emin - prec - 1) return 0;
    } else {
        if (fp_ndig - 1 + fp_exp > 310) return 2;       // 1e310 is above DBL_MAX
        if (fp_ndig + fp_exp < -325) return 0;          // 1e-325 is below half of the smallest subnormal
    }
    // N = the digits, M = 1, the value N / M * 2^b2
    fp_nlen = 0;
    if (fp_hex) {
        for (i = 0; i < fp_ndig; i++) fp_nlen = fp_mul_small(fp_n, fp_nlen, 16, fp_dig[i]);
    } else {
        i = 0;
        while (i + 4 <= fp_ndig) {
            fp_nlen = fp_mul_small(fp_n, fp_nlen, 10000,
                                   fp_dig[i] * 1000 + fp_dig[i + 1] * 100 + fp_dig[i + 2] * 10 + fp_dig[i + 3]);
            i = i + 4;
        }
        while (i < fp_ndig) {
            fp_nlen = fp_mul_small(fp_n, fp_nlen, 10, fp_dig[i]);
            i++;
        }
    }
    fp_m[0] = 1;
    fp_mlen = 1;
    b2 = fp_exp;
    if (!fp_hex) {
        if (fp_exp > 0) fp_nlen = fp_mul_pow5(fp_n, fp_nlen, fp_exp);
        else fp_mlen = fp_mul_pow5(fp_m, fp_mlen, -fp_exp);
    }
    // N / M into [1, 2): e is the exponent of its highest bit
    e = fp_bitlen(fp_n, fp_nlen) - fp_bitlen(fp_m, fp_mlen);
    if (e > 0) fp_mlen = fp_shl(fp_m, fp_mlen, e);
    else fp_nlen = fp_shl(fp_n, fp_nlen, -e);
    if (fp_cmp(fp_n, fp_nlen, fp_m, fp_mlen) < 0) {
        fp_nlen = fp_shl(fp_n, fp_nlen, 1);
        e--;
    }
    e = e + b2;
    fp_e2 = e;
    if (e > emax) return 2;
    nbits = prec;                       // the bits down to the last one the format keeps at this exponent
    if (e < emin) nbits = prec - (emin - e);
    if (nbits < 0) return 0;            // below half of the smallest subnormal
    round = 0;
    for (i = 0; i <= nbits; i++) {
        bit = 0;
        if (fp_cmp(fp_n, fp_nlen, fp_m, fp_mlen) >= 0) {
            fp_nlen = fp_sub(fp_n, fp_nlen, fp_m, fp_mlen);
            bit = 1;
        }
        if (i < nbits) {
            fp_mant_hi = (fp_mant_hi << 1) | (fp_mant_lo >> 31);
            fp_mant_lo = (fp_mant_lo << 1) | bit;
        } else {
            round = bit;
        }
        if (fp_nlen != 0) fp_nlen = fp_shl(fp_n, fp_nlen, 1);
    }
    // round to nearest, ties to even: the rest of N is the sticky bit
    if (round && (fp_nlen != 0 || (fp_mant_lo & 1))) {
        fp_mant_lo++;
        if (fp_mant_lo == 0) fp_mant_hi++;
    }
    if (fp_mant_hi == 0 && fp_mant_lo == 0) return 0;
    return 1;
}

// the literal s, len as a double: its bits in hi (sign, exponent, top of the fraction) and lo; 1 if s is a literal
int fp_to_double(char *s, int len, unsigned *hi, unsigned *lo) {
    int ok = fp_parse(s, len);
    int r = fp_round(53, -1022, 1023);
    *hi = 0;
    *lo = 0;
    if (r == 2) {
        *hi = 0x7FF00000;
    } else if (r == 1) {
        // a subnormal is its significand; a normal number puts (exponent + 1022) above it: the leading 1 adds the
        // last 1 of the biased exponent, and a significand rounded up to 2^53 the next exponent
        *hi = fp_mant_hi;
        *lo = fp_mant_lo;
        if (fp_e2 >= -1022) *hi = *hi + ((unsigned)(fp_e2 + 1022) << 20);
        if (*hi >= 0x7FF00000) {
            *hi = 0x7FF00000;
            *lo = 0;
        }
    }
    return ok;
}

// the literal s, len as a float: its bits in bits; 1 if s is a literal
int fp_to_float(char *s, int len, unsigned *bits) {
    int ok = fp_parse(s, len);
    int r = fp_round(24, -126, 127);
    *bits = 0;
    if (r == 2) {
        *bits = 0x7F800000;
    } else if (r == 1) {
        *bits = fp_mant_lo;
        if (fp_e2 >= -126) *bits = *bits + ((unsigned)(fp_e2 + 126) << 23);
        if (*bits >= 0x7F800000) *bits = 0x7F800000;
    }
    return ok;
}

#ifdef FPCONV_MAIN
#include <stdio.h>

char fp_line[8192];

// each line of stdin a literal: "text double_hi_lo float_bits" in hex, "bad" behind a line that is no literal
int main() {
    char *line = fp_line;
    unsigned hi, lo, fb;
    while (fgets(line, sizeof fp_line, stdin)) {
        int n = 0, ok1, ok2;
        while (line[n] != 0 && line[n] != '\n' && line[n] != '\r') n++;
        line[n] = 0;
        if (n == 0) continue;
        ok1 = fp_to_double(line, n, &hi, &lo);
        ok2 = fp_to_float(line, n, &fb);
        printf("%s %08x%08x %08x%s\n", line, hi, lo, fb, ok1 && ok2 ? "" : " bad");
    }
    return 0;
}
#endif
