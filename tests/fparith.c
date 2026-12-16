// Arithmetic with constants of double and float for the folding of cbelle (double g = 1.0 / 3;), with the bits gcc
// gives, without floating point and with 32-bit int and unsigned only. It comes behind fpconv.c and uses its big
// integers (fp_mul_small, fp_bitlen, fp_shl, fp_cmp, fp_sub: 16-bit limbs in unsigned words, the lowest first).
//
// A double is a pair of words (hi with the sign, the exponent and the top 20 bits of the fraction; lo), a float one
// word. Rounding is to nearest, ties to even, also into subnormals; zeros keep their sign as in IEEE 754.
//
//     void fk_add(unsigned ahi, unsigned alo, unsigned bhi, unsigned blo, unsigned *rhi, unsigned *rlo);  a + b
//     void fk_sub(...), fk_mul(...), fk_div(...)  the same for a - b, a * b, a / b
//     int fk_compare(unsigned ahi, unsigned alo, unsigned bhi, unsigned blo);  -1, 0, 1; 2 if one is a NaN (-0 == 0)
//     unsigned fk_addf(unsigned a, unsigned b), fk_subf, fk_mulf, fk_divf;  float: the double result rounded to
//                  float once more, which is exact for + - * / (53 >= 2 * 24 + 2)
//     int fk_comparef(unsigned a, unsigned b);
//     void fk_from_i32(int x, unsigned *rhi, unsigned *rlo), fk_from_u32(unsigned x, ...),
//          fk_from_i64(unsigned xhi, unsigned xlo, ...), fk_from_u64(unsigned xhi, unsigned xlo, ...)  to double
//     unsigned fk_from_i32f(int x), fk_from_u32f(unsigned x), fk_from_i64f(xhi, xlo), fk_from_u64f(xhi, xlo)
//                  to float, rounded once from the exact integer
//     unsigned fk_to_float(unsigned hi, unsigned lo);   void fk_from_float(unsigned f, unsigned *rhi, unsigned *rlo);
//     int fk_to_i32(hi, lo); unsigned fk_to_u32(hi, lo); void fk_to_i64(hi, lo, *rhi, *rlo), fk_to_u64(...)
//     int fk_to_i32f(f) ... (the same from a float)   toward zero
//
// Out of range in a conversion to an integer (C leaves it undefined) gives what x86 gives: i32 0x80000000, i64
// 0x8000000000000000 (cvttsd2si: also for a NaN); u32 the low 32 bits of the i64 conversion (gcc on x64);
// u64 below 2^63 the i64 conversion, from 2^63 to below 2^64 exact, else 0x8000000000000000. A NaN that an operation
// makes is the default NaN of x86 (0xFFF80000 00000000, float 0xFFC00000); a NaN operand gives it too, and
// fk_to_float of a NaN keeps its sign and the top of its payload, quieted (as cvtsd2ss).

#define FK_LIMBS 12
#define FK_ZERO 0
#define FK_FINITE 1
#define FK_INF 2
#define FK_NAN 3

unsigned fk_am[FK_LIMBS];       // the significands of the operands and of the result (big integers)
unsigned fk_bm[FK_LIMBS];
unsigned fk_rm[FK_LIMBS];
unsigned fk_tm[FK_LIMBS];       // room for a division

// the 64 bits xhi:xlo into the big integer m: its length
int fk_load64(unsigned *m, unsigned xhi, unsigned xlo) {
    int len = 4;
    m[0] = xlo & 0xFFFF;
    m[1] = xlo >> 16;
    m[2] = xhi & 0xFFFF;
    m[3] = xhi >> 16;
    while (len > 0 && m[len - 1] == 0) len--;
    return len;
}

// the low 64 bits of the big integer m (length len) into *xhi, *xlo
void fk_get64(unsigned *m, int len, unsigned *xhi, unsigned *xlo) {
    unsigned w[4];
    int i;
    for (i = 0; i < 4; i++) w[i] = i < len ? m[i] : 0;
    *xlo = w[0] | (w[1] << 16);
    *xhi = w[2] | (w[3] << 16);
}

