// K&R 4.6: static variables: internal to a file and a local one that keeps its value between calls
#include <stdio.h>

static int calls = 0;
static char buf[10];
static int bufp = 0;

static int getch(char *src, int *pos) {
    calls++;
    if (bufp > 0)
        return buf[--bufp];
    return src[*pos] ? src[(*pos)++] : -1;
}

static void ungetch(int c) {
    if (bufp < 10)
        buf[bufp++] = c;
}

int next_id(void) {
    static int id = 1000;
    return id++;
}

int fib_step(void) {
    static int a = 0, b = 1;
    int t = a;
    a = b;
    b = t + b;
    return t;
}

int main() {
    char *text = "abcde";
    int pos = 0, c, i;
    c = getch(text, &pos);
    ungetch(c);
    ungetch('Z');
    while ((c = getch(text, &pos)) != -1)
        putchar(c);
    printf("\ncalls %d\n", calls);
    for (i = 0; i < 4; i++)
        printf("id %d\n", next_id());
    for (i = 0; i < 12; i++)
        printf("%d ", fib_step());
    printf("\n");
    return 0;
}
