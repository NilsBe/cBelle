// float as in C (IEEE 754 binary32): literals with f (decimal, exponent, hex, the limits, the smallest subnormal,
// decimals that round), float arithmetic rounded to float after every operation (float op float and float op int stay
// float, float op double is double), every operator, comparisons (NaN too), compound assignments, ++/--, ?:, && || !
// and if/while on a float, conversions between float and double (double into float rounds, also to a subnormal; a
// double constant into a float variable), float to and from int, unsigned, long long, unsigned long long, char and
// short, locals, globals, static locals, arrays and pointers.
// The values are printed as their bits (%08x through a union); a NaN only with x != x (its bits differ between
// x86 SSE and ARM64).
// Reference: gcc -funsigned-char -fwrapv (-m32 -msse2 -mfpmath=sse on x86, -ffp-contract=off on ARM64), the same
// output on x86, x64, ARM64 and WebAssembly (float_test.out). Exit code 42.
//
// cbelle warns (provisional, float_test.warnings) at every implicit conversion of a float to an integer type,
// marked "// warns" at the end of the line.
#include <stdio.h>

union fbits {
    float f;
    unsigned u;
};

union dbits {
    double d;
    unsigned long long u;
};

unsigned fbits_of(float f) {
    union fbits b;
    b.f = f;
    return b.u;
}

unsigned long long dbits_of(double d) {
    union dbits b;
    b.d = d;
    return b.u;
}

void show(char *name, float f) {
    printf("%s %08x\n", name, fbits_of(f));
}

void showd(char *name, double d) {
    printf("%s %016llx\n", name, dbits_of(d));
}

float g_one = 1;
float g_tenth = 0.1;
float g_tenth_f = 0.1f;
float g_third = 1.0f / 3;
float g_third_d = 1.0 / 3;
float g_neg = -1.25f;
float g_zero;
float g_arr[4] = {0.1f, 1, 2.5, -0.0f};
float g_sub = 1e-45f;
int g_int = 2.75f;                     // warns

void literals(void) {
    show("lit 1.0f", 1.0f);
    show("lit 0.1f", 0.1f);
    show("lit 0.1 as float", (float)0.1);
    show("lit 1.5F", 1.5F);
    show("lit .5f", .5f);
    show("lit 5.f", 5.f);
    show("lit 2.5e-3F", 2.5e-3F);
    show("lit 1e10f", 1e10f);
    show("lit max", 3.4028235e38f);
    show("lit max hex", 0x1.fffffep127f);
    show("lit min normal", 1.17549435e-38f);
    show("lit min subnormal", 1e-45f);
    show("lit 1.4e-45f", 1.4e-45f);
    show("lit 7e-46f", 7e-46f);
    show("lit 8e-46f", 8e-46f);
    show("lit 16777217f", 16777217.0f);
    show("lit 16777219f", 16777219.0f);
    show("lit 123456789f", 123456789.0f);
    show("lit pi", 3.14159265358979323846f);
    show("lit e", 2.71828182845904523536f);
    show("lit 1.00000006f", 1.00000006f);
    show("lit 0.333333343f", 0.333333343f);
    show("lit hex 0x1.8p3f", 0x1.8p3f);
    show("lit hex 0x1p-149f", 0x1p-149f);
    show("lit hex 0X1.Cp-1F", 0X1.Cp-1F);
    show("lit -0.0f", -0.0f);
    show("lit -2.5f", -2.5f);
}

