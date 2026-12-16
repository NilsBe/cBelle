// K&R 5.1: pointers and addresses, & and *, swap through pointers
#include <stdio.h>

void swap(int *px, int *py) {
    int temp;
    temp = *px;
    *px = *py;
    *py = temp;
}

int main() {
    int x = 1, y = 2, z[10];
    int *ip;
    int i;

    for (i = 0; i < 10; i++)
        z[i] = i * i;
    ip = &x;
    y = *ip;
    printf("y = %d\n", y);
    *ip = 0;
    printf("x = %d\n", x);
    ip = &z[3];
    printf("*ip = %d\n", *ip);
    *ip = *ip + 10;
    printf("z[3] = %d\n", z[3]);
    y = *ip + 1;
    *ip += 1;
    ++*ip;
    (*ip)++;
    printf("y = %d, z[3] = %d\n", y, z[3]);

    int *iq = ip;
    *iq = 7;
    printf("z[3] = %d\n", z[3]);

    x = 5;
    y = 9;
    swap(&x, &y);
    printf("after swap: x = %d, y = %d\n", x, y);
    swap(&z[1], &z[9]);
    printf("z[1] = %d, z[9] = %d\n", z[1], z[9]);
    return 0;
}
