// The headers of cBelle (lib/include): the output is the same as with gcc and its C library.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stddef.h>
#include <stdbool.h>
#include <limits.h>
#include <stdio.h>          // a header again: left out, as its guards do in C
#include "console.c"        // what stdio.h brought already: left out too (gcc: examples/gcc/console.c)

// below 0, 0 or above 0 as -1, 0, 1 (C says only the sign)
int sign(int v) {
    if (v < 0)
        return -1;
    return v > 0;
}

void strings() {
    char a[32];
    char b[32];
    strcpy(a, "hello");
    printf("strlen %d, strcpy %s\n", strlen(a), a);
    strcat(a, ", world");
    printf("strcat %s (%d)\n", a, strlen(a));
    strncpy(b, "abcdef", 3);
    b[3] = 0;
    printf("strncpy %s\n", b);
    strncat(b, "xyz123", 2);
    printf("strncat %s\n", b);
    printf("strcmp %d %d %d\n", sign(strcmp("abc", "abd")), sign(strcmp("abc", "abc")), sign(strcmp("b", "abc")));
    printf("strncmp %d %d\n", sign(strncmp("abcx", "abcy", 3)), sign(strncmp("abcx", "abcy", 4)));
    printf("strchr %s, strrchr %s, strstr %s\n", strchr(a, 'o'), strrchr(a, 'o'), strstr(a, "wor"));
    if (strchr(a, 'q') == NULL && strstr(a, "xyz") == NULL)
        printf("not found: NULL\n");
    memset(b, '-', 5);
    b[5] = 0;
    printf("memset %s\n", b);
    memcpy(b, "12345", 3);
    printf("memcpy %s\n", b);
    strcpy(b, "abcdefgh");
    memmove(b + 2, b, 5);
    printf("memmove %s\n", b);
    printf("memcmp %d %d\n", sign(memcmp("ab\0c", "ab\0d", 4)), sign(memcmp("ab", "ab", 2)));
    printf("memchr %s\n", memchr("find me", 'm', 7));
}

void classes() {
    char *s = "aZ5 _\t~";
    for (int i = 0; s[i] != 0; i++) {
        int c = s[i];
        printf("%d: %d%d%d%d%d%d%d%d%d%d%d %c%c\n", c, isdigit(c) != 0, isalpha(c) != 0, isalnum(c) != 0,
               isupper(c) != 0, islower(c) != 0, isxdigit(c) != 0, isspace(c) != 0, iscntrl(c) != 0,
               isprint(c) != 0, isgraph(c) != 0, ispunct(c) != 0, toupper(c) == '\t' ? 't' : toupper(c),
               tolower(c) == '\t' ? 't' : tolower(c));
    }
}

int main() {
    puts("puts: a line");
    putchar('p');
    putchar('\n');
    printf("EOF %d, EXIT %d %d\n", EOF, EXIT_SUCCESS, EXIT_FAILURE);
    printf("abs %d %d, atoi %d %d %d\n", abs(-7), abs(7), atoi("  -123x"), atoi("+42"), atoi("z"));
    srand(5);
    int r1 = rand();
    int r2 = rand();
    srand(5);
    bool same = rand() == r1 && rand() == r2;
    printf("rand: in range %d, again the same after srand %d\n", r1 >= 0 && r1 <= RAND_MAX, same == true);
    size_t n = 3;
    printf("size_t %u, bool %d %d\n", n, true, false);
    printf("limits %d %d %u %d %d\n", INT_MAX, INT_MIN, UINT_MAX, CHAR_BIT, UCHAR_MAX);
    strings();
    classes();
#if defined(_WIN32) || defined(__linux__) || defined(__APPLE__) || defined(__wasi__)
    char *p = malloc(16);
    strcpy(p, "on the heap");
    printf("malloc: %s\n", p);
    free(p);
#else
    printf("malloc: on the heap\n");     // a board has no malloc
#endif
    return EXIT_SUCCESS;
}
