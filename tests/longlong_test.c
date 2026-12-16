// cBelle: long long and unsigned long long (windows-x64, linux-x64): the numbers of 64 bits, each operation at its
// limits, the shifts by 0, 31, 32, 63, the division with a sign, the casts, the fields of a struct (on a multiple of 8),
// arrays, pointers, calls and printf with %lld. The output is that of gcc (check.sh compares them); check.cmd compares
// the output on Windows with longlong_test.out, on wasm32-wasi (the printf of the library) too. Exit code 42.
#ifdef __wasm__
#include <stdio.h>
#else
#ifdef _WIN32
#pragma import msvcrt.dll cdecl
#endif
#ifdef __cplusplus
extern "C" {
#endif
int printf(const char *format, ...);
#ifdef __cplusplus
}
#endif
#endif

// an int in front of each long long: the long long on a multiple of 8, the struct 48 bytes
struct mix {
    int a;
    long long b;
    int c;
    unsigned long long d[2];
    int e;
};

struct mix g;
struct mix ms[2];
int before = 11;
long long big = 0x123456789ABCDEF0;
long long neg = -5;
long long negbig = -0x100000000;
long long from_int = -7;
unsigned long long ubig = 0xFFFFFFFFFFFFFFFF;
long long arr[4];
unsigned long long uarr[3];
long long gvalues[] = {-1, 0x7FFFFFFFFFFFFFFF, -0x7FFFFFFFFFFFFFFF, 3};
int after = 99;

long long add3(long long a, int b, long long c) {
    return a + (long long)b + c;
}

unsigned long long umax() {
    return 0xFFFFFFFFFFFFFFFF;
}

long long twice(long long x) {
    return x * 2;
}

long long sum(long long *p, int n) {
    long long s = 0;
    for (int i = 0; i < n; i++)
        s += p[i];
    return s;
}

// the bits that are 1 (a long long as a condition)
int bits(unsigned long long v) {
    int n = 0;
    while (v) {
        v = v & (v - 1);
        n++;
    }
    return n;
}

int main() {
    printf("numbers: %lld %lld %lld %lld %llu %llx\n", big, neg, negbig, from_int, ubig, 0x8000000000000000);
    printf("limits: %lld %lld %llu\n", 9223372036854775807, -9223372036854775807LL - 1, 18446744073709551615ULL);
    printf("globals around: %d %d\n", before, after);

    long long x = 0x7FFFFFFFFFFFFFFF;
    long long one = 1, a = -7, b = 2;
    int n = 40, k = -1;
    printf("overflow: %lld %lld\n", x + 1, -x - 2);
    printf("+ - *: %lld %lld %lld %lld\n", big + one, big - 0x100000000, 0x100000000 * 3, big * -1);
    printf("/ %%: %lld %lld %lld %lld %lld %lld\n", a / 2, a % 2, 7 / -b, a / b, a % b, big / 1000);
    printf("unsigned / %%: %llu %llu %llu\n", ubig / 10, ubig % 10, ubig / (unsigned long long)b);
    printf("<<: %lld %lld %lld %lld %lld\n", one << 0, one << 31, one << 32, one << 63, one << n);
    printf(">>: %lld %lld %llu %lld\n", neg >> 1, big >> n, ubig >> 63, negbig >> 32);
    printf("& | ^ ~ -: %llx %llx %llx %llx %lld\n", big & 0xFFFF, big | one, big ^ x, ~big, -big);
    printf("left number: %lld %lld %lld %lld\n", 5 - big, -3 * neg, 100 / neg, -1 - neg);

    printf("compare: %d %d %d %d %d %d\n", big > 0, neg < 0, ubig > 1, (long long)ubig < 0, big == x, a < b);
    printf("compare 64: %d %d %d %d\n", negbig < neg, x > big, ubig > (unsigned long long)x, 0x100000000 > big);
    if (a < b)
        printf("a < b\n");
    if (negbig)
        printf("negbig is not 0\n");
    if (!(big - big))
        printf("big - big is 0\n");
    printf("&& || ?: %d %d %d %lld %lld\n", big && neg, (big - big) || 0, x ? 1 : 0, k > 0 ? big : neg, k < 0 ? big : 0);
    printf("bits: %d %d %d\n", bits(ubig), bits((unsigned long long)big), bits(0));

    printf("casts: %lld %llu %llu %d %u %lld\n", (long long)k, (unsigned long long)(unsigned)k, (unsigned long long)k,
           (int)big, (unsigned)big, (long long)(unsigned)k);

    x = 10;
    x += 5;
    x -= big;
    x *= 3;
    x /= 2;
    x <<= 4;
    x >>= 2;
    x |= 1;
    x &= 0xFFFFFFFFF;
    x ^= 0x10;
    x++;
    x--;
    x++;
    printf("compound: %lld\n", x);
    big++;
    neg--;
    neg -= 1;
    printf("globals: %lld %lld\n", big, neg);

    g.a = 1;
    g.b = big;
    g.c = 3;
    g.d[0] = 0x1111111122222222;
    g.d[1] = ubig;
    g.e = 5;
    g.b += 1;
    g.d[0] += 2;
    struct mix *p = ms + 1;
    p->a = -1;
    p->b = -2;
    p->c = -3;
    p->d[1] = 0xFEDCBA9876543210;
    p->e = -4;
    p->b *= 100;
    ms[0].b = 77;
    printf("struct: %d %lld %d %llx %llx %d\n", g.a, g.b, g.c, g.d[0], g.d[1], g.e);
    printf("pointer: %d %lld %d %llx %d %lld\n", p->a, p->b, p->c, p->d[1], p->e, ms[0].b);
    printf("layout: %d %d %d %d %d %d\n", sizeof(struct mix), (int)((char *)&g.b - (char *)&g),
           (int)((char *)&g.c - (char *)&g), (int)((char *)&g.d[0] - (char *)&g), (int)((char *)&g.e - (char *)&g),
           (int)((char *)&ms[1] - (char *)&ms[0]));

    for (int i = 0; i < 4; i++)
        arr[i] = (long long)i * 0x100000000 - 1;
    arr[1] += 7;
    uarr[2] = umax();
    long long *q = arr;
    unsigned long long *u = uarr;
    *q = 123;
    printf("arrays: %lld %lld %lld %lld %llu %lld\n", arr[0], arr[1], q[2], *(q + 3), u[2], sum(arr, 4));
    printf("pointers: %d %lld %d\n", (int)((q + 3) - q), *(&arr[2]), (int)((char *)(q + 1) - (char *)q));
    printf("sizeof: %d %d %d %d %d\n", sizeof(long long), sizeof arr, sizeof x, sizeof *q, sizeof g.b);

    printf("calls: %lld %lld %lld %llu\n", add3(big, -1, 5), twice(twice(3)), add3(1, 2, 3), umax());
    printf("mixed arguments: %lld %d %lld %d\n", big, 7, neg, k);
    long long lv[] = {1, -2, 0x100000000, -0x7FFFFFFFFFFFFFFF};
    unsigned long long lu[3] = {5};
    long long lx[3] = {big, neg * 2};
    printf("values: %lld %lld %lld %lld %llu %llu %d %d %lld\n", lv[0], lv[1], lv[2], lv[3], lu[0], lu[2],
           (int)sizeof lv, (int)sizeof gvalues, gvalues[1] + gvalues[2] + lx[0] + lx[1] + lx[2]);
    return 42;
}
