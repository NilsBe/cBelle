// long long in calls on every target with long long, the same output as gcc: parameters and arguments mixed with int
// (on x86 a long long has 8 bytes on the stack, two words), own functions with ... and va_arg(ap, long long), a pointer
// to a function, a struct with a long long as a value and a parameter, a pointer to a long long as a parameter,
// recursion, the division with a sign and without, shifts by a variable, and printf / snprintf of the library of
// cBelle with %lld %llu %llx %lli; locals of a typedef of long long (int64_t as tcc has it).
#include <stdio.h>
#include <stdarg.h>

struct pair {
    int tag;
    long long v;
};

long long tbl[3] = {1, -1, 0x7FFFFFFFFFFFFFFFLL};
long long gsum[2] = {0, 0};

long long mixed(int a, long long b, int c, long long d) {
    return (long long)a + b * (long long)c - d;
}

int low_of(long long x, int add) {
    return (int)x + add;
}

long long sum_ll(int n, ...) {
    va_list ap;
    va_start(ap, n);
    long long s = 0;
    for (int i = 0; i < n; i++) s += va_arg(ap, long long);
    va_end(ap);
    return s;
}

long long after_wide(long long base, ...) {
    va_list ap;
    va_start(ap, base);
    int k = va_arg(ap, int);
    long long v = va_arg(ap, long long);
    unsigned u = va_arg(ap, unsigned);
    va_end(ap);
    return base + v * (long long)k + (long long)u;
}

long long add(long long a, long long b) {
    return a + b;
}

long long sub(long long a, long long b) {
    return a - b;
}

struct pair make(int t, long long v) {
    struct pair p;
    p.tag = t;
    p.v = v;
    return p;
}

long long get(struct pair p) {
    return p.v + (long long)p.tag;
}

void bump(long long *p, int n) {
    *p += (long long)n;
    (*p)++;
    p[1] = p[0] * 2;
}

long long fact(int n) {
    if (n <= 1) return 1;
    return (long long)n * fact(n - 1);
}

typedef long long int my64;
typedef unsigned long long umy64;

// locals of the typedefs, one behind an int: the frame has room for them (each two slots and one to align)
my64 typedef_locals(int k) {
    int i = k;
    my64 a = 1;
    umy64 b = 3;
    my64 c = (my64)i << 33, d = -(my64)i;
    return a + (my64)b + c + d;
}

unsigned long long umax(void) {
    return 18446744073709551615ULL;
}

int main() {
    long long big = 0x123456789ABCDEFLL, neg = -1234567890123LL;
    printf("mixed: %lld %lld %d\n", mixed(3, big, 2, neg), mixed(-1, neg, -3, big), low_of(big, 5));
    printf("varargs: %lld %lld %lld\n", sum_ll(3, big, neg, (long long)7), sum_ll(0), after_wide(neg, 3, big, 9u));
    long long (*op)(long long, long long) = add;
    long long r1 = op(big, neg);
    op = sub;
    printf("pointer: %lld %lld\n", r1, op(big, neg));
    struct pair p = make(4, big);
    printf("struct: %d %lld %lld %lld\n", p.tag, p.v, get(p), get(make(-2, neg)));
    long long two[2];
    two[0] = 40;
    two[1] = 0;
    bump(two, 1);
    bump(gsum, 10);
    printf("pointer param: %lld %lld %lld\n", two[0], two[1], gsum[0] + gsum[1]);
    printf("fact: %lld %lld\n", fact(20), fact(13) / fact(11));
    unsigned long long u = umax();
    printf("unsigned: %llu %llu %llu %llx\n", u / 10, u % 10, u / 0x100000000ULL, u >> 4);
    printf("signed: %lld %lld %lld %lld %lld\n", -7LL / 2, -7LL % 2, 7LL % -2, neg / 1000, neg % 1000);
    long long s = 0;
    for (int i = 0; i < 64; i += 7) s = s ^ ((1LL << i) + (big >> i));
    printf("shifts: %llx\n", s);
    int rounds = 0;
    long long x = big;
    while (x > 0) {
        x = x / 3;
        rounds++;
    }
    printf("rounds: %d %lld\n", rounds, tbl[0] + tbl[1] + (tbl[2] >> 60));
    char buf[64];
    snprintf(buf, sizeof buf, "%lld|%llu|%llx|%lli", neg, u, big, big);
    printf("snprintf: %s\n", buf);
    printf("widths: [%20lld] [%-8llx] [%+lld]\n", neg, 255LL, big);
    printf("typedef: %lld\n", typedef_locals(5));
    return 42;
}
