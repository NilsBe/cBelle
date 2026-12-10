// cBelle: pointers to functions (plan_sprache.md B5) on every target, with the console functions all have: a
// variable, a parameter (a callback), a typedef, an array as a table (global with values, local), a field of a struct,
// (*f)(x), &f, NULL and comparisons, an own qsort. Each line is a check; gcc -m32 -funsigned-char -fwrapv prints the
// same lines (funcptr_test.out).
#include "console.c"

void show(char *tag, int a) {
    print(tag);
    print(" ");
    print_int(a);
    println("");
}

int add(int a, int b) {
    return a + b;
}

int sub(int a, int b) {
    return a - b;
}

int mul(int a, int b) {
    return a * b;
}

int twice(int x) {
    return 2 * x;
}

int square(int x) {
    return x * x;
}

int counter = 0;

void count(void) {
    counter++;
}

char *greet(char *name) {
    return name + 1;
}

typedef int (*op_fn)(int, int);

op_fn table[] = {add, sub, mul};
int (*ops[3])(int, int) = {sub, mul, add};
int (*single)(int) = square;
op_fn none;

struct button {
    char *name;
    int (*press)(int);
    void (*done)(void);
};

// a callback: f for each element
int sum_map(int *a, int n, int (*f)(int)) {
    int s = 0;
    for (int i = 0; i < n; i++)
        s += f(a[i]);
    return s;
}

int apply(op_fn f, int a, int b) {
    return (*f)(a, b);
}

// a pointer to a function as the value of a function
op_fn pick(int i) {
    if (i == 0)
        return add;
    return table[i];
}

// sort with a comparison through a pointer
int less_up(int a, int b) {
    return a < b;
}

int less_down(int a, int b) {
    return a > b;
}

void sort(int *a, int n, int (*less)(int, int)) {
    for (int i = 1; i < n; i++) {
        int v = a[i], j = i - 1;
        while (j >= 0 && less(v, a[j])) {
            a[j + 1] = a[j];
            j--;
        }
        a[j + 1] = v;
    }
}

int main() {
    int (*f)(int, int) = add;
    show("f", f(3, 4));
    f = sub;
    show("f sub", f(3, 4));
    f = &mul;
    show("(*f)", (*f)(3, 4));
    for (int i = 0; i < 3; i++)
        show("table", table[i](10, 3));
    for (int i = 0; i < 3; i++)
        show("ops", ops[i](10, 3));
    show("single", single(7));
    show("none", none == 0);
    none = table[2];
    show("none set", none(6, 7));
    show("same", none == mul);
    show("other", none != add);

    int a[5] = {3, 1, 4, 1, 5};
    show("map twice", sum_map(a, 5, twice));
    show("map square", sum_map(a, 5, square));
    show("apply", apply(sub, 9, 4));
    show("pick 0", pick(0)(2, 5));
    show("pick 2", pick(2)(2, 5));

    op_fn local[2] = {mul, add};
    show("local", local[0](6, 7) + local[1](6, 7));

    struct button b;
    b.name = "ok";
    b.press = twice;
    b.done = count;
    struct button *p = &b;
    show("press", p->press(21));
    p->done();
    b.done();
    (*p->done)();
    show("counter", counter);
    print(greet("xhello"));
    println("");

    void (*g)(void) = count;
    g();
    show("counter", counter);

    sort(a, 5, less_up);
    for (int i = 0; i < 5; i++)
        show("up", a[i]);
    sort(a, 5, less_down);
    for (int i = 0; i < 5; i++)
        show("down", a[i]);
    return 0;
}
