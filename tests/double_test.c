// double as in C (IEEE 754 binary64, rounding to nearest): literals (decimal, exponent, hex, the limits and
// subnormals, decimals that need many digits to round right), every operator, comparisons (also with NaN: NaN != NaN,
// every ordering false, but NaN is true as a condition), compound assignments, ++/--, ?:, && || ! and if/while on a
// double, conversions to and from int, unsigned, long long, unsigned long long, char and short (toward zero), the
// usual arithmetic conversions (int + double ...), casts, -0.0, inf, NaN, locals, globals with constant initializers,
// static locals, arrays and pointers; long double (a double in cBelle, as in Microsoft C; 80 bits with gcc on Linux:
// only values both have exactly).
// The values are printed as their bits (%016llx through a union), so the test does not need %f. A NaN is only tested
// with x != x: its sign and payload differ between x86 SSE (0xFFF8...) and ARM64 (0x7FF8...).
// Reference: gcc -funsigned-char -fwrapv (-m32 -msse2 -mfpmath=sse on x86, -ffp-contract=off on ARM64: no fused
// multiply-add), the same output on x86, x64, ARM64 and WebAssembly (double_test.out). Exit code 42.
//
// cbelle warns (provisional, double_test.warnings) at every implicit conversion of a double to an integer type,
// marked "// warns" at the end of the line; a cast says it is meant and gives no warning.
#include <stdio.h>

union dbits {
    double d;
    unsigned long long u;
};

unsigned long long bits(double d) {
    union dbits b;
    b.d = d;
    return b.u;
}

void show(char *name, double d) {
    printf("%s %016llx\n", name, bits(d));
}

// globals with constant initializers: an int constant, constant expressions, a cast, a negative value
double g_one = 1;
double g_third = 1.0 / 3;
double g_expr = 2 * 3.5 + 1;
double g_neg = -2.5;
double g_mzero = -0.0;
double g_tiny = 4.9e-324;
double g_big = 1.7976931348623157e308;
double g_hex = 0x1.8p3;
double g_zero;
double g_arr[5] = {1, 2.5, -0.0, 1e-300, 0x1p-1074};
double g_part[4] = {0.25};
int g_int = 3.9;                       // warns
int g_cast = (int)-3.9;
unsigned g_uns = (unsigned)3e9;

// literals: each one's bits as gcc rounds it
void literals(void) {
    show("lit 1.0", 1.0);
    show("lit 0.1", 0.1);
    show("lit 0.2", 0.2);
    show("lit 0.3", 0.3);
    show("lit .5", .5);
    show("lit 5.", 5.);
    show("lit 1e10", 1e10);
    show("lit 1E+2", 1E+2);
    show("lit 1.e2", 1.e2);
    show("lit .5e1", .5e1);
    show("lit 2.5e-3", 2.5e-3);
    show("lit 1e308", 1e308);
    show("lit 1e-308", 1e-308);
    show("lit max", 1.7976931348623157e308);
    show("lit min normal", 2.2250738585072014e-308);
    show("lit min subnormal", 4.9e-324);
    show("lit below half of min", 2.4703282292062327e-324);
    show("lit above half of min", 2.4703282292062328e-324);
    show("lit 2^53+1", 9007199254740993.0);
    show("lit 2^53+3", 9007199254740995.0);
    show("lit pi", 3.14159265358979323846264338327950288);
    show("lit e", 2.718281828459045235360287471352662497757);
    show("lit 0.30000000000000004", 0.30000000000000004);
    show("lit 123456789012345678", 123456789012345678.0);
    show("lit 1e23", 1e23);
    show("lit 8.98846567431158e307", 8.98846567431158e307);
    show("lit 0.1 long", 0.1000000000000000055511151231257827021181583404541015625);
    show("lit hex 0x1.8p3", 0x1.8p3);
    show("lit hex 0x1p-1074", 0x1p-1074);
    show("lit hex 0x1.fffffffffffffp1023", 0x1.fffffffffffffp1023);
    show("lit hex 0x.8p1", 0x.8p1);
    show("lit hex 0x10p-4", 0x10p-4);
    show("lit hex 0XABCp-2", 0XABCp-2);
    show("lit hex 0x1P+0", 0x1P+0);
    show("lit -0.0", -0.0);
    show("lit -1.5", -1.5);
}

