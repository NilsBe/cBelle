// cBelle: the C of stage A on every target, with the console functions all have (as struct_test.c). Each line is a
// check; gcc -m32 -funsigned-char -fwrapv prints the same lines (stage_a_test.out). A1 *p, A2 several declarators,
// A3 do while, A4 switch, A5 ?:, A6 pointer arithmetic, A7 the comma in for, A8 sizeof of a variable.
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

void show4(char *tag, int a, int b, int c, int d) {
    print(tag);
    print(" ");
    print_int(a);
    print(" ");
    print_int(b);
    print(" ");
    print_int(c);
    print(" ");
    print_int(d);
    println("");
}

struct pt { int x, y; char name[6]; int *link; };
struct pt pts[5];
struct pt one;
int ga, gb = 7, *gp, garr[4];
char gtext[80];
unsigned gu = 5, gv, uarr[2];
int calls;
char *ga_s, *gb_s;

int count_call(int v) {
    calls++;
    return v;
}

void a1() {
    int *p = garr;
    *p = 11;
    *p += 4;
    (*p)++;
    show2("A1", garr[0], *p);
    char *s = gtext;
    *s = 200;
    show1("A1", *s);
    unsigned *u = uarr;
    *u = *u + (unsigned)3;
    show1("A1", (int)uarr[0]);
    struct pt *q = &one;
    q->link = garr;
    *q->link = 99;
    show2("A1", garr[0], *pts[0].name);
    int n = 0;
    char *t = "hello";
    while (*t != 0) {
        n++;
        t = t + 1;
    }
    show2("A1", n, -*p);
}

void a2() {
    int a = 1, b = a + 1, *p = garr, c;
    c = a + b;
    show4("A2", a, b, c, gb);
    char *s = "ab", *t = "cd";
    print("A2 ");
    print(s);
    println(t);
    int v0 = 0, v1 = 1, v2 = 2, v3 = 3, v4 = 4, v5 = 5, v6 = 6, v7 = 7, v8 = 8, v9 = 9, w0 = 10, w1 = 11, w2 = 12,
        w3 = 13, w4 = 14, w5 = 15, w6 = 16, w7 = 17, w8 = 18, w9 = 19, x0 = 20, x1 = 21, x2 = 22, x3 = 23, x4 = 24,
        x5 = 25, x6 = 26, x7 = 27, x8 = 28, x9 = 29, y0 = 30, y1 = 31, y2 = 32, y3 = 33, y4 = 34;
    show1("A2", v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + w0 + w1 + w2 + w3 + w4 + w5 + w6 + w7 + w8
           + w9 + x0 + x1 + x2 + x3 + x4 + x5 + x6 + x7 + x8 + x9 + y0 + y1 + y2 + y3 + y4);
    p[1] = 5;
    one.x = 3;
    one.y = 4;
    show3("A2", garr[1], one.x * one.y, (int)gv);
}

void a3() {
    int i = 0, n = 0;
    do {
        i++;
        if (i == 3) continue;
        if (i == 7) break;
        n += i;
    } while (i < 10);
    show2("A3", i, n);
    i = 100;
    do i++; while (i < 50);
    show1("A3", i);
    int k = 0;
    do {
        int j = 0;
        do {
            j++;
            k++;
        } while (j < 3);
    } while (k < 9);
    show1("A3", k);
    do { } while (0);
}

enum { RED = 2, GREEN = RED * 3, BLUE };
enum { TEXT_BYTES = sizeof gtext, PT_BYTES = sizeof(struct pt) };
int sized[sizeof(int) * 2];

int sw(int v) {
    int r = 0;
    switch (v) {
    case 1:
        r = 10;
    case 2:
        r += 20;
        break;
    default:
        r = -1;
        break;
    case -5:
        r = 55;
        break;
    case RED + GREEN:
        r = 8;
        break;
    case BLUE:
        {
            int inner = 70;
            r = inner + 1;
        }
        break;
    case 0x7FFFFFFF:
        r = 9;
    }
    return r;
}

int swu(unsigned u) {
    switch (u) {
    case -2:
        return 4;
    case 0xFFFFFFFF:
        return 1;
    case 0x80000000:
        return 2;
    case 3:
        return 3;
    }
    return 0;
}