// the double hi, lo (dbl 1) or the float lo (dbl 0) taken apart: FK_ZERO, FK_FINITE, FK_INF or FK_NAN; *sign 0 or 1;
// a finite value is the integer m (length *len) times 2^*e
int fk_unpack(unsigned hi, unsigned lo, int dbl, unsigned *m, int *len, int *e, int *sign) {
    unsigned ex, fhi, flo;
    *len = 0;
    *e = 0;
    if (dbl) {
        *sign = hi >> 31;
        ex = (hi >> 20) & 0x7FF;
        fhi = hi & 0xFFFFF;
        flo = lo;
        if (ex == 0x7FF) return (fhi | flo) != 0 ? FK_NAN : FK_INF;
        if (ex == 0) {
            if ((fhi | flo) == 0) return FK_ZERO;
            *e = -1074;
        } else {
            fhi = fhi | 0x100000;
            *e = (int)ex - 1075;
        }
    } else {
        *sign = lo >> 31;
        ex = (lo >> 23) & 0xFF;
        fhi = 0;
        flo = lo & 0x7FFFFF;
        if (ex == 0xFF) return flo != 0 ? FK_NAN : FK_INF;
        if (ex == 0) {
            if (flo == 0) return FK_ZERO;
            *e = -149;
        } else {
            flo = flo | 0x800000;
            *e = (int)ex - 150;
        }
    }
    *len = fk_load64(m, fhi, flo);
    return FK_FINITE;
}

// 1 if one of the lowest k bits of m (length len) is not 0
int fk_low_bits(unsigned *m, int len, int k) {
    int i;
    for (i = 0; i < len && k > 0; i++) {
        if (k >= 16) {
            if (m[i] != 0) return 1;
        } else if ((m[i] & ((1u << k) - 1)) != 0) {
            return 1;
        }
        k = k - 16;
    }
    return 0;
}

// m >> k in place (the bits below fall out): the new length
int fk_shr(unsigned *m, int len, int k) {
    int words = k >> 4, bits = k & 15, i, nlen;
    if (k <= 0) return len;
    if (words >= len) return 0;
    nlen = len - words;
    for (i = 0; i < nlen; i++) m[i] = m[i + words];
    if (bits != 0) {
        for (i = 0; i < nlen; i++) {
            unsigned up = i + 1 < nlen ? m[i + 1] : 0;
            m[i] = ((m[i] >> bits) | (up << (16 - bits))) & 0xFFFF;
        }
    }
    while (nlen > 0 && m[nlen - 1] == 0) nlen--;
    return nlen;
}

// m >> k in place, a 1 in the lowest bit if a bit that is not 0 fell out (it stands for the rest, far below the bit
// where the result is rounded): the new length
int fk_shr_jam(unsigned *m, int len, int k) {
    int lost = fk_low_bits(m, len, k);
    len = fk_shr(m, len, k);
    if (lost) {
        if (len == 0) {
            m[0] = 0;
            len = 1;
        }
        m[0] = m[0] | 1;
    }
    return len;
}

// a plus b into a: the new length
int fk_add_big(unsigned *a, int alen, unsigned *b, int blen) {
    unsigned carry = 0;
    int i, n = alen > blen ? alen : blen;
    for (i = 0; i < n; i++) {
        unsigned t = carry;
        if (i < alen) t = t + a[i];
        if (i < blen) t = t + b[i];
        a[i] = t & 0xFFFF;
        carry = t >> 16;
    }
    if (carry != 0) {
        a[n] = carry;
        n++;
    }
    return n;
}