void arithmetic(void) {
    float a = 1.5f, b = -0.1f, c = 3.0f, z = 0.0f, one = 1.0f, big = 3e38f, tiny = 1e-45f, m = 16777216.0f;
    show("add", a + b);
    show("sub", a - b);
    show("mul", a * b);
    show("div", a / b);
    show("1/3", one / c);
    show("neg", -a);
    show("neg zero", -z);
    show("big*10", big * 10);
    show("1/0", one / z);
    show("-1/0", -one / z);
    show("tiny/2", tiny / 2);
    show("tiny*3", tiny * 3);
    show("a*b+c", a * b + c);
    show("2^24 + 1", m + 1);
    show("2^24 + 3", m + 3);
    // float op float and float op int are float: each step rounded to float, also when the value goes to a double
    double d1 = m + 1.0f + 1.0f;
    double d2 = m + 1.0 + 1.0;
    double d3 = b * 3;
    double d4 = b * 3.0;
    double d5 = one / c;
    double d6 = one / 3.0;
    showd("float chain", d1);
    showd("double chain", d2);
    showd("float * int", d3);
    showd("float * double", d4);
    showd("float / float", d5);
    showd("float / double", d6);
    float sum = 0;
    for (int i = 0; i < 10; i++)
        sum = sum + 0.1f;
    show("ten times 0.1f", sum);
    float sumd = 0;
    for (int i = 0; i < 10; i++)
        sumd = sumd + 0.1;
    show("ten times 0.1 into float", sumd);
}

void comparisons(void) {
    float a = 1.5f, b = 2.5f, z = 0.0f, mz = -0.0f, inf = 1.0f / z;
    float nan = z / z;
    double tenth = 0.1;
    printf("cmp: %d %d %d %d %d %d\n", a < b, a <= b, a > b, a >= b, a == b, a != b);
    printf("cmp zero: %d %d\n", z == mz, mz < z);
    printf("cmp nan: %d %d %d %d %d %d\n", nan == nan, nan != nan, nan < a, nan <= a, nan > a, nan >= a);
    printf("cmp double: %d %d %d %d\n", 0.1f == tenth, 0.5f == 0.5, (double)0.1f == 0.1f, 0.1f < tenth);
    printf("cmp inf: %d %d\n", inf > 3.4028235e38f, -inf < -3.4028235e38f);
    printf("not: %d %d %d %d\n", !a, !z, !mz, !nan);
    printf("and or: %d %d %d %d\n", a && b, a && z, z || mz, nan || z);
    int r = 0;
    if (a)
        r = r + 1;
    if (mz)
        r = r + 10;
    if (nan)
        r = r + 100;
    if (nan != nan)
        r = r + 1000;
    printf("if: %d\n", r);
    int n = 0;
    float x = 0.0f;
    while (x < 1)
    {
        x = x + 0.1f;
        n++;
    }
    printf("while: %d\n", n);
    show("while x", x);
}

void assignments(void) {
    float f = 10.0f;
    double d = 0.1;
    int i = 7;
    f += 0.5f;
    show("+=", f);
    f -= d;
    show("-= double", f);
    f *= i;
    show("*= int", f);
    f /= 3;
    show("/= int", f);
    f = d;
    show("= double", f);
    d = f;
    showd("double = float", d);
    i += f;                            // warns
    printf("int += float: %d\n", i);
    i = 10;
    i *= 0.75f;                        // warns
    printf("int *= float: %d\n", i);
    float e = 0.5f;
    show("post ++", e++);
    show("pre ++", ++e);
    show("post --", e--);
    show("pre --", --e);
    float m = 16777216.0f;
    m++;
    show("2^24 ++", m);
    m += 2;
    show("2^24 += 2", m);
    int k = 1;
    show("?: float int", k ? f : 3);
    show("?: float int 2", k ? 3 : f);
    showd("?: float double", k ? f : 0.1);
}

