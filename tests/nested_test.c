// cBelle: a struct as a field of a struct (plan_sprache.md G2) and enum as a type (G3) on every target, with the
// console functions all have: struct rect { struct point a, b; } (K&R 6.2), an array of structs as a field, o.i.x,
// p->a.x, &r.a, a copy of r.a, r.a as a parameter and a value, values in { }, a struct of chars at an odd place;
// enum color c, as a parameter, a value, a field, typedef enum, enum { A, B } x. Each line is a check;
// gcc -m32 -funsigned-char -fwrapv prints the same lines (nested_test.out).
#include "console.c"

void show(char *tag, int a) {
    print(tag);
    print(" ");
    print_int(a);
    println("");
}

struct point {
    int x;
    int y;
};

struct rect {
    struct point a;
    struct point b;
};

struct shape {
    char kind;
    struct point corners[3];
    int count;
};

struct rgb {
    char r, g, b;
};

struct pixel {
    char tag;
    struct rgb color;
    short depth;
    struct rgb more[2];
};

enum color { RED, GREEN = 5, BLUE };
typedef enum { SMALL = 1, LARGE = 2 } size_kind;

struct item {
    enum color color;
    size_kind size;
    struct rect box;
};

enum { NORTH, EAST, SOUTH, WEST } heading = SOUTH;

struct rect screen = {{0, 0}, {640, 480}};
struct rect flat = {1, 2, 3, 4};
struct shape triangle = {'t', {{0, 0}, {4, 0}, {0, 3}}, 3};
struct pixel dot = {'p', {10, 20, 30}, -7, {{1, 2, 3}, {4, 5, 6}}};
struct item items[2] = {{GREEN, LARGE, {{1, 1}, {2, 2}}}, {BLUE, SMALL}};

int width(struct rect r) {
    return r.b.x - r.a.x;
}

int area(struct rect *r) {
    return (r->b.x - r->a.x) * (r->b.y - r->a.y);
}

struct point middle(struct rect r) {
    struct point m;
    m.x = (r.a.x + r.b.x) / 2;
    m.y = (r.a.y + r.b.y) / 2;
    return m;
}

int length_x(struct point p, struct point q) {
    return q.x - p.x;
}

enum color next_color(enum color c) {
    if (c == RED) return GREEN;
    if (c == GREEN) return BLUE;
    return RED;
}

int main() {
    show("screen b.x", screen.b.x);
    show("screen b.y", screen.b.y);
    show("flat", flat.a.x * 1000 + flat.a.y * 100 + flat.b.x * 10 + flat.b.y);
    show("sizeof rect", sizeof(struct rect));
    show("sizeof shape", sizeof(struct shape));
    show("sizeof pixel", sizeof(struct pixel));
    show("sizeof screen.a", sizeof screen.a);
    show("sizeof triangle.corners", sizeof triangle.corners);
    show("width", width(screen));
    show("area", area(&screen));
    struct point m = middle(screen);
    show("middle", m.x * 1000 + m.y);
    show("middle x", middle(screen).x);
    show("length", length_x(screen.a, screen.b));
    struct rect *p = &screen;
    p->a.x = 10;
    p->a.y += 5;
    show("pointer a", screen.a.x * 100 + screen.a.y);
    struct point *pa = &screen.b;
    pa->y = 400;
    show("address b", screen.b.y);
    struct point copy = screen.b;
    show("copy", copy.x + copy.y);
    screen.a = copy;
    show("assigned", screen.a.x);
    int sum = 0;
    for (int i = 0; i < triangle.count; i++) sum += triangle.corners[i].x * 10 + triangle.corners[i].y;
    show("triangle", sum);
    triangle.corners[2].y = 9;
    show("triangle set", triangle.corners[2].y);
    struct shape *sp = &triangle;
    show("shape pointer", sp->corners[1].x + sp->kind);
    show("dot", dot.tag + dot.color.r + dot.color.g + dot.color.b + dot.depth);
    show("dot more", dot.more[1].b * 10 + dot.more[0].r);
    dot.color.g = 99;
    show("dot set", dot.color.g);
    struct pixel *dp = &dot;
    dp->more[0].g = 77;
    show("dot pointer", dot.more[0].g + dp->color.b);

    // locals
    struct rect local = {{1, 2}, {screen.b.x, 8}};
    show("local", local.b.x + local.a.y);
    struct rect local_copy = local;
    local_copy.a.x = 50;
    show("local copy", local_copy.a.x + local.a.x);
    struct shape local_shape;
    local_shape.corners[1].y = 6;
    local_shape.count = 2;
    show("local shape", local_shape.corners[1].y * local_shape.count);
    struct rect boxes[2] = {{{0, 0}, {2, 2}}, {{1, 1}, {4, 5}}};
    show("boxes", area(&boxes[1]) + boxes[0].b.y);
    boxes[1].a = boxes[0].b;
    show("boxes set", boxes[1].a.x);

    // enum as a type
    enum color c = RED;
    c = next_color(c);
    show("color", c);
    show("next", next_color(c));
    show("heading", heading);
    show("item 0", items[0].color * 10 + items[0].size);
    show("item 1", items[1].color * 10 + items[1].size + items[1].box.b.x);
    show("item box", items[0].box.b.y);
    size_kind s = LARGE;
    show("typedef enum", s);
    show("sizeof enum", sizeof(enum color));
    enum color colors[3] = {BLUE, RED, GREEN};
    show("enum array", colors[0] + colors[2]);
    show("cast", (enum color)1 + 1);
    return 0;
}