// the value (-1)^sign * m * 2^e (m of length len, changed) rounded to a double (dbl 1: into *rhi, *rlo) or a float
// (dbl 0: into *rlo, *rhi 0)
void fk_pack(int sign, unsigned *m, int len, int e, int dbl, unsigned *rhi, unsigned *rlo) {
    int prec = dbl ? 53 : 24, emin = dbl ? -1022 : -126, emax = dbl ? 1023 : 127;
    int L, top, nbits, shift, round = 0, sticky = 0;
    unsigned mhi, mlo, shi = sign ? 0x80000000 : 0;
    *rhi = 0;
    *rlo = 0;
    L = fp_bitlen(m, len);
    if (L == 0) {
        if (dbl) *rhi = shi;
        else *rlo = shi;
        return;
    }
    top = e + L - 1;                    // the exponent of the highest bit
    if (top > emax) {
        if (dbl) *rhi = shi | 0x7FF00000;
        else *rlo = shi | 0x7F800000;
        return;
    }
    nbits = prec;                       // the bits the format keeps at this exponent
    if (top < emin) nbits = prec - (emin - top);
    if (nbits < 0) {
        if (dbl) *rhi = shi;
        else *rlo = shi;
        return;
    }
    shift = L - nbits;
    if (shift <= 0) {
        len = fp_shl(m, len, -shift);
    } else {
        round = (m[(shift - 1) >> 4] >> ((shift - 1) & 15)) & 1;    // the bit below the last one kept
        sticky = fk_low_bits(m, len, shift - 1);                     // and the bits below that
        len = fk_shr(m, len, shift);
    }
    fk_get64(m, len, &mhi, &mlo);
    if (round && (sticky || (mlo & 1))) {
        mlo++;
        if (mlo == 0) mhi++;
    }
    if (dbl) {
        // a subnormal is its significand, a normal number puts (exponent + 1022) above it (its leading 1 adds the
        // last 1); a significand rounded up to 2^53 moves to the next exponent, up to infinity
        if (top >= emin) mhi = mhi + ((unsigned)(top + 1022) << 20);
        if (mhi >= 0x7FF00000) {
            mhi = 0x7FF00000;
            mlo = 0;
        }
        *rhi = shi | mhi;
        *rlo = mlo;
    } else {
        if (top >= emin) mlo = mlo + ((unsigned)(top + 126) << 23);
        if (mlo >= 0x7F800000) mlo = 0x7F800000;
        *rlo = shi | mlo;
    }
}

// the default NaN of x86 as a double
void fk_nan(unsigned *rhi, unsigned *rlo) {
    *rhi = 0xFFF80000;
    *rlo = 0;
}

