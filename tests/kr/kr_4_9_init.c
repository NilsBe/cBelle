// K&R 4.9: initialization: external and automatic, arrays with fewer values, char arrays from strings
#include <stdio.h>

int days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
int partial[8] = { 1, 2, 3 };
char pattern[] = "ould";
char letters[] = { 'o', 'u', 'l', 'd', '\0' };
char roomy[10] = "ab";
int zeroed[5];
long big = 1000L * 1000L;

int binsum(int n) {
    int i, s = 0, low = 0, high = n - 1;
    for (i = low; i <= high; i++)
        s += days[i];
    return s;
}

int main() {
    int i, total = 0;
    int local[6] = { 9, 8 };
    char word[] = "local";
    printf("%d months, %d days\n", (int) (sizeof days / sizeof days[0]), binsum(12));
    for (i = 0; i < 8; i++)
        total += partial[i];
    printf("partial %d %d %d sum %d\n", partial[2], partial[3], partial[7], total);
    printf("pattern %s size %d, letters %s size %d\n", pattern, (int) sizeof pattern, letters, (int) sizeof letters);
    printf("roomy [%s] size %d, roomy[5] %d\n", roomy, (int) sizeof roomy, roomy[5]);
    for (i = 0; i < 6; i++)
        printf("%d ", local[i]);
    printf("\nzeroed %d %d, word %s %d, big %ld\n", zeroed[0], zeroed[4], word, (int) sizeof word, big);
    return 0;
}
