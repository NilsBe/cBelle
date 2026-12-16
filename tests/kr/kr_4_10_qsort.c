// K&R 4.10: recursion: quicksort with the middle element as partition and a swap function
#include <stdio.h>

void swap(int v[], int i, int j) {
    int temp;
    temp = v[i];
    v[i] = v[j];
    v[j] = temp;
}

void qsort(int v[], int left, int right) {
    int i, last;
    void swap(int v[], int i, int j);
    if (left >= right)
        return;
    swap(v, left, (left + right) / 2);
    last = left;
    for (i = left + 1; i <= right; i++)
        if (v[i] < v[left])
            swap(v, ++last, i);
    swap(v, left, last);
    qsort(v, left, last - 1);
    qsort(v, last + 1, right);
}

int main() {
    int v[30];
    int i, seed = 7;
    for (i = 0; i < 30; i++) {
        seed = (seed * 1103 + 12345) % 1000;
        v[i] = seed - 500;
    }
    qsort(v, 0, 29);
    for (i = 0; i < 30; i++)
        printf("%d%s", v[i], i % 10 == 9 ? "\n" : " ");
    return 0;
}
