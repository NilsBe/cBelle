// K&R 7.2: formatted output: printf with flags, field widths and precisions for numbers and strings
#include <stdio.h>

int main() {
    char *s = "hello, world";
    int i = 42, n = -17;
    long big = 123456789L;
    double x = 3.14159265, y = -0.000123, z = 12345.678;

    /* integers */
    printf("[%d] [%5d] [%-5d] [%05d] [%+d] [% d]\n", i, i, i, i, i, i);
    printf("[%d] [%6d] [%-6d] [%06d]\n", n, n, n, n);
    printf("[%x] [%X] [%#x] [%o] [%#o] [%8x]\n", 255, 255, 255, 8, 8, 48879);
    printf("[%u] [%ld] [%10ld] [%c] [%3c] [%-3c] [%%]\n", 4000000000u, big, big, 'A', 'B', 'C');
    printf("[%.3d] [%8.4d] [%-8.4d]\n", 7, 7, 7);
    printf("[%*d] [%-*d] [%.*f]\n", 6, i, 6, i, 2, x);

    /* floating point */
    printf("[%f] [%.2f] [%10.3f] [%-10.1f] [%.0f]\n", x, x, x, x, x);
    printf("[%e] [%.2e] [%E] [%12.4e]\n", z, z, y, x);
    printf("[%g] [%g] [%g] [%.3g] [%G]\n", x, y, z, z, 1e-10);
    printf("[%f] [%08.2f] [%+.1f]\n", y, x, x);

    /* strings, as in the table of the book */
    printf(":%s:\n", s);
    printf(":%10s:\n", s);
    printf(":%.10s:\n", s);
    printf(":%-10s:\n", s);
    printf(":%.15s:\n", s);
    printf(":%-15s:\n", s);
    printf(":%15.10s:\n", s);
    printf(":%-15.10s:\n", s);
    printf(":%.*s:\n", 5, s);

    /* a table */
    for (i = 1; i <= 5; i++)
        printf("%3d %6.2f %-8s|\n", i, i * 1.5, i % 2 ? "odd" : "even");
    return 0;
}
