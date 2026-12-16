// int, unsigned and long long mixed without a cast, as in C (the usual arithmetic conversions): an int is widened with
// its sign, an unsigned with zeros, a long long beside an unsigned long long becomes one; every operator, comparisons,
// assignments, arguments, return values, ?: and the compound assignments, with a variable, a number and an expression
// on either side; a long long as an index and beside a pointer. Into 32 bits a long long keeps its low half, as in C;
// cbelle warns there (mix64_test.warnings).
// The same output as gcc on every target with long long.
#include <stdio.h>

struct rec {
    int tag;
    long long v;
};

long long twice(long long x) {
    return x * 2;
}

unsigned long long plus_one(unsigned long long x) {
    return x + 1;
}

int low(int x) {
    return x;
}

long long from_int(int i) {
    return i;
}

unsigned long long from_unsigned(unsigned u) {
    return u;
}

int cut(long long x) {
    return x;
}

long long apply(long long (*f)(long long), int v) {
    return f(v);
}

int main() {
    int i = -7, k = 3;
    unsigned u = 4000000000u, w = 5;
    long long big = 0x123456789ABCDEFLL, neg = -1234567890123LL;
    unsigned long long ub = 0xFEDCBA9876543210ULL;
    short s = -300;
    char c = 200;

    // arithmetic: the int or the unsigned on either side, a variable, a number, an expression
    printf("add: %lld %lld %lld %lld\n", big + i, i + big, neg + u, u + neg);
    printf("sub: %lld %lld %lld %lld\n", big - i, i - big, neg - u, u - neg);
    printf("mul: %lld %lld %lld\n", neg * i, k * neg, big * (i + k));
    printf("div: %lld %lld %lld %lld\n", neg / i, big / k, neg % i, (k * 1000000000LL) / i);
    printf("bits: %llx %llx %llx %llx\n", big & i, big | u, ub ^ i, ub & u);
    printf("shift: %lld %lld %d\n", big >> k, neg << w, k << (big & 3));
    printf("unsigned: %llu %llu %llu %llu\n", ub + i, ub / k, i + ub, ub % u);
    printf("small: %lld %lld %lld\n", big + s, neg - c, s * big);
    printf("signs: %llu %llu %lld\n", ub + neg, neg + ub, (long long)(ub + neg));
    printf("literal: %lld %lld %lld\n", i + 5000000000LL, 5000000000LL * k, u + 1LL);

    // comparisons: an int below 0 beside an unsigned long long becomes a large number, as in C
    printf("compare: %d %d %d %d %d %d\n", neg < i, i < neg, big > u, u > big, i == (long long)i, k != big);
    printf("compare unsigned: %d %d %d %d\n", ub > i, i < ub, (unsigned long long)k < ub, ub >= u);
    printf("compare both: %d %d\n", neg < ub, ub > neg);

    // assignments, values of declarations, compound assignments
    long long a = i;
    unsigned long long b = u;
    unsigned long long d = i;
    long long e = u;
    printf("assign: %lld %llu %llu %lld\n", a, b, d, e);
    a = k;
    a += i;
    a -= u;
    a *= k;
    a /= i;
    a %= 1000;
    printf("compound: %lld\n", a);
    a = big;
    a <<= k;
    a >>= w;
    a |= i;
    a &= u;
    printf("compound bits: %lld\n", a);
    int n = big;
    unsigned m = ub;
    n += big;
    printf("cut: %d %u %d\n", n, m, (int)neg);

    // arguments and return values
    printf("args: %lld %llu %lld %llu\n", twice(i), plus_one(u), twice(k + i), plus_one(i));
    printf("returns: %lld %llu %d %d\n", from_int(i), from_unsigned(u), cut(big), low(neg));
    printf("pointer: %lld\n", apply(twice, i));

    // ?: with an int, an unsigned or a number on one side and a long long on the other, both branches
    long long t1 = k > 0 ? i : big, t2 = k < 0 ? i : big, t3 = k > 0 ? big : u, t4 = k < 0 ? big : u;
    long long t5 = k > 0 ? 1 : neg, t6 = k < 0 ? 1 : neg, t7 = k > 0 ? neg : 7, t8 = k > 0 ? i : 5000000000LL;
    printf("cond: %lld %lld %lld %lld %lld %lld %lld %lld\n", t1, t2, t3, t4, t5, t6, t7, t8);
    printf("cond mixed: %llu %llu\n", k > 0 ? i : ub, k < 0 ? i : ub);

    // a field, elements
    struct rec r;
    r.tag = 1;
    r.v = i;
    r.v += u;
    long long v[3] = {i, u, k * i};
    printf("place: %lld %lld %lld %lld\n", r.v, v[0], v[1], v[2]);

    // a long long as an index and beside a pointer: its value (the pointers have 32 bits in cBelle)
    int arr[5] = {10, 20, 30, 40, 50};
    long long two = 2, back = -1;
    int *q = arr + two;
    int *z = q - two;
    char *text = "abcdef";
    printf("index: %d %d %d %d %d %c %c\n", arr[two], q[back], *(q + back), z[two + 1], *(arr + 4LL), text[two],
           *(text + (k + two)));
    return 42;
}
