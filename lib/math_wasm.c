// The functions of C89 in <math.h> on wasm32-wasi (WASI has no libm), written in cBelle: sqrt, fabs, floor and ceil
// are instructions of wasm (wasm_f64_sqrt ..., built into cbelle); fmod, frexp, ldexp and modf work on the bits
// (exact); exp, log, pow, log10 compute with two doubles (a double-double: hi + lo, about 100 bits) and round once at
// the end, so an exact result (pow(2.0, 10.0), pow(16.0, 0.5), exp(0.0)) comes out exact and the others are within
// about one unit in the last place; sin, cos, tan reduce by pi/2 in three parts (exact up to about 2^19 pi/2, less
// above), asin, acos, atan, atan2, sinh, cosh, tanh and hypot are built on them. Included by math.h after math.c.
// The names of the helpers and globals begin with mt_.

double wasm_f64_sqrt(double mt_x);
double wasm_f64_floor(double mt_x);
double wasm_f64_ceil(double mt_x);
double wasm_f64_abs(double mt_x);

double sqrt(double mt_x) {
    return wasm_f64_sqrt(mt_x);
}

double floor(double mt_x) {
    return wasm_f64_floor(mt_x);
}

double ceil(double mt_x) {
    return wasm_f64_ceil(mt_x);
}

double fabs(double mt_x) {
    return wasm_f64_abs(mt_x);
}

// 2^n as a double, n from -1022 to 1023
double mt_two_to(int mt_n) {
    return mt_double_of((unsigned long long)(mt_n + 1023) << 52);
}

double ldexp(double mt_x, int mt_n) {
    if (mt_n > 1023) {
        mt_x = mt_x * mt_two_to(1023);
        mt_n = mt_n - 1023;
        if (mt_n > 1023) {
            mt_x = mt_x * mt_two_to(1023);
            mt_n = mt_n - 1023;
            if (mt_n > 1023)
                mt_n = 1023;
        }
    } else if (mt_n < -1022) {
        // 2^-1022 * 2^53 per step: the result rounds once, at the last multiplication
        mt_x = mt_x * mt_two_to(-969);
        mt_n = mt_n + 969;
        if (mt_n < -1022) {
            mt_x = mt_x * mt_two_to(-969);
            mt_n = mt_n + 969;
            if (mt_n < -1022)
                mt_n = -1022;
        }
    }
    return mt_x * mt_two_to(mt_n);
}

double frexp(double mt_x, int *mt_e) {
    unsigned long long mt_u = mt_bits_of(mt_x);
    int mt_ex = (int)((mt_u >> 52) & 0x7FF);
    if (mt_ex == 0) {
        if (mt_x == 0) {
            *mt_e = 0;
            return mt_x;
        }
        // a subnormal: times 2^64 first
        double mt_m = frexp(mt_x * mt_two_to(64), mt_e);
        *mt_e = *mt_e - 64;
        return mt_m;
    }
    if (mt_ex == 0x7FF) {
        *mt_e = 0;
        return mt_x;
    }
    *mt_e = mt_ex - 1022;
    return mt_double_of((mt_u & 0x800FFFFFFFFFFFFFULL) | 0x3FE0000000000000ULL);
}

double modf(double mt_x, double *mt_i) {
    double mt_t = trunc(mt_x);
    *mt_i = mt_t;
    if (mt_x != mt_x)
        return mt_x;
    if (mt_x == mt_t)
        return copysign(0.0, mt_x);                 // no fraction (also inf): 0 with the sign
    return mt_x - mt_t;
}

