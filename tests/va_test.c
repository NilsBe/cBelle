// Functions with ... (va_list, va_start, va_arg, va_end, va_copy): the output is the same as with gcc.
#include <stdarg.h>
#include "console.c"

struct point {
    int x, y;
};

// the sum of n numbers
int sum(int n, ...) {
    va_list ap;
    va_start(ap, n);
    int total = 0;
    for (int i = 0; i < n; i++)
        total += va_arg(ap, int);
    va_end(ap);
    return total;
}

// the texts up to a 0, one behind the other
void join(char *first, ...) {
    va_list ap;
    va_start(ap, first);
    char *s = first;
    while (s != 0) {
        print(s);
        s = va_arg(ap, char *);
    }
    va_end(ap);
    println("");
}

// a small printf: %d %u %x %s %c %p (a struct point *) and %%
void out(char *format, ...) {
    va_list ap;
    va_start(ap, format);
    for (int i = 0; format[i] != 0; i++) {
        if (format[i] != '%') {
            put_char(format[i]);
            continue;
        }
        i++;
        int c = format[i];
        if (c == 'd') print_int(va_arg(ap, int));
        else if (c == 'u') {
            unsigned u = va_arg(ap, unsigned);
            char digits[12];
            int n = 0;
            do {
                digits[n++] = '0' + u % 10;
                u = u / 10;
            } while (u != 0);
            while (n > 0) put_char(digits[--n]);
        } else if (c == 'x') {
            unsigned u = va_arg(ap, unsigned);
            char *hex = "0123456789abcdef";
            for (int shift = 28; shift >= 0; shift -= 4) put_char(hex[(u >> shift) & 15]);
        } else if (c == 's') print(va_arg(ap, char *));
        else if (c == 'c') put_char(va_arg(ap, int));
        else if (c == 'p') {
            struct point *p = va_arg(ap, struct point *);
            print("(");
            print_int(p->x);
            print(", ");
            print_int(p->y);
            print(")");
        } else put_char(c);
    }
    va_end(ap);
}

// the largest of its arguments behind the first two (their number, and the start value)
int largest(int n, int start, ...) {
    va_list ap;
    va_start(ap, start);
    int most = start;
    for (int i = 0; i < n; i++) {
        int v = va_arg(ap, int);
        if (v > most) most = v;
    }
    va_end(ap);
    return most;
}

// the numbers twice: once to count, once with a copy of the list
int twice(int n, ...) {
    va_list ap, copy;
    va_start(ap, n);
    va_copy(copy, ap);
    int a = 0, b = 0;
    for (int i = 0; i < n; i++) a += va_arg(ap, int);
    for (int i = 0; i < n; i++) b += 10 * va_arg(copy, int);
    va_end(copy);
    va_end(ap);
    return a + b;
}

// a va_list as a parameter: the work of out for a list that has started already
int count_rest(int n, va_list ap) {
    int c = 0;
    for (int i = 0; i < n; i++) {
        if (va_arg(ap, int) > 0) c++;
    }
    return c;
}

int positives(int n, ...) {
    va_list ap;
    va_start(ap, n);
    int c = count_rest(n, ap);
    va_end(ap);
    return c;
}

int main() {
    struct point p;
    p.x = 3;
    p.y = -4;
    out("sum: %d %d %d\n", sum(0), sum(1, 5), sum(4, 1, 2, 3, 4));
    join("one", ", ", "two", ", ", "three", (char *)0);
    join("alone", (char *)0);
    out("%s is %d, %u, %x, %c%c, 100%%\n", "minus one", -1, 4000000000u, 48879, 'o', 'k');
    out("point %p\n", &p);
    out("largest: %d %d\n", largest(3, 0, 7, -2, 9), largest(0, -5));
    out("twice: %d\n", twice(3, 1, 2, 3));
    out("positives: %d\n", positives(5, 1, -2, 3, 0, 5));
    // a call with ... in an argument of a call with ...
    out("nested: %d %d\n", sum(2, sum(2, 1, 2), sum(3, 10, 20, 30)), largest(2, sum(1, 4), 1, sum(2, 3, 3)));
    int a = 6, b = 7;
    out("locals: %d %d %s\n", a * b, sum(2, a, b), "end");
    return 0;
}
