// long as in C: 64 bits on linux-x64, linux-arm64 and macOS (LP64, __LP64__), 32 bits on Windows, the targets of 32
// bits and WebAssembly. Where it has 64 bits this test takes long, unsigned long and the numbers with L and UL, else
// long long for them: the same output (that of gcc) on every target with long long. Also %ld, %lu, %lx in printf
// and sscanf, LONG_MAX of <limits.h>, strtol, atol, labs, ldiv, a global long computed from numbers, long in
// structs, arrays, parameters, return values and behind pointers, long beside int and unsigned.
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

#if defined(__LP64__)
#define BIG long
#define BIG_BITS 64
#define FD "%ld"
#define FU "%lu"
#define FX "%lx"
BIG product = 1000L * 1000L * 1000L * 10L;
unsigned BIG mask = 0xFFFFFFFFFFUL;
BIG negative = -5000000000L;
BIG table[] = { 1L, -2L, 3000000000L * 2 };
#else
#define BIG long long
#define BIG_BITS 32
#define FD "%lld"
#define FU "%llu"
#define FX "%llx"
BIG product = 1000LL * 1000LL * 1000LL * 10LL;
unsigned BIG mask = 0xFFFFFFFFFFULL;
BIG negative = -5000000000LL;
BIG table[] = { 1LL, -2LL, 3000000000LL * 2 };
#endif

long small = 1000L * 1000L;    // long of 32 or 64 bits: the value fits in both

struct account {
    int id;
    BIG balance;
    char tag;
};

BIG twice(BIG x) {
    return x * 2;
}

void add_to(BIG *p, int v) {
    *p += v;
}

unsigned BIG shifted(unsigned BIG u, int n) {
    return u << n;
}

int main() {
    int failures = 0;
    printf("long bits as the target has them: %d\n", (int)sizeof(long) * 8 == BIG_BITS ||
           (BIG_BITS == 32 && sizeof(long) == 4));
    printf("small " FD "\n", (BIG)small);
    printf("product " FD ", mask " FU " " FX ", negative " FD "\n", product, mask, mask, negative);
    printf("table " FD " " FD " " FD "\n", table[0], table[1], table[2]);

    BIG a = 3000000000;
    BIG b = a * 3 + 7;
    unsigned BIG u = 18000000000000000000U;
    printf("a " FD ", b " FD ", b / 7 " FD ", b %% 1000 " FD "\n", a, b, b / 7, b % 1000);
    printf("u " FU ", u >> 3 " FU ", shifted " FX "\n", u, u >> 3, shifted(0xABCDU, 36));
    printf("twice " FD "\n", twice(-a));

    int i = -7;
    unsigned w = 4000000000U;
    BIG mixed = i + a;
    BIG widened = w;
    printf("mixed " FD ", widened " FD ", i < a %d\n", mixed, widened, i < a);

    struct account acc;
    acc.id = 1;
    acc.balance = 9000000000;
    acc.tag = 'x';
    add_to(&acc.balance, 5);
    printf("account %d " FD " %c\n", acc.id, acc.balance, acc.tag);

    BIG arr[3];
    for (int k = 0; k < 3; k++)
        arr[k] = a * (k + 1);
    BIG *p = arr;
    p++;
    printf("arr " FD " " FD ", p[1] " FD ", p - arr %d\n", arr[0], arr[2], p[1], (int)(p - arr));

    BIG read = 0;
    unsigned BIG uread = 0;
    sscanf("-6000000000 17", FD " " FU, &read, &uread);
    printf("sscanf " FD " " FU "\n", read, uread);

    printf("strtol %d, atol %d, labs %d\n", (int)strtol("-1234", 0, 10), (int)atol("99"), (int)labs(-77));
    ldiv_t q = ldiv(17, 5);
    printf("ldiv %d %d\n", (int)q.quot, (int)q.rem);
    printf("LONG_MAX at least 2^31-1: %d, at most 2^63-1: %d\n", LONG_MAX >= 2147483647,
           LONG_MAX <= 9223372036854775807LL);
    if (sizeof(long) == 8 && LONG_MAX != 9223372036854775807LL) failures++;
    if (sizeof(long) == 4 && LONG_MAX != 2147483647) failures++;
    if (b != 9000000007LL) failures++;
    printf("failures %d\n", failures);
    return 42 - failures;
}
