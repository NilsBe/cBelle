// K&R 1.5.1-1.5.4: copy the input with getchar/putchar, count characters in a double, lines, blanks and tabs
#include <stdio.h>

int main() {
    int c, nl, blanks, tabs, prev;
    double nc;

    nl = blanks = tabs = 0;
    prev = 'x';
    for (nc = 0; (c = getchar()) != EOF; ++nc) {
        if (c == '\n')
            ++nl;
        else if (c == ' ')
            ++blanks;
        else if (c == '\t')
            ++tabs;
        /* exercise 1-9: several blanks become one */
        if (c != ' ' || prev != ' ')
            putchar(c);
        prev = c;
    }
    printf("chars %.0f lines %d blanks %d tabs %d\n", nc, nl, blanks, tabs);
    printf("EOF is %d, getchar() != EOF at the end is %d\n", EOF, getchar() != EOF);
    return 0;
}
