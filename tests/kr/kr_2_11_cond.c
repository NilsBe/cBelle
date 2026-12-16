// K&R 2.11: conditional expressions, max, an array ten per line, plural with %s, lower with ?: (exercise 2-10)
#include <stdio.h>

int lower(int c) {
    return c >= 'A' && c <= 'Z' ? c + 'a' - 'A' : c;
}

int main() {
    int a[23];
    int i, n, z;
    char *s = "Conditional EXPRESSION";
    double d;

    n = 23;
    for (i = 0; i < n; i++)
        a[i] = i * i;
    for (i = 0; i < n; i++)
        printf("%4d%c", a[i], (i % 10 == 9 || i == n - 1) ? '\n' : ' ');
    for (n = 0; n < 3; n++)
        printf("You have %d item%s.\n", n, n == 1 ? "" : "s");
    z = (3 > 7) ? 3 : 7;
    printf("max %d\n", z);
    d = (n > 0) ? 2.5 : 1;
    printf("%g %g\n", d, (n < 0) ? 2.5 : 1);
    for (i = 0; s[i]; i++)
        putchar(lower(s[i]));
    putchar('\n');
    i = 5;
    printf("%s\n", i < 0 ? "negative" : i == 0 ? "zero" : "positive");
    return 0;
}
