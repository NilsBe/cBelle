// K&R 2.9: bitwise operators, getbits, setbits, invert and rightrot (exercises 2-6, 2-7, 2-8)
#include <stdio.h>

#define SET_ON 0x0F

/* getbits: n bits from position p */
unsigned getbits(unsigned x, int p, int n) {
    return (x >> (p + 1 - n)) & ~(~0u << n);
}

unsigned setbits(unsigned x, int p, int n, unsigned y) {
    unsigned mask = ~(~0u << n) << (p + 1 - n);
    return (x & ~mask) | ((y << (p + 1 - n)) & mask);
}

unsigned invert(unsigned x, int p, int n) {
    return x ^ (~(~0u << n) << (p + 1 - n));
}

int wordlength(void) {
    int i;
    unsigned v = ~0u;
    for (i = 1; (v = v >> 1) > 0; i++)
        ;
    return i;
}

unsigned rightrot(unsigned x, int n) {
    int w = wordlength();
    n = n % w;
    if (n == 0)
        return x;
    return (x >> n) | (x << (w - n));
}

int main() {
    unsigned x = 0xABCD1234;
    int n = 0x1234;

    printf("%x %x %x\n", n & 0177, n | SET_ON, n ^ 0xFF);
    printf("%x %x %x\n", x << 4, x >> 4, ~x);
    printf("%d %d\n", 1 & 2, 1 && 2);
    printf("%x %x\n", getbits(x, 7, 8), getbits(x, 31, 4));
    printf("%x %x\n", getbits(0x7F, 4, 3), getbits(x, 15, 16));
    printf("%x\n", setbits(x, 7, 8, 0x55));
    printf("%x\n", setbits(0, 31, 4, 0xF));
    printf("%x %x\n", invert(x, 7, 8), invert(0, 3, 4));
    printf("%d\n", wordlength());
    printf("%x %x %x\n", rightrot(x, 4), rightrot(x, 32), rightrot(1, 1));
    return 0;
}
