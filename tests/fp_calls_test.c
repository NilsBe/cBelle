// float and double in calls and in memory: parameters and return values of float and double, mixed with int, char,
// long long and pointers; more arguments than registers (10 doubles and 10 ints, 12 floats), so some go on the stack;
// an int argument into a double parameter and back; own functions with ... (va_arg(ap, double), a float argument is
// promoted to double, ints and doubles mixed); function pointers with float/double parameters and returns (variable,
// array, typedef, parameter, field); recursion; a struct with float and double fields mixed with int, char and long
// long (offsetof and sizeof as gcc lays them out, fields placed so the layout is the same on every target), passed
// and returned by value, through a pointer, in an array; pointers to float and double fields.
// The values are printed as their bits (%08x / %016llx through a union).
// Reference: gcc -funsigned-char -fwrapv (-m32 -msse2 -mfpmath=sse on x86, -ffp-contract=off on ARM64), the same
// output on x86, x64, ARM64 and WebAssembly (fp_calls_test.out). Exit code 42.
//
// cbelle warns (provisional, fp_calls_test.warnings) at every implicit conversion of a floating value to an integer
// type, marked "// warns" at the end of the line.
#include <stdio.h>
#include <stdarg.h>
#include <stddef.h>

union fbits {
    float f;
    unsigned u;
};

union dbits {
    double d;
    unsigned long long u;
};

void show(char *name, double d) {
    union dbits b;
    b.d = d;
    printf("%s %016llx\n", name, b.u);
}

void showf(char *name, float f) {
    union fbits b;
    b.f = f;
    printf("%s %08x\n", name, b.u);
}

// every field on a multiple of its size, the struct a multiple of 8: the same layout on Windows, Linux (also x86,
// where gcc puts a double on a multiple of 4) and macOS
struct sample {
    int tag;
    float f;
    double d;
    char c;
    char c2;
    short s;
    float f2;
    long long ll;
    double arr[2];
    float farr[3];
    int last;
};

struct vec {
    double x;
    double y;
};

struct mixed {
    float f;
    int i;
    double d;
};

struct vec g_vecs[2] = {{1.5, -2.5}, {0.1, 1e10}};
struct mixed g_mixed = {0.5f, 7, 0.25};

double add_d(double a, double b) {
    return a + b;
}

double sub_d(double a, double b) {
    return a - b;
}

double mul_d(double a, double b) {
    return a * b;
}

float add_f(float a, float b) {
    return a + b;
}

float half_f(float a) {
    return a / 2;
}

double to_double(float f) {
    return f;
}

float to_float(double d) {
    return d;
}

double from_int(int i) {
    return i;
}

int to_int(double d) {
    return d;                          // warns
}

unsigned to_unsigned(float f) {
    return f;                          // warns
}

long long to_ll(double d) {
    return (long long)d;
}

// arguments in both register files, then on the stack: 10 doubles and 10 ints, interleaved
double many(double d1, int i1, double d2, int i2, double d3, int i3, double d4, int i4, double d5, int i5, double d6,
            int i6, double d7, int i7, double d8, int i8, double d9, int i9, double d10, int i10) {
    double s = d1 * 1 + d2 * 2 + d3 * 3 + d4 * 4 + d5 * 5 + d6 * 6 + d7 * 7 + d8 * 8 + d9 * 9 + d10 * 10;
    int t = i1 + i2 * 2 + i3 * 3 + i4 * 4 + i5 * 5 + i6 * 6 + i7 * 7 + i8 * 8 + i9 * 9 + i10 * 10;
    return s + t * 1000;
}

float many_f(float a, float b, float c, float d, float e, float f, float g, float h, float i, float j, float k,
             float l) {
    return a - b + c - d + e - f + g - h + i - j + k - l * 0.5f;
}

// a char, a long long, a float, a pointer and a double one behind the other
double mixed_args(char c, float f, long long ll, double d, short s, double *p, float f2, unsigned u) {
    return c + f + ll + d + s + *p + f2 + u;
}

// ints first, then the floats: the floats past the integer registers on the stack
double ints_then_floats(int a, int b, int c, int d, int e, int f, int g, int h, int i, float x, double y, float z) {
    return a + b + c + d + e + f + g + h + i + x + y * 2 + z * 4;
}

double sum_va(int n, ...) {
    va_list ap;
    va_start(ap, n);
    double s = 0;
    for (int i = 0; i < n; i++)
        s = s * 2 + va_arg(ap, double);
    va_end(ap);
    return s;
}