void arithmetic(void) {
    double a = 1.5, b = -0.1, c = 3.0, z = 0.0, one = 1.0, big = 1e308, tiny = 4.9e-324;
    show("add", a + b);
    show("sub", a - b);
    show("mul", a * b);
    show("div", a / b);
    show("1/3", one / c);
    show("2/3", 2.0 / c);
    show("neg", -a);
    show("neg zero", -z);
    show("0 - zero", 0.0 - z);
    show("plus", +b);
    show("0.1+0.2", 0.1 + b * -2.0);
    show("big*10", big * 10);
    show("-big*10", -big * 10);
    show("1/0", one / z);
    show("-1/0", -one / z);
    show("1/-0", one / -z);
    show("tiny/2", tiny / 2);
    show("tiny*3", tiny * 3);
    show("subnormal*2^52", 1e-310 * 4503599627370496.0);
    show("mul exact", 1.0000000000000002 * 1.0000000000000002);
    show("a*b+c", a * b + c);
    show("(a+b)*c", (a + b) * c);
    show("a-b*c", a - b * c);
    show("chain", a / c / c * b - one + 7);
    double sum = 0;
    for (int i = 0; i < 10; i++)
        sum = sum + 0.1;
    show("ten times 0.1", sum);
}

void comparisons(void) {
    double a = 1.5, b = 2.5, z = 0.0, mz = -0.0, inf = 1.0 / z;
    double nan = z / z;
    printf("cmp: %d %d %d %d %d %d\n", a < b, a <= b, a > b, a >= b, a == b, a != b);
    printf("cmp eq: %d %d %d %d\n", a == 1.5, a <= 1.5, a >= 1.5, a != 1.5);
    printf("cmp zero: %d %d %d\n", z == mz, z < mz, mz < z);
    printf("cmp inf: %d %d %d\n", inf > 1e308, -inf < -1e308, inf == inf);
    printf("cmp nan: %d %d %d %d %d %d\n", nan == nan, nan != nan, nan < a, nan <= a, nan > a, nan >= a);
    printf("cmp nan 2: %d %d %d %d\n", a < nan, a == nan, a != nan, !(nan < a));
    printf("nan: %d %d %d\n", nan != nan, (inf - inf) != (inf - inf), (inf * z) != (inf * z));
    printf("not: %d %d %d %d %d\n", !a, !z, !mz, !nan, !inf);
    printf("and or: %d %d %d %d %d\n", a && b, a && z, z || mz, z || a, nan && a);
    int r = 0;
    if (a)
        r = r + 1;
    if (z)
        r = r + 10;
    if (mz)
        r = r + 100;
    if (nan)
        r = r + 1000;
    if (a > b)
        r = r + 10000;
    else
        r = r + 20000;
    if (nan < a || nan > a || nan == a)
        r = r + 100000;
    printf("if: %d\n", r);
    int n = 0;
    double x = 1.0;
    while (x < 100)
    {
        x = x * 1.5;
        n++;
    }
    printf("while: %d\n", n);
    show("while x", x);
    n = 0;
    double y = 3.0;
    while (y)
    {
        y = y - 1;
        n++;
    }
    printf("while y: %d\n", n);
    for (x = 0.0; x != 1.0; x = x + 0.125)
        n++;
    printf("for: %d\n", n);
    int c1 = a < b, c2 = a == b;
    printf("as int: %d %d\n", c1, c2);
}

