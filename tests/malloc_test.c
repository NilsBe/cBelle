// The test of malloc.c (lib\windows, lib\linux and lib\macos): 200 blocks of many sizes written and read back, the
// half of them freed and taken again without touching the others, realloc keeps the bytes, calloc gives zeros also in
// a block taken again, a block of 64 MB, free(0). check.cmd runs it on Windows (x86, x64), check.sh on Linux (also
// linux-arm64 --based), check_macos.sh on a Mac (macos-x64, macos-arm64): with -I lib\<system> -I lib.
// output: malloc: 6 of 6 ok
#include "console.c"
#include "malloc.c"

unsigned blocks[200];        // the blocks (a pointer as an unsigned: cBelle has no array of pointers)
int ok_count = 0;
int test_count = 0;

void check(int good, const char *what) {
    test_count++;
    if (good)
        ok_count++;
    else {
        print("wrong: ");
        println(what);
    }
}

// block i: 1 + 25 i bytes, byte j of it (i + j + mark) & 255
int size_of(int i) {
    return 1 + i * 25;
}

void fill(char *p, int i, int mark) {
    for (int j = 0; j < size_of(i); j++)
        p[j] = (i + j + mark) & 255;
}

int holds(char *p, int i, int mark) {
    for (int j = 0; j < size_of(i); j++) {
        if (p[j] != ((i + j + mark) & 255)) return 0;
    }
    return 1;
}

int main() {
    int good = 1;
    for (int i = 0; i < 200; i++) {
        char *p = malloc((unsigned)size_of(i));
        blocks[i] = (unsigned)p;
        if (p == 0)
            good = 0;
        else
            fill(p, i, 0);
    }
    check(good, "200 blocks");

    good = 1;
    for (int i = 0; i < 200; i++) {
        if (!holds((char *)blocks[i], i, 0)) good = 0;
    }
    check(good, "the bytes of the 200 blocks");

    // every second block freed and taken again with other bytes: the others keep theirs
    for (int i = 0; i < 200; i += 2)
        free((char *)blocks[i]);
    good = 1;
    for (int i = 0; i < 200; i += 2) {
        char *p = malloc((unsigned)size_of(i));
        blocks[i] = (unsigned)p;
        if (p == 0)
            good = 0;
        else
            fill(p, i, 7);
    }
    for (int i = 0; i < 200; i++) {
        int mark = 0;
        if (i % 2 == 0) mark = 7;
        if (!holds((char *)blocks[i], i, mark)) good = 0;
    }
    check(good, "freed blocks taken again");

    char *r = malloc(10);
    for (int j = 0; j < 10; j++)
        r[j] = 'a' + j;
    r = realloc(r, 100000);
    good = r != 0;
    for (int j = 0; good && j < 10; j++) {
        if (r[j] != 'a' + j) good = 0;
    }
    if (good) r[99999] = 1;
    check(good, "realloc");

    // a block of the class of 4000 bytes, full of 255, freed: calloc of that class gives zeros all the same
    char *f = malloc(4000);
    for (int j = 0; j < 4000; j++)
        f[j] = 255;
    free(f);
    char *z = calloc(1000, 4);
    good = z != 0;
    for (int j = 0; good && j < 4000; j++) {
        if (z[j] != 0) good = 0;
    }
    check(good, "calloc");

    char *big = malloc(64 << 20);
    good = big != 0;
    if (good) {
        big[0] = 1;
        big[(64 << 20) - 1] = 2;
        good = big[0] == 1 && big[(64 << 20) - 1] == 2;
    }
    check(good, "a block of 64 MB");
    free(0);

    print("malloc: ");
    print_int(ok_count);
    print(" of ");
    print_int(test_count);
    println(" ok");
    return 0;
}
