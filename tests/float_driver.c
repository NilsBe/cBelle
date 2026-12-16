// The floating conversions of lib/printf.c and fp_strtod_bits/fp_strtof_bits of lib/strtod.c against glibc
// (float_compare.py builds this with cbelle and with gcc and compares the outputs line by line). Each line of stdin:
//   P <bits in hex> <format>                one double into sprintf: the text and what sprintf returns
//   W <bits> <width> <precision> <format>   the same with * for the width and the precision
//   S <text>                                fp_strtod_bits (gcc: strtod): the bits, the bytes read, errno
//   F <text>                                fp_strtof_bits (gcc: strtof)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

// a double of its bits
double dbl(unsigned long long b) {
    double d;
    memcpy(&d, &b, 8);
    return d;
}
#define DBL(b) dbl(b)

#ifndef __CBELLE__
unsigned long long fp_strtod_bits(const char *s, char **end) {
    double d = strtod(s, end);
    unsigned long long b;
    memcpy(&b, &d, 8);
    return b;
}
unsigned fp_strtof_bits(const char *s, char **end) {
    float f = strtof(s, end);
    unsigned b;
    memcpy(&b, &f, 4);
    return b;
}
#endif

char line[4000];
char out[8000];

// the hex number at *s, then *s behind it and the spaces behind it
unsigned long long hex(char **s) {
    unsigned long long v = 0;
    char *p = *s;
    while (1) {
        int c = *p;
        if (c >= '0' && c <= '9')
            v = v * 16 + (c - '0');
        else if (c >= 'a' && c <= 'f')
            v = v * 16 + (c - 'a' + 10);
        else
            break;
        p++;
    }
    while (*p == ' ')
        p++;
    *s = p;
    return v;
}

int number(char **s) {
    int v = 0;
    int neg = 0;
    char *p = *s;
    if (*p == '-') {
        neg = 1;
        p++;
    }
    while (*p >= '0' && *p <= '9') {
        v = v * 10 + *p - '0';
        p++;
    }
    while (*p == ' ')
        p++;
    *s = p;
    if (neg)
        return -v;
    return v;
}

int main() {
    while (fgets(line, sizeof line, stdin) != 0) {
        int n = strlen(line);
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r'))
            n--;
        line[n] = 0;
        char *p = line + 2;
        if (line[0] == 'P') {
            unsigned long long b = hex(&p);
            int r = sprintf(out, p, DBL(b));
            printf("%s|%d\n", out, r);
        } else if (line[0] == 'W') {
            unsigned long long b = hex(&p);
            int w = number(&p);
            int pr = number(&p);
            int r = sprintf(out, p, w, pr, DBL(b));
            printf("%s|%d\n", out, r);
        } else if (line[0] == 'S') {
            char *end = 0;
            errno = 0;
            unsigned long long b = fp_strtod_bits(p, &end);
            printf("%016llx %d %d\n", b, (int)(end - p), errno);
        } else if (line[0] == 'F') {
            char *end = 0;
            errno = 0;
            unsigned b = fp_strtof_bits(p, &end);
            printf("%08x %d %d\n", b, (int)(end - p), errno);
        }
    }
    return 0;
}