int sw_nodefault(int v) {
    int r = 5;
    switch (v) {
    case 1: r = 6;
    }
    return r;
}

int sw_big(int v) {
    int r = 0;
    switch (v) {
    case 0: r = 1; break; case 1: r = 2; break; case 2: r = 3; break; case 3: r = 5; break;
    case 4: r = 7; break; case 5: r = 11; break; case 6: r = 13; break; case 7: r = 17; break;
    case 8: r = 19; break; case 9: r = 23; break; case 10: r = 29; break; case 11: r = 31; break;
    case 12: r = 37; break; case 13: r = 41; break; case 14: r = 43; break; case 15: r = 47; break;
    case 16: r = 53; break; case 17: r = 59; break; case 18: r = 61; break; case 19: r = 67; break;
    case 20: r = 71; break; case 21: r = 73; break; case 22: r = 79; break; case 23: r = 83; break;
    case 24: r = 89; break; case 25: r = 97; break; case 26: r = 101; break; case 27: r = 103; break;
    case 28: r = 107; break; case 29: r = 109; break; case 30: r = 113; break; case 31: r = 127; break;
    case 32: r = 131; break; case 33: r = 137; break; case 34: r = 139; break; case 35: r = 149; break;
    case 36: r = 151; break; case 37: r = 157; break; case 38: r = 163; break; case 39: r = 167; break;
    case 40: r = 173; break; case 41: r = 179; break; case 42: r = 181; break; case 43: r = 191; break;
    case 44: r = 193; break; case 45: r = 197; break; case 46: r = 199; break; case 47: r = 211; break;
    case 48: r = 223; break; case 49: r = 227; break; case 50: r = 229; break; case 51: r = 233; break;
    case 52: r = 239; break; case 53: r = 241; break; case 54: r = 251; break; case 55: r = 257; break;
    case 56: r = 263; break; case 57: r = 269; break; case 58: r = 271; break; case 59: r = 277; break;
    case 60: r = 281; break; case 61: r = 283; break; case 62: r = 293; break; case 63: r = 307; break;
    case 64: r = 311; break; case 65: r = 313; break; case 66: r = 317; break; case 67: r = 331; break;
    case 68: r = 337; break; case 69: r = 347; break; case 70: r = 349; break; case 71: r = 353; break;
    case 72: r = 359; break; case 73: r = 367; break; case 74: r = 373; break; case 75: r = 379; break;
    case 76: r = 383; break; case 77: r = 389; break; case 78: r = 397; break; case 79: r = 401; break;
    case 80: r = 409; break; case 81: r = 419; break; case 82: r = 421; break; case 83: r = 431; break;
    case 84: r = 433; break; case 85: r = 439; break; case 86: r = 443; break; case 87: r = 449; break;
    case 88: r = 457; break; case 89: r = 461; break; case 90: r = 463; break; case 91: r = 467; break;
    case 92: r = 479; break; case 93: r = 487; break; case 94: r = 491; break; case 95: r = 499; break;
    case 96: r = 503; break; case 97: r = 509; break; case 98: r = 521; break; case 99: r = 523; break;
    default: r = -7;
    }
    return r;
}

void a4() {
    int sum = 0;
    for (int v = -6; v < 12; v++) sum = sum * 3 + sw(v);
    show4("A4", sum, sw(1), sw(8), sw(9));
    show4("A4", swu(0xFFFFFFFF), swu(0x80000000), swu((unsigned)3), swu((unsigned)4));
    show2("A4", sw_nodefault(1), sw_nodefault(2));
    int big = 0;
    for (int v = -1; v < 101; v++) big = big * 7 + sw_big(v);
    show1("A4", big);
    calls = 0;
    int r = 0;
    switch (count_call(2) + 1) {
    case 3: r = 1;
    case 4: r += 2;
    }
    show2("A4", r, calls);
    int n = 0;
    for (int i = 0; i < 10; i++) {
        switch (i % 4) {
        case 0: continue;
        case 1: n += 1; break;
        case 2:
            switch (i) {
            case 2: n += 100; break;
            default: n += 1000;
            }
            break;
        default: n += 10;
        }
        n += 5;
    }
    show1("A4", n);
    switch (n) { }
    n = 1;
    show1("A4", n);
}

