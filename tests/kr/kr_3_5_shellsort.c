// K&R 3.5: Shell sort with three nested for loops
#include <stdio.h>

void shellsort(int v[], int n) {
    int gap, i, j, temp;
    for (gap = n / 2; gap > 0; gap /= 2)
        for (i = gap; i < n; i++)
            for (j = i - gap; j >= 0 && v[j] > v[j + gap]; j -= gap) {
                temp = v[j];
                v[j] = v[j + gap];
                v[j + gap] = temp;
            }
}

void show(int v[], int n) {
    int i;
    for (i = 0; i < n; i++)
        printf("%d%c", v[i], i == n - 1 ? '\n' : ' ');
}

int main() {
    int a[] = { 38, -5, 17, 99, 0, 23, 23, -41, 8, 64, 12, 7, 1000, -1, 3 };
    int n = sizeof a / sizeof a[0];
    int b[50];
    int i;
    show(a, n);
    shellsort(a, n);
    show(a, n);
    for (i = 0; i < 50; i++)
        b[i] = (i * 37 + 11) % 50;
    shellsort(b, 50);
    show(b, 50);
    return 0;
}
