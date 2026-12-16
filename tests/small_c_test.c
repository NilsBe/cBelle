// cBelle: the small things of C (plan_sprache.md G5) on every target, with the console functions all have: extern,
// signed, +x, (void)x, a value alone as a statement, <stdint.h>, __func__, __LINE__, __FILE__, a pointer of the top
// level with &g or an array, a struct declared in a function; arrays one behind the other in a declaration,
// *(int *)p = v, a #define whose name is in its value, ")" as an argument behind ... Each line is a check;
// gcc -m32 -funsigned-char -fwrapv prints the same lines (small_c_test.out).
#include "console.c"
#include <stdint.h>
#include <stdarg.h>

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

extern int counter;
extern int bump(int by);

struct spot {
    int x, y;
};
extern int later_table[], later_count;
extern char later_text[];
extern struct spot later_spot;

int use_counter() {
    extern int later_add;
    return bump(2) + counter + later_table[1] + later_count + later_text[0] - 'A' + later_spot.y + later_add;
}

int later_table[3] = {100, 200, 300};
int later_count = 1000;
char later_text[] = "BC";
struct spot later_spot = {5, 6};
int later_add = 7;

int counter = 10;

int bump(int by) {
    counter += by;
    return counter;
}

signed int s_int = -5;
signed short s_short = -300;
signed s_alone = -7;

int table[4] = {1, 2, 3, 4};
int value = 42;
int *value_pointer = &value;
int *table_pointer = table;
char text[] = "abc";
char *text_pointer = text;
unsigned u_value = 7;
unsigned *u_pointer = &u_value;
struct pair {
    int a, b;
};
struct pair one_pair = {3, 4};
struct pair *pair_pointer = &one_pair;
struct pair pairs[2] = {{5, 6}, {7, 8}};
struct pair *pairs_pointer = pairs;

int square(int x) {
    return x * x;
}

char *name_of_function() {
    return __func__;
}

int effects = 0;

int touch() {
    effects++;
    return effects;
}


// int a[3], b[3]: both in the frame (cbelle counted the first one only)
int two_arrays() {
    int a[3], b[3], c = 5;
    char d[6] = "abc", e[9];
    a[2] = 1;
    b[2] = 20;
    e[8] = 3;
    return a[2] + b[2] + c + d[1] + e[8];
}

// the lengths of the n texts behind n (a string ")" or "(" is a text, not a bracket of the call)
int lengths(int n, ...) {
    va_list ap;
    va_start(ap, n);
    int sum = 0;
    for (int i = 0; i < n; i++) {
        char *s = va_arg(ap, char *);
        while (*s++) sum++;
    }
    va_end(ap);
    return sum;
}

int deep = 4;
#define deep (deep + 10)

int main() {
    show("extern", use_counter());
    show("signed", s_int + s_short + s_alone);
    signed char_is_not_here = +3;
    show("plus", +char_is_not_here + -(+2));
    int x = 5;
    (void)x;
    (void)touch();
    show("void", effects);
    x;
    x + 1;
    touch() + 1;
    show("alone", effects);
    uint8_t u8 = 300;
    int16_t i16 = 40000;
    uint16_t u16 = 70000;
    int32_t i32 = INT32_MAX;
    uint32_t u32 = UINT32_MAX;
    intptr_t ip = -1;
    show("uint8_t", u8);
    show("int16_t", i16);
    show("uint16_t", u16);
    show("int32_t", i32 == 2147483647);
    show("uint32_t", u32 == 4294967295u);
    show("intptr_t", ip);
    show("sizes", sizeof(uint8_t) * 100 + sizeof(int16_t) * 10 + sizeof(uint32_t));
    show_text("func", __func__);
    show_text("func 2", name_of_function());
    show("line", __LINE__);
    char *file = __FILE__;
    int n = 0;
    while (file[n] != 0) n++;
    show("file", n >= 12 && file[n - 1] == 'c' && file[n - 2] == '.');
    show("value pointer", *value_pointer);
    *value_pointer = 43;
    show("value", value);
    show("table pointer", table_pointer[2]);
    show_text("text pointer", text_pointer);
    show("u pointer", *u_pointer);
    show("pair pointer", pair_pointer->a * 10 + pair_pointer->b);
    show("pairs pointer", pairs_pointer[1].b);

    struct inside {
        int x;
        char tag;
    };
    struct inside in = {7, 'i'};
    struct inside *ip2 = &in;
    show("struct inside", ip2->x + in.tag + sizeof(struct inside));

    show("two arrays", two_arrays());
    show("paren strings", lengths(3, ")", "((", ", ;"));
    int cell = 0;
    void *vp = &cell;
    *(int *)vp = 41;
    *(int *)vp += 1;
    show("cast place", cell);
    show("own name", deep);
#undef deep
    show("own name undone", deep);
    return 0;
}
