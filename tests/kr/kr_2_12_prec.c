// K&R 2.12: precedence and associativity of the operators, parentheses where the rules surprise
#include <stdio.h>

#define MASK 0x0F

int main() {
    int x = 0x30, a = 2, b = 3, c = 4, i;
    int arr[] = { 10, 20, 30 };
    int *p = arr;

    printf("%d %d\n", x & MASK == 0, (x & MASK) == 0);
    printf("%d %d %d\n", a + b * c, a - b - c, a * b % c);
    printf("%d %d\n", 1 << 2 + 1, (1 << 2) + 1);
    printf("%d %d\n", a < b == c > b, a | b ^ c & 1);
    printf("%d %d\n", !a + 1, ~a + 1);
    a = b = c;
    printf("%d %d %d\n", a, b, c);
    printf("%d\n", a > b ? a : b > c ? b : c);
    printf("%d %d\n", -a * -b, - -a);
    printf("%d %d\n", (int)sizeof arr / (int)sizeof arr[0], (int)sizeof(int) * 2);
    i = *p++;
    printf("%d %d\n", i, *p);
    i = ++*p;
    printf("%d %d\n", i, arr[1]);
    i = (*p)++;
    printf("%d %d %d\n", i, arr[1], *p + 1);
    a = 1;
    b = 0;
    printf("%d %d\n", a || b && 0, (a || b) && 0);
    i = (a = 5, a + 1);
    printf("%d %d\n", i, a);
    return 0;
}
