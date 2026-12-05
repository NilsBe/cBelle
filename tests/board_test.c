// cBelle: the same program on Windows and on a board, with the console functions both have (#include
// "console.c": lib\console.c on Windows, lib\pico\console.c for the Pico). The output must be the same on both:
// check.cmd compares the one of Windows with board_test.out; on the Pico: cbelle board_test.c --target pico
// -I lib\pico -I lib, then F9 (or run it in the console). Each line is a check of the code of the back end.
#include "console.c"

enum { COUNT = 10, BIG = 100000 };

int counter = 7;
int squares[COUNT];
unsigned words[4];
char text[16];
struct trio {
    int a, b, c;
};
struct trio trios[3];
const char *greeting = 0;

// the line "name: value"
void show(const char *name, int v) {
    print(name);
    print(": ");
    print_int(v);
    println("");
}

// recursion and the parameters in their places
int fib(int n) {
    if (n < 2) return n;
    return fib(n - 1) + fib(n - 2);
}

// six parameters: the first one is the deepest on the stack
int weigh(int a, int b, int c, int d, int e, int f) {
    return a * 100000 + b * 10000 + c * 1000 + d * 100 + e * 10 + f;
}

// 40 locals: the ones far from r7 need its offset in r3 (more than 124 bytes)
int many_locals() {
    int a0 = 1; int a1 = 2; int a2 = 3; int a3 = 4; int a4 = 5; int a5 = 6; int a6 = 7; int a7 = 8;
    int a8 = 9; int a9 = 10; int b0 = 11; int b1 = 12; int b2 = 13; int b3 = 14; int b4 = 15; int b5 = 16;
    int b6 = 17; int b7 = 18; int b8 = 19; int b9 = 20; int c0 = 21; int c1 = 22; int c2 = 23; int c3 = 24;
    int c4 = 25; int c5 = 26; int c6 = 27; int c7 = 28; int c8 = 29; int c9 = 30; int d0 = 31; int d1 = 32;
    int d2 = 33; int d3 = 34; int d4 = 35; int d5 = 36; int d6 = 37; int d7 = 38; int d8 = 39; int d9 = 40;
    d9 += a0;
    return a0 + a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8 + a9 + b0 + b1 + b2 + b3 + b4 + b5 + b6 + b7 + b8 + b9 + c0 +
           c1 + c2 + c3 + c4 + c5 + c6 + c7 + c8 + c9 + d0 + d1 + d2 + d3 + d4 + d5 + d6 + d7 + d8 + d9;
}

// a char * walks through a text: its length
int length(const char *s) {
    int n = 0;
    while (s[n] != 0) n++;
    return n;
}

void arithmetic() {
    int x = 1234567;
    int m = -7;
    show("add sub", x + 33 - 1000 - m);
    show("mul", x * 3 - m * m * 1000);
    show("div", x / 1000 + m / 2 + (-x) / 7);
    show("mod", x % 1000 + m % 2 + (-x) % 7);
    show("div by var", x / (m + 10) + BIG / m);
    show("mod by var", x % (m + 10) + BIG % m);
    show("pow2 div", x / 8 + m / 4 + (-x) / 16);
    show("pow2 mod", x % 8 + m % 4 + (-x) % 16);
    unsigned u = 0xFFFFFFF0;
    unsigned three = 3;
    show("unsigned div", (int)(u / three) + (int)(u / 16));
    show("unsigned mod", (int)(u % three) + (int)(u % 16));
    show("shifts", (x << 3) + (x >> 2) + (m >> 1) + (int)(u >> 28) + (1 << m + 9));
    show("bits", (x & 0xFF) + (x | 0x100000) + (x ^ 0x5555) + ~m);
    show("negative", -x + -(-5));
    show("big numbers", 0x12345678 - 300000 + 70000 * 3);
    show("small negatives", -1 + -255 + -256);
}

void comparisons() {
    int a = 5;
    int b = -3;
    unsigned big = 0x80000000;
    unsigned one = 1;
    int r = 0;
    if (a > b) r += 1;
    if (a >= 5) r += 2;
    if (b < 0) r += 4;
    if (b <= -3) r += 8;
    if (a == 5) r += 16;
    if (a != b) r += 32;
    if (big > one) r += 64;
    if (one < big) r += 128;
    if (big >= big) r += 256;
    if (!(a < b)) r += 512;
    show("conditions", r);
    show("as values", (a > b) + (a < b) * 2 + (a == 5) * 4 + (big > one) * 8 + !a * 16 + !0 * 32);
    show("and or", (a > 0 && b < 0) + (a < 0 || b < 0) * 2 + (a < 0 && fib(30) > 0) * 4 + (a > 0 || fib(30) > 0) * 8);
    show("compare 300", (a + 300 > 301) + (a - 300 < -294) * 2);
    // ?: in a condition, as an operand of a comparison, nested, over unsigned
    int c = 0;
    if (a > 3 ? b < 0 : b > 0) c += 1;
    c += (b > 0 ? 10 : 20) == 20 ? 100 : 1000;
    c += a > 9 ? 1 : a > 2 ? 10000 : 2;
    c += big > one ? (int)(big >> 28) * 100000 : 7;
    show("conditional", c);
}

