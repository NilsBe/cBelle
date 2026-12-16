// K&R 2.6: relational and logical operators, short circuit in a reading loop, the loop without && (exercise 2-2)
#include <stdio.h>

#define LIM 40

int calls;

int touch(int v) {
    ++calls;
    return v;
}

int main() {
    char s[LIM];
    int c, i, n;

    /* read lines with the book's condition; c is set only when i < LIM - 1 */
    for (n = 0; n < 2; n++) {
        for (i = 0; i < LIM - 1 && (c = getchar()) != '\n' && c != EOF; ++i)
            s[i] = c;
        s[i] = '\0';
        printf("[%s] %d\n", s, i);
    }
    /* the same without && and || */
    i = 0;
    while (i < LIM - 1) {
        c = getchar();
        if (c == '\n')
            break;
        else if (c == EOF)
            break;
        s[i++] = c;
    }
    s[i] = '\0';
    printf("[%s] %d\n", s, i);

    printf("%d %d %d %d\n", 3 < 4, 3 > 4, 4 <= 4, 4 != 4);
    printf("%d %d %d %d\n", !0, !5, 1 && 2, 0 || 0);
    calls = 0;
    if (touch(0) && touch(1))
        printf("not here\n");
    if (touch(1) || touch(1))
        printf("calls %d\n", calls);
    printf("%d\n", 1 < 2 == 1);
    return 0;
}
