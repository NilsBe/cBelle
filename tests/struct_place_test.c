// struct_place_test.c: a struct or union defined where its type stands (a field union { ... } u;, struct with and
// without a name, inside each other, an array of them, a global and a local with its fields in place, static in a
// function, in a typedef) and a struct declared ahead (struct node;, typedef struct list LIST; before its fields, a
// pointer to it in a field, a parameter, a global, a function declared before the fields come; struct name * of
// one not declared at all declares it, as in C). Output struct_place_test.out, the same as gcc.
#include <stdio.h>

struct node;
typedef struct node NODE;
typedef struct list LIST;

struct holder {
    NODE *first;
    struct node *last;
    LIST *owner;
};

int length(NODE *p);
NODE *start = 0;
struct later *first_later = 0;

struct chain {
    struct link *head;
    int count;
};

int chain_sum(struct chain *c);

struct node {
    int value;
    NODE *next;
};

struct list {
    char name[8];
    struct holder h;
};

struct value {
    int kind;
    union {
        int i;
        unsigned char b[4];
        struct {
            short low, high;
        } half;
    } u;
    struct pos {
        char row, col;
    } at;
    int after;
};

struct table {
    char tag;
    struct {
        int x, y;
    } pts[3];
    union sel {
        char c;
        short w[3];
    } s;
};

typedef struct {
    struct {
        int w, h;
    } size;
    char title[6];
} WINDOW;

struct {
    int a;
    char c;
} anon_global = {7, 'q'};

union {
    int i;
    char c;
} anon_union;

struct pair {
    int left, right;
} p1 = {1, 2}, p2;

int length(NODE *p) {
    int n = 0;
    while (p) {
        n++;
        p = p->next;
    }
    return n;
}

struct link {
    int value;
    struct link *next;
};

struct later {
    int x;
};

int chain_sum(struct chain *c) {
    int sum = 0;
    for (struct link *l = c->head; l; l = l->next) sum += l->value;
    return sum;
}

int counter() {
    static struct {
        int calls;
    } st;
    st.calls++;
    return st.calls;
}

int main() {
    NODE nodes[3];
    for (int i = 0; i < 3; i++) {
        nodes[i].value = 10 * (i + 1);
        nodes[i].next = 0;
        if (i > 0) nodes[i - 1].next = &nodes[i];
    }
    start = &nodes[0];
    LIST l;
    l.h.first = start;
    l.h.last = &nodes[2];
    l.h.owner = &l;
    printf("length %d last %d own %d\n", length(l.h.first), l.h.last->value, l.h.owner == &l);
    printf("sizeof node %d holder %d list %d\n", (int)sizeof(NODE), (int)sizeof(struct holder),
           (int)sizeof(LIST));

    struct value v;
    v.kind = 1;
    v.u.i = 0x04030201;
    printf("bytes %d %d %d %d\n", v.u.b[0], v.u.b[1], v.u.b[2], v.u.b[3]);
    v.u.half.low = 5;
    v.u.half.high = -6;
    printf("half %d %d i %d\n", v.u.half.low, v.u.half.high, v.u.i);
    v.at.row = 3;
    v.at.col = 9;
    v.after = 42;
    struct pos q = v.at;
    printf("pos %d %d after %d\n", q.row, q.col, v.after);
    printf("sizeof value %d pos %d\n", (int)sizeof(struct value), (int)sizeof(struct pos));
    struct value *pv = &v;
    pv->u.b[0] = 255;
    printf("through pointer %d %d\n", pv->u.i & 0xFFFF, pv->at.col);

    struct table t;
    t.tag = 'T';
    for (int i = 0; i < 3; i++) {
        t.pts[i].x = i;
        t.pts[i].y = i * i;
    }
    t.s.c = 'z';
    printf("table %c %d %d %c sizeof %d sel %d\n", t.tag, t.pts[2].x, t.pts[2].y, t.s.c, (int)sizeof(struct table),
           (int)sizeof(union sel));

    WINDOW w;
    w.size.w = 640;
    w.size.h = 480;
    w.title[0] = 'o';
    w.title[1] = 'k';
    w.title[2] = 0;
    printf("window %dx%d %s sizeof %d\n", w.size.w, w.size.h, w.title, (int)sizeof(WINDOW));

    printf("anon %d %c\n", anon_global.a, anon_global.c);
    anon_union.i = 0x41;
    printf("anon union %c sizeof %d\n", anon_union.c, (int)sizeof(anon_union));
    p2.left = p1.right;
    p2.right = p1.left;
    printf("pairs %d %d %d %d\n", p1.left, p1.right, p2.left, p2.right);

    struct local {
        int a, b;
    } x = {3, 4}, y;
    y = x;
    y.b = 40;
    struct {
        char n[4];
        int k;
    } z;
    z.n[0] = 'h';
    z.n[1] = 'i';
    z.n[2] = 0;
    z.k = x.a + y.b;
    struct local later;
    later.a = 100;
    printf("local %d %d %s %d later %d sizeof %d\n", y.a, y.b, z.n, z.k, later.a, (int)sizeof(z));

    struct ahead;
    struct ahead *pa = 0;
    printf("ahead %d\n", pa == 0);

    struct link links[2];
    links[0].value = 5;
    links[0].next = &links[1];
    links[1].value = 6;
    links[1].next = 0;
    struct chain c;
    c.head = links;
    c.count = 2;
    struct later one;
    one.x = 9;
    first_later = &one;
    printf("chain %d later %d\n", chain_sum(&c), first_later->x);

    counter();
    counter();
    printf("counter %d\n", counter());
    return 0;
}
