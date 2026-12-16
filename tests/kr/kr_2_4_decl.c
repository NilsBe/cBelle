// K&R 2.4: declarations, several per line, initializers, external and static are zero, const, strlen of the book
#include <stdio.h>

#define MAXLINE 1000

int lower, upper, step;
char c, line[MAXLINE];
int limit = MAXLINE + 1;
float eps = 1.0e-5;
static int counter;

int strlen2(const char s[]) {
    int i;
    i = 0;
    while (s[i] != '\0')
        ++i;
    return i;
}

int next(void) {
    static int calls = 0;
    return ++calls;
}

int main() {
    char esc = '\\';
    int i = 0;
    const double e = 2.71828182845905;
    const char msg[] = "warning: ";

    printf("%d %d %d %d %d\n", lower, upper, step, c, line[MAXLINE - 1]);
    printf("%d %g %d\n", limit, eps, counter);
    printf("%c %d %.5f\n", esc, i, e);
    printf("%s%d\n", msg, strlen2(msg));
    next();
    next();
    printf("calls %d\n", next());
    return 0;
}