void assignments(void) {
    double d = 10.0;
    int i = 3;
    d += 1.5;
    show("+=", d);
    d -= 0.25;
    show("-=", d);
    d *= -2;
    show("*=", d);
    d /= 3;
    show("/=", d);
    d += i;
    show("+= int", d);
    d -= 4000000000u;
    show("-= unsigned", d);
    d = 2.5;
    i += d;                            // warns
    printf("int += double: %d\n", i);
    i *= 1.9;                          // warns
    printf("int *= double: %d\n", i);
    i -= 0.5;                          // warns
    printf("int -= double: %d\n", i);
    i /= 0.5;                          // warns
    printf("int /= double: %d\n", i);
    double e = 0.5;
    show("post ++", e++);
    show("after", e);
    show("pre ++", ++e);
    show("post --", e--);
    show("pre --", --e);
    double big = 9007199254740992.0;
    big++;
    show("2^53 ++", big);
    double a, b;
    a = b = 0.75;
    show("a = b =", a + b);
    double t = (a = 1.25) * 2;
    show("value of =", t);
}

void conditional(void) {
    int k = 1, m = 0;
    double d = 2.5;
    float f = 0.1f;
    show("?: 1", k ? 1.5 : 2.5);
    show("?: 2", m ? 1.5 : 2.5);
    show("?: int", k ? d : 7);
    show("?: int 2", m ? d : 7);
    show("?: int left", m ? 7 : d);
    show("?: float", k ? f : d);
    show("?: float 2", m ? d : f);
    show("?: cond double", d ? 1.0 : 2.0);
    show("?: cond zero", (d - 2.5) ? 1.0 : 2.0);
}

// every conversion as gcc does it: toward zero, the values in range of the integer type
void conversions(void) {
    double d = -2.7, e = 2.9999, h = 3e9, big = 1.8e19, neg = -1e18, half = 0.5;
    printf("to int: %d %d %d %d %d\n", (int)d, (int)e, (int)-e, (int)half, (int)-half);
    printf("to unsigned: %u %u\n", (unsigned)h, (unsigned)4294967295.9);
    printf("to long long: %lld %lld %lld\n", (long long)neg, (long long)d, (long long)9.2e18);
    printf("to unsigned long long: %llu %llu %llu\n", (unsigned long long)big, (unsigned long long)h,
           (unsigned long long)9.3e18);
    printf("to char short: %d %d %d %d\n", (char)200.9, (short)-1234.9, (unsigned short)65535.5, (short)32767.99);
    int i = -7;
    unsigned u = 4000000001u, umax = 4294967295u;
    long long ll = -9007199254740993LL, llmax = 0x7FFFFFFFFFFFFFFFLL;
    unsigned long long ull = 0xFFFFFFFFFFFFFFFFULL, ull2 = 0x8000000000000401ULL, ull3 = 0x8000000000000400ULL;
    char c = 200;
    short s = -300;
    unsigned short us = 65535;
    show("from int", (double)i);
    show("from int min", (double)(-2147483647 - 1));
    show("from unsigned", (double)u);
    show("from unsigned max", (double)umax);
    show("from long long", (double)ll);
    show("from long long max", (double)llmax);
    show("from ull max", (double)ull);
    show("from ull 2^63+1025", (double)ull2);
    show("from ull 2^63+1024", (double)ull3);
    show("from ull 2^53+1", (double)9007199254740993ULL);
    show("from char", (double)c);
    show("from short", (double)s);
    show("from unsigned short", (double)us);
    // implicit: assignments and initializers in both directions
    double x = i;
    double y = u;
    double w = ll;
    double v = ull;
    double q = c;
    show("implicit int", x);
    show("implicit unsigned", y);
    show("implicit long long", w);
    show("implicit ull", v);
    show("implicit char", q);
    x = s;
    show("implicit short", x);
    int ni = d;                        // warns
    unsigned nu = h;                   // warns
    long long nl = neg;                // warns
    unsigned long long nul = big;      // warns
    char nc = 65.75;                   // warns
    short ns = d * 1000;               // warns
    printf("implicit to: %d %u %lld %llu %d %d\n", ni, nu, nl, nul, nc, ns);
    ni = e;                            // warns
    nu = 7.5;                          // warns
    printf("implicit to 2: %d %u\n", ni, nu);
    // mixed in one expression: the integer becomes a double
    show("int + double", i + 0.5);
    show("double + int", 0.5 + i);
    show("unsigned + double", u + 0.0);
    show("unsigned * double", u * 2.0);
    show("ll + double", ll + 0.0);
    show("ull + double", ull + 0.0);
    show("char * double", c * 0.5);
    show("int / double", 1 / 3.0);
    show("int / int then double", (double)(1 / 3));
    printf("cmp mixed: %d %d %d %d\n", i < 0.5, u > 4e9, ull == 18446744073709551616.0, 3 == 3.0);
    printf("globals int: %d %d %u\n", g_int, g_cast, g_uns);
}

