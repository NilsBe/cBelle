// The test program of fparith.c: each line of stdin an operation and its operands in hex, out the line, " = " and
// the result in hex ("nan" for any NaN). fparith_check.py compares it with gcc (doubles and floats of the machine).
//   add sub mul div cmp   two doubles (16 hex digits)        addf subf mulf divf cmpf   two floats (8)
//   i2d u2d i2f u2f       a 32-bit integer (8)               l2d ul2d l2f ul2f          a 64-bit integer (16)
//   d2f d2i d2u d2l d2ul  a double                           f2d f2i f2u f2l f2ul       a float
#include <stdio.h>
#include "fpconv.c"
#include "fparith.c"

char fk_line[256];

// the hex digits at s[*i] (up to 8) as a word, *i behind them; a blank in front is passed over
unsigned fk_hex(char *s, int *i) {
    unsigned v = 0;
    int k = 0;
    while (s[*i] == ' ') *i = *i + 1;
    while (k < 8) {
        int d = fp_hexval(s[*i]);
        if (d < 0) break;
        v = v * 16 + d;
        *i = *i + 1;
        k++;
    }
    return v;
}

// a double: two words of 8 digits each
void fk_hex64(char *s, int *i, unsigned *hi, unsigned *lo) {
    *hi = fk_hex(s, i);
    *lo = fk_hex(s, i);
}

int fk_is(char *a, char *b) {
    int i = 0;
    while (a[i] != 0 && a[i] == b[i]) i++;
    return a[i] == 0 && b[i] == 0;
}

void fk_put_double(unsigned hi, unsigned lo) {
    if (fk_compare(hi, lo, hi, lo) == 2) printf("nan\n");
    else printf("%08x%08x\n", hi, lo);
}

void fk_put_float(unsigned f) {
    if (fk_comparef(f, f) == 2) printf("nan\n");
    else printf("%08x\n", f);
}

int main() {
    char op[8];
    unsigned ahi, alo, bhi, blo, rhi, rlo;
    while (fgets(fk_line, sizeof fk_line, stdin)) {
        int n = 0, i = 0;
        while (fk_line[n] != 0 && fk_line[n] != '\n' && fk_line[n] != '\r') n++;
        fk_line[n] = 0;
        if (n == 0) continue;
        while (i < 7 && fk_line[i] != ' ' && fk_line[i] != 0) {
            op[i] = fk_line[i];
            i++;
        }
        op[i] = 0;
        printf("%s = ", fk_line);
        if (fk_is(op, "add") || fk_is(op, "sub") || fk_is(op, "mul") || fk_is(op, "div") || fk_is(op, "cmp")) {
            fk_hex64(fk_line, &i, &ahi, &alo);
            fk_hex64(fk_line, &i, &bhi, &blo);
            if (op[0] == 'c') {
                printf("%d\n", fk_compare(ahi, alo, bhi, blo));
                continue;
            }
            if (op[0] == 'a') fk_add(ahi, alo, bhi, blo, &rhi, &rlo);
            else if (op[0] == 's') fk_sub(ahi, alo, bhi, blo, &rhi, &rlo);
            else if (op[0] == 'm') fk_mul(ahi, alo, bhi, blo, &rhi, &rlo);
            else fk_div(ahi, alo, bhi, blo, &rhi, &rlo);
            fk_put_double(rhi, rlo);
        } else if (fk_is(op, "addf") || fk_is(op, "subf") || fk_is(op, "mulf") || fk_is(op, "divf")
                   || fk_is(op, "cmpf")) {
            alo = fk_hex(fk_line, &i);
            blo = fk_hex(fk_line, &i);
            if (op[0] == 'c') printf("%d\n", fk_comparef(alo, blo));
            else if (op[0] == 'a') fk_put_float(fk_addf(alo, blo));
            else if (op[0] == 's') fk_put_float(fk_subf(alo, blo));
            else if (op[0] == 'm') fk_put_float(fk_mulf(alo, blo));
            else fk_put_float(fk_divf(alo, blo));
        } else if (fk_is(op, "i2d") || fk_is(op, "u2d") || fk_is(op, "i2f") || fk_is(op, "u2f")) {
            alo = fk_hex(fk_line, &i);
            if (fk_is(op, "i2d")) fk_from_i32((int)alo, &rhi, &rlo);
            if (fk_is(op, "u2d")) fk_from_u32(alo, &rhi, &rlo);
            if (op[2] == 'd') fk_put_double(rhi, rlo);
            else if (op[0] == 'i') fk_put_float(fk_from_i32f((int)alo));
            else fk_put_float(fk_from_u32f(alo));
        } else if (fk_is(op, "l2d") || fk_is(op, "ul2d") || fk_is(op, "l2f") || fk_is(op, "ul2f")) {
            fk_hex64(fk_line, &i, &ahi, &alo);
            if (fk_is(op, "l2d")) fk_from_i64(ahi, alo, &rhi, &rlo);
            if (fk_is(op, "ul2d")) fk_from_u64(ahi, alo, &rhi, &rlo);
            if (fk_is(op, "l2d") || fk_is(op, "ul2d")) fk_put_double(rhi, rlo);
            else if (op[0] == 'l') fk_put_float(fk_from_i64f(ahi, alo));
            else fk_put_float(fk_from_u64f(ahi, alo));
        } else if (op[0] == 'd') {
            fk_hex64(fk_line, &i, &ahi, &alo);
            if (fk_is(op, "d2f")) fk_put_float(fk_to_float(ahi, alo));
            if (fk_is(op, "d2i")) printf("%08x\n", (unsigned)fk_to_i32(ahi, alo));
            if (fk_is(op, "d2u")) printf("%08x\n", fk_to_u32(ahi, alo));
            if (fk_is(op, "d2l") || fk_is(op, "d2ul")) {
                if (op[2] == 'l') fk_to_i64(ahi, alo, &rhi, &rlo);
                else fk_to_u64(ahi, alo, &rhi, &rlo);
                printf("%08x%08x\n", rhi, rlo);
            }
        } else if (op[0] == 'f') {
            alo = fk_hex(fk_line, &i);
            if (fk_is(op, "f2d")) {
                fk_from_float(alo, &rhi, &rlo);
                fk_put_double(rhi, rlo);
            }
            if (fk_is(op, "f2i")) printf("%08x\n", (unsigned)fk_to_i32f(alo));
            if (fk_is(op, "f2u")) printf("%08x\n", fk_to_u32f(alo));
            if (fk_is(op, "f2l") || fk_is(op, "f2ul")) {
                if (op[2] == 'l') fk_to_i64f(alo, &rhi, &rlo);
                else fk_to_u64f(alo, &rhi, &rlo);
                printf("%08x%08x\n", rhi, rlo);
            }
        } else {
            printf("?\n");
        }
    }
    return 0;
}