// fmod exactly: the mantissa of x minus that of y, shifted, as a long division
double fmod(double mt_x, double mt_y) {
    unsigned long long mt_ux = mt_bits_of(mt_x), mt_uy = mt_bits_of(mt_y), mt_sx = mt_ux >> 63, mt_i;
    int mt_ex = (int)((mt_ux >> 52) & 0x7FF), mt_ey = (int)((mt_uy >> 52) & 0x7FF);
    if ((mt_uy << 1) == 0 || mt_y != mt_y || mt_ex == 0x7FF)
        return (mt_x * mt_y) / (mt_x * mt_y);
    if ((mt_ux << 1) <= (mt_uy << 1)) {
        if ((mt_ux << 1) == (mt_uy << 1))
            return 0 * mt_x;
        return mt_x;
    }
    if (mt_ex == 0) {
        mt_i = mt_ux << 12;
        while ((mt_i >> 63) == 0) {
            mt_ex--;
            mt_i = mt_i << 1;
        }
        mt_ux = mt_ux << (1 - mt_ex);
    } else {
        mt_ux = (mt_ux & 0x000FFFFFFFFFFFFFULL) | 0x0010000000000000ULL;
    }
    if (mt_ey == 0) {
        mt_i = mt_uy << 12;
        while ((mt_i >> 63) == 0) {
            mt_ey--;
            mt_i = mt_i << 1;
        }
        mt_uy = mt_uy << (1 - mt_ey);
    } else {
        mt_uy = (mt_uy & 0x000FFFFFFFFFFFFFULL) | 0x0010000000000000ULL;
    }
    while (mt_ex > mt_ey) {
        mt_i = mt_ux - mt_uy;
        if ((mt_i >> 63) == 0) {
            if (mt_i == 0)
                return 0 * mt_x;
            mt_ux = mt_i;
        }
        mt_ux = mt_ux << 1;
        mt_ex--;
    }
    mt_i = mt_ux - mt_uy;
    if ((mt_i >> 63) == 0) {
        if (mt_i == 0)
            return 0 * mt_x;
        mt_ux = mt_i;
    }
    while ((mt_ux >> 52) == 0) {
        mt_ux = mt_ux << 1;
        mt_ex--;
    }
    if (mt_ex > 0)
        mt_ux = (mt_ux - 0x0010000000000000ULL) | ((unsigned long long)mt_ex << 52);
    else
        mt_ux = mt_ux >> (1 - mt_ex);
    return mt_double_of(mt_ux | (mt_sx << 63));
}

// ---- two doubles as one number (hi + lo, |lo| at most half a unit of hi): the result of each helper in mt_hi, mt_lo
double mt_hi, mt_lo;

// a + b exactly
void mt_two_sum(double mt_a, double mt_b) {
    double mt_s = mt_a + mt_b, mt_bb = mt_s - mt_a;
    mt_hi = mt_s;
    mt_lo = (mt_a - (mt_s - mt_bb)) + (mt_b - mt_bb);
}

// a * b exactly (Dekker: each split into two halves of 26 bits)
void mt_two_prod(double mt_a, double mt_b) {
    double mt_c = 134217729.0 * mt_a, mt_ah = mt_c - (mt_c - mt_a), mt_al = mt_a - mt_ah;
    double mt_d = 134217729.0 * mt_b, mt_bh = mt_d - (mt_d - mt_b), mt_bl = mt_b - mt_bh;
    double mt_p = mt_a * mt_b;
    mt_hi = mt_p;
    mt_lo = ((mt_ah * mt_bh - mt_p) + mt_ah * mt_bl + mt_al * mt_bh) + mt_al * mt_bl;
}

// ln 2 in two parts: the high one with 11 zero bits at its end (k * hi is exact for |k| < 2048)
double mt_ln2_hi = 6.93147180369123816490e-01;
double mt_ln2_lo = 1.90821492927058770002e-10;

// log x of a positive finite x as hi + lo: x = 2^k m with m from sqrt(1/2) to sqrt(2), log m = 2 atanh f with
// f = (m - 1) / (m + 1) (|f| at most 0.172): 2f in two parts, the rest of the series f^3/3 ... in one
void mt_log_dd(double mt_x) {
    int mt_k = 0;
    unsigned long long mt_u = mt_bits_of(mt_x);
    if ((mt_u >> 52) == 0) {
        // subnormal: times 2^54
        mt_x = mt_x * mt_two_to(54);
        mt_u = mt_bits_of(mt_x);
        mt_k = -54;
    }
    mt_k = mt_k + (int)(mt_u >> 52) - 1023;
    double mt_m = mt_double_of((mt_u & 0x000FFFFFFFFFFFFFULL) | 0x3FF0000000000000ULL);
    if (mt_m > 1.41421356237309504880) {
        mt_m = mt_m * 0.5;
        mt_k++;
    }
    double mt_n = mt_m - 1.0;                       // exact
    mt_two_sum(mt_m, 1.0);
    double mt_v = mt_hi, mt_vl = mt_lo;
    double mt_f = mt_n / mt_v;
    mt_two_prod(mt_f, mt_v);
    double mt_fl = ((mt_n - mt_hi) - mt_lo - mt_f * mt_vl) / mt_v;
    double mt_s = mt_f * mt_f;
    double mt_t = mt_s * (1.0 / 3 + mt_s * (1.0 / 5 + mt_s * (1.0 / 7 + mt_s * (1.0 / 9 + mt_s * (1.0 / 11 +
                  mt_s * (1.0 / 13 + mt_s * (1.0 / 15 + mt_s * (1.0 / 17 + mt_s * (1.0 / 19 + mt_s * (1.0 / 21 +
                  mt_s * (1.0 / 23)))))))))));
    // log m = 2f + 2fl + 2f t
    mt_two_sum(2 * mt_f, 2 * mt_fl + 2 * mt_f * mt_t);
    double mt_mh = mt_hi, mt_ml = mt_lo;
    // + k ln 2
    double mt_kh = mt_k * mt_ln2_hi, mt_kl = mt_k * mt_ln2_lo;
    mt_two_sum(mt_kh, mt_mh);
    double mt_h = mt_hi, mt_l = mt_lo + mt_ml + mt_kl;
    mt_two_sum(mt_h, mt_l);
}