// a + b, or a - b with negb 1 (b with its sign turned)
void fk_addsub(unsigned ahi, unsigned alo, unsigned bhi, unsigned blo, int negb, unsigned *rhi, unsigned *rlo) {
    int ca, cb, la, lb, ea, eb, sa, sb, d, c, e, sign;
    ca = fk_unpack(ahi, alo, 1, fk_am, &la, &ea, &sa);
    cb = fk_unpack(bhi, blo, 1, fk_bm, &lb, &eb, &sb);
    if (negb) sb = 1 - sb;
    if (ca == FK_NAN || cb == FK_NAN || (ca == FK_INF && cb == FK_INF && sa != sb)) {
        fk_nan(rhi, rlo);
        return;
    }
    if (ca == FK_INF || cb == FK_INF) {
        sign = ca == FK_INF ? sa : sb;
        *rhi = (sign ? 0x80000000 : 0) | 0x7FF00000;
        *rlo = 0;
        return;
    }
    if (ca == FK_ZERO && cb == FK_ZERO) {
        *rhi = sa && sb ? 0x80000000 : 0;       // -0 + -0 is -0, else +0
        *rlo = 0;
        return;
    }
    if (cb == FK_ZERO) {
        fk_pack(sa, fk_am, la, ea, 1, rhi, rlo);
        return;
    }
    if (ca == FK_ZERO) {
        fk_pack(sb, fk_bm, lb, eb, 1, rhi, rlo);
        return;
    }
    // A the operand with the larger exponent, shifted left up to 64 bits onto the exponent of B; B shifted right
    // beyond that, its lost bits a 1 at the bottom (more than 60 bits under the rounding of the result)
    if (ea < eb) {
        int t;
        unsigned w;
        int i;
        for (i = 0; i < FK_LIMBS; i++) {
            w = fk_am[i];
            fk_am[i] = fk_bm[i];
            fk_bm[i] = w;
        }
        t = la; la = lb; lb = t;
        t = ea; ea = eb; eb = t;
        t = sa; sa = sb; sb = t;
    }
    d = ea - eb;
    if (d <= 64) {
        la = fp_shl(fk_am, la, d);
        e = eb;
    } else {
        la = fp_shl(fk_am, la, 64);
        lb = fk_shr_jam(fk_bm, lb, d - 64);
        e = ea - 64;
    }
    if (sa == sb) {
        la = fk_add_big(fk_am, la, fk_bm, lb);
        fk_pack(sa, fk_am, la, e, 1, rhi, rlo);
        return;
    }
    c = fp_cmp(fk_am, la, fk_bm, lb);
    if (c == 0) {
        *rhi = 0;                               // x - x is +0
        *rlo = 0;
        return;
    }
    if (c > 0) {
        la = fp_sub(fk_am, la, fk_bm, lb);
        fk_pack(sa, fk_am, la, e, 1, rhi, rlo);
    } else {
        lb = fp_sub(fk_bm, lb, fk_am, la);
        fk_pack(sb, fk_bm, lb, e, 1, rhi, rlo);
    }
}

// a + b of two doubles
void fk_add(unsigned ahi, unsigned alo, unsigned bhi, unsigned blo, unsigned *rhi, unsigned *rlo) {
    fk_addsub(ahi, alo, bhi, blo, 0, rhi, rlo);
}

// a - b of two doubles
void fk_sub(unsigned ahi, unsigned alo, unsigned bhi, unsigned blo, unsigned *rhi, unsigned *rlo) {
    fk_addsub(ahi, alo, bhi, blo, 1, rhi, rlo);
}

// a * b of two doubles
void fk_mul(unsigned ahi, unsigned alo, unsigned bhi, unsigned blo, unsigned *rhi, unsigned *rlo) {
    int ca, cb, la, lb, ea, eb, sa, sb, i, j, len;
    unsigned shi;
    ca = fk_unpack(ahi, alo, 1, fk_am, &la, &ea, &sa);
    cb = fk_unpack(bhi, blo, 1, fk_bm, &lb, &eb, &sb);
    shi = sa != sb ? 0x80000000 : 0;
    if (ca == FK_NAN || cb == FK_NAN || (ca == FK_INF && cb == FK_ZERO) || (ca == FK_ZERO && cb == FK_INF)) {
        fk_nan(rhi, rlo);
        return;
    }
    *rlo = 0;
    if (ca == FK_INF || cb == FK_INF) {
        *rhi = shi | 0x7FF00000;
        return;
    }
    if (ca == FK_ZERO || cb == FK_ZERO) {
        *rhi = shi;
        return;
    }
    // the product of the significands, limb by limb (a limb times a limb plus two limbs fits in 32 bits)
    for (i = 0; i < FK_LIMBS; i++) fk_rm[i] = 0;
    for (i = 0; i < la; i++) {
        unsigned carry = 0;
        for (j = 0; j < lb; j++) {
            unsigned t = fk_am[i] * fk_bm[j] + fk_rm[i + j] + carry;
            fk_rm[i + j] = t & 0xFFFF;
            carry = t >> 16;
        }
        fk_rm[i + lb] = carry;
    }
    len = la + lb;
    while (len > 0 && fk_rm[len - 1] == 0) len--;
    fk_pack(sa != sb, fk_rm, len, ea + eb, 1, rhi, rlo);
}