void loops() {
    int sum = 0;
    for (int i = 0; i < 100; i++) {
        if (i % 3 == 0) continue;
        if (i > 50) break;
        sum += i;
    }
    show("for", sum);
    int n = 0;
    while (n < 1000) n += 7;
    show("while", n);
}

void arrays() {
    for (int i = 0; i < COUNT; i++) squares[i] = i * i;
    squares[3] += 100;
    squares[4]++;
    int s = 0;
    for (int i = 0; i < COUNT; i++) s += squares[i];
    show("int array", s);
    words[0] = 0xFFFFFFFF;
    words[1] = words[0] >> 4;
    words[2] = words[1] / 3;
    show("unsigned array", (int)(words[2] % 1000) + (int)(words[1] >> 24));
    text[0] = 'c';
    text[1] = 'B';
    text[2] = 'e';
    text[3] = 0;
    text[1] += 32;
    print("chars: ");
    println(text);
    greeting = "Hello, board!";
    show("length", length(greeting));
    const char *p = greeting + 7;
    println(p);
    show("pointer difference", p - greeting);
    show("byte of a text", greeting[1]);
    // *p is p[0]
    int *ip = squares;
    *ip = 21;
    *ip += 2;
    (*ip)++;
    unsigned *up = words;
    *up = 0xFFFFFFF0;
    *up += 3;
    char *t = text;
    *t = 'B';
    *(t + 1) += 1;
    show("*p", *ip + (int)(*up >> 28) + *t + *(t + 1));
    // several declarators in one declaration
    int x = 3, y = x * 2, *q = squares, z;
    z = x + y + q[1];
    for (int i = 0, j = 5; i < j; i++) z += j;
    show("declarators", z);
    // do ... while with continue and break
    int dn = 0, dsum = 0;
    do {
        dn++;
        if (dn == 2) continue;
        if (dn == 6) break;
        dsum += dn;
    } while (dn < 10);
    do dsum += 100; while (0);
    show("do", dn * 1000 + dsum);
    // pointer arithmetic: by elements of int and of a struct of 12 bytes (times 12: no shift)
    int *sp = squares + 2, *se = squares + COUNT, k = 3;
    sp = sp + k;
    sp--;
    sp += 2;
    struct trio *tp = trios;
    tp++;
    tp->b = 7;
    tp = tp + 1;
    tp->c = 9;
    show("p + n", *sp + (int)(se - sp) * 1000 + trios[1].b * 10000 + trios[2].c * 100000 + (int)(tp - trios) * 1000000);
    // commas in the init and the step of a for
    int fa, fb, fs = 0;
    for (fa = 1, fb = 8; fa < fb; fa += 2, fb--) fs += fa * fb;
    show("for comma", fs * 100 + fa * 10 + fb);
    // sizeof of an expression: arrays whole, a struct through a pointer, pointers of 4 bytes, an element of a char *
    show("sizeof", sizeof squares + sizeof text * 100 + sizeof trios * 10000 + sizeof *tp * 1000000
         + sizeof t * 100000000 + sizeof t[1] * 10 + sizeof tp->c * 1000);
}

void globals() {
    counter += 5;
    counter = counter * 2;
    counter--;
    show("global", counter);
}

// a switch of 20 cases (the comparisons stand in front of the body: the jumps of Thumb reach them), falling through
int code_of(int v) {
    int r = 0;
    switch (v) {
    case 0: r = 3; break;
    case 1: r = 5; break;
    case 2: r = 7;
    case 3: r += 11; break;
    case 4: r = 13; break;
    case 5: r = 17; break;
    case 6: r = 19; break;
    case 7: r = 23; break;
    case 8: r = 29; break;
    case 9: r = 31; break;
    case 10: r = 37; break;
    case 11: r = 41; break;
    case 12: r = 43; break;
    case 13: r = 47; break;
    case 14: r = 53; break;
    case 15: r = 59; break;
    case 16: r = 61; break;
    case 17: r = 67; break;
    case 100: r = 71; break;
    case -1: r = 73; break;
    default: r = 1000;
    }
    return r;
}

void calls() {
    show("fib 20", fib(20));
    show("six parameters", weigh(1, 2, 3, 4, 5, 6));
    show("40 locals", many_locals());
    int codes = code_of(100) + code_of(-1);
    for (int i = 0; i < 20; i++) codes += code_of(i) * (i + 1);
    show("switch", codes);
    print("hex ");
    print_byte(0xA5);
    put_char(' ');
    put_hex(12);
    println("");
}

int main() {
    println("board test");
    arithmetic();
    comparisons();
    loops();
    arrays();
    globals();
    calls();
    println("done");
    return 0;
}
