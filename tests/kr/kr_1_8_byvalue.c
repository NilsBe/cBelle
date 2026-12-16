// K&R 1.8: arguments are passed by value, the parameter is a private copy that the function may change
#include <stdio.h>

int power(int base, int n) {
    int p;
    for (p = 1; n > 0; --n)
        p = p * base;
    return p;
}

void fill(int a[], int n, int v) {
    /* an array is passed as its address: the caller sees the change */
    while (n > 0)
        a[--n] = v;
}

int main() {
    int n = 5, i;
    int a[4];
    printf("%d\n", power(3, n));
    printf("n is still %d\n", n);
    fill(a, 4, 7);
    for (i = 0; i < 4; ++i)
        printf("%d ", a[i]);
    printf("\n");
    return 0;
}