// a / b of two doubles
void fk_div(unsigned ahi, unsigned alo, unsigned bhi, unsigned blo, unsigned *rhi, unsigned *rlo) {
    int ca, cb, la, lb, ea, eb, sa, sb, s, i, qlen, rlen, bits;
    unsigned shi;
    ca = fk_unpack(ahi, alo, 1, fk_am, &la, &ea, &sa);
    cb = fk_unpack(bhi, blo, 1, fk_bm, &lb, &eb, &sb);
    shi = sa != sb ? 0x80000000 : 0;
    if (ca == FK_NAN || cb == FK_NAN || (ca == FK_INF && cb == FK_INF) || (ca == FK_ZERO && cb == FK_ZERO)) {
        fk_nan(rhi, rlo);
        return;
    }
    *rlo = 0;
    if (ca == FK_INF || cb == FK_ZERO) {
        *rhi = shi | 0x7FF00000;
        return;
    }
    if (ca == FK_ZERO || cb == FK_INF) {
        *rhi = shi;
        return;
    }
    // the quotient of A << s by B with at least 56 bits, bit by bit; a remainder is a 1 at its bottom
    s = fp_bitlen(fk_bm, lb) - fp_bitlen(fk_am, la) + 56;
    la = fp_shl(fk_am, la, s);
    bits = fp_bitlen(fk_am, la);
    qlen = 0;
    rlen = 0;
    for (i = bits - 1; i >= 0; i--) {
        unsigned bit = (fk_am[i >> 4] >> (i & 15)) & 1;
        unsigned q = 0;
        rlen = fp_mul_small(fk_tm, rlen, 2, bit);
        if (fp_cmp(fk_tm, rlen, fk_bm, lb) >= 0) {
            rlen = fp_sub(fk_tm, rlen, fk_bm, lb);
            q = 1;
        }
        qlen = fp_mul_small(fk_rm, qlen, 2, q);
    }
    if (rlen != 0) {
        if (qlen == 0) {
            fk_rm[0] = 0;
            qlen = 1;
        }
        fk_rm[0] = fk_rm[0] | 1;
    }
    fk_pack(sa != sb, fk_rm, qlen, ea - eb - s, 1, rhi, rlo);
}

// a compared with b (doubles): -1, 0 or 1 as a is below, equal to or above b; 2 if one of them is a NaN
int fk_compare(unsigned ahi, unsigned alo, unsigned bhi, unsigned blo) {
    unsigned ma = ahi & 0x7FFFFFFF, mb = bhi & 0x7FFFFFFF;
    int c;
    if (ma > 0x7FF00000 || (ma == 0x7FF00000 && alo != 0)) return 2;
    if (mb > 0x7FF00000 || (mb == 0x7FF00000 && blo != 0)) return 2;
    if ((ma | alo | mb | blo) == 0) return 0;                       // -0 == +0
    if ((ahi >> 31) != (bhi >> 31)) return (ahi >> 31) ? -1 : 1;
    c = 0;
    if (ma != mb) c = ma < mb ? -1 : 1;
    else if (alo != blo) c = alo < blo ? -1 : 1;
    return (ahi >> 31) ? -c : c;
}

// the 64-bit integer xhi:xlo (signed with sgn 1) as a double (dbl 1) or a float (dbl 0), rounded once
void fk_from64(unsigned xhi, unsigned xlo, int sgn, int dbl, unsigned *rhi, unsigned *rlo) {
    int neg = 0, len;
    if (sgn && (xhi >> 31)) {
        neg = 1;
        xhi = ~xhi;
        xlo = ~xlo + 1;
        if (xlo == 0) xhi++;
    }
    len = fk_load64(fk_rm, xhi, xlo);
    fk_pack(neg, fk_rm, len, 0, dbl, rhi, rlo);
}

void fk_from_i32(int x, unsigned *rhi, unsigned *rlo) {
    fk_from64(x < 0 ? 0xFFFFFFFF : 0, (unsigned)x, 1, 1, rhi, rlo);
}

