// cBelle: unsigned * and unsigned arrays (the registers of a board are unsigned: unsigned *sio = (unsigned
// *)0xD0000000;), a pointer of the top level with an address. check.cmd compares the output with unsigned.out; clang
// gives the same.
#pragma import msvcrt.dll cdecl
int printf(const char *format, ...);

unsigned words[4];
unsigned *view = (unsigned *)0;
unsigned *registers = (unsigned *)0xD0000000;      // an address of a board: here only a number, never read

// the sum of the n words at p
unsigned sum(unsigned *p, int n) {
    unsigned s = 0;
    for (int i = 0; i < n; i++) s += p[i];
    return s;
}

int main() {
    words[0] = 0xFFFFFFFF;
    words[1] = 7;
    unsigned *p = words;
    p[2] = p[0] >> 28;                  // unsigned: a logical shift, 15
    p[3] = p[1] * 3;
    p[3] += 1;
    printf("%u %u %u %u\n", p[0], p[1], p[2], p[3]);
    if (p[0] > 1) printf("0xFFFFFFFF > 1 as unsigned\n");
    view = p;
    printf("view[1] %u, sum %u\n", view[1], sum(words, 4));
    printf("registers %d\n", registers == (unsigned *)0xD0000000);
    char *bytes = (char *)words;
    printf("byte %d\n", bytes[4]);
    return 0;
}
