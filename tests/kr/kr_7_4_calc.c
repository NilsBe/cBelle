// K&R 7.4: a rudimentary calculator: scanf("%lf") reads numbers and adds them up
#include <stdio.h>

int main() {
    double sum, v;
    int n = 0;

    sum = 0;
    while (scanf("%lf", &v) == 1) {
        n++;
        sum += v;
        printf("\t%.2f\n", sum);
    }
    printf("%d numbers\n", n);
    return 0;
}
