// cBelle: int and unsigned mixed without a cast, by the rule of C (plan_sprache.md D1): the int becomes an unsigned,
// on Windows (x86 and x64), with the console functions all targets have. Each line is a check; gcc -m32
// -funsigned-char -fwrapv prints the same lines (mixed_test.out). cbelle warns at < <= > >= / % of an int with an
// unsigned, where the result is not that of two ints: its messages are mixed_test.warnings (check.cmd).
#include "console.c"

unsigned ug = 3000000000u;
int ig = -2;
unsigned table[4];
char text[8];

// an unsigned in decimal (print_int would show a large one below 0)
void print_u(unsigned v) {
    char digits[12];
    int n = 0;
    do {
        digits[n++] = '0' + v % 10;
        v = v / 10;
    } while (v != 0);
    while (n > 0) {
        char d[2];
        d[0] = digits[--n];
        d[1] = 0;
        print(d);
    }
}

void show(char *tag, unsigned a, unsigned b) {
    print(tag);
    print(" ");
    print_u(a);
    print(" ");
    print_u(b);
    println("");
}

int half(int v) {
    return v / 2;
}

unsigned twice(unsigned v) {
    return 2 * v;
}

unsigned give_int(int v) {
    return v;
}

int main() {
    println("mixed test");
    int i = -1, j = 7;
    unsigned u = 1, w = 2;
    // a comparison: the int as an unsigned (-1 is 4294967295)
    show("D1", i < u, i > u);
    show("D1", u <= i, u >= i);
    show("D1", j < w, w < j);
    show("D1", (int)u > i, i < (int)u);
    // / and %: without a sign
    show("D1", i / w, i % w);
    show("D1", w / i, (unsigned)(-7) % 3u);
    show("D1", j / w, j % w);
    // + - * & | ^ == !=: the same bits as with two ints (no warning)
    show("D1", i + u, i - u);
    show("D1", (unsigned)(i * w), i & w);
    show("D1", i | w, i ^ u);
    show("D1", i == 4294967295u, i != u);
    // an int for an unsigned and back: assigned, passed, returned
    unsigned a = i;
    int b = ug;
    show("D2", a, (unsigned)b);
    print("D2 ");
    print_int(b);
    print(" ");
    print_int(half(ug));
    print(" ");
    print_int(twice(i));
    println("");
    show("D2", give_int(-3), twice(j));
    ig = ug;
    ug = -5;
    show("D2", (unsigned)ig, ug);
    // compound assignments: the operation of an unsigned, the value into the place
    int k = -8;
    k += w;
    unsigned m = 10;
    m -= j;
    m *= i;
    show("D3", (unsigned)k, m);
    k = -8;
    k /= w;
    show("D3", (unsigned)k, w);
    // ?: of an int and an unsigned is an unsigned
    unsigned c = j > 0 ? i : u;
    show("D4", c, (j > 0 ? i : u) > 5);
    // a pointer and an unsigned: p + u, p - u, p[u]
    char *s = "abcdef";
    unsigned two = 2;
    char *p = s + two;
    print("D5 ");
    print(p);
    print(" ");
    print(p - two + 1);
    println("");
    table[two] = 42;
    unsigned *tp = table + two;
    show("D5", *tp, table[two]);
    text[two] = 'x';
    show("D5", text[two], (unsigned)(tp - table));
    // a char element (0 .. 255) with an unsigned
    text[0] = 200;
    show("D6", text[0] < u, text[0] + u);
    println("done");
    return 0;
}
