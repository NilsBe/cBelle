// K&R 2.5: arithmetic operators, % and the leap year rule, integer division truncates, unary minus
#include <stdio.h>

int main() {
    int year, n;
    int years[] = { 1900, 1984, 1999, 2000, 2023, 2024, 2100, 2400 };

    for (n = 0; n < 8; n++) {
        year = years[n];
        if ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)
            printf("%d is a leap year\n", year);
        else
            printf("%d is not a leap year\n", year);
    }
    printf("%d %d %d %d\n", 7 / 2, 7 % 2, -7 / 2, -7 % 2);
    printf("%d %d %d\n", 2 + 3 * 4, (2 + 3) * 4, 20 - 6 - 4);
    printf("%d %d\n", -(-5), - 3 + + 4);
    printf("%.4f %.4f\n", 7.0 / 2, -7.0 / 2.0);
    n = 1000;
    printf("%d\n", n * n / 1000);
    return 0;
}
