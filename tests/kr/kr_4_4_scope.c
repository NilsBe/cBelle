// K&R 4.4/4.5: scope rules: a "header" part with extern declarations, the definitions after their first use
#include <stdio.h>

/* what a header file calc.h would hold */
#define STACKSIZE 8
extern int depth;
extern int stack[];
void push(int);
int pop(void);
int counter(void);

int main() {
    int i;
    for (i = 1; i <= 5; i++)
        push(i * i);
    printf("depth %d\n", depth);
    while (depth > 0)
        printf("%d ", pop());
    printf("\n");
    i = counter();
    i = counter();
    printf("counter %d\n", i);
    return 0;
}

/* stack.c */
int depth = 0;
int stack[STACKSIZE];

void push(int x) {
    if (depth < STACKSIZE)
        stack[depth++] = x;
}

int pop(void) {
    return depth > 0 ? stack[--depth] : 0;
}

/* counter.c: a file-scope variable only this part uses */
static int count = 100;

int counter(void) {
    return count++;
}
