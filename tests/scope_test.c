// A name in an inner block that is there already (plan_tcc.md 17): a local hides a global variable and a local of a
// block around it up to the end of its block, as in C; the output must match gcc's
#include <stdio.h>

int ch = 7;
int tab[3] = {1, 2, 3};
char name[8] = "global";

struct pair {
    int a, b;
};

// a local with the name of a global, the global again behind its block
int hide_global() {
    int sum = ch;
    {
        int ch = 100;
        sum += ch;
        ch++;
        sum += ch;
    }
    sum += ch;
    int tab = 5;                // a global array hidden by an int
    return sum + tab;
}

// the same name in blocks inside each other, of the same type and of others
int nested(int n) {
    int x = n;
    int r = 0;
    {
        int x = n * 10;
        r += x;
        {
            char x = 'A';
            r += x;
            {
                int x = 3;
                r += x;
            }
            r += x;
        }
        r += x;
    }
    r += x;
    return r;
}

// blocks one behind the other and inside each other: a slot of a block that has ended is free again, but not the
// one a local around still has
int slots() {
    int r = 0;
    {
        int x = 1;
        r += x;
    }
    {
        int x = 20;
        {
            int x = 300;
            {
                int x = 4000;
                r += x;
            }
            r += x;
        }
        r += x;
    }
    return r;
}

// a parameter hidden in a block of the function, a for with its own i and one in its body
int params(int a, int b) {
    int r = 0;
    for (int i = 0; i < 3; i++) {
        int i2 = i;
        {
            int a = i * 100;
            r += a + i2;
        }
        r += a;
    }
    for (int i = 0; i < 2; i++) {
        int i = 9;
        r += i;
    }
    if (b > 0) {
        int b = -1;
        r += b;
    }
    return r + b;
}

// addresses and pointers: each local its own place
int places() {
    int v = 1;
    int *p = &v;
    {
        int v = 2;
        int *q = &v;
        *q += 40;
        *p += 10;
        if (p == q) return -1;
        return v + *p;
    }
}

// a struct and an array hiding a local of another kind, a loop that comes again
int kinds() {
    int r = 0;
    int s = 4;
    for (int k = 0; k < 3; k++) {
        struct pair s;
        s.a = k;
        s.b = k * 2;
        r += s.a + s.b;
        {
            int s[3];
            s[0] = 1;
            s[1] = 2;
            s[2] = k;
            r += s[0] + s[1] + s[2];
        }
    }
    return r + s;
}

// a static variable of an inner block with the name of a local around
int counter() {
    int n = 1000;
    {
        static int n = 0;
        n++;
        return n;
    }
}

// a static variable with the name of a global
int statics() {
    int r = ch;
    {
        static int ch = 1;
        ch *= 2;
        r += ch;
    }
    return r + ch;
}

// a local hiding a function: an int, a pointer to a function, a static variable; args, a function of the console
// library of cBelle
int twice(int x) {
    return 2 * x;
}

int add2(int a, int b) {
    return a + b;
}

int functions() {
    int r = twice(3);
    {
        int twice = 10;
        r += twice;
        twice++;
        r += twice;
    }
    r += twice(4);
    {
        int (*twice)(int, int) = add2;
        r += twice(20, 30);
    }
    {
        static int add2 = 7;
        add2 += 1;
        r += add2;
    }
    int args = 1;
    return r + add2(100, 200) + args;
}

int main() {
    printf("globals: %d %d %s\n", hide_global(), ch, name);
    {
        char name[4] = "loc";
        printf("array: %s %d\n", name, tab[2]);
    }
    printf("nested: %d %d\n", nested(2), nested(-5));
    printf("slots: %d\n", slots());
    printf("params: %d %d\n", params(5, 1), params(1, 0));
    printf("places: %d\n", places());
    printf("kinds: %d\n", kinds());
    counter();
    counter();
    printf("static: %d\n", counter());
    int first = statics();
    printf("static global: %d %d\n", first, statics());
    int once = functions();
    printf("functions: %d %d\n", once, functions());
    return 0;
}
