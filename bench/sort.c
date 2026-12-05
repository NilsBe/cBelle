// arrays: quicksort of one million pseudo-random numbers
int printf(char *format, ...);

enum { N = 1000000 };

int a[1000000];

void quicksort(int lo, int hi) {
    if (lo >= hi)
        return;
    int pivot = a[(lo + hi) / 2];
    int i = lo, j = hi;
    while (i <= j) {
        while (a[i] < pivot)
            i++;
        while (a[j] > pivot)
            j--;
        if (i <= j) {
            int t = a[i];
            a[i] = a[j];
            a[j] = t;
            i++;
            j--;
        }
    }
    quicksort(lo, j);
    quicksort(i, hi);
}

int main() {
    unsigned x = 12345;
    for (int i = 0; i < N; i++) {
        x = x * 1103515245u + 12345u;
        a[i] = (int)(x >> 1);
    }
    quicksort(0, N - 1);
    int ordered = 1;
    for (int i = 1; i < N; i++) {
        if (a[i - 1] > a[i])
            ordered = 0;
    }
    printf("sorted %d, in order %d, middle %d\n", N, ordered, a[N / 2]);
    return 0;
}
