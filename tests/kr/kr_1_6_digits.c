// K&R 1.6: arrays, count each digit, white space and other characters; a histogram of word lengths (exercise 1-13)
#include <stdio.h>

#define MAXLEN 10

int main() {
    int c, i, nwhite, nother, len;
    int ndigit[10];
    int lengths[MAXLEN + 1];

    nwhite = nother = len = 0;
    for (i = 0; i < 10; ++i)
        ndigit[i] = 0;
    for (i = 0; i <= MAXLEN; ++i)
        lengths[i] = 0;
    while ((c = getchar()) != EOF) {
        if (c >= '0' && c <= '9')
            ++ndigit[c - '0'];
        else if (c == ' ' || c == '\n' || c == '\t')
            ++nwhite;
        else
            ++nother;
        if (c == ' ' || c == '\n' || c == '\t') {
            if (len > 0)
                ++lengths[len > MAXLEN ? MAXLEN : len];
            len = 0;
        } else
            ++len;
    }
    printf("digits =");
    for (i = 0; i < 10; ++i)
        printf(" %d", ndigit[i]);
    printf(", white space = %d, other = %d\n", nwhite, nother);
    for (i = 1; i <= MAXLEN; ++i) {
        printf("%2d |", i);
        for (c = 0; c < lengths[i]; ++c)
            putchar('*');
        putchar('\n');
    }
    return 0;
}
