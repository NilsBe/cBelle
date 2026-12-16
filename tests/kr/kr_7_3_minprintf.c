// K&R 7.3: a small printf of its own with a variable argument list (va_list, va_start, va_arg, va_end)
#include <stdio.h>
#include <stdarg.h>

/* minprintf: understands %d, %f, %s, %c and %%, the rest is copied */
void minprintf(char *fmt, ...) {
    va_list ap;
    char *p, *sval;
    int ival;
    double dval;

    va_start(ap, fmt);
    for (p = fmt; *p; p++) {
        if (*p != '%') {
            putchar(*p);
            continue;
        }
        switch (*++p) {
        case 'd':
            ival = va_arg(ap, int);
            printf("%d", ival);
            break;
        case 'f':
            dval = va_arg(ap, double);
            printf("%f", dval);
            break;
        case 's':
            for (sval = va_arg(ap, char *); *sval; sval++)
                putchar(*sval);
            break;
        case 'c':
            putchar(va_arg(ap, int));
            break;
        default:
            putchar(*p);
            break;
        }
    }
    va_end(ap);
}

/* sum of n ints */
int sum(int n, ...) {
    va_list ap;
    int total = 0;
    va_start(ap, n);
    while (n-- > 0)
        total += va_arg(ap, int);
    va_end(ap);
    return total;
}

/* the largest of n doubles */
double maxof(int n, ...) {
    va_list ap;
    double m, v;
    va_start(ap, n);
    m = va_arg(ap, double);
    while (--n > 0) {
        v = va_arg(ap, double);
        if (v > m)
            m = v;
    }
    va_end(ap);
    return m;
}

/* passes its list on to vprintf */
void report(char *tag, char *fmt, ...) {
    va_list ap;
    printf("[%s] ", tag);
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
}

int main() {
    minprintf("int %d, double %f, string %s, char %c, percent %%\n", 42, 2.5, "text", 'x');
    minprintf("negative %d and %f\n", -7, -0.125);
    minprintf("no arguments\n");
    printf("sum %d %d %d\n", sum(0), sum(3, 1, 2, 3), sum(5, 10, 20, 30, 40, 50));
    printf("max %g %g\n", maxof(3, 1.5, 9.25, -3.0), maxof(1, -2.0));
    report("info", "%d items, %s\n", 3, "done");
    return 0;
}
