// cBelle: static variables in a function (plan_sprache.md A6) on every target, with the console functions all have
// (as values_test.c): a global with the name of a local, its value from the start of the program, kept between the
// calls. Each line is a check; gcc -m32 -funsigned-char -fwrapv prints the same lines (static_test.out).
#include "console.c"

struct pair {
    int a;
    int b;
};

int other = 5;

void show(char *tag, int a, int b) {
    print(tag);
    print(" ");
    print_int(a);
    print(" ");
    print_int(b);
    println("");
}

// a counter that keeps its value between the calls
int next_number() {
    static int calls = 0;
    calls++;
    return calls;
}

// two functions with a static variable of the same name: each its own
int count_a() {
    static int count = 100;
    count += 1;
    return count;
}

int count_b() {
    static int count = 200;
    count += 10;
    return count;
}

// a table with values, a buffer, a string, several in one declaration, unsigned and a pointer
int digit_sum(int n) {
    static int weights[] = {1, 2, 3, 4};
    static char name[] = "abc";
    static int first = 7, second;
    static unsigned mask = 0xFF00u;
    static int *last = 0;
    second += n;
    last = &second;
    return weights[n & 3] + name[1] + first + *last + (int)(mask >> 8) + (int)sizeof weights;
}

// a buffer that keeps its text: the address of the static stays valid after the return
char *remember(int c) {
    static char text[8];
    static int used;
    if (used < 7) {
        text[used] = c;
        used++;
        text[used] = 0;
    }
    return text;
}

// a struct and an array of structs
int pairs(int n) {
    static struct pair p;
    static struct pair many[3];
    p.a += n;
    many[n % 3].b += p.a;
    return many[0].b + many[1].b + many[2].b;
}

// a static in an inner block, and a local of the same name in another block
int blocks(int n) {
    int sum = 0;
    if (n > 0) {
        static int seen;
        seen++;
        sum += seen;
    }
    {
        int seen = 1000;
        sum += seen;
    }
    return sum;
}

// a recursion: all calls share the one static
int depth(int n) {
    static int deepest;
    if (n > deepest) deepest = n;
    if (n < 5) depth(n + 1);
    return deepest;
}

// the calls one after the other (C leaves the order of the arguments open)
int main() {
    int a = next_number();
    int b = next_number();
    show("calls", a, b);
    a = next_number();
    b = next_number();
    show("calls again", a, b);
    show("count a b", count_a(), count_b());
    show("count a b again", count_a(), count_b());
    a = digit_sum(1);
    b = digit_sum(2);
    show("digit_sum", a, b);
    remember('h');
    remember('i');
    char *t = remember('!');
    print("remember ");
    println(t);
    a = remember('x') == t;
    show("remember same", a, t[3]);
    a = pairs(1);
    b = pairs(2);
    show("pairs", a, b);
    a = pairs(3);
    b = pairs(4);
    show("pairs again", a, b);
    a = blocks(1);
    b = blocks(2);
    show("blocks", a, b);
    a = blocks(0);
    b = blocks(5);
    show("blocks zero", a, b);
    a = depth(0);
    b = depth(7);
    show("depth", a, b);
    show("other", other, 0);
    return 0;
}
