// setjmp and longjmp of <setjmp.h> (plan_sprache C5): back from the depth of calls, a jmp_buf as a field (tcc's
// error_jmp_buf), longjmp with 0, a loop over longjmp, setjmp in if, switch, while and with !, a setjmp inside the
// call of another one. The output is setjmp_test.out, which gcc gives too (gcc -m32 -funsigned-char).
#include <stdio.h>
#include <setjmp.h>

jmp_buf top;
int depth = 0;

struct state {
    int code;
    jmp_buf error;
};
struct state st;

// down into the calls, back with longjmp from the deepest
void dive(int n) {
    if (n == 0) longjmp(top, 42);
    depth++;
    dive(n - 1);
    printf("never here\n");
}

// an error far down, as tcc has it: its code in the state, back to where it began
void fail(struct state *s, int code) {
    s->code = code;
    longjmp(s->error, code);
}

void check(int x) {
    if (x < 0) fail(&st, -x);
}

int parse(int x) {
    if (setjmp(st.error) == 0) {
        check(x);
        return x * 2;
    }
    return 1000 + st.code;
}

jmp_buf again;
int rounds = 0;

// a setjmp inside: its own jmp_buf, back to the outer one from in there
int inner(int v) {
    jmp_buf mine;
    int r = setjmp(mine);
    if (r == 0) longjmp(mine, v + 1);
    if (r > 3) longjmp(top, r * 10);
    return r;
}

int main() {
    int r = setjmp(top);
    if (r == 0) dive(10);
    printf("dive: %d %d\n", r, depth);

    int a = parse(5);
    int b = parse(-7);
    int c = parse(3);
    printf("parse: %d %d %d\n", a, b, c);

    jmp_buf z;
    switch (setjmp(z)) {
    case 0:
        longjmp(z, 0);
        break;
    case 1:
        printf("zero: setjmp gives 1\n");
        break;
    default:
        printf("zero: wrong\n");
    }

    while (setjmp(again) != 5) {
        rounds++;
        longjmp(again, rounds);
    }
    printf("loop: %d rounds\n", rounds);

    int got = 0;
    if (!setjmp(top)) {
        got = inner(1);
        printf("inner: %d\n", got);
        got = inner(5);
        printf("never here either\n");
    } else {
        printf("inner: back to main\n");
    }
    return 0;
}
