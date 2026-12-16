// K&R 2.2: data types and sizes, the ranges from <limits.h> and computed by hand (exercise 2-1)
#include <stdio.h>
#include <limits.h>

int main() {
    unsigned char uc;
    unsigned short us;
    unsigned int ui;
    signed char sc;
    short s;

    printf("CHAR_BIT %d\n", CHAR_BIT);
    printf("signed char %d .. %d, unsigned char %d\n", SCHAR_MIN, SCHAR_MAX, UCHAR_MAX);
    printf("short %d .. %d, unsigned short %d\n", SHRT_MIN, SHRT_MAX, USHRT_MAX);
    printf("int %d .. %d, unsigned int %u\n", INT_MIN, INT_MAX, UINT_MAX);
    printf("sizeof: char %d short %d int %d float %d double %d\n", (int)sizeof(char), (int)sizeof(short),
           (int)sizeof(int), (int)sizeof(float), (int)sizeof(double));

    /* the same by computation: the largest unsigned value is ~0, the signed one half of it */
    uc = ~0;
    us = ~0;
    ui = ~0;
    printf("computed unsigned: %d %d %u\n", uc, us, ui);
    printf("computed signed max: %d %d %d\n", (int)(uc >> 1), (int)(us >> 1), (int)(ui >> 1));
    sc = uc >> 1;
    s = us >> 1;
    printf("computed signed min: %d %d %d\n", -sc - 1, -s - 1, -(int)(ui >> 1) - 1);
    printf("short int %d bytes, long int has at least 4: %d\n", (int)sizeof(short int), sizeof(long int) >= 4);
    return 0;
}
