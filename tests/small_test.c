// cBelle: char, short and unsigned short variables alone (plan_sprache.md B3c) on every target, with the console
// functions all have: locals, globals, static, parameters, return values, casts, & of them, sizeof. Each line is a
// check; gcc -m32 -funsigned-char -fwrapv prints the same lines (small_test.out).
#include "console.c"

void show(char *tag, int a, int b) {
    print(tag);
    print(" ");
    print_int(a);
    print(" ");
    print_int(b);
    println("");
}

char gc = 300;
short gs = 40000;
unsigned short gu = -1;
char gz;
short gn;

char next_char(char c) {
    return c + 1;
}

short twice(short s) {
    return s * 2;
}

unsigned short add_u(unsigned short a, unsigned short b) {
    return a + b;
}

int as_int(char c, short s, unsigned short u) {
    return c * 100000 + s + u;
}

// a char through its address, as read() fills it
void fill(char *p, int v) {
    *p = v;
}

void fill_short(short *p, int v) {
    *p = v;
}

int counter() {
    static char n = 250;
    n += 3;
    return n;
}

int main() {
    // globals: the start value narrowed
    show("globals", gc, gs);
    show("gu gz", gu, gz);
    show("gn", gn, 0);
    gc = 'A' + 256;
    gs = -32769;
    gu = 70000;
    show("stored", gc, gs);
    show("gu", gu, 0);

    // locals
    char c = 255;
    short s = -1;
    unsigned short u = 65535;
    show("locals", c, s);
    show("u", u, 0);
    c++;
    s++;
    u++;
    show("++", c, s);
    show("u++", u, 0);
    c--;
    s--;
    u--;
    show("--", c, s);
    show("u--", u, 0);
    s = 32767;
    s += 1;
    c = 200;
    c += 100;
    show("+=", c, s);
    u = 1000;
    u *= 1000;
    show("*=", u, 0);
    s = 100;
    s *= -400;
    show("s *=", s, 0);
    c = 0x1FF;
    c >>= 1;
    show(">>=", c, 0);
    s = -2;
    s >>= 1;
    show("s >>=", s, 0);
    u = 0x8000;
    u >>= 3;
    show("u >>=", u, 0);

    // the value of an assignment and of ++ as a value
    int a = (c = 511);
    int b = (s = 40000);
    show("as value", a, b);
    c = 255;
    a = c++;
    b = c;
    show("c++ value", a, b);
    s = 32767;
    a = s++;
    b = ++s;
    show("s++ ++s", a, b);
    u = 0;
    a = u--;
    b = --u;
    show("u-- --u", a, b);

    // without a value, then its byte through its address (a store through &c changes only that byte)
    char r;
    fill(&r, 'k');
    show("&r", r, 0);

    // parameters and return values: narrowed
    show("next_char", next_char(255), next_char('a'));
    show("twice", twice(20000), twice(-3));
    show("add_u", add_u(65535, 2), add_u(300, 400));
    show("as_int", as_int(257, 65537, -1), as_int('b', -5, 70000));

    // casts
    int big = 0x12345678;
    show("(char)", (char)big, (char)-1);
    show("(short)", (short)big, (short)0xFFFF);
    show("(unsigned short)", (unsigned short)big, (unsigned short)-2);
    show("(unsigned char)", (unsigned char)300, (char)(big >> 8));

    // & of a char, a short: their bytes
    c = 'x';
    fill(&c, 'q');
    char *pc = &c;
    show("&c", c, *pc);
    s = -1;
    fill_short(&s, 5);
    show("&s", s, 0);
    fill_short(&s, -7);
    short *ps = &s;
    show("&s neg", s, *ps);
    u = 9;
    unsigned short *pu = &u;
    *pu = 65534;
    show("&u", u, *pu);

    // sizeof
    show("sizeof c s", sizeof(c), sizeof s);
    show("sizeof u gc", sizeof u, sizeof(gc));

    // static char
    counter();
    counter();
    show("static", counter(), 0);

    // comparisons and arithmetic as an int
    c = 200;
    s = -200;
    show("compare", c > s, c + s);
    show("mix", c * s, s / 3);
    unsigned short m = 50000;
    show("ushort compare", m > 40000, m - 60000);
    return 0;
}