void fk_from_u32(unsigned x, unsigned *rhi, unsigned *rlo) {
    fk_from64(0, x, 0, 1, rhi, rlo);
}

void fk_from_i64(unsigned xhi, unsigned xlo, unsigned *rhi, unsigned *rlo) {
    fk_from64(xhi, xlo, 1, 1, rhi, rlo);
}

void fk_from_u64(unsigned xhi, unsigned xlo, unsigned *rhi, unsigned *rlo) {
    fk_from64(xhi, xlo, 0, 1, rhi, rlo);
}

unsigned fk_from_i32f(int x) {
    unsigned hi, lo;
    fk_from64(x < 0 ? 0xFFFFFFFF : 0, (unsigned)x, 1, 0, &hi, &lo);
    return lo;
}

unsigned fk_from_u32f(unsigned x) {
    unsigned hi, lo;
    fk_from64(0, x, 0, 0, &hi, &lo);
    return lo;
}

unsigned fk_from_i64f(unsigned xhi, unsigned xlo) {
    unsigned hi, lo;
    fk_from64(xhi, xlo, 1, 0, &hi, &lo);
    return lo;
}

unsigned fk_from_u64f(unsigned xhi, unsigned xlo) {
    unsigned hi, lo;
    fk_from64(xhi, xlo, 0, 0, &hi, &lo);
    return lo;
}

// the double hi, lo as a float, rounded to nearest even (also into subnormals)
unsigned fk_to_float(unsigned hi, unsigned lo) {
    int c, len, e, sign;
    unsigned rhi, rlo;
    c = fk_unpack(hi, lo, 1, fk_rm, &len, &e, &sign);
    if (c == FK_NAN) return (hi & 0x80000000) | 0x7FC00000 | ((hi & 0xFFFFF) << 3) | (lo >> 29);
    if (c == FK_INF) return (hi & 0x80000000) | 0x7F800000;
    fk_pack(sign, fk_rm, len, e, 0, &rhi, &rlo);
    return rlo;
}

// the float f as a double (exact)
void fk_from_float(unsigned f, unsigned *rhi, unsigned *rlo) {
    int c, len, e, sign;
    c = fk_unpack(0, f, 0, fk_rm, &len, &e, &sign);
    *rlo = 0;
    if (c == FK_NAN) {
        *rhi = (f & 0x80000000) | 0x7FF80000 | ((f & 0x7FFFFF) >> 3);
        *rlo = f << 29;
        return;
    }
    if (c == FK_INF) {
        *rhi = (f & 0x80000000) | 0x7FF00000;
        return;
    }
    fk_pack(sign, fk_rm, len, e, 1, rhi, rlo);
}

// the double hi, lo toward zero as a 64-bit integer: *rhi, *rlo its magnitude, *neg its sign; 1 if it fits in 64
// bits, 0 if not (or a NaN or an infinity)
int fk_trunc64(unsigned hi, unsigned lo, unsigned *rhi, unsigned *rlo, int *neg) {
    int c, len, e;
    c = fk_unpack(hi, lo, 1, fk_rm, &len, &e, neg);
    *rhi = 0;
    *rlo = 0;
    if (c == FK_NAN || c == FK_INF) return 0;
    if (c == FK_ZERO) return 1;
    if (e >= 0) {
        if (fp_bitlen(fk_rm, len) + e > 64) return 0;
        len = fp_shl(fk_rm, len, e);
    } else {
        len = fk_shr(fk_rm, len, -e);
    }
    fk_get64(fk_rm, len, rhi, rlo);
    return 1;
}

// the double toward zero as a signed 64-bit integer (out of range: 0x8000000000000000)
void fk_to_i64(unsigned hi, unsigned lo, unsigned *rhi, unsigned *rlo) {
    unsigned mhi, mlo;
    int neg;
    int ok = fk_trunc64(hi, lo, &mhi, &mlo, &neg);
    if (!ok || ((mhi >> 31) && !(neg && mhi == 0x80000000 && mlo == 0))) {
        *rhi = 0x80000000;
        *rlo = 0;
        return;
    }
    if (neg) {
        mhi = ~mhi;
        mlo = ~mlo + 1;
        if (mlo == 0) mhi++;
    }
    *rhi = mhi;
    *rlo = mlo;
}

