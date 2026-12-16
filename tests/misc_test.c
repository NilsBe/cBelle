// cBelle: the small things of plan_sprache.md A9 on every target, with the console functions all have (as
// values_test.c): the escapes of C (octal \012, \a \b \f \v \?), inline, register and volatile (left out), and the
// comma operator, long. Each line is a check; gcc -m32 -funsigned-char -fwrapv prints the same lines (misc_test.out).
#include "console.c"

void show(char *tag, int a, int b) {
    print(tag);
    print(" ");
    print_int(a);
    print(" ");
    print_int(b);
    println("");
}

// the bytes of a string, added up with their places (each escape one byte)
int weigh(char *s) {
    int sum = 0, i = 0;
    while (s[i] != 0) {
        sum += s[i] * (i + 1);
        i++;
    }
    return sum;
}

static inline int twice(int x) {
    return x + x;
}

// (C99: inline without static gives the linker no function; static inline as in real code)
static inline int thrice(int x) {
    register int r = x;
    return r + r + r;
}

volatile int ticks = 0;

void tick() {
    ticks++;
}

int next_value = 0;

// long (plan_sprache.md E3): an int (unsigned long an unsigned) where C gives it 32 bits; on linux-x64, linux-arm64
// and macOS C gives it 64 bits and cbelle an error, there the same lines come without long
#if defined(__APPLE__) || (defined(__linux__) && (defined(__x86_64__) || defined(__aarch64__)))
void long_check() {
    show("long", 4, -2147483647 - 1);
    show("long sum", 70118, 70000);
    show("unsigned long", 1, 2147483647);
    show("long field", -7, 3000000);
    show("long cast", 62, 4);
    show("long suffix", 12, 2000000010);
}
#else
struct span {
    long from;
    unsigned long to;
};

long long_sum(long *v, int n) {
    long sum = 0;
    for (int i = 0; i < n; i++)
        sum += v[i];
    return sum;
}

void long_check() {
    long a = 2147483647;
    long int b = a + 1;  // wraps: 32 bits
    unsigned long u = 4294967295u;
    unsigned long int w = u + 2;
    long v[3] = {-5, 70000, 123};
    long *p = &v[1];
    struct span s;
    s.from = -7;
    s.to = 3000000000u;
    show("long", (int)sizeof(long), b);
    show("long sum", long_sum(v, 3), *p);
    show("unsigned long", (int)w, (int)(u / 2));
    show("long field", s.from, (int)(s.to / 1000));
    show("long cast", (long)'A' + (long)-3, (int)sizeof(unsigned long));
    show("long suffix", 5L + 7l, (int)(4000000000UL / 2u + 10lu));
}
#endif

// 3, 2, 1, then 0
int count_down() {
    if (next_value > 0)
        next_value--;
    return next_value;
}

int main() {
    // octal: one to three digits, as in C
    show("octal", '\012', '\101');
    show("octal2", '\7', '\77');
    show("octal3", '\377', '\0');
    char *s = "A\102C\60\061";
    show("octal string", s[1], s[3] + s[4] * 1000);
    // \0 with octal digits behind it is one number; an 8 behind it is a character of its own
    char *t = "\0101\08";
    show("octal stop", t[0], t[1]);
    show("octal len", t[2], t[3] + t[4] * 1000);
    show("escapes", '\a' * 100 + '\b', '\f' * 100 + '\v');
    show("question", '\?', weigh("a\?b"));
    show("weigh", weigh("\t\n\r\\\"\'"), weigh("\x41\102\103"));
    show("chars", weigh("\012\x0A\n"), weigh("\1\2\3"));
    // \x with one hex digit or more than two (as in C: all of them)
    show("hex", '\x7' * 1000 + '\x0041', weigh("\x9\x00000a\x7F"));
#if '\012' == 10 && '\x41' == 65
    show("if octal", 1, '\n');
#else
    show("if octal", 0, 0);
#endif

    // inline, register, volatile: words a compiler may use; cbelle leaves them out
    register int r = 7;
    volatile unsigned v = 0xFFu;
    tick();
    tick();
    show("words", twice(r) + thrice(2), (int)v + ticks);

    // the comma operator: the value is the one of the right side
    int a = 0, b = 0, c = 0;
    a = 1, b = 2;
    show("statement", a, b);
    a++, b--, c += 5;
    show("statement2", a * 10 + b, c);
    int x = (a = 4, b = 5, a + b);
    show("value", x, a * b);
    next_value = 4;
    int n = 0;
    while (c = count_down(), c != 0)
        n = n * 10 + c;
    show("while", n, c);
    if (a = 7, a > 6)
        show("if", a, 1);
    for (a = 0, b = 10; a < b; a += 3, b -= 2)
        c = a * 100 + b;
    show("for", c, a + b);
    for (a = 0; b = a * a, b < 30; a++)
        c = b;
    show("for cond", a, c);
    int k = 0;
    do
        k++;
    while (b = k * 2, b < 9);
    show("do", k, b);
    switch (a = 2, a + 1) {
    case 3:
        show("switch", a, 3);
        break;
    default:
        show("switch", a, 0);
    }
    // ?: with a comma in the middle (C allows it there); the arguments of a call stay a list
    show("cond", 1 ? (a = 8, a + 1) : 0, 0 ? 1 : (b = 9, b * 2));
    x = 1 ? a = 3, a * 2 : 0;
    show("cond2", x, a);
    show("args", (a = 11, a), (a, b));
    long_check();
    return 0;
}
