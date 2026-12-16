// K&R 2.7: type conversions, atoi, lower, htoi (exercise 2-3), the book's portable rand/srand, casts, sqrt
#include <stdio.h>
#include <ctype.h>
#include <math.h>

int atoi(const char s[]) {
    int i, n;
    n = 0;
    for (i = 0; s[i] >= '0' && s[i] <= '9'; ++i)
        n = 10 * n + (s[i] - '0');
    return n;
}

int lower(int c) {
    if (c >= 'A' && c <= 'Z')
        return c + 'a' - 'A';
    else
        return c;
}

int htoi(char s[]) {
    int i = 0, n = 0, d;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
        i = 2;
    for (; isxdigit(s[i]); ++i) {
        d = isdigit(s[i]) ? s[i] - '0' : tolower(s[i]) - 'a' + 10;
        n = 16 * n + d;
    }
    return n;
}

unsigned long int next = 1;

int rand(void) {
    next = next * 1103515245 + 12345;
    return (unsigned int)(next / 65536) % 32768;
}

void srand(unsigned int seed) {
    next = seed;
}

int main() {
    int i, n;
    char s[] = "Hello, World 42";
    float f;

    printf("%d %d %d\n", atoi("1234"), atoi("56abc"), atoi(""));
    for (i = 0; s[i] != '\0'; i++)
        putchar(lower(s[i]));
    putchar('\n');
    printf("%d %d %d\n", htoi("0x1F"), htoi("ff"), htoi("0XaBc"));
    srand(1);
    for (i = 0; i < 5; i++)
        printf("%d ", rand());
    printf("\n");
    srand(42);
    printf("%d\n", rand());
    n = 2;
    printf("%.6f\n", sqrt((double)n));
    f = 7 / 2;
    printf("%g %g %d\n", f, 7 / 2.0f, (int)3.99);
    i = 3.7;
    printf("%d %d\n", i, (int)-3.7);
    printf("%d %d\n", -1 < 1u, (unsigned)-1 == 4294967295u);
    printf("%d %d %d\n", isdigit('7') != 0, isupper('a') != 0, toupper('q'));
    return 0;
}
