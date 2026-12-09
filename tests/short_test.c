// cBelle: short and unsigned short behind a pointer and in arrays (plan_sprache.md B3a) on every target, with the
// console functions all have. Each line is a check; gcc -m32 -funsigned-char -fwrapv prints the same lines
// (short_test.out).
#include "console.c"

void show(char *tag, int a, int b) {
    print(tag);
    print(" ");
    print_int(a);
    print(" ");
    print_int(b);
    println("");
}

short table[6];
unsigned short ports[] = {80, 443, 65535, 8080};
short signs[4] = {-1, 32767, -32768, 7};
short int words[3] = {0x1234, -2};

int sum(short *p, int n) {
    int s = 0;
    for (int i = 0; i < n; i++)
        s += p[i];
    return s;
}

// a short through a char *: the low byte first (all targets are little endian)
int low_high(short *p) {
    char *c = (char *)p;
    return c[0] + c[1] * 256;
}

unsigned short *pick(unsigned short *a, int i) {
    return a + i;
}

int main() {
    show("sizeof", (int)sizeof(short), (int)sizeof(unsigned short));
    show("sizeof arrays", (int)sizeof(table), (int)sizeof(ports));
    show("sizeof element", (int)sizeof(signs[0]), (int)sizeof(*ports));
    show("signs", signs[0], signs[2]);
    show("ports", ports[1], ports[2]);
    show("words", words[0], words[1] + words[2]);
    // a value that does not fit is cut to 16 bits, as in C
    table[0] = 70000;
    table[1] = -5;
    table[2] = 40000;
    show("cut", table[0], table[2]);
    show("sum", sum(table, 6), sum(signs, 4));
    unsigned short *u = ports;
    u[3] = u[3] + 1;
    u[0]--;
    show("unsigned", u[3], u[0]);
    u[2]++;
    show("unsigned wrap", u[2], *pick(ports, 1));
    short *p = signs;
    p++;
    show("pointer", *p, p[1]);
    *p += 2;
    show("wrap", *p, (int)(p - signs));
    // the value of an assignment is the stored one
    show("value", (table[3] = 65537), (u[1] = 70000));
    p = &table[4];
    *p = 0x1234;
    show("bytes", low_high(table + 4), table[4]);
    short local[5] = {1, 2, -3};
    unsigned short big[3];
    big[0] = 65535;
    big[1] = 1;
    big[2] = 2;
    show("local", local[2] + local[4], big[0] + big[1]);
    show("local size", (int)sizeof(local), (int)sizeof(big));
    for (int i = 0; i < 5; i++)
        local[i] = local[i] * 1000;
    show("loop", local[1], local[2]);
    short *q = local + 1;
    show("diff", (int)(q - local), q[1]);
    unsigned short *r = &big[1];
    r--;
    show("back", *r, (int)(r == big));
    return 0;
}
