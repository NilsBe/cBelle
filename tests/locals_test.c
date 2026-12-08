// cBelle: local arrays and structs and & of a local (plan_sprache.md A1 and A2), on every target whose stack lies
// below 4 GB, with the console functions all have (as stage_a_test.c). Each line is a check; gcc -m32
// -funsigned-char -fwrapv prints the same lines (locals_test.out).
#include "console.c"

// a tag and its numbers on one line
void show1(char *tag, int a) {
    print(tag);
    print(" ");
    print_int(a);
    println("");
}

void show2(char *tag, int a, int b) {
    print(tag);
    print(" ");
    print_int(a);
    print(" ");
    print_int(b);
    println("");
}

void show3(char *tag, int a, int b, int c) {
    print(tag);
    print(" ");
    print_int(a);
    print(" ");
    print_int(b);
    print(" ");
    print_int(c);
    println("");
}

struct pt { int x, y; char name[6]; int *link; };
int gcount = 5;
unsigned gflags;

int sum(int *a, int n) {
    int s = 0;
    for (int i = 0; i < n; i++) s += a[i];
    return s;
}

int length(char *s) {
    int n = 0;
    while (s[n] != 0) n++;
    return n;
}

void swap(int *a, int *b) {
    int t = *a;
    *a = *b;
    *b = t;
}

void move(struct pt *p, int dx) {
    p->x += dx;
    p->y -= dx;
}

// two results: the quotient through q, the remainder through r
void divide(int a, int b, int *q, int *r) {
    *q = a / b;
    *r = a % b;
}

// arrays: int, unsigned, char, filled and read, passed on, their sizeof
void l1() {
    int a[10];
    for (int i = 0; i < 10; i++) a[i] = i * i;
    show3("L1", a[3], a[9], sum(a, 10));
    unsigned u[3];
    u[0] = 0xFFFFFFFF;
    u[1] = u[0] / 2;
    u[2] = 7;
    show2("L1", (int)(u[1] >> 28), (int)(u[0] % u[2]));
    char buf[12];
    buf[0] = 'c';
    buf[1] = 'B';
    buf[2] = 0;
    print("L1 ");
    println(buf);
    char text[9];
    char *from = "locals";
    int i = 0;
    while (from[i] != 0) {
        text[i] = from[i];
        i++;
    }
    text[i] = 0;
    show3("L1", length(text), (int)sizeof text, (int)sizeof a);
    show2("L1", (int)sizeof u, (int)sizeof buf[1]);
    int *p = a + 2;
    p[1] = 100;
    *p = -1;
    show3("L1", a[2], a[3], (int)(p - a));
    buf[1] = 200;
    show1("L1", buf[1]);
}

// structs: one, an array of them, through a pointer, a field that is an array
void l2() {
    struct pt s;
    s.x = 3;
    s.y = 4;
    s.name[0] = 'p';
    s.name[1] = 0;
    s.link = &s.y;
    move(&s, 10);
    show3("L2", s.x, s.y, *s.link);
    print("L2 ");
    println(s.name);
    struct pt ps[3];
    for (int i = 0; i < 3; i++) {
        ps[i].x = i;
        ps[i].y = 10 * i;
    }
    struct pt *q = ps;
    q++;
    q->x = 50;
    move(&ps[2], 1);
    show3("L2", ps[1].x, ps[2].x, ps[2].y);
    show3("L2", (int)sizeof s, (int)sizeof ps, (int)sizeof ps[1].name);
    struct pt *r = &s;
    r->y = 77;
    show1("L2", s.y);
}

// & of a local, a parameter, a global
void l3(int param) {
    int a = 1, b = 2;
    swap(&a, &b);
    show2("L3", a, b);
    int q, r;
    divide(17, 5, &q, &r);
    show2("L3", q, r);
    int *pp = &param;
    *pp += 5;
    show1("L3", param);
    unsigned u = 3;
    unsigned *pu = &u;
    *pu = *pu * 3;
    show1("L3", (int)u);
    int *g = &gcount;
    *g = 9;
    unsigned *gf = &gflags;
    *gf = 0x80000000;
    show2("L3", gcount, (int)(gflags >> 31));
    int x = 4;
    int *px = &x;
    x = 8;
    show1("L3", *px);
}

// a block in each call of a recursion, blocks of the same name in two blocks, a large array
int depth(int n) {
    int a[4];
    a[0] = n;
    if (n > 0) a[1] = depth(n - 1);
    else a[1] = 0;
    return a[0] + a[1];
}

void l4() {
    show1("L4", depth(10));
    int n = 0;
    if (gcount > 0) {
        int a[3];
        a[2] = 6;
        n += a[2];
    }
    if (gcount > 1) {
        int a[5];
        a[4] = 7;
        n += a[4];
    }
    show1("L4", n);
    int big[2000];
    for (int i = 0; i < 2000; i++) big[i] = i;
    show2("L4", big[1999], sum(big, 2000));
    char line[5000];
    line[4999] = 'z';
    line[0] = 'a';
    show2("L4", line[0], line[4999]);
}

int main() {
    println("locals test");
    l1();
    l2();
    l3(10);
    l4();
    println("done");
    return 0;
}
