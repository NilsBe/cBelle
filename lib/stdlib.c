// The functions of <stdlib.h> (lib/include/stdlib.h) in cBelle that are not in console.c (exit) and malloc.c (malloc,
// calloc, realloc, free): abs, atoi, atol, strtol, strtoul, rand, srand, qsort, div, ldiv, labs, bsearch and getenv. The names of the globals, parameters
// and locals begin with sl_: in cBelle a local may not have the name of a global of the program that includes this
// file.

int abs(int sl_v) {
    if (sl_v < 0)
        return -sl_v;
    return sl_v;
}

// the number at the start of sl_s: spaces first, a sign, then the digits up to the first other byte (0 without one)
int atoi(const char *sl_s) {
    while (*sl_s == ' ' || (*sl_s >= 9 && *sl_s <= 13))
        sl_s++;
    int sl_negative = 0;
    if (*sl_s == '-' || *sl_s == '+') {
        sl_negative = *sl_s == '-';
        sl_s++;
    }
    int sl_v = 0;
    while (*sl_s >= '0' && *sl_s <= '9') {
        sl_v = sl_v * 10 + *sl_s - '0';
        sl_s++;
    }
    if (sl_negative)
        return -sl_v;
    return sl_v;
}

unsigned sl_next = 1;    // the state of rand

// a number from 0 to RAND_MAX (32767), the same row on every target as in the example of the C standard
int rand() {
    sl_next = sl_next * 1103515245 + 12345;
    return (int)(sl_next / 65536 % 32768);
}

// the row of rand starts anew from sl_seed
void srand(unsigned sl_seed) {
    sl_next = sl_seed;
}

// sl_size bytes at sl_a and sl_b change places
void sl_swap(char *sl_a, char *sl_b, unsigned sl_size) {
    for (unsigned sl_i = 0; sl_i < sl_size; sl_i++) {
        char sl_t = sl_a[sl_i];
        sl_a[sl_i] = sl_b[sl_i];
        sl_b[sl_i] = sl_t;
    }
}

// sl_n elements of sl_size bytes at sl_base into the order of sl_cmp (a value below 0: its first argument comes
// first), as in C: a quicksort with the middle element as the pivot, the smaller part by recursion and the larger one
// in the loop (a depth of log n)
void qsort(void *sl_base, unsigned sl_n, unsigned sl_size, int (*sl_cmp)(const void *, const void *)) {
    char *sl_b = sl_base;
    while (sl_n > 1) {
        sl_swap(sl_b, sl_b + sl_n / 2 * sl_size, sl_size);
        unsigned sl_last = 0;
        for (unsigned sl_i = 1; sl_i < sl_n; sl_i++) {
            if (sl_cmp(sl_b + sl_i * sl_size, sl_b) < 0) {
                sl_last++;
                sl_swap(sl_b + sl_last * sl_size, sl_b + sl_i * sl_size, sl_size);
            }
        }
        sl_swap(sl_b, sl_b + sl_last * sl_size, sl_size);
        if (sl_last < sl_n - sl_last - 1) {
            qsort(sl_b, sl_last, sl_size, sl_cmp);
            sl_b = sl_b + (sl_last + 1) * sl_size;
            sl_n = sl_n - sl_last - 1;
        } else {
            qsort(sl_b + (sl_last + 1) * sl_size, sl_n - sl_last - 1, sl_size, sl_cmp);
            sl_n = sl_last;
        }
    }
}

// strtol, strtoul and atol give a long: an int where long would have 64 bits (Linux and macOS of 64 bits: cbelle has
// long only where it has 32)
#if !defined(_WIN32) && (defined(__x86_64__) || defined(__aarch64__))
#define SL_LONG int
#else
#define SL_LONG long
#endif

