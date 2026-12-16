// K&R 3.8: goto out of two nested loops when two arrays have an element in common
#include <stdio.h>

int common(int a[], int n, int b[], int m) {
    int i, j;
    for (i = 0; i < n; i++)
        for (j = 0; j < m; j++)
            if (a[i] == b[j])
                goto found;
    printf("no common element\n");
    return -1;
found:
    printf("a[%d] == b[%d] == %d\n", i, j, a[i]);
    return a[i];
}

int main() {
    int a[] = { 3, 8, 14, 21, 30 };
    int b[] = { 1, 2, 21, 5, 14 };
    int c[] = { 100, 200 };
    common(a, 5, b, 5);
    common(a, 5, c, 2);
    common(b, 5, a, 5);
    return 0;
}
