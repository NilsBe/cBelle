// cBelle: the values of a struct (plan_sprache.md G4) on every target, with the console functions all have: a struct
// and an array of them at the top level and in a function, static, the { } of an element left out, an open size, the
// rest 0, a string and a function as the value of a pointer, a char array with a string, an array field, char and
// short fields, a union (its first field), constants of an enum, any expression in a function. Each line is a check;
// gcc -m32 -funsigned-char -fwrapv prints the same lines (struct_init_test.out).
#include "console.c"

void show(char *tag, int a) {
    print(tag);
    print(" ");
    print_int(a);
    println("");
}

void show_text(char *tag, char *s) {
    print(tag);
    print(" ");
    println(s);
}

enum { RED = 1, GREEN = 2, BLUE = 4 };

struct point {
    int x;
    int y;
};

struct key {
    char *word;
    int count;
};

struct mixed {
    char c;
    short s;
    int i;
    unsigned u;
    char name[6];
    short list[3];
};

union number {
    int i;
    char bytes[4];
};

int twice(int v) {
    return 2 * v;
}

int square(int v) {
    return v * v;
}

struct op {
    char *name;
    int (*f)(int);
};

struct point origin = {0, 0};
struct point corner = {640, 480};
struct point half = {5};
struct point empty_point;
struct point line[2] = {{1, 2}, {3, 4}};
struct point flat[] = {10, 20, 30, 40, 50};
struct point open_size[] = {{7, 8}, {9, 10}, {11, 12},};
struct key keytab[] = {
    {"auto", 0},
    {"break", 0},
    {"case", 3},
    {"char", 0}
};
struct key keys_flat[] = {"do", 1, "else", 2};
struct mixed mix = {'a', -2, 70000, 0xFFFFFFFF, "hi", {-1, 2}};
struct mixed mix_rest = {'z'};
union number num = {0x41424344};
struct op ops[] = {{"twice", twice}, {"square", square}};
struct point colors = {RED | BLUE, GREEN * 3 + 1};
struct key no_key = {0, -1};

void show_point(char *tag, struct point *p) {
    print(tag);
    print(" ");
    print_int(p->x);
    print(" ");
    print_int(p->y);
    println("");
}

int counter() {
    static struct point calls = {100, 0};
    calls.y++;
    return calls.x + calls.y;
}

int main() {
    show_point("origin", &origin);
    show_point("corner", &corner);
    show_point("half", &half);
    show_point("empty", &empty_point);
    show_point("line 0", &line[0]);
    show_point("line 1", &line[1]);
    show("flat count", sizeof flat / sizeof flat[0]);
    show_point("flat 0", &flat[0]);
    show_point("flat 2", &flat[2]);
    show("open count", sizeof open_size / sizeof open_size[0]);
    show_point("open 2", &open_size[2]);
    int n = sizeof keytab / sizeof keytab[0];
    show("keys", n);
    for (int i = 0; i < n; i++) {
        print(keytab[i].word);
        print(" ");
        print_int(keytab[i].count);
        println("");
    }
    show("keys flat", sizeof keys_flat / sizeof keys_flat[0]);
    show_text("keys flat 1", keys_flat[1].word);
    show("keys flat 1 count", keys_flat[1].count);
    show("mix c", mix.c);
    show("mix s", mix.s);
    show("mix i", mix.i);
    show("mix u", mix.u == 0xFFFFFFFF);
    show_text("mix name", mix.name);
    show("mix list", mix.list[0] * 100 + mix.list[1] * 10 + mix.list[2]);
    show("mix rest", mix_rest.c + mix_rest.s + mix_rest.i + mix_rest.name[0] + mix_rest.list[2]);
    show("union", num.bytes[0]);
    for (int i = 0; i < 2; i++) {
        print(ops[i].name);
        print(" ");
        print_int(ops[i].f(6));
        println("");
    }
    show_point("colors", &colors);
    show("no key", no_key.word == 0);
    show("no key count", no_key.count);
    counter();
    show("static", counter());

    // in a function: any expression
    int a = 3, b = 4;
    struct point local = {a + 1, b * 2};
    show_point("local", &local);
    struct point local_half = {a};
    show_point("local half", &local_half);
    struct point copy = local;
    show_point("copy", &copy);
    struct point local_line[3] = {{1, a}, {b, 2}};
    show_point("local line 0", &local_line[0]);
    show_point("local line 1", &local_line[1]);
    show_point("local line 2", &local_line[2]);
    struct point local_open[] = {a, b, 5, 6, 7};
    show("local open count", sizeof local_open / sizeof local_open[0]);
    show_point("local open 2", &local_open[2]);
    struct key local_key = {"local", a * 10};
    show_text("local key", local_key.word);
    show("local key count", local_key.count);
    struct mixed local_mix = {'b', -3, a, 7, "abc", {a, -4}};
    show("local mix c", local_mix.c);
    show("local mix s", local_mix.s);
    show("local mix i", local_mix.i);
    show_text("local mix name", local_mix.name);
    show("local mix list", local_mix.list[0] * 100 + local_mix.list[1] * 10 + local_mix.list[2]);
    struct op local_op = {"local twice", twice};
    show("local op", local_op.f(a));
    union number local_num = {0x31323334};
    show("local union", local_num.bytes[3]);
    struct point colors_local = {RED, BLUE};
    show_point("colors local", &colors_local);
    // each time the code comes there: the values again
    for (int i = 0; i < 2; i++) {
        struct point again = {i, 9};
        again.y = again.y + again.x;
        show_point("again", &again);
    }
    return 0;
}
