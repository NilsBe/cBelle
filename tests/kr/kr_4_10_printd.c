// K&R 4.10: recursion: printd prints a number in decimal by calling itself for the leading digits
#include <stdio.h>

void printd(int n) {
    if (n < 0) {
        putchar('-');
        n = -n;
    }
    if (n / 10)
        printd(n / 10);
    putchar(n % 10 + '0');
}

int itoa_r(int n, char s[], int i) {
    if (n / 10)
        i = itoa_r(n / 10, s, i);
    s[i++] = n % 10 + '0';
    s[i] = '\0';
    return i;
}

int main() {
    int v[] = { 0, 5, -42, 123, -9876, 2147483647, 1000000 };
    char s[20];
    int i;
    for (i = 0; i < 7; i++) {
        printd(v[i]);
        putchar('\n');
    }
    itoa_r(40960, s, 0);
    printf("itoa_r %s\n", s);
    return 0;
}
