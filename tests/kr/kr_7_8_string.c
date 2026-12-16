// K&R 7.8: miscellaneous functions: string operations, character class tests and ungetc
#include <stdio.h>
#include <string.h>
#include <ctype.h>

/* read an integer from stdin with getc, give back the first character after it with ungetc */
int readint(int *v) {
    int c, sign = 1, n = 0;
    while ((c = getc(stdin)) == ' ' || c == '\t' || c == '\n')
        ;
    if (c == EOF)
        return 0;
    if (c == '-') {
        sign = -1;
        c = getc(stdin);
    }
    if (!isdigit(c)) {
        ungetc(c, stdin);
        return -1;
    }
    for (; isdigit(c); c = getc(stdin))
        n = 10 * n + (c - '0');
    ungetc(c, stdin);
    *v = sign * n;
    return 1;
}

int main() {
    char s[64], t[64];
    char *p;
    int c, v, r;

    strcpy(s, "hello");
    strcat(s, ", world");
    printf("%s (%d)\n", s, (int) strlen(s));
    strncpy(t, s, 5);
    t[5] = '\0';
    printf("strncpy: %s\n", t);
    strncat(t, "!!!???", 3);
    printf("strncat: %s\n", t);
    printf("strcmp: %d %d %d\n", strcmp("abc", "abc") == 0, strcmp("abc", "abd") < 0, strcmp("b", "a") > 0);
    printf("strncmp: %d %d\n", strncmp("abcdef", "abcxyz", 3) == 0, strncmp("abcdef", "abcxyz", 4) < 0);
    p = strchr(s, 'o');
    printf("strchr: %s\n", p);
    p = strrchr(s, 'o');
    printf("strrchr: %s\n", p);
    printf("strchr none: %d\n", strchr(s, 'z') == NULL);

    /* the character class tests over a few characters */
    for (p = "aZ5 \t.!_\n"; *p; p++) {
        c = *p;
        printf("%3d: alpha %d upper %d lower %d digit %d alnum %d space %d punct %d -> %c%c\n",
               c, isalpha(c) != 0, isupper(c) != 0, islower(c) != 0, isdigit(c) != 0, isalnum(c) != 0,
               isspace(c) != 0, ispunct(c) != 0, isprint(c) ? toupper(c) : '?', isprint(c) ? tolower(c) : '?');
    }
    printf("xdigit: %d %d %d cntrl: %d %d\n", isxdigit('f') != 0, isxdigit('G') != 0, isxdigit('9') != 0,
           iscntrl('\n') != 0, iscntrl('a') != 0);

    /* ungetc: numbers and the words between them */
    while ((r = readint(&v)) != 0) {
        if (r > 0)
            printf("number %d\n", v);
        else {
            printf("word ");
            while ((c = getc(stdin)) != EOF && !isspace(c))
                putchar(c);
            putchar('\n');
        }
    }
    return 0;
}