// e^r - 1 for |r| at most 0.35 (Taylor up to r^14)
double mt_expm1_small(double mt_r) {
    return mt_r + mt_r * mt_r * (1.0 / 2 + mt_r * (1.0 / 6 + mt_r * (1.0 / 24 + mt_r * (1.0 / 120 +
           mt_r * (1.0 / 720 + mt_r * (1.0 / 5040 + mt_r * (1.0 / 40320 + mt_r * (1.0 / 362880 +
           mt_r * (1.0 / 3628800 + mt_r * (1.0 / 39916800 + mt_r * (1.0 / 479001600 +
           mt_r * (1.0 / 6227020800.0 + mt_r * (1.0 / 87178291200.0)))))))))))));
}

// e^(h + l), l small beside h: k = h / ln 2 rounded, r = h + l - k ln 2 in two parts, 2^k (1 + (e^r - 1))
double mt_exp_dd(double mt_h, double mt_l) {
    if (mt_h != mt_h)
        return mt_h;
    if (mt_h > 709.782712893384)
        return 1e300 * 1e300;
    if (mt_h < -745.1332191019412)
        return 0.0;
    double mt_kd = wasm_f64_floor(mt_h * 1.44269504088896338700 + 0.5);
    int mt_k = (int)mt_kd;
    mt_two_sum(mt_h - mt_kd * mt_ln2_hi, mt_l - mt_kd * mt_ln2_lo);
    double mt_p = mt_expm1_small(mt_hi);
    double mt_y = 1.0 + (mt_p + mt_lo * (1.0 + mt_p));
    if (mt_k > 1023)
        return mt_y * 2.0 * mt_two_to(mt_k - 1);
    if (mt_k < -1021)
        return mt_y * mt_two_to(mt_k + 1000) * mt_two_to(-1000);
    return mt_y * mt_two_to(mt_k);
}

double exp(double mt_x) {
    return mt_exp_dd(mt_x, 0.0);
}

double log(double mt_x) {
    if (mt_x != mt_x)
        return mt_x;
    if (mt_x == 0)
        return -1e300 * 1e300;
    if (mt_x < 0)
        return (mt_x - mt_x) / (mt_x - mt_x);
    if (mt_x > 1.79e308)
        return mt_x;                                // inf
    mt_log_dd(mt_x);
    return mt_hi;
}

double log10(double mt_x) {
    if (mt_x != mt_x || mt_x <= 0 || mt_x > 1.79e308)
        return log(mt_x);
    // (hi + lo) / ln 10: 1 / ln 10 in two parts
    mt_log_dd(mt_x);
    double mt_h = mt_hi, mt_l = mt_lo;
    mt_two_prod(mt_h, 4.34294481903251816668e-01);
    return mt_hi + (mt_lo + mt_h * 1.98250696326137304e-17 + mt_l * 4.34294481903251816668e-01);
}

// y is an integer (1), an odd integer (2), no integer (0)
int mt_integer(double mt_y) {
    if (trunc(mt_y) != mt_y)
        return 0;
    if (fabs(mt_y) >= 9007199254740992.0)
        return 1;
    if (fmod(mt_y, 2.0) != 0)
        return 2;
    return 1;
}

