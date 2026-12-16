// K&R 5.3: pointers and arrays, strlen with a pointer, a[i] and *(a+i), arrays passed as pointers
#include <stdio.h>

int my_strlen(char *s) {
    int n;
    for (n = 0; *s != '\0'; s++)
        n++;
    return n;
}

int sum(int *v, int n) {
    int i, t = 0;
    for (i = 0; i < n; i++)
        t += *(v + i);
    return t;
}

int sum_arr(int v[], int n) {
    int t = 0;
    while (n-- > 0)
        t += v[n];
    return t;
}

int main() {
    int a[10];
    int *pa;
    int i;
    char array[100] = "hello, world";
    char *ptr = array;

    for (i = 0; i < 10; i++)
        a[i] = 3 * i + 1;
    pa = &a[0];
    printf("%d %d %d\n", *pa, *(pa + 1), pa[2]);
    pa = a;
    printf("%d %d\n", *(a + 5), pa[5]);
    printf("%d\n", (int)(&a[7] - a));
    printf("%d %d\n", sum(a, 10), sum_arr(&a[2], 3));
    printf("%d\n", sum(a + 4, 2));

    printf("%d\n", my_strlen("hello, world"));
    printf("%d\n", my_strlen(array));
    printf("%d\n", my_strlen(ptr + 7));
    printf("%d\n", my_strlen(""));
    return 0;
}
