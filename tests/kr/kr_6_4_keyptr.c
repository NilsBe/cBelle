// K&R 6.4: pointers to structures, the keyword count with a binsearch that returns struct key *
#include <stdio.h>
#include <ctype.h>
#include <string.h>

#define MAXWORD 100

struct key {
    char *word;
    int count;
} keytab[] = {
    { "auto", 0 }, { "break", 0 }, { "case", 0 }, { "char", 0 }, { "const", 0 },
    { "continue", 0 }, { "default", 0 }, { "do", 0 }, { "double", 0 }, { "else", 0 },
    { "for", 0 }, { "if", 0 }, { "int", 0 }, { "return", 0 }, { "struct", 0 },
    { "unsigned", 0 }, { "void", 0 }, { "volatile", 0 }, { "while", 0 }
};

#define NKEYS (sizeof keytab / sizeof keytab[0])

int getch(void);
void ungetch(int);

int getword(char *word, int lim) {
    int c;
    char *w = word;

    while (isspace(c = getch()))
        ;
    if (c != EOF)
        *w++ = c;
    if (!isalpha(c)) {
        *w = '\0';
        return c;
    }
    for ( ; --lim > 0; w++)
        if (!isalnum(*w = getch()) && *w != '_') {
            ungetch(*w);
            break;
        }
    *w = '\0';
    return word[0];
}

struct key *binsearch(char *word, struct key *tab, int n) {
    int cond;
    struct key *low = &tab[0];
    struct key *high = &tab[n];
    struct key *mid;

    while (low < high) {
        mid = low + (high - low) / 2;
        if ((cond = strcmp(word, mid->word)) < 0)
            high = mid;
        else if (cond > 0)
            low = mid + 1;
        else
            return mid;
    }
    return NULL;
}

int main() {
    char word[MAXWORD];
    struct key *p;

    while (getword(word, MAXWORD) != EOF)
        if (isalpha(word[0]))
            if ((p = binsearch(word, keytab, NKEYS)) != NULL)
                p->count++;
    for (p = keytab; p < keytab + NKEYS; p++)
        if (p->count > 0)
            printf("%4d %s (index %d)\n", p->count, p->word, (int)(p - keytab));
    p = &keytab[3];
    printf("%s %c\n", p->word, *p->word);
    printf("%d\n", (++p)->count);
    printf("%s\n", (p + 1)->word);
    return 0;
}

char buf[100];
int bufp = 0;

int getch(void) {
    return (bufp > 0) ? buf[--bufp] : getchar();
}

void ungetch(int c) {
    buf[bufp++] = c;
}
