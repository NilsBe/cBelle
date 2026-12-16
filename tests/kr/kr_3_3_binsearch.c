// K&R 3.3: binary search in a sorted int array with else-if chains
#include <stdio.h>

int binsearch(int x, int v[], int n) {
    int low, high, mid;
    low = 0;
    high = n - 1;
    while (low <= high) {
        mid = (low + high) / 2;
        if (x < v[mid])
            high = mid - 1;
        else if (x > v[mid])
            low = mid + 1;
        else
            return mid;
    }
    return -1;
}

int main() {
    int v[20];
    int i;
    for (i = 0; i < 20; i++)
        v[i] = i * 3 + 1;
    for (i = -2; i < 64; i += 5)
        printf("%d -> %d\n", i, binsearch(i, v, 20));
    printf("first %d last %d empty %d\n", binsearch(1, v, 20), binsearch(58, v, 20), binsearch(1, v, 0));
    return 0;
}