double pow(double mt_x, double mt_y) {
    if (mt_y == 0 || mt_x == 1)
        return 1.0;
    if (mt_x != mt_x || mt_y != mt_y)
        return mt_x + mt_y;
    int mt_n = mt_integer(mt_y);
    double mt_ay = fabs(mt_y), mt_ax = fabs(mt_x), mt_inf = 1e300 * 1e300;
    if (mt_ay > 1.79e308) {
        // y infinite
        if (mt_ax == 1)
            return 1.0;
        if ((mt_ax > 1) == (mt_y > 0))
            return mt_inf;
        return 0.0;
    }
    if (mt_x == 0 || mt_ax > 1.79e308) {
        // x 0 or infinite: 0 or inf, the sign of x for an odd y
        double mt_r = 0.0;
        if ((mt_x == 0) == (mt_y < 0))
            mt_r = mt_inf;
        if (mt_n == 2 && mt_bits_of(mt_x) >> 63)
            mt_r = -mt_r;
        return mt_r;
    }
    double mt_sign = 1.0;
    if (mt_x < 0) {
        if (mt_n == 0)
            return (mt_x - mt_x) / (mt_x - mt_x);   // NaN
        if (mt_n == 2)
            mt_sign = -1.0;
    }
    // e^(y log |x|), y log |x| in two parts
    mt_log_dd(mt_ax);
    double mt_l = mt_lo;
    mt_two_prod(mt_y, mt_hi);
    double mt_h = mt_hi;
    mt_l = mt_lo + mt_y * mt_l;
    mt_two_sum(mt_h, mt_l);
    return mt_sign * mt_exp_dd(mt_hi, mt_lo);
}

// ---- sin, cos, tan
// sin and cos of r + rl for |r| at most pi/4 (Taylor), rl small beside r
double mt_sin_kernel(double mt_r, double mt_rl) {
    double mt_s = mt_r * mt_r;
    double mt_p = mt_s * (-1.0 / 6 + mt_s * (1.0 / 120 + mt_s * (-1.0 / 5040 + mt_s * (1.0 / 362880 +
                  mt_s * (-1.0 / 39916800 + mt_s * (1.0 / 6227020800.0 + mt_s * (-1.0 / 1307674368000.0 +
                  mt_s * (1.0 / 355687428096000.0))))))));
    return mt_r + (mt_r * mt_p + mt_rl * (1.0 - 0.5 * mt_s));
}

double mt_cos_kernel(double mt_r, double mt_rl) {
    double mt_s = mt_r * mt_r;
    double mt_p = mt_s * mt_s * (1.0 / 24 + mt_s * (-1.0 / 720 + mt_s * (1.0 / 40320 + mt_s * (-1.0 / 3628800 +
                  mt_s * (1.0 / 479001600 + mt_s * (-1.0 / 87178291200.0 + mt_s * (1.0 / 20922789888000.0 +
                  mt_s * (-1.0 / 6402373705728000.0))))))));
    double mt_h = 0.5 * mt_s, mt_w = 1.0 - mt_h;
    // 1 - s/2 + p - r rl, the rounding of 1 - s/2 kept
    return mt_w + (((1.0 - mt_w) - mt_h) + (mt_p - mt_r * mt_rl));
}

// x = n pi/2 + r: r into mt_hi, mt_lo (pi/2 in three parts of 33 bits each with the rest behind it: exact for |n| up to
// about 2^19), n & 3 back
int mt_reduce(double mt_x) {
    if (fabs(mt_x) <= 0.785398163397448279) {
        mt_hi = mt_x;
        mt_lo = 0.0;
        return 0;
    }
    double mt_n = wasm_f64_floor(mt_x * 6.36619772367581382433e-01 + 0.5);
    double mt_r = mt_x - mt_n * 1.57079632673412561417e+00;           // exact
    double mt_t = mt_r, mt_w = mt_n * 6.07710050630396597660e-11;
    mt_r = mt_t - mt_w;
    mt_t = mt_r;
    double mt_w3 = mt_n * 2.02226624871116645580e-21;
    mt_r = mt_t - mt_w3;
    mt_w = mt_n * 8.47842766036889956997e-32 - ((mt_t - mt_r) - mt_w3);
    mt_hi = mt_r - mt_w;
    mt_lo = (mt_r - mt_hi) - mt_w;
    return (int)fmod(mt_n, 4.0) & 3;
}

double sin(double mt_x) {
    if (mt_x != mt_x || fabs(mt_x) > 1.79e308)
        return (mt_x - mt_x) / (mt_x - mt_x);
    int mt_q = mt_reduce(mt_x);
    double mt_r = mt_hi, mt_rl = mt_lo;
    if (mt_q == 0)
        return mt_sin_kernel(mt_r, mt_rl);
    if (mt_q == 1)
        return mt_cos_kernel(mt_r, mt_rl);
    if (mt_q == 2)
        return -mt_sin_kernel(mt_r, mt_rl);
    return -mt_cos_kernel(mt_r, mt_rl);
}

