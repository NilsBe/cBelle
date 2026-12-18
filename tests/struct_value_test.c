// cBelle: a struct as a value and union (plan_sprache.md B6) on every target, with the console functions all have:
// a = b of locals, globals, elements and through pointers, struct p y = x, structs of chars and shorts (on an odd
// place in an array), a large struct, union; a struct in parentheses with a field behind it ((*p).x, (r.in).c, (f()).x,
// K&R 6.2) and an array parameter of structs (struct point tab[], K&R 6.3). Each line is a check; gcc -m32
// -funsigned-char -fwrapv prints the same lines (struct_value_test.out).
#include "console.c"

void show(char *tag, int a) {
    print(tag);
    print(" ");
    print_int(a);
    println("");
}

struct point {
    int x, y;
};

struct name {
    char c[3];
};

struct mixed {
    char a;
    short b;
    int c;
    char d;
};

struct big {
    int v[40];
    char tail;
};

union word {
    unsigned u;
    short half[2];
    char bytes[4];
};

struct point gp;
struct point gq;
struct name names[3];
struct big gb;
union word gw;

void fill(struct point *p, int x, int y) {
    p->x = x;
    p->y = y;
}

// a struct as a parameter (a copy) and as the value of a function
struct point make(int x, int y) {
    struct point r;
    r.x = x;
    r.y = y;
    return r;
}

int sum(struct point p) {
    int s = p.x + p.y;
    p.x = 1000;
    return s;
}

struct point add(struct point a, struct point b) {
    struct point r = a;
    r.x += b.x;
    r.y += b.y;
    return r;
}

struct mixed swap_ends(struct mixed m, int k) {
    char t = m.a;
    m.a = m.d;
    m.d = t;
    m.c += k;
    return m;
}

struct big big_make(int k) {
    struct big b;
    for (int i = 0; i < 40; i++)
        b.v[i] = i * k;
    b.tail = 'T';
    return b;
}

int big_sum(int first, struct big b, char c) {
    int s = first + c;
    for (int i = 0; i < 40; i++)
        s += b.v[i];
    b.v[39] = 0;
    return s + b.tail;
}

struct point fib_pair(int n) {
    if (n == 0)
        return make(0, 1);
    struct point p = fib_pair(n - 1);
    return make(p.y, p.x + p.y);
}

// (e).field: e a struct in parentheses, as K&R writes (*pp).x (K&R 6.2)
struct box {
    char tag;
    short h;
    unsigned low : 3;
    unsigned high : 5;
    int arr[4];
    struct mixed m;
    int n;
};

struct box boxes[3];

int box_sum(struct box tab[], int count) {
    int s = 0;
    for (int i = 0; i < count; i++)
        s += tab[i].n + (tab[i]).arr[1];
    tab[0].n = 1;
    return s;
}

void parens() {
    struct box *p = &boxes[1];
    struct box local;
    (*p).tag = 'z';
    (*p).h = -300;
    (*p).h *= 2;
    (*p).low = 5;
    (*p).high = 31;
    (*p).arr[2] = 40;
    (*p).m.b = -7;
    (*p).m.d = 'd';
    (*p).n = 10;
    (*p).n += 5;
    (*p).n++;
    ++(*p).n;
    int *ip = &(*p).arr[2];
    *ip += 2;
    show("(*p).tag", (*p).tag);
    show("(*p).h", (*p).h);
    show("(*p).low", (*p).low);
    show("(*p).high", (*p).high);
    show("(*p).arr[2]", (*p).arr[2]);
    show("(*p).m.b", (*p).m.b);
    show("((*p).m).d", ((*p).m).d);
    show("(*p).n", (*p).n);
    (*(boxes + 2)).n = 99;
    (boxes[2]).arr[1] = 3;
    show("(boxes[2]).n", (boxes[2]).n);
    show("(*(boxes + 2)).arr[1]", (*(boxes + 2)).arr[1]);
    local.n = 4;
    (local).n *= 3;
    show("(local).n", (local).n);
    show("(make(7, 8)).y", (make(7, 8)).y);
    (*p).m = swap_ends((*p).m, 1);
    show("(*p).m.a", (*p).m.a);
    (boxes[0]).m = (*p).m;
    show("(boxes[0]).m.a", (boxes[0]).m.a);
    show("box_sum", box_sum(boxes, 3));
    show("boxes[0].n", boxes[0].n);
}

int main() {
    struct point a, b;
    fill(&a, 3, 4);
    b = a;
    a.x = 9;
    show("b.x", b.x);
    show("b.y", b.y);
    show("a.x", a.x);

    gq = b;
    show("gq.y", gq.y);
    gp = gq;
    gp.y++;
    show("gp.y", gp.y);
    show("gq.y", gq.y);

    struct point c = gp;
    show("c.x", c.x);
    struct point *p = &c, *q = &a;
    *p = *q;
    show("c.x after", c.x);
    struct point arr[3];
    arr[1] = a;
    arr[2] = arr[1];
    arr[0] = *p;
    show("arr[2].x", arr[2].x);
    show("arr[0].y", arr[0].y);
    p[0] = arr[2];
    show("p[0].y", p[0].y);

    names[0].c[0] = 'a';
    names[0].c[1] = 'b';
    names[0].c[2] = 'c';
    names[1] = names[0];
    names[1].c[1] = 'x';
    names[2] = names[1];
    for (int i = 0; i < 3; i++) {
        put_char(names[i].c[0]);
        put_char(names[i].c[1]);
        put_char(names[i].c[2]);
    }
    println("");

    struct mixed m1, m2;
    m1.a = 'q';
    m1.b = -7;
    m1.c = 100000;
    m1.d = 'z';
    m2 = m1;
    show("m2.b", m2.b);
    show("m2.c", m2.c);
    put_char(m2.a);
    put_char(m2.d);
    println("");

    for (int i = 0; i < 40; i++)
        gb.v[i] = i * i;
    gb.tail = 'T';
    struct big lb;
    lb = gb;
    show("lb.v[39]", lb.v[39]);
    show("lb.v[17]", lb.v[17]);
    put_char(lb.tail);
    println("");

    union word w;
    w.u = 0x01020304;
    show("w.bytes[0]", w.bytes[0]);
    show("w.half[1]", w.half[1]);
    show("sizeof w", sizeof(union word));
    gw = w;
    gw.bytes[3] = 9;
    show("gw.u", gw.u);
    show("w.u", w.u);

    struct point e = make(5, 6);
    show("e.y", e.y);
    show("sum", sum(e));
    show("e.x still", e.x);
    e = add(e, make(10, 20));
    show("add.x", e.x);
    show("add.y", e.y);
    show("make().x", make(7, 8).x);
    show("sum(make)", sum(make(2, 3)));
    show("nested", add(make(1, 1), add(make(2, 2), make(3, 3))).y);
    arr[1] = make(-4, 44);
    show("arr[1].y", arr[1].y);
    *p = add(arr[1], *q);
    show("*p.x", p->x);
    struct mixed m3 = swap_ends(m1, 5);
    put_char(m3.a);
    put_char(m3.d);
    put_char(m1.a);
    println("");
    show("m3.c", m3.c);
    show("m3.b", m3.b);
    show("fib 20", fib_pair(20).x);
    struct big bb = big_make(3);
    show("big_sum", big_sum(1, bb, 2));
    show("bb.v[39]", bb.v[39]);
    show("big_make", big_sum(0, big_make(2), 0));
    make(1, 2);
    parens();
    return 0;
}
