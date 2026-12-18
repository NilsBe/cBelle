// The small gaps of the tcc trial run (plan_tcc.md 18-23) and what came with them: ++ and -- of a place in
// parentheses (*(++(p->buf)), (k)++, (x) = v), a typedef in a function (up to the end of its block, hiding one outside
// it), sizeof of a string, a chain behind parentheses in sizeof (sizeof((tab)[0]) of a macro countof), a place behind
// the value of a call (f(x)[i] = v, f(x)->field = v), a void * for a pointer to a function and back and a function
// declared in a body (unsigned half(int n); as K&R 4.2 writes it, called above its definition), and the names of the
// console (print, millis, args, put_char) as the program's own: <stdio.h> alone takes them as con_print ... (K&R 6.8
// has a print of its own), and __cbelle_wide and __cbelle_float of the library in a condition with more in it (a 0 or
// a 1 as any other; cbelle crashed on it before). The output is gaps_test.out, which gcc gives too (gcc -m32
// -funsigned-char).
#include <stdio.h>
#include <string.h>

#define countof(tab) (sizeof(tab) / sizeof((tab)[0]))

int gate_and(int x);

typedef int number;

// the names of the console, the program's own (without #include "console.c")
int millis = 7;
char *args = "own args";

void print(char *what, int n) {
    printf("%s %d\n", what, n);
}

int put_char(int c) {
    return putchar(c);
}

struct reader {
    char *buf;
    int line;
};

struct node {
    int value;
    short small[3];
    struct node *next;
};

struct node first_node, second_node;
int (*operation)(int);
int table[7];

struct node *head() {
    return &first_node;
}

char *same(char *s) {
    return s;
}

int twice(int x) {
    return 2 * x;
}

int plus_one(int x) {
    return x + 1;
}

// the address of a function as a void *, as dlsym and GetProcAddress give it
void *lookup(int which) {
    if (which == 1) return (void *)twice;
    return (void *)plus_one;
}

// the next byte of the reader, as tcc's inp() reads it: *(++(file->buf_ptr))
int next_byte(struct reader *r) {
    return *(++(r->buf));
}

int typedefs() {
    typedef unsigned int U;
    U u = 4000000000U;
    U list[2], *p = list;
    list[1] = 7;
    int sum = 0;
    {
        typedef char U;
        U c = 300;
        sum = c + (int)sizeof(U);
    }
    for (int i = 0; i < 2; i++) {
        typedef short number;
        number n = 70000;
        sum = sum + n + (int)sizeof(number);
    }
    number big = 100000;
    printf("typedef: %u %u %d %d %d\n", u, p[1], sum, (int)sizeof(U), big);
    return sum;
}

int main() {
    char text[16] = "abcdef";
    struct reader r;
    r.buf = text;
    r.line = 1;
    int a = next_byte(&r);
    int b = next_byte(&r);
    ++(r.line);
    (r.line)++;
    int k = 10;
    --(k);
    (k) += 5;
    ((k)) *= 2;
    int k2 = ++(k);
    printf("parentheses: %c %c %d %d %d\n", a, b, r.line, k, k2);

    typedefs();

    int grid[3][4];
    printf("sizeof: %d %d %d %d %d %d\n", (int)sizeof("abc"), (int)sizeof "two" "parts", (int)countof(table),
           (int)countof(grid), (int)sizeof((grid)[1]), (int)sizeof((first_node).small));

    same(text)[0] = 'X';
    strcpy(text, "hello")[4] = '!';
    same(text)[1]++;
    head()->value = 5;
    head()->small[2] = 40000;
    first_node.next = &second_node;
    head()->next->value += 9;
    head()->value--;
    int v = same(text)[2] = 'L';
    printf("call places: %s %d %d %d %d\n", text, first_node.value, first_node.small[2], second_node.value, v);

    operation = lookup(1);
    int (*other)(int) = lookup(2);
    void *back = operation;
    int (*again)(int) = back;
    printf("void * and functions: %d %d %d %d\n", operation(21), other(41), again(4), back == (void *)twice);
    unsigned scaled(int n, int by);
    unsigned half(int n);
    int (*keep)(int);
    keep = twice;
    printf("declared in the body: %d %d %d\n", half(9) * 10, keep(3), (int)scaled(4, 5));
    printf("gate %d\n", gate_and(4));
    print("own print, millis", millis);
    printf("%s\n", args);
    put_char('!');
    put_char('\n');
    return 0;
}

unsigned half(int n) {
    return n / 2;
}

unsigned scaled(int n, int by) {
    return n * by;
}

// (the last function: cbelle skipped from inside the condition to the end of the file and beyond)
#ifdef __CBELLE__
int gate_and(int x) {
    if (__cbelle_wide && x && 0)
        return 9;
    return x + (__cbelle_float && 0);
}
#else
int gate_and(int x) {
    return x;
}
#endif
