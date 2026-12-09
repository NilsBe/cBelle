// cBelle: goto and labels (plan_sprache.md A8) on every target, with the console functions all have (as
// values_test.c). Each line is a check; gcc -m32 -funsigned-char -fwrapv prints the same lines (goto_test.out).
#include "console.c"

void show(char *tag, int a, int b) {
    print(tag);
    print(" ");
    print_int(a);
    print(" ");
    print_int(b);
    println("");
}

// a loop made of goto: back to a label above
int sum_to(int n) {
    int i = 1, sum = 0;
again:
    sum += i;
    i++;
    if (i <= n)
        goto again;
    return sum;
}

// out of two loops at once: the first pair whose product is n
int find_pair(int n) {
    int a, b;
    for (a = 1; a < 20; a++) {
        for (b = a; b < 20; b++) {
            if (a * b == n)
                goto found;
        }
    }
    return -1;
found:
    return a * 100 + b;
}

// the cleanup at the end, as C code does it after an error: each step that fails jumps to what undoes the ones before
int steps_done = 0;

int run_steps(int fail_at) {
    int result = 0;
    steps_done = 1;
    if (fail_at == 1)
        goto undo_none;
    steps_done = 2;
    if (fail_at == 2)
        goto undo_one;
    steps_done = 3;
    if (fail_at == 3)
        goto undo_two;
    result = 1;
    return result;
undo_two:
    steps_done -= 1;
undo_one:
    steps_done -= 1;
undo_none:
    return -fail_at;
}

// a label with the name of a variable (labels have names of their own), a label in front of a block
int names(int x) {
    int done = 0;
    if (x > 5)
        goto done;
    x = x * 10;
done:
    {
        done = x + 1;
    }
    return done;
}

// goto inside a switch, and from a switch out of the loop around it
int count_until_stop(char *s) {
    int letters = 0, i = 0;
    while (1) {
        switch (s[i]) {
        case 0:
            goto end;
        case '.':
            goto end;
        case ' ':
            break;
        default:
            letters++;
            break;
        }
        i++;
    }
end:
    return letters * 100 + i;
}

// the same label names in another function are other labels
int again_elsewhere(int n) {
    int steps = 0;
again:
    if (n > 1) {
        n = n % 2 == 0 ? n / 2 : 3 * n + 1;
        steps++;
        goto again;
    }
    goto found;
found:
    return steps;
}

// forward over code that does not run, a label as the last statement before }: with ;
int skip(int x) {
    goto later;
    x = 1000;
later:
    x++;
    if (x > 0)
        goto out;
    x = -1;
out:
    ;
    return x;
}

int main() {
    show("sum_to", sum_to(10), sum_to(1));
    show("find_pair", find_pair(36), find_pair(97));
    int r = run_steps(0);
    show("run_steps 0", r, steps_done);
    r = run_steps(1);
    show("run_steps 1", r, steps_done);
    r = run_steps(2);
    show("run_steps 2", r, steps_done);
    r = run_steps(3);
    show("run_steps 3", r, steps_done);
    show("names", names(3), names(9));
    show("count_until_stop", count_until_stop("ab cd. ef"), count_until_stop("xyz"));
    show("again_elsewhere", again_elsewhere(6), again_elsewhere(27));
    show("skip", skip(5), skip(-7));
    return 0;
}
