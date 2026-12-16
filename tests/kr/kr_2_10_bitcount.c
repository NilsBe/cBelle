// K&R 2.10: assignment operators, bitcount with x >>= 1, and the faster one with x &= (x - 1) (exercise 2-9)
#include <stdio.h>

int bitcount(unsigned x) {
    int b;
    for (b = 0; x != 0; x >>= 1)
        if (x & 01)
            b++;
    return b;
}

int bitcount2(unsigned x) {
    int b;
    for (b = 0; x != 0; x &= (x - 1))
        b++;
    return b;
}

int main() {
    unsigned tests[] = { 0, 1, 7, 0x80000000u, 0xFFFFFFFFu, 0xAAAA5555u, 1234567 };
    int i, a[4];
    int k;

    for (i = 0; i < 7; i++)
        printf("%u %d %d\n", tests[i], bitcount(tests[i]), bitcount2(tests[i]));
    k = 10;
    k += 5;
    printf("%d ", k);
    k -= 3;
    printf("%d ", k);
    k *= 2 + 1;
    printf("%d ", k);
    k /= 4;
    printf("%d ", k);
    k %= 5;
    printf("%d ", k);
    k <<= 3;
    printf("%d ", k);
    k >>= 1;
    printf("%d ", k);
    k |= 0x30;
    printf("%d ", k);
    k ^= 0xFF;
    printf("%d ", k);
    k &= 0x0F;
    printf("%d\n", k);
    for (i = 0; i < 4; i++)
        a[i] = i;
    i = 1;
    a[i + 1] += 10;
    a[i] *= a[i + 2] + 1;
    printf("%d %d %d %d\n", a[0], a[1], a[2], a[3]);
    printf("%d\n", (k = 3) + (i = 4));
    return 0;
}