// 'i' an int, 'd' a double, 'l' a long long: each value printed
void print_va(char *types, ...) {
    va_list ap;
    va_start(ap, types);
    for (int i = 0; types[i] != 0; i++)
    {
        if (types[i] == 'i')
            printf("va int %d\n", va_arg(ap, int));
        else if (types[i] == 'l')
            printf("va ll %lld\n", va_arg(ap, long long));
        else
            show("va double", va_arg(ap, double));
    }
    va_end(ap);
}

double va_pass(int n, va_list ap) {
    double s = 0;
    for (int i = 0; i < n; i++)
        s = s + va_arg(ap, double);
    return s;
}

double va_outer(int n, ...) {
    va_list ap;
    va_start(ap, n);
    double s = va_pass(n, ap);
    va_end(ap);
    return s;
}

typedef double (*binop)(double, double);
typedef float (*unop_f)(float);

double apply(binop f, double a, double b) {
    return f(a, b);
}

binop pick(int i) {
    if (i == 0)
        return add_d;
    return mul_d;
}

struct calc {
    binop op;
    double arg;
};

double power(double x, int n) {
    if (n == 0)
        return 1;
    if (n % 2 == 1)
        return x * power(x, n - 1);
    double h = power(x, n / 2);
    return h * h;
}

float fsum_rec(float *a, int n) {
    if (n == 0)
        return 0;
    return a[0] + fsum_rec(a + 1, n - 1);
}

struct vec vadd(struct vec a, struct vec b) {
    struct vec r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    return r;
}

struct vec vscale(struct vec a, double k) {
    a.x = a.x * k;
    a.y *= k;
    return a;
}

struct mixed remix(struct mixed m, float add) {
    m.f += add;
    m.i = m.i * 2;
    m.d = m.d - m.f;
    return m;
}

double dot(struct vec *a, struct vec *b) {
    return a->x * b->x + a->y * b->y;
}

void scale_in_place(double *p, float *q, double k) {
    *p = *p * k;
    *q = *q * k;
}