void conversions(void) {
    float f = -2.7f, big = 3e9f, huge = 1.5e19f, h = 255.75f;
    printf("to int: %d %d %d\n", (int)f, (int)-f, (int)0.99f);
    printf("to unsigned: %u %u\n", (unsigned)big, (unsigned)h);
    printf("to long long: %lld %lld\n", (long long)-1e18f, (long long)f);
    printf("to ull: %llu %llu\n", (unsigned long long)huge, (unsigned long long)big);
    printf("to char short: %d %d %d\n", (char)h, (short)-32768.5f, (unsigned short)65535.9f);
    int i = 16777217, i2 = -16777219, imin = -2147483647 - 1;
    unsigned u = 4000000001u, umax = 4294967295u;
    long long ll = -0x7FFFFFFFFFFFFFFFLL, ll2 = 0x20000020000001LL;
    unsigned long long ull = 0xFFFFFFFFFFFFFFFFULL, ull2 = 0x8000008000000001ULL, ull3 = 0x8000008000000000ULL;
    char c = 255;
    short s = -32768;
    show("from int", (float)i);
    show("from int 2", (float)i2);
    show("from int min", (float)imin);
    show("from unsigned", (float)u);
    show("from unsigned max", (float)umax);
    show("from long long", (float)ll);
    show("from long long 2", (float)ll2);
    show("from ull max", (float)ull);
    show("from ull just above half", (float)ull2);
    show("from ull half", (float)ull3);
    show("from char", (float)c);
    show("from short", (float)s);
    float fi = i;
    float fu = u;
    float fl = ll2;
    float fq = ull2;
    float fc = c;
    show("implicit int", fi);
    show("implicit unsigned", fu);
    show("implicit long long", fl);
    show("implicit ull", fq);
    show("implicit char", fc);
    int ni = f;                        // warns
    unsigned nu = big;                 // warns
    long long nl = big;                // warns
    unsigned long long nq = huge;      // warns
    char nc = h;                       // warns
    short ns = f * 100;                // warns
    printf("implicit to: %d %u %lld %llu %d %d\n", ni, nu, nl, nq, nc, ns);
    // float <-> double: widening is exact, narrowing rounds to nearest even
    double d = 0.1;
    showd("float to double", (double)0.1f);
    show("double to float", (float)d);
    show("1+2^-24 to float", (float)(1.0 + 0x1p-24));
    show("1+3*2^-24 to float", (float)(1.0 + 0x1.8p-23));
    show("1+2^-24+2^-50 to float", (float)(1.0 + 0x1p-24 + 0x1p-50));
    show("1e-40 to float", (float)1e-40);
    show("1e-46 to float", (float)1e-46);
    double dsub = 0x1p-150, dsub3 = 0x1.8p-150;
    show("half min to float", (float)dsub);
    show("3/4 min to float", (float)dsub3);
    float nf = d * 3;
    show("implicit double to float", nf);
    // float beside the integers in one expression
    show("int + float", i + 0.0f);
    show("unsigned + float", u + 0.0f);
    show("ll + float", ll2 + 0.0f);
    show("ull + float", ull + 0.0f);
    show("char * float", c * 0.5f);
    showd("float + double", 0.1f + d);
    printf("g int: %d\n", g_int);
}

void globals(void) {
    show("g one", g_one);
    show("g tenth", g_tenth);
    show("g tenth f", g_tenth_f);
    show("g third", g_third);
    show("g third d", g_third_d);
    show("g neg", g_neg);
    show("g zero", g_zero);
    show("g sub", g_sub);
    for (int i = 0; i < 4; i++)
        show("g arr", g_arr[i]);
    g_arr[2] *= 3;
    show("g arr *=", g_arr[2]);
}

float counter(float step) {
    static float acc = 0.1f;
    acc += step;
    return acc;
}

void statics_arrays(void) {
    show("static 1", counter(0.2f));
    show("static 2", counter(0.2f));
    float a[5] = {0.5f, 1.25f, 3, -1e-45f};
    float *p = a + 1;
    show("a[3]", a[3]);
    show("a[4]", a[4]);
    show("*p", *p);
    show("p[-1]", p[-1]);
    p += 2;
    show("p += 2", *p);
    *p *= 2;
    show("*p *= 2", a[3]);
    float s = 0;
    for (float *q = a; q != a + 5; q++)
        s = s + *q;
    show("sum", s);
    printf("sizeof: %d %d\n", (int)sizeof(float), (int)sizeof a);
    printf("p - a: %d\n", (int)(p - a));
}

int main() {
    literals();
    arithmetic();
    comparisons();
    assignments();
    conversions();
    globals();
    statics_arrays();
    return 42;
}