int a5_f(int a) {
    return a > 0 ? a : -a;
}

void a5() {
    int a = 3, b = 0, c = -2;
    show3("A5", a ? 1 : 2, b ? 1 : 2, a5_f(c));
    show1("A5", a > 2 ? b > 0 ? 10 : 20 : 30);
    show1("A5", b ? 1 : c ? 2 : 3);
    if (a < 4 ? b : 1) println("A5 wrong");
    else println("A5 right");
    if ((a < 3 ? 1 : 2) == 2) println("A5 eq");
    show2("A5", a == (b ? 1 : 3), (a ? 5 : 6) + 1);
    show1("A5", a || b ? 7 : 8);
    show1("A5", b && a ? 7 : 8);
    char *s = a ? "yes" : "no";
    char *z = b ? s : 0;
    print("A5 ");
    print(s);
    print(" ");
    print_int(z == 0);
    println("");
    int x = c < 0 ? 1 : 2 + 3;
    show2("A5", x, (c > 0 ? 1 : 2) + 3);
    int i = 0, k = 0;
    while (i < (a ? 5 : 2)) {
        i++;
        k += i % 2 ? i : 0;
    }
    show1("A5", k);
    unsigned u = a ? (unsigned)7 : gu;
    show2("A5", (int)u, a5_f(a ? -9 : 9));
    show1("A5", 1 + (a < 0 ? 100 : 200) * 2);
}

void a6() {
    int *p = garr;
    for (int i = 0; i < 4; i++) garr[i] = i * 10;
    int *q = p + 3;
    show3("A6", *q, q - p, *(p + 1));
    q = q - 2;
    show1("A6", *q);
    q += 2;
    q -= 1;
    q++;
    q--;
    show4("A6", *q, q > p, q < p, q == p + 2);
    struct pt *s = pts;
    for (int i = 0; i < 5; i++) pts[i].x = i + 100;
    struct pt *t = s + 4;
    show2("A6", t->x, t - s);
    t--;
    t -= 2;
    struct pt *s2 = s + 2;
    show2("A6", t->x, s2->x);
    unsigned *u = uarr;
    unsigned *w = u + 1;
    show1("A6", w - u);
    char *c = gtext + 5;
    show1("A6", c - gtext);
    int n = 2;
    show1("A6", *(p + n * 1));
    // the chain behind a value in parentheses: (s + 1)->x, (p + 1)[i], also assigned and with &
    show3("A6", (s + 1)->x, (p + 1)[1], (s + 1)[1].x);
    (s + 3)->y = 7;
    (s + 3)->y += 2;
    (p + 2)[1]++;
    int *f = &(s + 3)->y;
    show3("A6", pts[3].y, garr[3], *f);
}

void a7() {
    int i, j, n = 0;
    for (i = 0, j = 10; i < j; i++, j--) n += j - i;
    show3("A7", i, j, n);
    for (int a = 0, b = 1; a < 5; a++, b += b) n += b;
    show1("A7", n);
}

void a8() {
    int x = 0;
    int *p = garr;
    struct pt *s = pts;
    show4("A8", (int)sizeof x, (int)sizeof(x), (int)sizeof garr, (int)sizeof gtext);
    show3("A8", (int)sizeof *p, (int)sizeof p[0], (int)sizeof gtext[1]);
    show4("A8", (int)sizeof one, (int)sizeof pts, (int)sizeof pts[1], (int)sizeof s->name);
    show3("A8", (int)sizeof x + 1, (int)(sizeof(x) * 2), (int)sizeof one.name);
    calls = 0;
    show2("A8", (int)sizeof(int) - 1, calls);
    show4("A8", (int)sizeof(struct pt), TEXT_BYTES, PT_BYTES, (int)sizeof sized);
    show1("A4", swu(0xFFFFFFFE));
}

int main() {
    println("stage a test");
    a1();
    a2();
    a3();
    a4();
    a5();
    a6();
    a7();
    a8();
    println("done");
    return 0;
}
