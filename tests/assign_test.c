// cBelle: an assignment and ++ / -- as a value (plan_sprache.md A3 and A4), on every target, with the console
// functions all have (as locals_test.c). Each line is a check; gcc -m32 -funsigned-char -fwrapv prints the same
// lines (assign_test.out).
#include "console.c"

struct node {
    int n;
    struct node *next;
};

int g = 0, h = 0;
int calls = 0;
char text[16];
int numbers[8];
struct node nodes[4];

// a tag and its numbers on one line
void show1(char *tag, int a) {
    print(tag);
    print(" ");
    print_int(a);
    println("");
}

void show2(char *tag, int a, int b) {
    print(tag);
    print(" ");
    print_int(a);
    print(" ");
    print_int(b);
    println("");
}

void show3(char *tag, int a, int b, int c) {
    print(tag);
    print(" ");
    print_int(a);
    print(" ");
    print_int(b);
    print(" ");
    print_int(c);
    println("");
}

// the next node of the list from p on, 0 at its end (as a pointer that a while tests)
struct node *next_of(struct node *p) {
    calls++;
    return p->next;
}

int twice(int v) {
    return 2 * v;
}

int main() {
    println("assign test");
    // a = b = 0, of locals and globals, the value of the whole
    int a = 5, b = 6, c = 7;
    a = b = c = 3;
    show3("A1", a, b, c);
    g = h = 41;
    show2("A1", g, h);
    a = (b = 4) + (c = 5);
    show3("A1", a, b, c);
    show1("A1", twice(a = 21));
    // if ((x = f()) != 0) and while ((c = s[i]) != 0)
    nodes[0].n = 1;
    nodes[0].next = &nodes[1];
    nodes[1].n = 2;
    nodes[1].next = &nodes[2];
    nodes[2].n = 3;
    nodes[2].next = 0;
    struct node *p = &nodes[0];
    int sum = p->n;
    while ((p = next_of(p)) != 0) sum += p->n;
    show2("A1", sum, calls);
    char *s = "hello";
    int i = 0, n = 0;
    while ((c = s[i]) != 0) {
        if (c == 'l') n++;
        i++;
    }
    show2("A1", i, n);
    if ((a = 0) != 0) println("A1 wrong");
    else show1("A1", a);
    // compound assignments as a value: the new value
    a = 10;
    b = (a += 5);
    show2("A2", a, b);
    b = (a -= 3) * 2;
    show2("A2", a, b);
    b = (a <<= 2);
    show2("A2", a, b);
    unsigned u = 7;
    unsigned v = (u *= 3u);
    show2("A2", (int)u, (int)v);
    // x++, x--, ++x, --x as a value
    a = 5;
    b = a++;
    show2("A3", a, b);
    b = a--;
    show2("A3", a, b);
    b = ++a;
    show2("A3", a, b);
    b = --a;
    show2("A3", a, b);
    b = a++ + 10;
    show2("A3", a, b);
    g = 9;
    b = g++ * 2;
    show2("A3", g, b);
    b = --g;
    show2("A3", g, b);
    // p[n++] = c, *p++ = c, c = *p++: the copy of a text
    n = 0;
    text[n++] = 'a';
    text[n++] = 'b';
    text[n++] = 'c';
    text[n] = 0;
    print("A4 ");
    print(text);
    print(" ");
    print_int(n);
    println("");
    char *q = text;
    *q++ = 'x';
    *q++ = 'y';
    show2("A4", text[0] + 0, (int)(q - text));
    char *from = "copy", *to = text;
    while ((*to++ = *from++) != 0) {
    }
    print("A4 ");
    print(text);
    print(" ");
    print_int((int)(to - text));
    println("");
    q = text;
    c = *q++;
    show2("A4", c, (int)(q - text));
    // int * and struct pointers step by an element
    int *ip = numbers;
    *ip++ = 11;
    *ip++ = 22;
    *ip++ = 33;
    show3("A5", numbers[0], numbers[2], (int)(ip - numbers));
    ip = numbers;
    a = *ip++;
    a += *ip++;
    show2("A5", a, *ip);
    struct node *np = nodes;
    struct node *old = np++;
    show2("A5", old->n, np->n);
    np = &nodes[2];
    old = np--;
    show2("A5", old->n, np->n);
    // elements and fields: ++ and -- as a value
    numbers[3] = 7;
    a = numbers[3]++;
    show2("A6", a, numbers[3]);
    a = ++numbers[3];
    show2("A6", a, numbers[3]);
    a = nodes[0].n++;
    show2("A6", a, nodes[0].n);
    p = &nodes[1];
    a = p->n--;
    show2("A6", a, p->n);
    a = (*ip)++;
    show2("A6", a, *ip);
    // a char element: the value is the byte stored
    text[0] = 250;
    a = (text[1] = 300);
    show2("A7", a, text[1] + 0);
    a = text[0]++ + 0;
    show2("A7", a, text[0] + 0);
    text[0] = 255;
    a = ++text[0];
    show2("A7", a, text[0] + 0);
    a = (text[2] += 10);
    show2("A7", a, text[2] + 0);
    // in a for and as an argument
    int total = 0;
    for (i = 0; i < 4; total += i++) {
    }
    show2("A8", i, total);
    show1("A8", twice(n++));
    show1("A8", n);
    // a statement ++x and --x
    a = 1;
    ++a;
    --a;
    --a;
    show1("A8", a);
    println("done");
    return 0;
}
