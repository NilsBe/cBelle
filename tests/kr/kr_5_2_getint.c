// K&R 5.2: pointers as function arguments, getint reads integers from stdin with getch/ungetch
#include <stdio.h>
#include <ctype.h>

#define BUFSIZE 100
#define SIZE 20

char buf[BUFSIZE];
int bufp = 0;

int getch(void) {
    return (bufp > 0) ? buf[--bufp] : getchar();
}

void ungetch(int c) {
    if (bufp >= BUFSIZE)
        printf("ungetch: too many characters\n");
    else
        buf[bufp++] = c;
}

// stores the next integer of the input in *pn; returns EOF, 0 for something that is not a number, else positive
int getint(int *pn) {
    int c, sign;

    while (isspace(c = getch()))
        ;
    if (!isdigit(c) && c != EOF && c != '+' && c != '-') {
        ungetch(c);
        return 0;
    }
    sign = (c == '-') ? -1 : 1;
    if (c == '+' || c == '-')
        c = getch();
    for (*pn = 0; isdigit(c); c = getch())
        *pn = 10 * *pn + (c - '0');
    *pn *= sign;
    if (c != EOF)
        ungetch(c);
    return c;
}

int main() {
    int n, r, array[SIZE];
    int sum = 0;

    for (n = 0; n < SIZE && (r = getint(&array[n])) != EOF; ) {
        if (r == 0) {
            getch();                    // skip the character that is not part of a number
            continue;
        }
        n++;
    }
    for (r = 0; r < n; r++) {
        printf("%d: %d\n", r, array[r]);
        sum += array[r];
    }
    printf("%d numbers, sum %d\n", n, sum);
    return 0;
}