// the double toward zero as an unsigned 64-bit integer (below 2^63 as fk_to_i64, from 2^64 0x8000000000000000)
void fk_to_u64(unsigned hi, unsigned lo, unsigned *rhi, unsigned *rlo) {
    unsigned mhi, mlo;
    int neg;
    int ok = fk_trunc64(hi, lo, &mhi, &mlo, &neg);
    if (ok && !neg && (mhi >> 31)) {
        *rhi = mhi;
        *rlo = mlo;
        return;
    }
    fk_to_i64(hi, lo, rhi, rlo);
}

// the double toward zero as an int (out of range: 0x80000000)
int fk_to_i32(unsigned hi, unsigned lo) {
    unsigned mhi, mlo;
    int neg;
    int ok = fk_trunc64(hi, lo, &mhi, &mlo, &neg);
    if (!ok || mhi != 0 || mlo > 0x80000000 || (mlo == 0x80000000 && !neg)) return (int)0x80000000;
    return neg ? (int)(0 - mlo) : (int)mlo;
}

// the double toward zero as an unsigned (out of range: the low 32 bits of fk_to_i64)
unsigned fk_to_u32(unsigned hi, unsigned lo) {
    unsigned rhi, rlo;
    fk_to_i64(hi, lo, &rhi, &rlo);
    return rlo;
}

// the same for floats: each one goes through the double it is exactly
unsigned fk_floatop(unsigned a, unsigned b, int op) {
    unsigned ahi, alo, bhi, blo, rhi, rlo;
    fk_from_float(a, &ahi, &alo);
    fk_from_float(b, &bhi, &blo);
    if (op == 0) fk_add(ahi, alo, bhi, blo, &rhi, &rlo);
    else if (op == 1) fk_sub(ahi, alo, bhi, blo, &rhi, &rlo);
    else if (op == 2) fk_mul(ahi, alo, bhi, blo, &rhi, &rlo);
    else fk_div(ahi, alo, bhi, blo, &rhi, &rlo);
    if (fk_compare(rhi, rlo, rhi, rlo) == 2) return 0xFFC00000;   // the default NaN of x86 as a float
    return fk_to_float(rhi, rlo);
}

unsigned fk_addf(unsigned a, unsigned b) { return fk_floatop(a, b, 0); }
unsigned fk_subf(unsigned a, unsigned b) { return fk_floatop(a, b, 1); }
unsigned fk_mulf(unsigned a, unsigned b) { return fk_floatop(a, b, 2); }
unsigned fk_divf(unsigned a, unsigned b) { return fk_floatop(a, b, 3); }

int fk_comparef(unsigned a, unsigned b) {
    unsigned ahi, alo, bhi, blo;
    fk_from_float(a, &ahi, &alo);
    fk_from_float(b, &bhi, &blo);
    return fk_compare(ahi, alo, bhi, blo);
}

int fk_to_i32f(unsigned f) {
    unsigned hi, lo;
    fk_from_float(f, &hi, &lo);
    return fk_to_i32(hi, lo);
}

unsigned fk_to_u32f(unsigned f) {
    unsigned hi, lo;
    fk_from_float(f, &hi, &lo);
    return fk_to_u32(hi, lo);
}

void fk_to_i64f(unsigned f, unsigned *rhi, unsigned *rlo) {
    unsigned hi, lo;
    fk_from_float(f, &hi, &lo);
    fk_to_i64(hi, lo, rhi, rlo);
}

void fk_to_u64f(unsigned f, unsigned *rhi, unsigned *rlo) {
    unsigned hi, lo;
    fk_from_float(f, &hi, &lo);
    fk_to_u64(hi, lo, rhi, rlo);
}
