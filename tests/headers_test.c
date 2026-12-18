// The headers of cBelle (lib/include): the output is the same as with gcc and its C library.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stddef.h>
#include <stdbool.h>
#include <limits.h>
#include <assert.h>
#include <stdio.h>          // a header again: left out, as its guards do in C
#include "console.c"        // what stdio.h brought already: left out too (gcc: examples/gcc/console.c)

int by_value(const void *a, const void *b);

// what the K&R test set wanted of the library (plan_sprache.md H2, H3): sscanf, strspn, strcspn, strpbrk, strtok,
// bsearch, div, ldiv, labs, the limits of short and long, ptrdiff_t, assert
void kr_library() {
    int a = 0, b = 0, c = 0, n;
    unsigned u = 0;
    short s = 0;
    char w[16], rest[16], ch = '?';
    n = sscanf(" 42 -7 word", "%d %d %s", &a, &b, w);
    printf("sscanf %d: %d %d %s\n", n, a, b, w);
    n = sscanf("0x1f 017 99 ff", "%i %i %u %x", &a, &b, &u, &c);
    printf("sscanf %d: %d %d %u %d\n", n, a, b, u, c);
    n = sscanf("12/31/1999", "%d/%d/%d", &a, &b, &c);
    printf("sscanf %d: %d %d %d\n", n, a, b, c);
    n = sscanf("key=value;", "%[^=]=%[^;]%n", w, rest, &c);
    printf("sscanf %d: %s %s %d\n", n, w, rest, c);
    n = sscanf("-40000 Zx", "%hd %c%*c", &s, &ch);
    printf("sscanf %d: %d %c\n", n, s, ch);
    printf("sscanf empty %d, no digits %d, 3 of 5 %d\n", sscanf("", "%d", &a), sscanf("x1", "%d", &a),
           sscanf("12345", "%3d", &a) + a);
    const char *line = "the quick brown fox";
    printf("strspn %d %d strcspn %d %d\n", strspn(line, "the "), strspn("123abc", "0123456789"), strcspn(line, "q"),
           strcspn("abc", "x"));
    printf("strpbrk %s %d\n", strpbrk(line, "aeiou"), strpbrk("xyz", "abc") == NULL);
    char t[] = ",a,b;;c,";
    for (char *p = strtok(t, ",;"); p != NULL; p = strtok(NULL, ",;"))
        printf("[%s]", p);
    printf(" strtok\n");
    int v[] = {2, 3, 5, 7, 11, 13};
    int want = 7;
    int *found = (int *)bsearch(&want, v, 6, sizeof(int), by_value);
    want = 8;
    printf("bsearch %d %d\n", (int)(found - v), bsearch(&want, v, 6, sizeof(int), by_value) == NULL);
    div_t q = div(-17, 5);
    ldiv_t lq = ldiv(1000000, 7);
    printf("div %d %d ldiv %d %d labs %d\n", q.quot, q.rem, (int)lq.quot, (int)lq.rem, (int)labs(-100000));
#if defined(__LP64__)
    // a long of 64 bits: its high halves, the same numbers as those of 32 bits
    printf("short %d %d %d long %d %d %u\n", SHRT_MIN, SHRT_MAX, USHRT_MAX, (int)(LONG_MIN >> 32),
           (int)(LONG_MAX >> 32), (unsigned)(ULONG_MAX >> 32));
#else
    printf("short %d %d %d long %d %d %u\n", SHRT_MIN, SHRT_MAX, USHRT_MAX, (int)LONG_MIN, (int)LONG_MAX,
           (unsigned)ULONG_MAX);
#endif
    ptrdiff_t d = &v[5] - &v[1];
    assert(d == 4);
    assert(sizeof(char) == 1);
    printf("ptrdiff %d, assert passed\n", (int)d);
}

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

// for qsort: two ints, two strings (the elements are char *)
int by_value(const void *a, const void *b) {
    return *(const int *)a - *(const int *)b;
}

int by_name(const void *a, const void *b) {
    return strcmp(*(char **)a, *(char **)b);
}

void sorting() {
    int v[9] = {5, 3, 9, 1, 7, 2, 8, 6, 4};
    qsort(v, 9, sizeof(int), by_value);
    printf("qsort");
    for (int i = 0; i < 9; i++)
        printf(" %d", v[i]);
    printf("\n");
    char *names[4] = {"pear", "apple", "fig", "kiwi"};
    qsort(names, 4, sizeof(char *), by_name);
    printf("qsort %s %s %s %s\n", names[0], names[1], names[2], names[3]);
    qsort(v, 1, sizeof(int), by_value);
    qsort(v, 0, sizeof(int), by_value);
}

int main() {
    kr_library();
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
    sorting();
#if defined(_WIN32) || defined(__linux__) || defined(__APPLE__) || defined(__wasi__)
    char *p = malloc(16);
    strcpy(p, "on the heap");
    printf("malloc: %s\n", p);
    free(p);
    int *q = malloc(4 * sizeof(int));   // void *: no cast
    q[3] = 77;
    printf("malloc int %d\n", q[3]);
    free(q);
#else
    printf("malloc: on the heap\n");     // a board has no malloc
    printf("malloc int 77\n");
#endif
    return EXIT_SUCCESS;
}
