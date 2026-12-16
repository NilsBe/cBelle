// K&R 1.7: functions, power(m, n) with a prototype before main and the definition after it
#include <stdio.h>

int power(int m, int n);
double fahr_to_celsius(double fahr);

int main() {
    int i;
    for (i = 0; i < 10; ++i)
        printf("%d %d %d\n", i, power(2, i), power(-3, i));
    for (i = 0; i <= 100; i = i + 25)
        printf("%d %.2f\n", i, fahr_to_celsius(i));
    return 0;
}

/* power: base to the n-th power, n >= 0 */
int power(int base, int n) {
    int i, p;
    p = 1;
    for (i = 1; i <= n; ++i)
        p = p * base;
    return p;
}

double fahr_to_celsius(double fahr) {
    return (5.0 / 9.0) * (fahr - 32.0);
}
