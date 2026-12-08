// cBelle: arrays with values (plan_sprache.md A5), global and local, on every target, with the console functions all
// have (as assign_test.c): int t[] = {1, 2, 3}, unsigned m[4] = {1}, char s[] = "abc", char d[] = {'a', 0}. Each
// line is a check; gcc -m32 -funsigned-char -fwrapv prints the same lines (values_test.out).
#include "console.c"

enum { RED = 1, GREEN = 2, BLUE = 4 };

int before = 11;
int primes[] = {2, 3, 5, 7, 11, 13};
unsigned masks[4] = {0xFF, 0xFF00u, -1};
char hello[] = "hello";
char exact[3] = "abc";
char room[8] = "ab";
char digits[] = {'0', '1', '2', 0};
char high[] = {200, 255, 1};
int colours[] = {RED, GREEN | BLUE, RED + GREEN + BLUE, sizeof(int) * 3,};
int zeros[3];
char text[4];
int after = 22;

void show(char *tag, int a, int b) {
    print(tag);
    print(" ");
    print_int(a);
    print(" ");
    print_int(b);
    println("");
}

int sum(int *p, int n) {
    int s = 0;
    for (int i = 0; i < n; i++) s += p[i];
    return s;
}

// a local array with values gets them again each time its declaration runs
int fresh(int change) {
    int t[4] = {10, 20};
    char w[] = "xyz";
    int r = t[0] + t[1] + t[2] + t[3] + w[0] + w[3];
    t[2] = change;
    w[0] = 'a';
    return r + t[2] - change;
}

int main() {
    println("values test");
    // global arrays
    show("A5", sum(primes, 6), (int)sizeof primes);
    show("A5", (int)masks[1], (int)(masks[2] == 0xFFFFFFFFu));
    show("A5", (int)masks[3], (int)sizeof masks);
    print("A5 ");
    print(hello);
    print(" ");
    print(digits);
    print(" ");
    print(room);
    println("");
    show("A5", (int)sizeof hello, (int)sizeof exact);
    show("A5", exact[0] + exact[2], room[7]);
    show("A5", high[0] + high[1], high[2]);
    show("A5", colours[0] + colours[1] + colours[2], colours[3]);
    show("A5", (int)(sizeof colours / sizeof colours[0]), zeros[0] + zeros[1] + zeros[2]);
    show("A5", before, after);
    // they are variables: changed, then read again
    primes[0] = 100;
    hello[0] = 'j';
    text[0] = 'o';
    text[1] = 'k';
    show("A5", sum(primes, 6), text[0] + text[1]);
    print("A5 ");
    println(hello);
    // local arrays
    int sq[] = {1, 4, 9, 16, 25, 36, 49};
    char word[8] = "local";
    unsigned u[3] = {7};
    show("A5", sq[0] + sq[6], (int)sizeof sq);
    print("A5 ");
    print(word);
    println("");
    show("A5", word[5] + word[7], (int)sizeof word);
    show("A5", (int)(u[0] + u[1] + u[2]), (int)sizeof u);
    show("A5", fresh(5), fresh(6));
    int total = 0;
    for (int r = 0; r < 3; r++) {
        int t[3] = {r, 1};
        total += t[0] + t[1] + t[2];
        t[2] = 99;
    }
    show("A5", total, sum(sq, 7));
    int pair[3] = {sum(primes, 2), before * 2};
    show("A5", pair[0] + pair[2], pair[1]);
    println("done");
    return 0;
}
