// schar_test.c: signed char, a byte with its sign (char itself is unsigned in cbelle), and int8_t of <stdint.h>: a
// variable, a parameter, a value of a function, a global with a value, a pointer, arrays (global, local, with values),
// fields of a struct, casts, sizeof, ++ and += on a variable and on an element. Output schar_test.out, the same as gcc.
#include <stdio.h>
#include <stdint.h>

signed char g = -5;
signed char table[4] = {-1, 127, -128, 3};
signed char zeros[6];
int8_t small = -100;

struct sample {
    unsigned char c;
    signed char level;
    short s;
    signed char deltas[3];
};

struct sample one;

signed char half(signed char x) {
    return x / 2;
}

int sum(signed char *p, int n) {
    int total = 0;
    for (int i = 0; i < n; i++) total += p[i];
    return total;
}

signed char wrap(int x) {
    return x;
}

int main() {
    signed char a = -3, b = 200;
    printf("a %d b %d g %d small %d\n", a, b, g, small);
    printf("half %d %d wrap %d %d %d\n", half(-7), half(a), wrap(255), wrap(128), wrap(127));
    printf("table %d %d %d %d sum %d\n", table[0], table[1], table[2], table[3], sum(table, 4));
    signed char local[5] = {-10, -20, 30};
    printf("local %d %d %d %d sum %d\n", local[0], local[1], local[2], local[4], sum(local, 5));
    signed char *p = table + 1;
    printf("p %d %d *p %d p - table %d\n", p[0], p[1], *p, (int)(p - table));
    p++;
    printf("p++ %d\n", *p);
    table[3] = -50;
    table[3] += -100;
    printf("table[3] %d\n", table[3]);
    zeros[2] = 250;
    zeros[2]++;
    int old = zeros[2]++;
    printf("zeros %d %d %d\n", zeros[1], zeros[2], old);
    a = 127;
    a++;
    printf("a++ %d\n", a);
    a = -128;
    a--;
    printf("a-- %d\n", a);
    int c = (a = 300);
    printf("a = 300: %d %d\n", c, a);
    one.c = 200;
    one.level = 200;
    one.s = -2;
    one.deltas[0] = -1;
    one.deltas[2] = 129;
    struct sample *q = &one;
    q->level -= 1;
    printf("one %d %d %d %d %d %d\n", one.c, one.level, q->s, q->deltas[0], q->deltas[1], one.deltas[2]);
    printf("cast %d %d %d\n", (signed char)255, (signed char)0x180, (int)(signed char)-1 + (unsigned char)255);
    printf("sizeof %d %d %d %d %d\n", (int)sizeof(signed char), (int)sizeof(int8_t), (int)sizeof a, (int)sizeof table,
           (int)sizeof(struct sample));
    signed char *r = &a;
    *r = -9;
    printf("&a %d compare %d %d\n", a, a < 0, table[2] < table[0]);
    printf("min %d max %d\n", INT8_MIN, INT8_MAX);
    return 0;
}
