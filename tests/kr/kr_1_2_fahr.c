// K&R 1.2/1.3: a table of temperatures, first in int, then in float with a for loop
#include <stdio.h>

int main() {
    int fahr, celsius;
    int lower = 0, upper = 300, step = 20;
    fahr = lower;
    while (fahr <= upper) {
        celsius = 5 * (fahr - 32) / 9;
        printf("%d\t%d\n", fahr, celsius);
        fahr = fahr + step;
    }
    float f;
    for (f = 300; f >= 0; f = f - 20)
        printf("%3.0f %6.1f\n", f, (5.0 / 9.0) * (f - 32));
    return 0;
}
