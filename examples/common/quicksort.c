// Quicksort: pick the middle element, move the smaller ones to the left and the larger ones to the right, sort both
// halves the same way. Twelve numbers are shown before and after; then 3000 numbers of a pseudo-random generator (a
// linear congruential one, the same on every target) are sorted, and the program checks the order and the sum.
// expect-output: before: 68 88 17 98 27 45 41 22 10 61 52 59
// expect-output: after:  10 17 22 27 41 45 52 59 61 68 88 98
// expect-output: 3000 numbers sorted: in order, the sum unchanged
// expect-output: smallest 5, largest 32748
#include "console.c"

enum { MANY = 3000 };

int a[3000];
unsigned seed = 12345;

// the next pseudo-random number, 0 .. 32767 (the generator of the C standard's example rand)
int next_random() {
    seed = seed * 1103515245u + 12345u;
    return (int)((seed >> 16) & 32767u);
}

void swap(int i, int j) {
    int t = a[i];
    a[i] = a[j];
    a[j] = t;
}

// a[lo] .. a[hi] in ascending order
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
            swap(i, j);
            i++;
            j--;
        }
    }
    quicksort(lo, j);
    quicksort(i, hi);
}

void show(const char *label, int n) {
    print(label);
    for (int i = 0; i < n; i++) {
        put_char(' ');
        print_int(a[i]);
    }
    println("");
}

// the first n numbers of the generator into a; their sum
int fill(int n, int range) {
    int sum = 0;
    for (int i = 0; i < n; i++) {
        a[i] = next_random() % range;
        sum += a[i];
    }
    return sum;
}

int main() {
    fill(12, 100);
    show("before:", 12);
    quicksort(0, 11);
    show("after: ", 12);
    int sum = fill(MANY, 32768);
    quicksort(0, MANY - 1);
    int ordered = 1, after = 0;
    for (int i = 0; i < MANY; i++) {
        after += a[i];
        if (i > 0 && a[i - 1] > a[i])
            ordered = 0;
    }
    print_int(MANY);
    print(" numbers sorted: ");
    if (ordered != 0 && after == sum)
        println("in order, the sum unchanged");
    else
        println("WRONG");
    print("smallest ");
    print_int(a[0]);
    print(", largest ");
    print_int(a[MANY - 1]);
    println("");
    return 0;
}