double cos(double mt_x) {
    if (mt_x != mt_x || fabs(mt_x) > 1.79e308)
        return (mt_x - mt_x) / (mt_x - mt_x);
    int mt_q = mt_reduce(mt_x);
    double mt_r = mt_hi, mt_rl = mt_lo;
    if (mt_q == 0)
        return mt_cos_kernel(mt_r, mt_rl);
    if (mt_q == 1)
        return -mt_sin_kernel(mt_r, mt_rl);
    if (mt_q == 2)
        return -mt_cos_kernel(mt_r, mt_rl);
    return mt_sin_kernel(mt_r, mt_rl);
}

double tan(double mt_x) {
    if (mt_x != mt_x || fabs(mt_x) > 1.79e308)
        return (mt_x - mt_x) / (mt_x - mt_x);
    int mt_q = mt_reduce(mt_x);
    double mt_r = mt_hi, mt_rl = mt_lo;
    double mt_s = mt_sin_kernel(mt_r, mt_rl), mt_c = mt_cos_kernel(mt_r, mt_rl);
    if (mt_q & 1)
        return -mt_c / mt_s;
    return mt_s / mt_c;
}

// ---- atan, atan2, asin, acos: atan(x) for |x| up to 7/16 by its series, above it from atan(1/2), atan(1), atan(3/2)
// and pi/2 (each in two parts) and the series of a small rest t
double mt_atan_hi[4] = {4.63647609000806093515e-01, 7.85398163397448278999e-01, 9.82793723247329054082e-01,
                        1.57079632679489655800e+00};
double mt_atan_lo[4] = {2.26987774529616870924e-17, 3.06161699786838301793e-17, 1.39033110312309984516e-17,
                        6.12323399573676603587e-17};

// atan t - t for |t| at most 7/16 (the series up to t^49)
double mt_atan_series(double mt_t) {
    double mt_s = mt_t * mt_t, mt_p = 0.0;
    int mt_k = 49;
    while (mt_k >= 3) {
        mt_p = mt_s * (1.0 / mt_k - mt_p);
        mt_k = mt_k - 2;
    }
    return -mt_t * mt_p;
}

double atan(double mt_x) {
    if (mt_x != mt_x)
        return mt_x;
    double mt_a = fabs(mt_x), mt_t = mt_a, mt_r;
    int mt_i = -1;
    if (mt_a > 2.4375) {
        mt_i = 3;
        mt_t = -1.0 / mt_a;                         // (-0 for an inf: pi/2)
    } else if (mt_a > 1.1875) {
        mt_i = 2;
        mt_t = (mt_a - 1.5) / (1.0 + 1.5 * mt_a);
    } else if (mt_a > 0.6875) {
        mt_i = 1;
        mt_t = (mt_a - 1.0) / (mt_a + 1.0);
    } else if (mt_a > 0.4375) {
        mt_i = 0;
        mt_t = (2.0 * mt_a - 1.0) / (2.0 + mt_a);
    }
    if (mt_i < 0)
        mt_r = mt_t + mt_atan_series(mt_t);
    else
        mt_r = mt_atan_hi[mt_i] + ((mt_atan_series(mt_t) + mt_atan_lo[mt_i]) + mt_t);
    if (mt_x < 0)
        return -mt_r;
    return mt_r;
}

double atan2(double mt_y, double mt_x) {
    double mt_pi = 3.14159265358979311600e+00, mt_pi_lo = 1.22464679914735317720e-16;
    if (mt_x != mt_x || mt_y != mt_y)
        return mt_x + mt_y;
    int mt_ny = (int)(mt_bits_of(mt_y) >> 63), mt_nx = (int)(mt_bits_of(mt_x) >> 63);
    double mt_r;
    if (mt_y == 0) {
        // the sign of y; x below 0 (also -0): pi
        if (mt_nx)
            mt_r = mt_pi + mt_pi_lo;
        else
            mt_r = 0.0;
    } else if (mt_x == 0) {
        mt_r = mt_atan_hi[3] + mt_atan_lo[3];
    } else if (fabs(mt_x) > 1.79e308 && fabs(mt_y) > 1.79e308) {
        if (mt_nx)
            mt_r = 3 * (mt_atan_hi[1] + mt_atan_lo[1]);
        else
            mt_r = mt_atan_hi[1] + mt_atan_lo[1];
    } else if (fabs(mt_x) > 1.79e308) {
        if (mt_nx)
            mt_r = mt_pi + mt_pi_lo;
        else
            mt_r = 0.0;
    } else if (fabs(mt_y) > 1.79e308) {
        mt_r = mt_atan_hi[3] + mt_atan_lo[3];
    } else {
        double mt_a = atan(fabs(mt_y / mt_x));
        if (mt_nx)
            mt_r = mt_pi - (mt_a - mt_pi_lo);
        else
            mt_r = mt_a;
    }
    if (mt_ny)
        return -mt_r;
    return mt_r;
}

