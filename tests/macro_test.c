// cBelle: macros with parameters, #undef, \ at the end of a line, # and ## (plan_sprache.md C3) on every target, with
// the console functions all have. The traps of C: parentheses, an argument with a comma in ( ) or in a string, a
// macro in an argument and in the text of a macro, a macro without "(" behind it (a name), a macro whose text names
// itself, the blanks of #, ... with __VA_ARGS__. Each line is a check; gcc -m32 -funsigned-char -fwrapv prints the
// same lines (macro_test.out).
#include "console.c"

void show(char *tag, int a) {
    print(tag);
    print(" ");
    print_int(a);
    println("");
}

void show_text(char *tag, char *s) {
    print(tag);
    print(" ");
    println(s);
}

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define SQUARE(x) ((x) * (x))
#define BAD_SQUARE(x) x * x
#define LOWORD(l) ((l) & 0xFFFF)
#define HIWORD(l) (((l) >> 16) & 0xFFFF)
#define RGB(r, g, b) ((r) | ((g) << 8) | ((b) << 16))
#define TEXT(x) #x
#define TEXT2(x) TEXT(x)
#define JOIN(a, b) a ## b
#define NEG(x) -x
#define ADD3(a, b, c) (a + b + c)
#define NONE() 42
#define EMPTY(x)
#define FIRST(a, ...) (a)
#define COUNT_ARGS(...) count_args(0, __VA_ARGS__)
#define SHOW_ALL(tag, ...) show(tag, sum_of(__VA_ARGS__, 0))
#define TWICE(x) (2 * (x))
#define QUAD(x) TWICE(TWICE(x))
#define LIMIT 100
#define CLAMP(x) ((x) > LIMIT ? LIMIT : (x))
#define LONG_ONE(a, b) \
    ((a) * 10 + \
     (b))
#define SWAP(t, a, b) { t tmp = a; a = b; b = tmp; }
#define CALL(f, x) f(x)
#define VALUE 7
#define abs(x) my_abs(x)

int count_args(int first, ...) {
    return first;
}

// the numbers up to the 0 behind them
int sum_of(int a, int b, int c, int d) {
    if (b == 0) return a;
    if (c == 0) return a + b;
    if (d == 0) return a + b + c;
    return a + b + c + d;
}

int my_abs(int v) {
    return v < 0 ? -v : v;
}

int twice(int v) {
    return 2 * v;
}

// a macro whose text names itself: the name inside stays the function (as in C)
#define twice(x) (twice(x) + 1)

int calls = 0;

int next() {
    calls++;
    return calls;
}

int main() {
    show("max", MAX(3, 7));
    show("max expr", MAX(2 + 3, 4 * 1));
    show("square", SQUARE(1 + 2));
    show("bad square", BAD_SQUARE(1 + 2));
    show("loword", LOWORD(0x12345678));
    show("hiword", HIWORD(0x12345678));
    show("rgb", RGB(1, 2, 3));
    show_text("text", TEXT(hello   world));
    show_text("text string", TEXT("a\b" 'c'));
    show_text("text value", TEXT2(VALUE));
    show_text("text value raw", TEXT(VALUE));
    int ab = 5, xy7 = 9;
    show("join", JOIN(a, b));
    show("join number", JOIN(xy, 7));
    show("neg", NEG(-1));
    show("comma in parens", ADD3((1, 2), 3, 4));
    show_text("comma in string", TEXT2("x,y"));
    show("no args", NONE());
    EMPTY(this is dropped);
    show("first", FIRST(9, 8, 7));
    show("varargs", COUNT_ARGS(5, 6));
    SHOW_ALL("sum", 1, 2, 3);
    show("nested", QUAD(3));
    show("value in macro", CLAMP(150));
    show("value in macro 2", CLAMP(VALUE));
    show("over lines", LONG_ONE(4,
                                2));
    int a = 1, b = 2;
    SWAP(int, a, b);
    show("swap", a * 10 + b);
    show("call", CALL(twice, 21));
    show("self", abs(-5));
    show("self twice", twice(10));
    show("once", MAX(next(), 0));
    show("calls", calls);
    int (*f)(int) = twice;
    show("pointer", f(4));
    show("max nested", MAX(1, MAX(5, 3)));
    show("max nested 2", MAX(MAX(2, 9), MAX(4, 6)));
    show("self in argument", MAX(twice(1), 0));
    show_text("text expanded", TEXT2(MAX(1, 2)));
    show_text("text minus", TEXT2(-VALUE+1));
    show("neg value", NEG(-VALUE));
#undef MAX
#define MAX(a, b) ((a) < (b) ? (b) : (a))
    show("redefined", MAX(1, 2));
#undef VALUE
#ifdef VALUE
    show("undef", 0);
#else
    show("undef", 1);
#endif
#define VALUE 8
    show("value again", VALUE);
    int MAX = 3;
    show("name alone", MAX);
    return 0;
}
