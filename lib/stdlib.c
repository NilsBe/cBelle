// The functions of <stdlib.h> (lib/include/stdlib.h) in cBelle that are not in console.c (exit) and malloc.c
// (malloc, calloc, realloc, free): abs, atoi, rand and srand. The names of the globals, parameters and locals begin
// with sl_: in cBelle a local may not have the name of a global of the program that includes this file.

int abs(int sl_v) {
    if (sl_v < 0)
        return -sl_v;
    return sl_v;
}

// the number at the start of sl_s: spaces first, a sign, then the digits up to the first other byte (0 without one)
int atoi(const char *sl_s) {
    while (*sl_s == ' ' || (*sl_s >= 9 && *sl_s <= 13))
        sl_s++;
    int sl_negative = 0;
    if (*sl_s == '-' || *sl_s == '+') {
        sl_negative = *sl_s == '-';
        sl_s++;
    }
    int sl_v = 0;
    while (*sl_s >= '0' && *sl_s <= '9') {
        sl_v = sl_v * 10 + *sl_s - '0';
        sl_s++;
    }
    if (sl_negative)
        return -sl_v;
    return sl_v;
}

unsigned sl_next = 1;    // the state of rand

// a number from 0 to RAND_MAX (32767), the same row on every target as in the example of the C standard
int rand() {
    sl_next = sl_next * 1103515245 + 12345;
    return (int)(sl_next / 65536 % 32768);
}

// the row of rand starts anew from sl_seed
void srand(unsigned sl_seed) {
    sl_next = sl_seed;
}