double asin(double mt_x) {
    if (fabs(mt_x) > 1)
        return (mt_x - mt_x) / (mt_x - mt_x);
    return atan2(mt_x, wasm_f64_sqrt((1.0 - mt_x) * (1.0 + mt_x)));
}

double acos(double mt_x) {
    if (fabs(mt_x) > 1)
        return (mt_x - mt_x) / (mt_x - mt_x);
    return atan2(wasm_f64_sqrt((1.0 - mt_x) * (1.0 + mt_x)), mt_x);
}

// ---- sinh, cosh, tanh from e^x - 1
double mt_expm1(double mt_x) {
    if (fabs(mt_x) <= 0.34)
        return mt_expm1_small(mt_x);
    return exp(mt_x) - 1.0;
}

double sinh(double mt_x) {
    double mt_a = fabs(mt_x), mt_r;
    if (mt_x != mt_x)
        return mt_x;
    if (mt_a < 22) {
        double mt_t = mt_expm1(mt_a);
        if (mt_a < 1)
            mt_r = 0.5 * (2.0 * mt_t - mt_t * mt_t / (mt_t + 1.0));
        else
            mt_r = 0.5 * (mt_t + mt_t / (mt_t + 1.0));
    } else if (mt_a < 709.7) {
        mt_r = 0.5 * exp(mt_a);
    } else {
        double mt_w = exp(0.5 * mt_a);
        mt_r = (0.5 * mt_w) * mt_w;
    }
    if (mt_x < 0)
        return -mt_r;
    return mt_r;
}

double cosh(double mt_x) {
    double mt_a = fabs(mt_x);
    if (mt_x != mt_x)
        return mt_x;
    if (mt_a < 0.34657359027997264) {
        double mt_t = mt_expm1(mt_a), mt_w = 1.0 + mt_t;
        return 1.0 + (mt_t * mt_t) / (mt_w + mt_w);
    }
    if (mt_a < 22) {
        double mt_t = exp(mt_a);
        return 0.5 * mt_t + 0.5 / mt_t;
    }
    if (mt_a < 709.7)
        return 0.5 * exp(mt_a);
    double mt_w = exp(0.5 * mt_a);
    return (0.5 * mt_w) * mt_w;
}

double tanh(double mt_x) {
    double mt_a = fabs(mt_x), mt_r;
    if (mt_x != mt_x)
        return mt_x;
    if (mt_a >= 22)
        mt_r = 1.0;
    else if (mt_a >= 1) {
        double mt_t = mt_expm1(2.0 * mt_a);
        mt_r = 1.0 - 2.0 / (mt_t + 2.0);
    } else {
        double mt_t = mt_expm1(-2.0 * mt_a);
        mt_r = -mt_t / (mt_t + 2.0);
    }
    if (mt_x < 0)
        return -mt_r;
    return mt_r;
}

// hypot: the larger one times sqrt(1 + q^2), q the smaller / the larger (no overflow on the way)
double hypot(double mt_x, double mt_y) {
    double mt_a = fabs(mt_x), mt_b = fabs(mt_y);
    if (mt_a > 1.79e308 || mt_b > 1.79e308)
        return 1e300 * 1e300;
    if (mt_a != mt_a || mt_b != mt_b)
        return mt_a + mt_b;
    if (mt_a < mt_b) {
        double mt_t = mt_a;
        mt_a = mt_b;
        mt_b = mt_t;
    }
    if (mt_b == 0)
        return mt_a;
    if (mt_a < 1e150 && mt_b > 1e-150)
        return wasm_f64_sqrt(mt_a * mt_a + mt_b * mt_b);
    double mt_q = mt_b / mt_a;
    return mt_a * wasm_f64_sqrt(1.0 + mt_q * mt_q);
}