void globals(void) {
    show("g one", g_one);
    show("g third", g_third);
    show("g expr", g_expr);
    show("g neg", g_neg);
    show("g mzero", g_mzero);
    show("g tiny", g_tiny);
    show("g big", g_big);
    show("g hex", g_hex);
    show("g zero", g_zero);
    for (int i = 0; i < 5; i++)
        show("g arr", g_arr[i]);
    show("g part 0", g_part[0]);
    show("g part 3", g_part[3]);
    g_zero = g_third * 3;
    show("g store", g_zero);
    g_arr[1] += 0.25;
    show("g arr +=", g_arr[1]);
}

double counter(double step) {
    static double acc = 0.5;
    static double hist[3] = {1.0, 2.0};
    acc = acc + step;
    hist[2] = hist[2] + acc;
    return acc + hist[2];
}

void statics(void) {
    show("static 1", counter(0.25));
    show("static 2", counter(0.25));
    show("static 3", counter(-1.0));
}

void arrays_pointers(void) {
    double a[6] = {1.0, 2.5, -3.25, 0.1, 1e100};
    double *p = a;
    double *q = &a[3];
    show("a[2]", a[2]);
    show("a[5]", a[5]);
    show("*p", *p);
    show("p[1]", p[1]);
    show("*(p + 2)", *(p + 2));
    p++;
    show("p++", *p);
    p += 2;
    show("p += 2", *p);
    printf("q - p: %d, q - a: %d\n", (int)(q - p), (int)(q - a));
    *p += 1.5;
    show("*p += ", a[3]);
    p[1] = p[0] * 2;
    show("p[1] =", a[4]);
    (*q)++;
    show("(*q)++", a[3]);
    double s = 0;
    for (double *r = a; r < a + 6; r++)
        s += *r;
    show("sum", s);
    printf("sizeof: %d %d %d\n", (int)sizeof(double), (int)sizeof a, (int)sizeof a[0]);
    double m[2][3] = {{1, 2, 3}, {4.5, 5.5}};
    show("m[1][1]", m[1][1]);
    show("m[1][2]", m[1][2]);
    double *row = m[1];
    show("row[0]", row[0]);
    int idx = 2;
    show("a[idx]", a[idx]);
}

long double ld_global = 1.5L;

long double ld_half(long double x) {
    return x / 2;
}

void long_double() {
    long double a = 2.5L, b = ld_half(a);
    show("ld half", (double)b);
    show("ld global", (double)(ld_global * a));
    long double c = 3;
    c += 0.25;
    show("ld c", (double)c);
    printf("ld: %d %d %d\n", (int)(a * 4), a > b, c == 3.25);
}

int main() {
    literals();
    arithmetic();
    comparisons();
    assignments();
    conditional();
    conversions();
    globals();
    statics();
    arrays_pointers();
    long_double();
    return 42;
}