int main() {
    // layout
    printf("sizeof sample %d vec %d mixed %d\n", (int)sizeof(struct sample), (int)sizeof(struct vec),
           (int)sizeof(struct mixed));
    printf("offsets %d %d %d %d %d %d %d %d %d %d %d\n", (int)offsetof(struct sample, tag),
           (int)offsetof(struct sample, f), (int)offsetof(struct sample, d), (int)offsetof(struct sample, c),
           (int)offsetof(struct sample, c2), (int)offsetof(struct sample, s), (int)offsetof(struct sample, f2),
           (int)offsetof(struct sample, ll), (int)offsetof(struct sample, arr), (int)offsetof(struct sample, farr),
           (int)offsetof(struct sample, last));
    printf("offsets mixed %d %d %d\n", (int)offsetof(struct mixed, f), (int)offsetof(struct mixed, i),
           (int)offsetof(struct mixed, d));

    struct sample s;
    s.tag = 1;
    s.f = 0.1f;
    s.d = 0.1;
    s.c = 'x';
    s.c2 = 200;
    s.s = -5;
    s.f2 = s.f * 2;
    s.ll = -3;
    s.arr[0] = s.d + s.f;
    s.arr[1] = s.ll * s.d;
    s.farr[0] = s.c;
    s.farr[1] = s.s;
    s.farr[2] = s.c2 / 3.0f;
    s.last = s.tag + 41;
    showf("s.f", s.f);
    show("s.d", s.d);
    showf("s.f2", s.f2);
    show("s.arr[0]", s.arr[0]);
    show("s.arr[1]", s.arr[1]);
    showf("s.farr[0]", s.farr[0]);
    showf("s.farr[1]", s.farr[1]);
    showf("s.farr[2]", s.farr[2]);
    printf("s ints %d %d %d %d %lld %d\n", s.tag, s.c, s.c2, s.s, s.ll, s.last);
    struct sample *sp = &s;
    sp->d += 1;
    sp->f -= 1;
    show("sp->d", sp->d);
    showf("sp->f", sp->f);
    double *pd = &s.d;
    float *pf = &sp->f2;
    scale_in_place(pd, pf, 2.5);
    show("*pd", s.d);
    showf("*pf", s.f2);
    int si = s.d;                      // warns
    printf("field to int %d\n", si);

    // simple calls
    show("add_d", add_d(1.5, 0.25));
    show("add_d int args", add_d(1, 2));
    showf("add_f", add_f(0.1f, 0.2f));
    showf("add_f double args", add_f(0.1, 0.2));
    showf("half_f", half_f(3));
    show("to_double", to_double(0.1f));
    showf("to_float", to_float(0.1));
    show("from_int", from_int(-7));
    printf("to_int %d %d\n", to_int(-2.9), to_int(1e9));
    printf("to_unsigned %u\n", to_unsigned(3e9f));
    printf("to_ll %lld\n", to_ll(-1e15));
    int ai = 3;
    printf("int param from double %d\n", (int)from_int(2.75)); // warns
    show("double param from int", add_d(ai, ai));
    show("nested", add_d(add_d(1, 2), sub_d(mul_d(3, 4), add_d(0.5, 0.25))));

    // many arguments
    show("many", many(1.5, 1, 2.5, 2, 3.5, 3, 4.5, 4, 5.5, 5, 6.5, 6, 7.5, 7, 8.5, 8, 9.5, 9, 10.5, 10));
    show("many neg", many(-0.1, -1, 0.2, 2, -0.3, -3, 0.4, 4, -0.5, -5, 0.6, 6, -0.7, -7, 0.8, 8, -0.9, -9, 1.1, 10));
    showf("many_f", many_f(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12.5f));
    showf("many_f 2", many_f(0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 1.0f, 1.1f, 1.2f));
    double dv = 0.125;
    show("mixed_args", mixed_args('A', 0.5f, -10000000000LL, 0.25, -2, &dv, 1.5f, 4000000000u));
    show("ints_then_floats", ints_then_floats(1, 2, 3, 4, 5, 6, 7, 8, 9, 0.5f, 0.25, 0.125f));

    // own functions with ...
    float fl = 0.1f;
    show("sum_va", sum_va(4, 1.0, 0.5, fl, 2.25));
    show("sum_va 0", sum_va(0));
    show("sum_va many", sum_va(12, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 11.0, 0.1));
    print_va("idildi", 5, 0.1, -6, 1234567890123LL, fl, 7);
    print_va("dddddddddidd", 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10, 11.0, 12.0f);
    show("va_list passed", va_outer(3, 0.5, 0.25, 0.125));

    // function pointers
    binop op = add_d;
    show("op", op(1.5, 2.25));
    op = sub_d;
    show("(*op)", (*op)(1.5, 2.25));
    binop ops[3] = {add_d, sub_d, mul_d};
    for (int i = 0; i < 3; i++)
        show("ops[i]", ops[i](0.1, 3));
    show("apply", apply(mul_d, 1.5, -4));
    binop p0 = pick(0), p1 = pick(1);
    show("pick", p0(2, 3) + p1(2, 3));
    unop_f uf = half_f;
    showf("unop_f", uf(5));
    float (*fp2)(float, float) = add_f;
    showf("fp2", fp2(1e-45f, 1e-45f));
    double (*conv)(float) = to_double;
    show("conv", conv(1.1f));
    struct calc cl;
    cl.op = mul_d;
    cl.arg = 0.5;
    show("field op", cl.op(cl.arg, 10));
    printf("op == sub_d: %d\n", op == sub_d);

    // recursion
    show("power 1.1^10", power(1.1, 10));
    show("power 2^-1074", power(0.5, 1074));
    float fa[6] = {0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f};
    showf("fsum_rec", fsum_rec(fa, 6));

    // structs by value, through pointers, in arrays
    struct vec a = {1.5, 2.5};
    struct vec b;
    b.x = 0.1;
    b.y = -0.2;
    struct vec c = vadd(a, b);
    show("vadd x", c.x);
    show("vadd y", c.y);
    c = vscale(c, 3);
    show("vscale x", c.x);
    show("vscale y", c.y);
    show("vadd().y", vadd(g_vecs[0], g_vecs[1]).y);
    show("dot", dot(&a, &g_vecs[1]));
    struct mixed m = remix(g_mixed, 0.25f);
    showf("remix f", m.f);
    printf("remix i %d\n", m.i);
    show("remix d", m.d);
    struct mixed m2 = {1.5f, 3, -0.5};
    m2 = remix(m2, m2.f);
    showf("remix 2 f", m2.f);
    show("remix 2 d", m2.d);
    struct vec arr[3];
    for (int i = 0; i < 3; i++)
    {
        arr[i].x = i * 0.5;
        arr[i].y = arr[i].x / 3;
    }
    struct vec *vp = arr + 2;
    show("arr[2].y", vp->y);
    show("(vp - 1)->x", (vp - 1)->x);
    return 42;
}
