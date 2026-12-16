// typedef_array_test.c: the typedef of an array (typedef int jmp_buf[6]): a global, a local, several behind one type,
// with values, a field of a struct, a parameter (a pointer to the first element), extern, static in a function,
// sizeof, of char, short, long long and structs, a typedef of such a typedef. Output typedef_array_test.out, the same
// as gcc.
#include <stdio.h>

typedef int buffer[6];
typedef char name16[16];
typedef short pair[2];
typedef struct point {
    int x, y;
} point;
typedef point line[2];
typedef buffer other;

buffer g;
buffer h = {1, 2, 3};
name16 title = "cbelle";
extern buffer g;
line diagonal = {{0, 0}, {3, 4}};

struct state {
    int id;
    buffer saved;
    name16 label;
    pair p;
};

struct state st;

int sum(buffer b) {
    int total = 0;
    for (int i = 0; i < 6; i++) total += b[i];
    return total;
}

int count_calls() {
    static buffer calls;
    calls[0]++;
    return calls[0];
}

int main() {
    buffer a, b;
    other c = {10, 20};
    name16 local_name = "local";
    pair q = {-1, 7};
    for (int i = 0; i < 6; i++) {
        a[i] = i;
        b[i] = i * i;
        g[i] = 100 + i;
    }
    printf("sum %d %d %d %d %d\n", sum(a), sum(b), sum(c), sum(g), sum(h));
    printf("%s %s %d %d\n", title, local_name, q[0], q[1]);
    st.id = 5;
    st.saved[5] = 42;
    st.label[0] = 'x';
    st.p[1] = -3;
    struct state *s = &st;
    printf("state %d %d %c %d %d\n", s->id, s->saved[5], s->label[0], s->p[1], sum(s->saved));
    printf("diagonal %d %d %d %d\n", diagonal[0].x, diagonal[1].x, diagonal[1].y, diagonal[0].y);
    count_calls();
    count_calls();
    printf("calls %d\n", count_calls());
    printf("sizeof %d %d %d %d %d %d %d\n", (int)sizeof(buffer), (int)sizeof(name16), (int)sizeof(pair), (int)sizeof(line),
           (int)sizeof a, (int)sizeof title, (int)sizeof(struct state));
    return 0;
}