// the number at the start of sl_s in the base sl_base (2 to 36; 0: 0x... sixteen, 0... eight, else ten), spaces
// first, a sign; *sl_end (if it is not NULL) the first byte behind it, sl_s without digits. Its value as unsigned and
// in *sl_over 1 if it does not fit into 32 bits
unsigned sl_number(const char *sl_s, char **sl_end, int sl_base, int *sl_negative, int *sl_over) {
    const char *sl_p = sl_s;
    while (*sl_p == ' ' || (*sl_p >= 9 && *sl_p <= 13))
        sl_p++;
    *sl_negative = 0;
    *sl_over = 0;
    if (*sl_p == '-' || *sl_p == '+') {
        *sl_negative = *sl_p == '-';
        sl_p++;
    }
    if ((sl_base == 0 || sl_base == 16) && sl_p[0] == '0' && (sl_p[1] == 'x' || sl_p[1] == 'X')) {
        int sl_h = sl_p[2];
        if ((sl_h >= '0' && sl_h <= '9') || (sl_h >= 'a' && sl_h <= 'f') || (sl_h >= 'A' && sl_h <= 'F')) {
            sl_p = sl_p + 2;
            sl_base = 16;
        }
    }
    if (sl_base == 0) {
        if (*sl_p == '0')
            sl_base = 8;
        else
            sl_base = 10;
    }
    unsigned sl_v = 0;
    const char *sl_first = sl_p;
    for (;;) {
        int sl_d = 99, sl_c = *sl_p;
        if (sl_c >= '0' && sl_c <= '9')
            sl_d = sl_c - '0';
        else if (sl_c >= 'a' && sl_c <= 'z')
            sl_d = sl_c - 'a' + 10;
        else if (sl_c >= 'A' && sl_c <= 'Z')
            sl_d = sl_c - 'A' + 10;
        if (sl_d >= sl_base) break;
        if (sl_v > (0xFFFFFFFFU - sl_d) / (unsigned)sl_base) *sl_over = 1;
        sl_v = sl_v * sl_base + sl_d;
        sl_p++;
    }
    if (sl_end != 0) {
        if (sl_p == sl_first)
            *sl_end = (char *)sl_s;
        else
            *sl_end = (char *)sl_p;
    }
    return sl_v;
}

// the number at the start of sl_s (see sl_number) as a long; LONG_MAX or LONG_MIN and errno ERANGE if it does not fit
SL_LONG strtol(const char *sl_s, char **sl_end, int sl_base) {
    int sl_negative = 0, sl_over = 0;
    unsigned sl_v = sl_number(sl_s, sl_end, sl_base, &sl_negative, &sl_over);
    if (sl_negative) {
        if (sl_over || sl_v > 0x80000000U) {
            errno = 34;
            return -2147483647 - 1;
        }
        return -(int)sl_v;
    }
    if (sl_over || sl_v > 0x7FFFFFFFU) {
        errno = 34;
        return 2147483647;
    }
    return (int)sl_v;
}

// the number at the start of sl_s (see sl_number) as an unsigned long, with a - turned around (as in C); ULONG_MAX
// and errno ERANGE if it does not fit
unsigned strtoul(const char *sl_s, char **sl_end, int sl_base) {
    int sl_negative = 0, sl_over = 0;
    unsigned sl_v = sl_number(sl_s, sl_end, sl_base, &sl_negative, &sl_over);
    if (sl_over) {
        errno = 34;
        return 0xFFFFFFFFU;
    }
    if (sl_negative) return 0 - sl_v;
    return sl_v;
}

SL_LONG atol(const char *sl_s) {
    return atoi(sl_s);
}

// the quotient and the remainder of div and ldiv (a long is an int in cBelle), as C rounds: toward 0
typedef struct {
    int quot;
    int rem;
} div_t;

typedef struct {
    SL_LONG quot;
    SL_LONG rem;
} ldiv_t;

div_t div(int sl_a, int sl_b) {
    div_t sl_r;
    sl_r.quot = sl_a / sl_b;
    sl_r.rem = sl_a % sl_b;
    return sl_r;
}

ldiv_t ldiv(SL_LONG sl_a, SL_LONG sl_b) {
    ldiv_t sl_r;
    sl_r.quot = sl_a / sl_b;
    sl_r.rem = sl_a % sl_b;
    return sl_r;
}

SL_LONG labs(SL_LONG sl_v) {
    if (sl_v < 0) return -sl_v;
    return sl_v;
}

// The element of the sl_n elements of sl_size bytes at sl_base (sorted as sl_cmp says) that sl_cmp finds equal to
// *sl_key, NULL if there is none: the half where it must be, again and again
void *bsearch(const void *sl_key, const void *sl_base, unsigned sl_n, unsigned sl_size,
              int (*sl_cmp)(const void *, const void *)) {
    unsigned sl_low = 0, sl_high = sl_n;
    while (sl_low < sl_high) {
        unsigned sl_mid = sl_low + (sl_high - sl_low) / 2;
        char *sl_p = (char *)sl_base + sl_mid * sl_size;
        int sl_c = sl_cmp(sl_key, sl_p);
        if (sl_c == 0) return sl_p;
        if (sl_c < 0) sl_high = sl_mid;
        else sl_low = sl_mid + 1;
    }
    return 0;
}

// the value of the environment variable sl_name (in a buffer of the console, the next call may write it again), NULL
// without one; on the boards always NULL
char *getenv(const char *sl_name) {
#ifdef CON_ENV
    return con_getenv(sl_name);
#else
    return 0;
#endif
}
