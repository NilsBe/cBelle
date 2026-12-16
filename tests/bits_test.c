// bits_test.c: bit fields (unsigned and int, 1 to 32 bits, several in one int, a new int when one does not fit,
// without a name, : 0, in a union, in a struct in a struct, in an array of structs, through a pointer, the int read
// through a cast as tcc does it) with =, +=, |=, ++, --, as values in expressions (also f.a = f.b = 1, x = f.a++), with their sign; a pointer to a
// function without a value as a parameter (void (*cb)(int)). Output bits_test.out, the same as gcc.
#include <stdio.h>

typedef unsigned DWORD;

typedef struct {
    unsigned func_call : 8, func_args : 8, func_export : 1;
} func_attr_t;

#define FUNC_CALL(r) (((func_attr_t *)&(r))->func_call)
#define FUNC_ARGS(r) (((func_attr_t *)&(r))->func_args)
#define FUNC_EXPORT(r) (((func_attr_t *)&(r))->func_export)

struct flags {
    int kind;
    unsigned a : 3;
    int b : 5;
    unsigned : 2;
    unsigned c : 1;
    DWORD d : 20;
    unsigned : 0;
    unsigned e : 4;
    unsigned all : 32;
    int last;
};

struct split {
    unsigned p : 20, q : 20;
    int r : 30;
};

union word {
    unsigned w;
    struct {
        unsigned low : 16, high : 16;
    } h;
    unsigned top : 4;
};

struct outer {
    char name[4];
    struct flags f;
    struct {
        int s : 4, t : 4;
    } in;
};

struct flags table[3];

void show(struct flags *p) {
    printf("kind %d a %u b %d c %u d %u e %u all %u last %d\n", p->kind, p->a, p->b, p->c, p->d, p->e, p->all,
           p->last);
}

int sum = 0;

void add(int v) {
    sum += v;
}

void each(int n, void (*cb)(int)) {
    for (int i = 1; i <= n; i++) cb(i);
}

int main() {
    printf("sizeof flags %d func_attr_t %d word %d outer %d\n", (int)sizeof(struct flags), (int)sizeof(func_attr_t),
           (int)sizeof(union word), (int)sizeof(struct outer));

    struct split sp;
    sp.p = 0xFFFFF;
    sp.q = 0x12345;
    sp.r = -5;
    sp.p++;
    unsigned *spw = (unsigned *)&sp;
    printf("split sizeof %d p %x q %x r %d words %x %x %x\n", (int)sizeof(sp), sp.p, sp.q, sp.r, spw[0], spw[1],
           spw[2]);

    struct flags f;
    f.kind = 7;
    f.a = 5;
    f.b = -3;
    f.c = 1;
    f.d = 0xABCDE;
    f.e = 9;
    f.all = 0xFFFFFFF0;
    f.last = 42;
    show(&f);
    unsigned *raw = (unsigned *)&f;
    printf("raw %x %x %x %x\n", raw[1], raw[2], raw[3], raw[4]);

    f.a = 13;               // 3 bits: 5
    f.b = 17;               // 5 bits with its sign: -15
    f.d += 0x100000 - 0xABCDE + 3;
    f.e++;
    f.e--;
    f.e |= 6;
    f.b--;
    f.c ^= 1;
    f.all += 0x20;
    show(&f);
    printf("raw %x %x %x %x\n", raw[1], raw[2], raw[3], raw[4]);
    int x = f.a * 10 + f.b;
    unsigned y = f.d + f.e;
    printf("x %d y %u b<0 %d\n", x, y, f.b < 0);

    int r = 0;
    FUNC_CALL(r) = 3;
    FUNC_ARGS(r) = 12;
    FUNC_EXPORT(r) = 1;
    printf("r %x call %u args %u export %u\n", r, FUNC_CALL(r), FUNC_ARGS(r), FUNC_EXPORT(r));
    FUNC_ARGS(r) += 4;
    printf("r %x args %u\n", r, FUNC_ARGS(r));

    union word u;
    u.w = 0x12345678;
    printf("low %x high %x top %x\n", u.h.low, u.h.high, u.top);
    u.h.high = 0xBEEF;
    u.top = 0;
    printf("w %x\n", u.w);

    struct outer o;
    o.f.kind = 1;
    o.f.b = -16;
    o.in.s = 7;
    o.in.t = -8;
    o.in.s++;
    printf("outer b %d s %d t %d\n", o.f.b, o.in.s, o.in.t);

    for (int i = 0; i < 3; i++) {
        table[i].a = i + 1;
        table[i].b = -i;
        table[i].d = i * 1000;
    }
    table[2].d += table[1].d;
    struct flags *p = &table[1];
    p->c = 1;
    p++;
    p->e = 15;
    show(&table[1]);
    show(&table[2]);
    struct flags copy = table[2];
    copy.a++;
    printf("copy a %u table a %u\n", copy.a, table[2].a);

    // an assignment to a bit field as a value: the value cut to its bits, with its sign
    struct flags v;
    v.a = 0;
    v.b = 0;
    x = v.a = 9;
    int w = v.b = 17;
    printf("value a %d b %d\n", x, w);
    v.a = 7;
    x = v.a++;
    w = ++v.a;
    printf("post %d pre %d a %u\n", x, w, v.a);
    v.b = 15;
    x = v.b++;
    printf("b post %d b %d\n", x, v.b);
    v.a = v.c = 3;
    x = (v.b += 3);
    w = (p->e = 20);
    printf("chain a %u c %u b %d e %d %u\n", v.a, v.c, x, w, p->e);
    if ((v.all = 0xFFFFFFFF) == 0xFFFFFFFF) printf("all %u\n", v.all--);

    each(4, add);
    printf("sum %d\n", sum);
    return 0;
}
