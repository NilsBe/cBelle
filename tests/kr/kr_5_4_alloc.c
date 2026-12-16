// K&R 5.4: address arithmetic, a stack allocator alloc/afree on a static buffer
#include <stdio.h>
#include <string.h>

#define ALLOCSIZE 100

static char allocbuf[ALLOCSIZE];
static char *allocp = allocbuf;

char *alloc(int n) {
    if (allocbuf + ALLOCSIZE - allocp >= n) {
        allocp += n;
        return allocp - n;
    }
    return 0;
}

void afree(char *p) {
    if (p >= allocbuf && p < allocbuf + ALLOCSIZE)
        allocp = p;
}

int used(void) {
    return allocp - allocbuf;
}

int main() {
    char *a, *b, *c, *d;

    a = alloc(10);
    strcpy(a, "first");
    b = alloc(30);
    strcpy(b, "second block");
    printf("used %d, b - a = %d\n", used(), (int)(b - a));
    c = alloc(70);
    printf("big alloc %s\n", c == NULL ? "failed" : "worked");
    c = alloc(60);
    printf("alloc 60 %s, used %d\n", c != NULL ? "worked" : "failed", used());
    afree(c);
    printf("after afree used %d\n", used());
    afree(b);
    d = alloc(5);
    printf("d == b: %d, used %d\n", d == b, used());
    printf("%s %s\n", a, b);
    if (d > a && d <= a + 10)
        printf("d follows a\n");
    afree(allocbuf);
    printf("used %d\n", used());
    return 0;
}
