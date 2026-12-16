// K&R 4.7/4.8: register variables and parameters, and block structure: names hidden in inner blocks
#include <stdio.h>

int x = 1;

int sumsq(register int n) {
    register int i, s = 0;
    for (i = 1; i <= n; i++)
        s += i * i;
    return s;
}

int main() {
    register char c;
    int i = 5;
    printf("outer x %d\n", x);
    {
        int x = 2;
        printf("block x %d\n", x);
        if (i > 0) {
            int i;
            for (i = 0; i < 3; i++) {
                int x = i * 10;
                printf("inner i %d x %d\n", i, x);
            }
        }
        printf("block x again %d, i %d\n", x, i);
    }
    printf("outer x again %d\n", x);
    for (c = 'a'; c <= 'e'; c++)
        putchar(c);
    putchar('\n');
    printf("sumsq(10) %d\n", sumsq(10));
    return 0;
}
