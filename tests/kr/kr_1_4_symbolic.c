// K&R 1.3/1.4: the for statement and symbolic constants, a table printed backwards (exercise 1-5)
#include <stdio.h>

#define LOWER 0
#define UPPER 300
#define STEP 20

int main() {
    int fahr;
    for (fahr = LOWER; fahr <= UPPER; fahr = fahr + STEP)
        printf("%3d %6.1f\n", fahr, (5.0 / 9.0) * (fahr - 32));
    printf("---\n");
    for (fahr = UPPER; fahr >= LOWER; fahr = fahr - STEP)
        printf("%3d %6.1f\n", fahr, (5.0 / 9.0) * (fahr - 32));
    /* exercise 1-4: celsius to fahrenheit, with a float variable */
    float celsius;
    for (celsius = -20; celsius <= 40; celsius = celsius + 10)
        printf("%5.1f %5.1f\n", celsius, celsius * 9 / 5 + 32);
    return 0;
}
