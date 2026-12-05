// cBelle: struct on Windows and on the boards, with the console functions both have (as board_test.c). check.cmd
// compares the output of Windows and of the emulators with struct_test.out. Each line is a check: a field of a
// global struct, of an array of structs, through a pointer, a chain of pointers, an array in a struct, & and sizeof.
#include "console.c"

struct point {
    int x;
    int y;
};

struct node {
    int value;
    unsigned flags;
    const char *label;
    struct node *next;
    int counts[3];
    char name[6];
    unsigned big[2];
};

// one word: an array of it needs no multiplication
struct one {
    int v;
};

enum { NODES = 4, NODE_BYTES = sizeof(struct node) };

struct point origin;
struct point points[5];
struct node nodes[NODES];
struct one ones[3];
unsigned pool[32];
int value = 99;             // a global with the name of a field

// the line "name: value"
void show(const char *name, int v) {
    print(name);
    print(": ");
    print_int(v);
    println("");
}

// a struct through a pointer: the parameter and the value
int sum_point(struct point *p) {
    return p->x + p->y;
}

// a pointer to a struct as the value of a function
struct node *last_node(struct node *n) {
    while (n->next != 0) n = n->next;
    return n;
}

void move(struct point *p, int dx, int dy) {
    p->x += dx;
    p->y = p->y + dy;
}

void add_one(int *p) {
    p[0]++;
}

void globals() {
    origin.x = 3;
    origin.y = origin.x * 4;
    origin.y++;
    show("origin", origin.x * 100 + origin.y);
    show("sum of &origin", sum_point(&origin));
    move(&origin, 10, 20);
    show("moved", origin.x * 100 + origin.y);
}

void arrays() {
    for (int i = 0; i < 5; i++) {
        points[i].x = i;
        points[i].y = i * i;
    }
    int total = 0;
    for (int i = 0; i < 5; i++) total += points[i].x * 10 + points[i].y;
    show("points", total);
    struct point *p = points;
    show("p[3]", p[3].x * 100 + p[3].y);
    p = &points[4];
    show("&points[4]", p->x * 100 + p->y);
    for (int i = 0; i < 3; i++) ones[i].v = 7 * (i + 1);
    show("ones", ones[0].v + ones[1].v * 100 + ones[2].v * 10000);
}

void chain() {
    for (int i = 0; i < NODES; i++) {
        nodes[i].value = (i + 1) * 11;
        nodes[i].next = 0;
        if (i > 0) nodes[i - 1].next = &nodes[i];
    }
    nodes[0].label = "first";
    struct node *n = &nodes[0];
    show("chain", n->next->next->value);
    show("last", last_node(n)->value);
    int sum = 0;
    for (struct node *m = n; m != 0; m = m->next) sum += m->value;
    show("sum of the list", sum);
    print("label: ");
    println(n->label);
    show("value of the global", value);
}

void inner_arrays() {
    struct node *n = &nodes[1];
    for (int i = 0; i < 3; i++) n->counts[i] = (i + 1) * 5;
    n->counts[1] += 100;
    show("counts", n->counts[0] + n->counts[1] + n->counts[2]);
    n->name[0] = 'a';
    n->name[1] = 'b';
    n->name[2] = 'c';
    n->name[3] = 0;
    print("name: ");
    println(n->name);
    nodes[2].name[0] = 'x';
    nodes[2].name[1] = 0;
    print("nodes[2].name: ");
    println(nodes[2].name);
    add_one(&n->counts[2]);
    show("&n->counts[2]", n->counts[2]);
    add_one(&n->value);
    show("&n->value", n->value);
    char *c = &n->name[1];
    show("&n->name[1]", c[0]);
}

void unsigned_fields() {
    struct node *n = &nodes[3];
    n->flags = 0x80000000;
    n->big[1] = 0xFFFFFFF0;
    int above = 0;
    if (n->flags > 5) above++;
    if (n->big[1] > n->flags) above++;
    show("unsigned compares", above);
    show("flags >> 28", (int)(n->flags >> 28));
}

void casts_and_sizes() {
    show("sizeof(struct node)", sizeof(struct node));
    show("NODE_BYTES", NODE_BYTES);
    show("sizeof(struct point *)", sizeof(struct point *));
    show("sizeof(char)", sizeof(char));
    // structs in memory of another type, as the tables of a compiler that grow
    struct point *q = (struct point *)pool;
    for (int i = 0; i < 4; i++) {
        q[i].x = i + 1;
        q[i].y = 0 - i;
    }
    show("pool", (int)pool[0] * 1000 + (int)pool[2] * 100 + (int)pool[6] + q[3].y);
    struct node *none = 0;
    if (none == 0) println("null pointer");
}

int main() {
    println("struct test");
    globals();
    arrays();
    chain();
    inner_arrays();
    unsigned_fields();
    casts_and_sizes();
    println("done");
    return 0;
}
